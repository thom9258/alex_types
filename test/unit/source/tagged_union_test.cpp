#include <alex_types/tagged_union.hpp>
#include <gtest/gtest.h>

#include <print>
#include <string>
#include <type_traits>
#include <vector>

using namespace alex;

struct vec2 {
  float x, y;
};

namespace {
using simple_tagged_union = tagged_union<int, double, vec2>;

static_assert(sizeof(simple_tagged_union) ==
              sizeof(std::size_t) + sizeof(vec2));

static_assert(std::is_default_constructible_v<simple_tagged_union>);
static_assert(std::is_destructible_v<simple_tagged_union>);

static_assert(simple_tagged_union::tag_of<int>() == 0);
static_assert(simple_tagged_union::tag_of<double>() == 1);
static_assert(simple_tagged_union::tag_of<vec2>() == 2);
} // namespace

namespace {
using simple_type_list_t = detail::type_list<int, float, std::string>;
static_assert(std::same_as<simple_type_list_t::at<0>, int>);
static_assert(std::same_as<simple_type_list_t::at<1>, float>);
static_assert(std::same_as<simple_type_list_t::at<2>, std::string>);
static_assert(simple_type_list_t::contains<int>());
static_assert(simple_type_list_t::contains<float>());
static_assert(simple_type_list_t::contains<std::string>());
static_assert(!simple_type_list_t::contains<std::vector<double>>());
} // namespace

TEST(tagged_union, default_initialized_is_invalid_tag) {
  auto v = simple_tagged_union{};
  EXPECT_EQ(v.tag(), detail::tagged_union_invalid_tag);
}

TEST(tagged_union, default_initialized_is_none) {
  auto v = simple_tagged_union{};
  EXPECT_EQ(v.initialized(), false);
  EXPECT_EQ(v.is<0>(), false);
  EXPECT_EQ(v.is<1>(), false);
  EXPECT_EQ(v.is<2>(), false);
}

TEST(tagged_union, default_initialized_cant_peek) {
  auto v = simple_tagged_union{};
  EXPECT_EQ(v.peek<int>(), nullptr);
  EXPECT_EQ(v.peek<double>(), nullptr);
  EXPECT_EQ(v.peek<vec2>(), nullptr);

  EXPECT_EQ(v.peek<0>(), nullptr);
  EXPECT_EQ(v.peek<1>(), nullptr);
  EXPECT_EQ(v.peek<2>(), nullptr);
}

TEST(tagged_union, construct_correctly_sets_internal_state) {
  auto v = simple_tagged_union{};

  v.set(27);
  EXPECT_TRUE(v.is<int>());
  EXPECT_EQ(v.tag(), 0);

  v.set(3.13);
  EXPECT_TRUE(v.is<double>());
  EXPECT_EQ(v.tag(), 1);

  v.set(vec2{1.01f, 0.5f});
  EXPECT_TRUE(v.is<vec2>());
  EXPECT_EQ(v.tag(), 2);
}

TEST(tagged_union, set_on_itself) {
  auto v = tagged_union<double, std::string>{};
  v.set(std::string("alice"));
  EXPECT_TRUE(v.is<std::string>());

  { // lvalue
    const auto s = std::string("alex");
    v.set(s);
    EXPECT_TRUE(v.is<std::string>());
  }

  { // rvalue
    v.set(std::string("alex"));
    EXPECT_TRUE(v.is<std::string>());
  }

}

TEST(tagged_union, construct) {
  auto v = simple_tagged_union{};

  v.set(vec2{1.01f, 0.5f});

  switch (v.tag()) {
  case v.tag_of<vec2>():
    std::println("is vec2");
    break;
  case v.tag_of<double>():
    std::println("is double");
    break;
  case v.tag_of<int>():
    std::println("is int");
    break;
  };

  if (int *pi = v.peek<int>()) {
    std::println("modified int");
    *pi = 2;
  } else if (double *pd = v.peek<1>()) {
    std::println("modified double");
    *pd = 3.14;
  } else if (vec2 *pv2 = v.peek<vec2>()) {
    std::println("modified vec2");
    pv2->x = 4;
  }

  const auto stringified =
      v.match([](int i) { return std::format("int {}", i); },
              [](double d) { return std::format("double {}", d); },
              [](vec2 v2) { return std::format("vec2 {},{}", v2.x, v2.y); });
  std::println("value: {}", stringified);

  const auto is_vec2 =
      v.match([](auto) { return false; }, [](vec2) { return true; });
  std::println("was vec2: {}", is_vec2 ? "yes" : "no");
}

TEST(tagged_union, const_match_and_visit) {

  const auto v = std::invoke([]() {
    auto res = simple_tagged_union{};
    res.set(vec2{1.01f, 0.5f});
    return res;
  });

  const auto stringified = v.match(
      [](int i) { return std::format("int {}", i); },
      [](double d) { return std::format("double {}", d); },
      [](const vec2 &v2) { return std::format("vec2 {},{}", v2.x, v2.y); });
  std::println("value: {}", stringified);

  const auto is_vec2 =
      v.match([](auto) { return false; }, [](vec2) { return true; });
  std::println("was vec2: {}", is_vec2 ? "yes" : "no");
}

namespace operator_signal {

struct target {
  target() = default;
  ~target() = default;
  target(const target &) = delete;
  target &operator=(const target &) = delete;
  target(target &&) = default;
  target &operator=(target &&) = default;

  bool constructed = false;
  bool moved = false;
  bool copied = false;
  bool destructed = false;
};

// Check that the tagged union does not care about destructors or constructors
struct object {
  explicit object(std::nullptr_t) = delete;

  explicit object(target *signals) : _signals{signals} {
    _signals->constructed = true;
  }

  object(const object &other) = delete;

  object &operator=(const object &) = delete;

  object(object &&other) {
    std::swap(_signals, other._signals);
    _signals->moved = true;
    other._signals->moved = true;
  }

  object &operator=(object &&other) {
    std::swap(_signals, other._signals);
    _signals->moved = true;
    other._signals->moved = true;
    return *this;
  }

  ~object() { _signals->destructed = true; }

  target *_signals;
};

} // namespace operator_signal

TEST(signaller, signals_works) {
  auto signals = operator_signal::target{};
  {
    auto object = operator_signal::object(&signals);
    EXPECT_TRUE(signals.constructed);
    EXPECT_FALSE(signals.destructed);
  }

  EXPECT_TRUE(signals.destructed);
}

TEST(tagged_union, union_calls_constructor_on_emplace) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_TRUE(signals.constructed);
}

TEST(tagged_union, union_calls_destructors_in_its_own_destructor) {
  auto signals = operator_signal::target{};
  {
    auto v = tagged_union<int, operator_signal::object>{};
    std::ignore = v.emplace<operator_signal::object>(&signals);
    EXPECT_FALSE(signals.destructed);
  }

  EXPECT_TRUE(signals.destructed);
}

TEST(tagged_union, union_calls_destructors_on_emplace) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_FALSE(signals.destructed);

  std::ignore = v.emplace<int>(23);
  EXPECT_TRUE(signals.destructed);
}

TEST(tagged_union, union_calls_destructors_on_lvalue_set) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_FALSE(signals.destructed);

  const auto value = int{23};
  v.set(value);
  EXPECT_TRUE(signals.destructed);
}

TEST(tagged_union, union_calls_destructors_on_rvalue_set) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_FALSE(signals.destructed);

  v.set(23);
  EXPECT_TRUE(signals.destructed);
}
