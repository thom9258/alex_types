#include <alex_types/inline_vector.hpp>
#include <gtest/gtest.h>

#include <string>

using namespace alex;

TEST(inline_vector, simple_info) {
  constexpr const auto s = 128u;
  auto v = inline_vector<s, int>();
  EXPECT_EQ(v.max_length(), s);
  EXPECT_EQ(v.length(), 0);
  EXPECT_EQ(v.empty(), true);
  EXPECT_EQ(v.full(), false);
}

TEST(inline_vector, put_returns_valid_ptr) {
  auto vector = inline_vector<10, int>();
  auto p = vector.put(15);
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 15);
}

TEST(inline_vector, put_increments_length) {
  auto v = inline_vector<10, int>();
  EXPECT_EQ(v.length(), 0);
  std::ignore = v.put(15);
  EXPECT_EQ(v.length(), 1);
  std::ignore = v.put(7);
  EXPECT_EQ(v.length(), 2);
  std::ignore = v.put(30);
  EXPECT_EQ(v.length(), 3);
}

TEST(inline_vector, put_beyond_max_returns_nullptr) {
  auto v = inline_vector<3, int>();
  auto p = v.put(1);
  EXPECT_NE(p, nullptr);
  p = v.put(2);
  EXPECT_NE(p, nullptr);
  p = v.put(3);
  EXPECT_NE(p, nullptr);
  p = v.put(4);
  EXPECT_EQ(p, nullptr);
}

TEST(inline_vector, emplace_increments_length) {
  auto v = inline_vector<10, int>();
  EXPECT_EQ(v.length(), 0);
  std::ignore = v.emplace(15);
  EXPECT_EQ(v.length(), 1);
  std::ignore = v.emplace(7);
  EXPECT_EQ(v.length(), 2);
  std::ignore = v.emplace(30);
  EXPECT_EQ(v.length(), 3);
}

struct non_default_constructable {
  explicit non_default_constructable(int v) : _v{v} {}
  int _v;
};

TEST(inline_vector, emplace_works_for_non_default_constructable_types) {
  auto v = inline_vector<10, non_default_constructable>();
  std::ignore = v.emplace(3);
  std::ignore = v.emplace(4);
  EXPECT_EQ(v.length(), 2);
}

TEST(inline_vector, emplace_at) {
  auto v = inline_vector<10, std::string>();
  std::ignore = v.emplace("alice");
  std::ignore = v.emplace("bob");
  EXPECT_EQ(v.length(), 2);
  std::ignore = v.emplace_at(1, "alex");
  ASSERT_EQ(v.length(), 3);
  EXPECT_EQ(*v.peek(0), "alice");
  EXPECT_EQ(*v.peek(1), "alex");
  EXPECT_EQ(*v.peek(2), "bob");
}

struct as_mutable {
  static auto &view(auto &v) { return v; }
};
struct as_const {
  static auto &view(auto &v) { return std::as_const(v); }
};

template <typename Access>
class inline_vector_access : public ::testing::Test {};

using access_kinds = ::testing::Types<as_mutable, as_const>;
TYPED_TEST_SUITE(inline_vector_access, access_kinds);

TYPED_TEST(inline_vector_access, peek_indexes_correctly) {
  auto v = inline_vector<int{4}, char>();
  std::ignore = v.put('a');
  std::ignore = v.put('b');
  std::ignore = v.put('c');
  std::ignore = v.put('d');

  auto &view = TypeParam::view(v);
  static_assert(std::is_reference_v<decltype(view)>);

  ASSERT_EQ(view.length(), view.max_length());

  auto p = view.peek(0);
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'a');

  p = view.peek(1);
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'b');

  p = view.peek(2);
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'c');

  p = view.peek(3);
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'd');

  p = view.peek(4);
  ASSERT_EQ(p, nullptr);
}

TYPED_TEST(inline_vector_access, last) {
  auto v = inline_vector<8, char>();
  auto &view = TypeParam::view(v);
  static_assert(std::is_reference_v<decltype(view)>);

  EXPECT_EQ(view.last(), nullptr);

  std::ignore = v.put('a');
  auto p = view.last();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'a');

  std::ignore = v.put('b');
  p = view.last();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'b');
}

TYPED_TEST(inline_vector_access, first) {
  auto v = inline_vector<8, char>();
  auto &view = TypeParam::view(v);
  static_assert(std::is_reference_v<decltype(view)>);

  EXPECT_EQ(view.first(), nullptr);

  std::ignore = v.put('a');
  auto p = view.first();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'a');

  std::ignore = v.put('b');
  p = view.first();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 'a');
}

#if 0

static_assert(std::invoke([] {
  auto v = inline_vector<4, std::string>{};
  std::ignore = v.put("a");
  std::ignore = v.emplace_at(0, "b");
  return v.length() == 2;
}));

#endif
