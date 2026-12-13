#include <alex_types/inline_string.hpp>
#include <alex_types/inline_string_formatter.hpp>
#include <alex_types/inline_vector.hpp>

#include <print>
#include <ranges>

int main() {
  const auto string = alex::inline_string("hi, this is alex");
  std::println("inline string: {}", string);

  auto values = alex::inline_vector<10, float>{};
  std::ignore = values.emplace(3.14f);
  std::ignore = values.emplace(0.1f);
  std::ignore = values.emplace(0.2f);
  std::ignore = values.emplace(0.3f);
  for (auto [index, value] : values | std::views::enumerate) {
    std::println("{}: {}", index, value);
  }
}
