#pragma once

#if 0
#include <alex_types/inline_vector.hpp>

#include <cstddef>

namespace alex {

template <std::size_t N, typename T> class inline_generational_vector {
public:
  using length_t = decltype(N);
  static const constexpr auto max_length_v =
      static_cast<length_t>((N < 1) ? 1 : N);

  using index_t = std::size_t;
  using generation_t = std::size_t;

  struct ref {
    index_t index;
    index_t generation;
  };

  using value_t = T;
  using reference_t = T &;
  using const_reference_t = const T &;
  using rvalue_reference_t = T &&;
  using pointer_t = T *;
  using const_pointer_t = const T *;

  constexpr auto max_length() const -> length_t {
    return _entries.max_length();
  }

  constexpr auto full() const -> bool { return _entries.full(); }

  constexpr auto empty() const -> bool { return _entries.empty(); }

  constexpr auto occupied() const -> std::size_t { return _entries.empty(); }

  constexpr auto insert(key_t key, const_reference_t value) -> void;

  constexpr auto insert(key_t key, rvalue_reference_t value) -> void;

  constexpr auto find(key_t key) -> pointer_t;

  constexpr auto find(key_t key) const -> const_pointer_t { return find(key); }

  constexpr auto contains(key_t key) const -> bool {
    return find(key) != nullptr;
  }

  constexpr auto reset() -> void { _entries.reset(); }

private:
  template <typename V> struct entry {
    generation_t generation;
    V value;
  };

  inline_vector<N, entry<value_t>> _entries;
};

} // namespace alex
 
#endif
