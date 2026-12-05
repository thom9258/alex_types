#pragma once

#include <alex_types/assert.hpp>

#include <functional>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

namespace alex {

namespace detail {

inline constexpr const auto tagged_union_invalid_tag =
    std::numeric_limits<std::size_t>::max();

/** @brief pack_at deduction guide and undefined invalid case.
 *  @tparam I the index to get the type of.
 *  @tparam Ts the types to index into.
 */
template <std::size_t I, typename... Ts> struct pack_at;

/** @brief pack_at base case.
 *  @tparam First the matching type at index 0.
 *  @tparam Rest the rest of the types after First.
 */
template <typename First, typename... Rest> struct pack_at<0, First, Rest...> {
  using type = First;
};

/** @brief pack_at recursive case.
 *  @tparam I the current recursion index.
 *  @tparam First the matching type at the current index.
 *  @tparam Rest the rest of the types after First.
 *  @note recursively inherits its own type until I becomes 0 and the base
 *        case is hit, or until the undefined deduction guide results in a
 *        compile-error.
 */
template <std::size_t I, typename First, typename... Rest>
struct pack_at<I, First, Rest...> : pack_at<I - 1, Rest...> {};

/** @brief A list of types with utility functions to query the held types.
 *  @Tparam Ts the types to store.
 */
template <typename... Ts> struct type_list {
  /** @brief The total count of types.
   */
  static constexpr auto length_v = sizeof...(Ts);

  /** @brief Get type at index 'I'.
   */
  template <std::size_t I> using at = pack_at<I, Ts...>::type;

  /** @brief Check if type 'T' is specified in the type_list.
   */
  template <typename T> [[nodiscard]] static consteval auto contains() -> bool {
    if constexpr ((std::is_same_v<T, Ts> || ...)) {
      return true;
    }

    return false;
  }

  /** @brief Check if index 'I' is a valid index into the type_list.
   */
  template <std::size_t I>
  [[nodiscard]] static consteval auto indexable() -> bool {
    return I < length_v;
  }
};

/** @brief union chain link inside a larger chain.
 *
 * @Tparam First the type this chain link can hold values of.
 * @Tparam Rest the types the next links in the chain can hold values of.
 *
 * @note the held value of type 'First' is contained in a explicitly defaulted
 * union. the lifetime of the held value is managed externally, and any access
 * before construction or after destruction is considered undefined behavior.
 */
template <typename First, typename... Rest> struct union_chain {
  union choice_t {
    constexpr choice_t() {}
    constexpr ~choice_t() {}
    First value;
    union_chain<Rest...> next;
  } choice;
};

/** @brief last union chain link inside a larger chain.
 *
 * @Tparam Last the type this chain link can hold values of.
 *
 * @note the held value of type 'Last' is contained in a explicitly defaulted
 * union. the lifetime of the held value is managed externally, and any access
 * before construction or after destruction is considered undefined behavior.
 */
template <typename Last> struct union_chain<Last> {
  union choice_t {
    constexpr choice_t() {}
    constexpr ~choice_t() {}
    Last value;
  } choice;
};

/** @brief Get index of type 'T' in types 'Ts'.
 *
 *  @Tparam T the type to get the index of.
 *  @Tparam Ts the types to find the type 'T' in.
 */
template <typename T, typename... Ts>
  requires(type_list<Ts...>::template contains<T>())
[[nodiscard]]
consteval auto union_chain_index() -> std::size_t {
  constexpr bool matches[]{std::is_same_v<T, Ts>..., false};
  for (std::size_t index{0}; index < sizeof...(Ts); ++index) {
    if (matches[index]) {
      return index;
    }
  }

  std::unreachable();
}

/** @brief get a pointer to the contained type of a union_chain at index.
 *
 * @Tparam I the chain index to get a value pointer from.
 * @Tparam Ts the types in the union_chain.
 *
 * Recursively descent down the chain to find the union_chain whose index
 * matches 'I', and return a pointer to its stored value.
 *
 * @note the held value at index 'I' is contained in a explicitly defaulted
 * union. the lifetime of the held value is managed externally, and any access
 * before construction or after destruction is considered undefined behavior.
 */
template <std::size_t I, typename... Ts>
[[nodiscard]] constexpr auto union_chain_peek(union_chain<Ts...> *link)
    -> type_list<Ts...>::template at<I> * {
  if constexpr (I == 0) {
    return std::addressof(link->choice.value);
  } else {
    return union_chain_peek<I - 1>(std::addressof(link->choice.next));
  }
}

template <std::size_t I, typename... Ts>
[[nodiscard]] constexpr auto union_chain_peek(const union_chain<Ts...> *link)
    -> const type_list<Ts...>::template at<I> * {
  if constexpr (I == 0) {
    return std::addressof(link->choice.value);
  } else {
    return union_chain_peek<I - 1>(std::addressof(link->choice.next));
  }
}

template <typename Visitor, typename Return, typename... Ts>
concept is_valid_visitor =
    (std::is_same_v<Return, std::invoke_result_t<Visitor &, Ts &>> && ...);

template <class... Fs> struct create_visitor : Fs... {
  using Fs::operator()...;
};

} // namespace detail

template <typename... Ts> class tagged_union {
public:
  static_assert(sizeof...(Ts) > 0);
  using type_list = detail::type_list<Ts...>;

  constexpr ~tagged_union() { destroy_current(); }

  /**
   * Get the chain index of type 'T'.
   * @Tparam T the type to get the tag index for.
   */
  template <typename T>
    requires(type_list::template contains<T>())
  [[nodiscard]] static consteval auto tag_of() -> std::size_t {
    return detail::union_chain_index<T, Ts...>();
  }

  /**
   * @brief Construct in-place the index of tag index at 'T' to 'value'..
   * @Tparam T the type to set.
   * @Tparam Args the arguments to forward to the constructor of 'T'.
   * @param the arguments to forward.
   * The internally held current tag index is set to the tag index of 'T'.
   */
  template <typename T, typename... Args>
    requires(type_list::template contains<T>())
  [[nodiscard]]
  constexpr auto emplace(Args &&...args) -> T * {
    destroy_current();
    constexpr auto target_tag = tag_of<T>();
    auto *target = detail::union_chain_peek<target_tag>(&_chain);
    auto *result = std::construct_at(target, std::forward<Args>(args)...);
    _tag = target_tag;
    return result;
  }

  /**
   * @brief Set the index of tag index at 'T' to 'value' using copy semantics.
   * @Tparam T the type to set.
   * @param value the value to copy.
   * The internally held current tag index is set to the tag index of 'T'.
   */
  template <typename T>
    requires(type_list::template contains<T>())
  constexpr auto set(const T &value) -> T * {
    if (is<T>()) {
      auto *target = peek<T>();
      *target = value;
      return target;
    }

    return emplace<T>(value);
  }

  /**
   * @brief Set the index of tag index at 'T' to 'value' using move semantics.
   * @Tparam T the type to set.
   * @param value the value to insert.
   * The internally held current tag index is set to the tag index of 'T'.
   */
  template <typename T>
    requires(type_list::template contains<T>())
  constexpr auto set(T &&value) -> T * {
    if (is<T>()) {
      auto *target = peek<T>();
      *target = std::move(value);
      return target;
    }

    return emplace<T>(std::move(value));
  }

  /**
   * @brief Check if tagged_union contains any value.
   */
  [[nodiscard]] constexpr auto initialized() const -> bool {
    return tag() != detail::tagged_union_invalid_tag;
  }

  /**
   * @brief Get current tag index.
   */
  [[nodiscard]] constexpr auto tag() const -> std::size_t { return _tag; }

  /**
   * @brief Check current tag index matches the tag index of 'V'.
   * @Tparam the index to check for.
   */
  template <std::size_t I>
    requires(type_list::template indexable<I>())
  [[nodiscard]] constexpr auto is() const -> bool {
    return tag() == I;
  }

  /**
   * @brief Check current tag index matches the tag index of type 'T'.
   * @Tparam the type to check for.
   */
  template <typename T>
    requires(type_list::template contains<T>())
  [[nodiscard]] constexpr auto is() const -> bool {
    return tag_of<T>() == tag();
  }

  /**
   * @brief Get a pointer to the value at tag index 'V'.
   * @Tparam the index to peek at.
   * @return a pointer to the type at tag index 'V', the returned pointer
   *         is non-null if tag index 'V' is equal to 'tag()' , otherwise
   *         the nullptr is returned.
   */
  template <std::size_t I>
    requires(type_list::template indexable<I>())
  [[nodiscard]] constexpr auto peek() -> typename type_list::template at<I> * {
    if (!is<I>()) {
      return nullptr;
    }

    return detail::union_chain_peek<I>(&_chain);
  }

  template <std::size_t I>
    requires(type_list::template indexable<I>())
  [[nodiscard]] constexpr auto peek() const -> const
      typename type_list::template at<I> * {
    if (!is<I>()) {
      return nullptr;
    }

    return detail::union_chain_peek<I>(&_chain);
  }

  /**
   * @brief Get a pointer to the value of type 'T'.
   * @Tparam the index to peek at.
   * @return a pointer to the type at tag index 'V', the returned pointer
   *         is non-null if tag index 'V' is equal to 'tag()' , otherwise
   *         the nullptr is returned.
   */
  template <typename T>
    requires(type_list::template contains<T>())
  [[nodiscard]] constexpr auto peek() -> T * {
    return peek<tag_of<T>()>();
  }

  template <typename T>
    requires(type_list::template contains<T>())
  [[nodiscard]] constexpr auto peek() const -> const T * {
    return peek<tag_of<T>()>();
  }

  /**
   * @brief Apply a visitor object of type 'Visitor' to tagged_union.
   * @Tparam Visitor the visitor object to apply.
   *
   * The visitor object's call operator matching the type at the current tag
   * index is engaged.
   * @return A value of the shared result type of the visitor's call operators.
   */
  template <typename Visitor,
            typename Result = std::invoke_result_t<
                Visitor, typename type_list::template at<0> &>>
  [[nodiscard]] constexpr auto visit(Visitor &&visitor) -> Result {
    return _visit(*this, visitor);
  }

  template <typename Visitor,
            typename Result = std::invoke_result_t<
                Visitor, typename type_list::template at<0> &>>
  [[nodiscard]] constexpr auto visit(Visitor &&visitor) const -> Result {
    return _visit(*this, visitor);
  }

  /**
   * @brief Apply a series of functions that can be invoked on values contained
   * in the tagged_union.
   * @Tparam Fns the functions to apply.
   *
   * The functions are not required to contain a match for every possible
   * contained value.
   * a function with input of type 'auto' can be provided as a "default case" if
   * default invokation is decired.
   *
   * The function matching the type at the current tag index is
   * invoked with the value at the current tag index.
   *
   * @return The invoked result of the function matching the current tag index
   *         applied to the value stored at current tag index.
   */
  template <typename... Fns> [[nodiscard]] constexpr auto match(Fns &&...fs) {
    return visit(detail::create_visitor{std::forward<Fns>(fs)...});
  }

  template <typename... Fns>
  [[nodiscard]] constexpr auto match(Fns &&...fs) const -> auto {
    return visit(detail::create_visitor{std::forward<Fns>(fs)...});
  }

private:
  /**
   * @brief Apply a visitor object of type 'Visitor' to tagged_union.
   * @Tparam Visitor the visitor object to apply.
   *
   * The visitor object's call operator matching the type at the current tag
   * index is engaged.
   *
   * @return A value of the shared result type of the visitor's call operators.
   */
  template <typename Self, typename Visitor,
            typename Result = std::invoke_result_t<
                Visitor, typename type_list::template at<0> &>>
  [[nodiscard]] static constexpr auto _visit(Self &self, Visitor &&visitor)
      -> Result {
    static_assert(detail::is_valid_visitor<Visitor, Result, Ts...>,
                  "all visitor overloads must return the same result type");

    ALEX_TYPES_ASSERT(
        self.initialized(),
        "tagged_union must not be visited in when uninitialized.");

    return [&]<std::size_t... Is>(std::index_sequence<Is...>) -> Result {
      using fn_t = Result (*)(Self &, Visitor &);
      static constexpr fn_t table[] = {[](Self &s, Visitor &v) -> Result {
        return std::invoke(v, *detail::union_chain_peek<Is>(&s._chain));
      }...};
      return table[self._tag](self, visitor);
    }(std::index_sequence_for<Ts...>{});
  }

  /**
   * @brief destroy the currently held value at index tag().
   */
  constexpr auto destroy_current() -> void {
    if (!initialized()) {
      return;
    }

    auto destroy = [](auto &value) -> void {
      std::destroy_at(std::addressof(value));
    };

    match(destroy);
    _tag = detail::tagged_union_invalid_tag;
  }

  std::size_t _tag{detail::tagged_union_invalid_tag};
  detail::union_chain<Ts...> _chain;
};

} // namespace alex
