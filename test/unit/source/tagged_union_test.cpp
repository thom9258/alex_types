#include <alex_types/tagged_union.hpp>
#include <gtest/gtest.h>

#include <print>
#include <string>
#include <type_traits>
#include <vector>

using namespace alex;

inline constexpr const auto long_string =
    "this is a long long string that can not be small string optimized";

namespace {
consteval auto consteval_peek_in_chain() {
  auto chain = detail::union_chain<int, std::string, double>{};
  return detail::union_chain_peek<1>(&chain);
}

static_assert(consteval_peek_in_chain());

consteval auto consteval_construct_in_chain() {
  auto chain = detail::union_chain<int, std::string, double>{};
  auto string = detail::union_chain_construct<1>(&chain, long_string);
  const auto ok = *string == long_string;
  std::destroy_at(string);
  return ok;
}

static_assert(consteval_construct_in_chain());

} // namespace

struct vec2 {
  float x, y;
};

namespace {
using simple_tagged_union = tagged_union<std::string, double, vec2>;

static_assert(sizeof(simple_tagged_union) ==
              sizeof(std::size_t) + sizeof(std::string));

static_assert(std::is_default_constructible_v<simple_tagged_union>);
static_assert(std::is_copy_constructible_v<simple_tagged_union>);
static_assert(std::is_move_constructible_v<simple_tagged_union>);
static_assert(std::is_destructible_v<simple_tagged_union>);
static_assert(simple_tagged_union::tag_of<std::string>() == 0);
static_assert(simple_tagged_union::tag_of<double>() == 1);
static_assert(simple_tagged_union::tag_of<vec2>() == 2);

using simple_type_list_t = detail::type_list<int, float, std::string>;
static_assert(std::same_as<simple_type_list_t::at<0>, int>);
static_assert(std::same_as<simple_type_list_t::at<1>, float>);
static_assert(std::same_as<simple_type_list_t::at<2>, std::string>);
static_assert(simple_type_list_t::contains<int>());
static_assert(simple_type_list_t::contains<float>());
static_assert(simple_type_list_t::contains<std::string>());
static_assert(!simple_type_list_t::contains<std::vector<double>>());

consteval auto consteval_emplace_non_first() -> bool {
  auto v = simple_tagged_union{};
  std::ignore = v.emplace<vec2>(3.2f, 4.7f);
  return v.is<vec2>();
}

static_assert(consteval_emplace_non_first());

consteval auto consteval_emplace_heap_string() -> bool {
  auto v = simple_tagged_union{};
  std::ignore =
      v.emplace<std::string>("This is a string that is long enough to not be "
                             "small string optimized and placed inline");
  v.set<double>(7.32);
  return v.is<double>();
}

static_assert(consteval_emplace_heap_string());

} // namespace

TEST(tagged_union, default_initialized_is_invalid_tag) {
  auto v = simple_tagged_union{};
  EXPECT_EQ(v.tag(), detail::tagged_union_invalid_tag);
}

TEST(tagged_union, default_initialized_is_none) {
  auto v = simple_tagged_union{};
  EXPECT_FALSE(v.has_value());
  EXPECT_TRUE(v.empty());
  EXPECT_FALSE(v.is<0>());
  EXPECT_FALSE(v.is<1>());
  EXPECT_FALSE(v.is<2>());
}

TEST(tagged_union, default_initialized_cant_peek) {
  auto v = simple_tagged_union{};
  EXPECT_EQ(v.peek<std::string>(), nullptr);
  EXPECT_EQ(v.peek<double>(), nullptr);
  EXPECT_EQ(v.peek<vec2>(), nullptr);

  EXPECT_EQ(v.peek<0>(), nullptr);
  EXPECT_EQ(v.peek<1>(), nullptr);
  EXPECT_EQ(v.peek<2>(), nullptr);
}

TEST(tagged_union, construct_correctly_sets_internal_state) {
  auto v = simple_tagged_union{};

  v.set<std::string>(long_string);
  EXPECT_TRUE(v.is<std::string>());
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
  case v.tag_of<std::string>():
    std::println("is string");
    break;
  };

  if (std::string *pi = v.peek<std::string>()) {
    std::println("modified string");
    *pi = 2;
  } else if (double *pd = v.peek<1>()) {
    std::println("modified double");
    *pd = 3.14;
  } else if (vec2 *pv2 = v.peek<vec2>()) {
    std::println("modified vec2");
    pv2->x = 4;
  }

  const auto stringified =
      v.match([](std::string &i) { return std::format("string {}", i); },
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
      [](const std::string &i) { return std::format("string {}", i); },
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
  target(target &&) = delete;
  target &operator=(target &&) = delete;

  int constructed{0};
  int moved{0};
  int copied{0};
  int destructed{0};
};

// Check that the tagged union does not care about destructors or constructors
struct object {
  object() = default;
  explicit object(std::nullptr_t) = delete;
  explicit object(target *signals) : _signals{signals} {
    _signals->constructed = true;
  }

  object(const object &other) = delete;

  object &operator=(const object &) = delete;

  object(object &&other) {
    std::swap(_signals, other._signals);
    _signals->moved = true;
  }

  object &operator=(object &&other) {
    std::swap(_signals, other._signals);
    _signals->moved = true;
    other._signals->moved = true;
    return *this;
  }

  ~object() {
    if (_signals != nullptr) {
      _signals->destructed = true;
    }
  }

  target *_signals{nullptr};
};

} // namespace operator_signal

