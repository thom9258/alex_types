#pragma once

#include <functional>

namespace alex {

namespace traits {
struct strong_type_mark {};

template <typename T>
concept is_strong_type =
    std::same_as<typename T::is_strong_type_mark, strong_type_mark>;

} // namespace traits

template <typename Host, typename T> class strong_type {
  static_assert(traits::is_strong_type<Host>);

public:
  using is_strong_type_mark = typename traits::strong_type_mark;
  using value_t = T;
  using reference_t = T &;
  using const_reference_t = const T &;
  using rvalue_reference_t = T &&;

  explicit constexpr strong_type(const_reference_t value) : _value{value} {}
  explicit constexpr strong_type(rvalue_reference_t value) : _value{std::move(value)} {}

  template <typename... Args>
  static constexpr auto create(Args &&...args) -> Host {
    return Host(value_t(std::forward<Args>(args)...));
  }

  constexpr auto value() & -> reference_t { return _value; }
  constexpr auto value() && -> rvalue_reference_t { return std::move(_value); }
  constexpr auto value() const & -> const_reference_t { return _value; }
  constexpr auto value() const && = delete;

private:
  value_t _value;
};

namespace strong_type_operators {

template <typename L, typename R, typename Result> struct addable {
  [[nodiscard]]
  friend constexpr auto operator+(const L &l, const R &r) -> Result
    requires traits::is_strong_type<L> && traits::is_strong_type<R>
  {
    return Result(l.value() + r.value());
  }
};

template <typename L, typename R, typename Result> struct subtractable {
  [[nodiscard]]
  friend constexpr auto operator-(const L &l, const R &r) -> Result
    requires traits::is_strong_type<L> && traits::is_strong_type<R>
  {
    return Result(l.value() - r.value());
  }
};

template <typename L, typename R, typename Result> struct multiplicable {
  [[nodiscard]]
  friend constexpr auto operator*(const L &l, const R &r) -> Result
    requires traits::is_strong_type<L> && traits::is_strong_type<R>
  {
    return Result(l.value() * r.value());
  }
};

template <typename L, typename R, typename Result> struct divisible {
  [[nodiscard]]
  friend constexpr auto operator/(const L &l, const R &r) -> Result
    requires traits::is_strong_type<L> && traits::is_strong_type<R>
  {
    return Result(l.value() / r.value());
  }
};

template <typename L, typename R> struct equality_comparable {
  [[nodiscard]]
  friend constexpr auto operator==(const L &l, const R &r) -> bool
    requires traits::is_strong_type<L> && traits::is_strong_type<R>
  {
    return l.value() == r.value();
  }
};

} // namespace strong_type_operators

} // namespace alex
