#include <alex_types/inline_string.hpp>
#include <alex_types/inline_string_formatter.hpp>

#include <gtest/gtest.h>

using namespace alex;

static_assert(sizeof(inline_string<10>) ==
              sizeof(inline_string<1>::character_t) * 10);

static_assert(sizeof(inline_string("helloworld")) == sizeof("helloworld"));

TEST(inline_string, construct_from_literal) {
  auto v = inline_string{"my string literal"};
  EXPECT_GE(v.length(), 0u);
  EXPECT_GE(v.max_length(), 17u);
  EXPECT_GE(v.buffer_size(), 18u);
}

TEST(inline_string, construct_with_smaller_literal) {
  inline_string<64> v{"oke"};
  EXPECT_EQ(v.length(), 3u);
  EXPECT_EQ(v.max_length(), 63u);
  EXPECT_EQ(v.buffer_size(), 64u);
  EXPECT_EQ(sizeof(v), sizeof(decltype(v)::character_t) * 64u);
}

TEST(inline_string, comparison) {
  EXPECT_EQ(inline_string("jackie"), inline_string("jackie"));
  EXPECT_NE(inline_string("alice"), inline_string("carter"));
  EXPECT_NE(inline_string("foo"), inline_string("bar"));
}

TEST(inline_string, addition) {
  const auto added = inline_string("foo") + inline_string("barbaz");
  EXPECT_EQ(added.view(), inline_string("foobarbaz").view());
}

TEST(inline_string, formattable) {
  const auto formatted = std::format("{}", inline_string("mystr"));
  EXPECT_EQ(formatted, "mystr");
}

inline constexpr const auto base_dir = inline_string("/users/bob");
inline constexpr const auto images_dir = base_dir + "/images";
inline constexpr const auto backgrounds_dir = images_dir + "/backgrounds";
inline constexpr const auto documents_dir = base_dir + "/documents";
inline constexpr const auto homework_dir = documents_dir + "/homework";

TEST(inline_string, works_as_composable_globals) {
  EXPECT_EQ(base_dir, inline_string("/users/bob"));
  EXPECT_EQ(images_dir, inline_string("/users/bob/images"));
  EXPECT_EQ(backgrounds_dir, inline_string("/users/bob/images/backgrounds"));
  EXPECT_EQ(documents_dir, inline_string("/users/bob/documents"));
  EXPECT_EQ(homework_dir, inline_string("/users/bob/documents/homework"));
}

TEST(inline_string, try_set) {
  auto buffer = inline_string<124>("");
  EXPECT_TRUE(buffer.try_set("jeff"));
  EXPECT_EQ(buffer, inline_string("jeff"));
  EXPECT_TRUE(buffer.try_set("hello"));
  EXPECT_EQ(buffer.view(), "hello");
  EXPECT_TRUE(buffer.try_set("space cowboy"));
  EXPECT_EQ(buffer.view(), "space cowboy");

  const auto exact_fit = std::string(buffer.max_length(), 'a');
  ASSERT_TRUE(buffer.try_set(exact_fit));

  const auto too_large = std::string(buffer.buffer_size(), 'a');
  ASSERT_FALSE(buffer.try_set(too_large));
}

TEST(inline_string, formatter) {
  EXPECT_EQ(std::format("{}", inline_string<124>("alice")), "alice");
  EXPECT_EQ(std::format("{}", inline_string("alice")), "alice");
  EXPECT_EQ(std::format("{:>10}", inline_string("cobbler")), "   cobbler");
  EXPECT_EQ(std::format("{:<10}", inline_string("alex")), "alex      ");
}
