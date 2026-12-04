#pragma once

#include <algorithm>
#include <format>
#include <string_view>
#include <utility>

namespace alex {

namespace detail {

using inline_string_length_t = std::size_t;

template <inline_string_length_t N> using literal_reference = const char (&)[N];

template <inline_string_length_t N>
constexpr auto validate_literal(literal_reference<N> literal) -> void {
  static_assert(N > 0);
  if (literal[N - 1] != '\0') {
    // compile-time error if literal is not null-terminated
    std::unreachable();
  }
}

} // namespace detail

template <detail::inline_string_length_t N> class inline_string {
public:
  static constexpr const auto max_length_v = (N < 1) ? 1 : N;
  static constexpr const auto nullterminator_v = char{'\0'};

  using character_t = char;
  using length_t = detail::inline_string_length_t;

  constexpr inline_string() = default;

  explicit consteval inline_string(detail::literal_reference<N> literal) {
    detail::validate_literal(literal);
    std::copy_n(literal, N, _buffer);
  }

  template <detail::inline_string_length_t OtherN>
    requires(OtherN <= max_length_v)
  explicit consteval inline_string(detail::literal_reference<OtherN> literal) {
    detail::validate_literal(literal);
    std::copy_n(literal, OtherN, _buffer);
  }

  static constexpr auto max_length() -> detail::inline_string_length_t {
    return max_length_v;
  }

  constexpr auto length() const -> length_t {
    for (auto i = length_t{0}; i < max_length(); i++) {
      if (_buffer[i] == '\0') {
        return i;
      }
    }

    return max_length();
  }

  constexpr auto try_set(std::string_view other) -> bool {
    const auto characters_to_write = std::min(other.size(), max_length()-1);
    if (characters_to_write > max_length_v) {
      return false;
    }

    std::copy_n(other.data(), characters_to_write, _buffer);
    _buffer[characters_to_write] = nullterminator_v;
    return true;
  }

  constexpr auto view() const -> std::string_view {
    return {_buffer, length()};
  }

  constexpr auto unsafe_dataptr() const -> const character_t * {
    return _buffer;
  }
  constexpr auto unsafe_mutable_dataptr() -> character_t * { return _buffer; }

  template <length_t OtherN>
  constexpr auto operator==(inline_string<OtherN> other) const -> bool {
    return view() == other.view();
  }

  template <length_t OtherN>
  consteval auto operator==(detail::literal_reference<OtherN> other) const
      -> bool {
    return *this == inline_string<OtherN>(other);
  }

private:
  character_t _buffer[max_length_v]{};
};

template <detail::inline_string_length_t N>
inline_string(const char (&)[N]) -> inline_string<N>;

template <detail::inline_string_length_t LhsN,
          detail::inline_string_length_t RhsN,
          detail::inline_string_length_t ResultN =
              inline_string<LhsN>::max_length() +
              inline_string<RhsN>::max_length() - 1>
constexpr auto operator+(const inline_string<LhsN> &lhs,
                         const inline_string<RhsN> &rhs)
    -> inline_string<ResultN> {
  auto result = inline_string<ResultN>{};
  const auto lhs_length = lhs.length();
  auto *out = result.unsafe_mutable_dataptr();
  std::copy_n(lhs.unsafe_dataptr(), lhs_length, out);
  std::copy_n(rhs.unsafe_dataptr(), rhs.length(), out + lhs_length);
  return result;
}

template <detail::inline_string_length_t LhsN,
          detail::inline_string_length_t RhsN,
          detail::inline_string_length_t ResultN =
              inline_string<LhsN>::max_length() + RhsN - 1>
constexpr auto operator+(const inline_string<LhsN> &lhs,
                         detail::literal_reference<RhsN> rhs)
    -> inline_string<ResultN> {
  return lhs + inline_string<RhsN>(rhs);
}

} // namespace alex

namespace std {
template <size_t inline_string_size>
struct formatter<alex::inline_string<inline_string_size>> {
  constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }

  auto format(const alex::inline_string<inline_string_size> &obj,
              format_context &ctx) const {
    return format_to(ctx.out(), "{}", obj.view());
  }
};
} // namespace std