TEST(signaller, signals_works) {
  auto signals = operator_signal::target{};
  {
    auto object = operator_signal::object(&signals);
    EXPECT_EQ(signals.constructed, 1);
    EXPECT_EQ(signals.destructed, 0);
  }

  EXPECT_EQ(signals.destructed, 1);
}

TEST(tagged_union, union_calls_constructor_on_emplace) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_EQ(signals.constructed, 1);
}

TEST(tagged_union, union_calls_destructors_in_its_own_destructor) {
  auto signals = operator_signal::target{};
  {
    auto v = tagged_union<int, operator_signal::object>{};
    std::ignore = v.emplace<operator_signal::object>(&signals);
    EXPECT_EQ(signals.destructed, 0);
  }

  EXPECT_EQ(signals.destructed, 1);
}

TEST(tagged_union, union_calls_destructors_on_emplace) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_EQ(signals.destructed, 0);
  EXPECT_FALSE(signals.destructed);

  std::ignore = v.emplace<int>(23);
  EXPECT_EQ(signals.destructed, 1);
}

TEST(tagged_union, union_calls_destructors_on_lvalue_set) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_EQ(signals.destructed, 0);

  const auto value = int{23};
  v.set(value);
  EXPECT_EQ(signals.destructed, 1);
}

TEST(tagged_union, union_calls_destructors_on_rvalue_set) {
  auto signals = operator_signal::target{};
  auto v = tagged_union<int, operator_signal::object>{};
  std::ignore = v.emplace<operator_signal::object>(&signals);
  EXPECT_EQ(signals.destructed, 0);

  v.set(23);
  EXPECT_EQ(signals.destructed, 1);
}

TEST(tagged_union, copy_assignment_operator) {
  auto a = tagged_union<std::string, float>{};
  auto b = decltype(a){};
  std::ignore = a.emplace<std::string>(long_string);
  b = a;

  ASSERT_TRUE(a.is<std::string>());
  EXPECT_EQ(*a.peek<std::string>(), long_string);

  ASSERT_TRUE(b.is<std::string>());
  EXPECT_EQ(*b.peek<std::string>(), long_string);

  EXPECT_NE(a.peek<std::string>(), b.peek<std::string>());
}

TEST(tagged_union, move_assignment_operator_destructs_moved_from) {
  auto a = tagged_union<std::string, float>{};
  auto b = decltype(a){};
  std::ignore = a.emplace<std::string>(long_string);
  b = std::move(a);

  ASSERT_TRUE(a.empty());
  ASSERT_TRUE(b.is<std::string>());
  EXPECT_EQ(*b.peek<std::string>(), long_string);
}

TEST(tagged_union, move_assignment_operator_to_itself_does_not_destruct_self) {
  auto a = tagged_union<std::string, float>{};
  std::ignore = a.emplace<std::string>(long_string);
  auto &aliased_a = a;
  a = std::move(aliased_a);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(a.is<std::string>());
  EXPECT_EQ(*a.peek<std::string>(), long_string);
}

namespace {
struct shape {
  int sides;
};
struct triangle : shape {};
struct square : shape {};
using shape_union = tagged_union<triangle, square>;

// shape& for non-const values, const shape& for const values
constexpr auto as_shape = []<typename T>(T &value) -> auto & {
  if constexpr (std::is_const_v<T>) {
    return static_cast<const shape &>(value);
  } else {
    return static_cast<shape &>(value);
  }
};

static_assert(
    std::same_as<decltype(std::declval<shape_union &>().visit(as_shape)),
                 shape &>);

static_assert(
    std::same_as<decltype(std::declval<const shape_union &>().visit(as_shape)),
                 const shape &>);

consteval auto consteval_const_visit_returns_const_ref_pointing_to_value()
    -> bool {
  auto v = shape_union{};
  std::ignore = v.emplace<square>(square{{4}});
  const auto &c = v;
  const shape &s = c.visit(as_shape);
  return s.sides == 4 && &s == static_cast<const shape *>(c.peek<square>());
}
static_assert(consteval_const_visit_returns_const_ref_pointing_to_value());

} // namespace

#if 0
TEST(tagged_union, assignment_constructor_and_operators) {
  using value = tagged_union<std::string, float>;
  auto a = value::make<float>(23.4f);
  auto b = value::make<std::string>("hello world");
}
#endif

TEST(tagged_union, move_assignment_calls_destructors_on_moved_from_element) {
  auto signals = operator_signal::target{};
  auto a = tagged_union<int, operator_signal::object>{};
  std::ignore = a.emplace<operator_signal::object>(&signals);

  EXPECT_EQ(signals.constructed, 1);
  EXPECT_EQ(signals.destructed, 0);
  EXPECT_EQ(signals.moved, 0);

  auto b = decltype(a){};
  b = std::move(a);

  EXPECT_EQ(signals.constructed, 1);
  EXPECT_EQ(signals.destructed, 0);
  EXPECT_EQ(signals.moved, 1);
}

TEST(tagged_union, empty_move_assignment_calls_destructors_on_moved_from_element) {
  auto signals = operator_signal::target{};
  auto a = tagged_union<int, operator_signal::object>{};
  std::ignore = a.emplace<operator_signal::object>(&signals);

  EXPECT_EQ(signals.constructed, 1);
  EXPECT_EQ(signals.destructed, 0);
  EXPECT_EQ(signals.moved, 0);

  auto b = decltype(a){};
  b = std::move(a);

  EXPECT_EQ(signals.constructed, 1);
  EXPECT_EQ(signals.destructed, 0);
  EXPECT_EQ(signals.moved, 1);
}


