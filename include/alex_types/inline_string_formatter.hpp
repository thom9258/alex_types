#pragma once
#include <alex_types/inline_string.hpp>
#include <format>
#include <string_view>

template <std::size_t N>
struct std::formatter<alex::inline_string<N>, char>
    : std::formatter<std::string_view, char> {
  auto format(const alex::inline_string<N> &s, auto &ctx) const {
    return std::formatter<std::string_view, char>::format(s.view(), ctx);
  }
};

static_assert(std::formattable<alex::inline_string<5>, char>);
