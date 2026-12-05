#pragma once

#include <alex_types/assert.hpp>

#include <algorithm>
#include <string_view>
#include <utility>

namespace alex {

namespace detail {

inline constexpr const char lost_nullterminator_assert_message[] =
    "'inline_string' has lost its null-terminator!\n"
    "This is likely caused by incorrect usage of "
    "'inline_string<>::unsafe_mutable_dataptr()'.\n"
    "For runtime validation of this critical error "
    "use 'inline_string<>::is_null_terminated()'.";

inline constexpr const char invalid_c_str_v[] = "";

using inline_string_length_t = std::size_t;

using inline_string_character_t = char;

inline constexpr auto inline_string_nullterminator_v =
    inline_string_character_t{'\0'};

/** @brief A using declaration for references to string literals.
 *  @tparam N the length of the string literal.
 */
template <inline_string_length_t N> using literal_reference = const char (&)[N];

/** @brief Validate a string literal reference.
 *  @tparam N the length of the string literal.
 *  @param literal the literal to validate.
 */
template <inline_string_length_t N>
constexpr auto validate_literal(literal_reference<N> literal) -> void {
  static_assert(N > 0);
  if (literal[N - 1] != '\0') {
    // compile-time error if literal is not null-terminated
    std::unreachable();
  }
}

} // namespace detail

/** @brief string with inline character memory.
 *  @tparam N the buffer length of the inline string character memory.
 *  @note the inline_string will at-most hold N-1 non nullterminator characters.
 *        As such a inline_string("alex") has a N = 5 and at-most holds 4
 *        characters.
 */
template <detail::inline_string_length_t N> class inline_string {
public:
  /** @brief length of the inline memory buffer.
   */
  static_assert(N > 0);
  static constexpr const auto buffer_size_v = N;

  /** @brief length type of the inline memory.
   */
  using length_t = detail::inline_string_length_t;

  /**
   * @brief character type of the inline memory.
   * @note wide characters are not supported.
   */
  using character_t = detail::inline_string_character_t;

  /** @brief character marking the end of the string.
   */
  static constexpr const auto nullterminator_v =
      detail::inline_string_nullterminator_v;

  /**
   * @brief inline buffer size.
   * @return the length of the inline memory buffer.
   */
  static constexpr auto buffer_size() -> detail::inline_string_length_t {
    return buffer_size_v;
  }

  /**
   * @brief maximum length of a string stored inside the inline buffer.
   * @return the maximum length of a string inside of the inline buffer.
   */
  static constexpr auto max_length() -> detail::inline_string_length_t {
    return buffer_size_v - 1;
  }

  /** @brief inline string default constructor.
   */
  constexpr inline_string() = default;

  /**
   * @brief inline string constructor from string literal.
   * @param literal the literal reference to initialize as.
   * @note consteval validated ensure nullterminated literals are provided.
   */
  explicit consteval inline_string(detail::literal_reference<N> literal) {
    detail::validate_literal(literal);
    std::copy_n(literal, N, _buffer);
  }

  /**
   * @brief inline string constructor from string literal of smaller size than
   *        buffer_size().
   * @tparam OtherN the size of the literal to initialize as.
   * @param literal the literal reference to initialize as.
   * @note consteval validated ensure nullterminated literals are provided.
   */
  template <detail::inline_string_length_t OtherN>
    requires(OtherN <= buffer_size_v)
  explicit consteval inline_string(detail::literal_reference<OtherN> literal) {
    detail::validate_literal(literal);
    std::copy_n(literal, OtherN, _buffer);
  }

  /**
   * @brief check stored string is null-terminated.
   * @return 'true' if the string has a null-terminator, 'false' otherwise.
   */
  constexpr auto is_null_terminated() const -> bool {
    for (auto i = length_t{0}; i < buffer_size(); i++) {
      if (_buffer[i] == nullterminator_v) {
        return true;
      }
    }

    return false;
  }

  /**
   * @brief measure length of the stored string.
   * @note length is not stored, but calcualted on each call to this function.
   * @return the current length of the contained string.
   */
  constexpr auto length() const -> length_t {
    auto i = length_t{0};
    for (; i < buffer_size(); i++) {
      if (_buffer[i] == nullterminator_v) {
        return i;
      }
    }

    ALEX_TYPES_ASSERT(false, detail::lost_nullterminator_assert_message);
    return i;
  }

  /**
   * @brief try to set inline string with potential truncation.
   * @param string the string to set.
   *
   * The string will be truncated if its length is larger than max_length().
   * nulltermination of the string after setting is enforced.
   *
   * @return 'true' if the string fits, 'false' if the string was truncated.
   */
  constexpr auto try_set(std::string_view string) -> bool {
    const auto characters_to_write = std::min(string.size(), max_length());
    std::copy_n(string.data(), characters_to_write, _buffer);
    _buffer[characters_to_write] = nullterminator_v;
    return characters_to_write >= string.size();
  }

  /**
   * @brief convert the inline buffer into a std::string_view.
   * @return the std::string_view excluding the first nullterminator.
   */
  constexpr auto view() const -> std::string_view {
    return {_buffer, length()};
  }

  /**
   * @brief get a c string to the inline buffer.
   * @return a guaranteed non-nullptr pointer to the inline buffer
   *         if the inline buffer is nullterminated,
   *         otherwise a guaranteed non-nullptr pointer that is
   *         zero-length and null-terminated is returned.
   */
  constexpr auto c_str() const -> const character_t * {
    if (is_null_terminated()) {
      return _buffer;
    }

    ALEX_TYPES_ASSERT(false, detail::lost_nullterminator_assert_message);
    return detail::invalid_c_str_v;
  }

  /**
   * @brief get a unchecked unsafe mutable c string to the inline buffer.
   *
   * @note that this pointer is never validated, and any usage of this
   *       function is considered unsafe. A caller must ensure the inline
   *       memory is nullterminated inside the bounds of the buffer before
   *       any other usage of the instance is performed.
   *       After calls to this function, the inline memory can be validated
   *       using is_null_terminated().
   *
   * @return a guaranteed non-nullptr pointer to the inline buffer.
   */
  constexpr auto unsafe_mutable_dataptr() -> character_t * { return _buffer; }

  /**
   * @brief compare with other inline_string.
   * @tparam OtherN the length of the other inline string for comparison.
   * @param other the other inline string for comparison.
   * @return 'true' if the content of each inline memories is equal and each
   *         length()'s are equal, otherwise 'false' is returned.
   */
  template <length_t OtherN>
  constexpr auto operator==(inline_string<OtherN> other) const -> bool {
    return view() == other.view();
  }

  /**
   * @brief compare with string literal.
   * @tparam OtherN the length of the string literal for comparison.
   * @param other the string literal for comparison.
   * @return 'true' if the content of the inline memory and the string
   *         literal is equal and the length of the string literal is
   *         equal to length(), otherwise 'false' is returned.
   */
  template <length_t OtherN>
  consteval auto operator==(detail::literal_reference<OtherN> other) const
      -> bool {
    return *this == inline_string<OtherN>(other);
  }

  /**
   * @brief compare with std::string_view.
   * @param other the view for comparison.
   * @return 'true' if the content of this instance is equal to 'other',
   *         otherwise 'false' is returned.
   */
  constexpr auto operator==(std::string_view other) const -> bool {
    return view() == other;
  }

private:
  character_t _buffer[buffer_size_v]{};
};

/**
 * @brief Class template argument deduction (CTAD) for inline_string length
 *        from string literals of unspecified length.
 *
 * @tparam N the string literal length for deduction.
 * @param the string literal.
 */
template <detail::inline_string_length_t N>
inline_string(const char (&)[N]) -> inline_string<N>;

/**
 * @brief concatenate inline_strings.
 *
 * @tparam LhsN the length of inline_string on the left hand side.
 * @tparam RhsN the length of inline_string on the right hand side.
 * @param lhs the left hand side inline_string.
 * @param rhs the right hand side inline_string.

 * @return A concatenated string with a buffer_size() equal to both
 *         max_length()'s combined plus 1 for the null-terminator
 *         at the end.
 */
template <detail::inline_string_length_t LhsN,
          detail::inline_string_length_t RhsN,
          detail::inline_string_length_t ResultN =
              inline_string<LhsN>::max_length() +
              inline_string<RhsN>::max_length() + 1>
constexpr auto operator+(const inline_string<LhsN> &lhs,
                         const inline_string<RhsN> &rhs)
    -> inline_string<ResultN> {
  auto result = inline_string<ResultN>{};
  auto *out = result.unsafe_mutable_dataptr();
  const auto lhs_view = lhs.view();
  const auto rhs_view = rhs.view();
  std::copy_n(lhs_view.data(), lhs_view.size(), out);
  std::copy_n(rhs_view.data(), rhs_view.size(), out + lhs_view.size());
  return result;
}

/**
 * @brief concatenate an inline_string with a string literal.
 *
 * @tparam LhsN the length of inline_string on the left hand side.
 * @tparam RhsN the length of string literal on the right hand side.
 * @param lhs the left hand side inline_string.
 * @param rhs the right hand side string literal.

 * @return A concatenated string with a max_length() equal to the
 *         max_length() of the inline_string and the size of the
 *         string literal combined minus 1 as there is only one
 *         nullterminator slot needed.
 */
template <detail::inline_string_length_t LhsN,
          detail::inline_string_length_t RhsN,
          detail::inline_string_length_t ResultN =
              inline_string<LhsN>::max_length() + RhsN>
constexpr auto operator+(const inline_string<LhsN> &lhs,
                         detail::literal_reference<RhsN> rhs)
    -> inline_string<ResultN> {
  return lhs + inline_string<RhsN>(rhs);
}

} // namespace alex
