#pragma once

#include "alex_types/assert.hpp"
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>
#include <algorithm>

namespace alex {
namespace detail {
using inline_vector_length_t = std::size_t;
}

template <detail::inline_vector_length_t N, typename T> class inline_vector {
public:
  using length_t = detail::inline_vector_length_t;
  using index_t = length_t;

  static_assert(N > 0);
  static const constexpr auto max_length_v = N;

  using value_t = T;
  using reference_t = T &;
  using const_reference_t = const T &;
  using pointer_t = T *;
  using const_pointer_t = const T *;

  /**
   * @brief default constructor.
   * contained instances of `value_t` are uninitialized and
   * `length()` is 0;
   */
  constexpr inline_vector() {}

  /**
   * @brief copy constructor.
   * @param `other` the other vector.
   * copies elements of `other` to this.
   */
  constexpr inline_vector(const inline_vector &other) {
    std::uninitialized_copy_n(other.begin(), other.length(), begin());
    _length = other.length();
  }

  /**
   * @brief move constructor.
   * @param `other` the other vector.
   * moves elements of `other` to this.
   */
  constexpr inline_vector(inline_vector &&other) {
    std::uninitialized_move_n(other.begin(), other.length(), begin());
    _length = other.length();
  }

  /**
   * @brief destructor.
   * if `value_t` is trivially destructible, do nothing.
   */
  constexpr ~inline_vector()
    requires std::is_trivially_destructible_v<value_t>
  = default;

  /**
   * @brief destructor.
   * if `value_t` is not trivially destructible, destroy each element
   * from back to front.
   */
  constexpr ~inline_vector() { reset(); }

  constexpr auto max_length() const -> length_t { return max_length_v; }

  constexpr auto length() const -> length_t { return _length; }

  constexpr auto full() const -> bool { return length() == max_length(); }

  constexpr auto empty() const -> bool { return length() == 0; }

  /**
   * @brief put value at end.
   * @param `value` the value to copy to end.
   * @return if not full a pointer to the element, nullptr if full.
   */
  [[nodiscard]]
  constexpr auto put(const_reference_t value) & -> pointer_t {
    if (full()) {
      return nullptr;
    }

    std::construct_at(&_buffer[_length], value);
    _length++;
    return last();
  }

  constexpr auto put(const_reference_t value) && = delete;

  /**
   * @brief emplace value at end.
   * @tparam `args` constructor arguments for emplacement.
   * @return if not full a pointer to the element, nullptr if full.
   */
  template <typename... Args>
  [[nodiscard]]
  constexpr auto emplace(Args &&...args) & -> pointer_t {
    if (full()) {
      return nullptr;
    }

    std::construct_at(&_buffer[_length], std::forward<Args>(args)...);
    _length++;
    return last();
  }

  template <typename... Args>
  constexpr auto emplace(Args &&...args) && = delete;

  /**
   * @brief emplace value at provided location.
   * @param `index` the location to emplace.
   * @param `args` constructor arguments for emplacement.
   * @return if not full a pointer to the element, nullptr if full.
   */
  template <typename... Args>
  [[nodiscard]]
  constexpr auto emplace_at(index_t index, Args &&...args) & -> pointer_t {
    if (full() || !in_range(index)) {
      return nullptr;
    }

    auto value = value_t(std::forward<Args>(args)...);
    // move the last element back to the end, this ensures last element does not
    // call operator= with a uninitialized this*
    std::construct_at(&_buffer[_length], std::move(_buffer[_length - 1]));
    _length++;

    std::move_backward(&_buffer[index], &_buffer[_length - 2],
                       &_buffer[_length - 1]);
    _buffer[index] = std::move(value);
    return &_buffer[index];
  }

  template <typename... Args>
  constexpr auto emplace_at(index_t index, Args &&...args) && = delete;

  constexpr auto begin() const & -> const_pointer_t { return _buffer; }
  constexpr auto begin() const && = delete;
  constexpr auto begin() & -> pointer_t { return _buffer; }
  constexpr auto begin() && = delete;

  constexpr auto end() const & -> const_pointer_t { return _buffer + _length; }
  constexpr auto end() const && = delete;
  constexpr auto end() & -> pointer_t { return _buffer + _length; }
  constexpr auto end() && = delete;

  constexpr auto first() & -> pointer_t { return empty() ? nullptr : begin(); }
  constexpr auto first() && = delete;

  constexpr auto first() const & -> const_pointer_t {
    return empty() ? nullptr : begin();
  }

  constexpr auto first() const && = delete;

  constexpr auto last() & -> pointer_t {
    return empty() ? nullptr : end() - 1;
  }

  constexpr auto last() const & -> const_pointer_t {
    return empty() ? nullptr : end() - 1;
  }

  constexpr auto last() const && = delete;

  constexpr auto peek(index_t index) & -> pointer_t {
    return in_range(index) ? _buffer + index : nullptr;
  }

  constexpr auto peek(index_t index) && = delete;

  constexpr auto peek(index_t index) const & -> const_pointer_t {
    return in_range(index) ? _buffer + index : nullptr;
  }

  constexpr auto peek(index_t index) const && = delete;

  constexpr auto pop() -> void {
    if (empty()) {
      ALEX_TYPES_ASSERT(false, "pop was called on an empty inline_vector");
      return;
    }

    std::destroy_at(last());
    _length--;
  }

  constexpr auto reset() -> void {
    while (!empty()) {
      std::destroy_at(last());
      _length--;
    }
  }

private:
  constexpr auto in_range(index_t index) const -> bool {
    return index < length();
  }

  union {
    // @note Defer construction and destruction of elements in _buffer
    //       so it can be handled explicitly through API usage.
    value_t _buffer[max_length_v];
  };

  length_t _length{0};
};

} // namespace alex
