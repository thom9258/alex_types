#pragma once

#include <memory>

namespace loud {

struct target {
  constexpr target() = default;
  constexpr ~target() = default;
  constexpr target(const target &) = delete;
  constexpr target &operator=(const target &) = delete;
  constexpr target(target &&) = delete;
  constexpr target &operator=(target &&) = delete;

  int constructed{0};
  int copy_constructed{0};
  int move_constructed{0};
  int copy_assigned{0};
  int move_assigned{0};
  int destructed{0};

  [[nodiscard]] constexpr auto alive() const -> int {
    return constructed + copy_constructed + move_constructed - destructed;
  }
};

struct moveable_object {
  constexpr moveable_object() = default;
  constexpr explicit moveable_object(std::nullptr_t) = delete;
  constexpr explicit moveable_object(target *signals) : _signals{signals} {
    _signals->constructed++;
  }

  constexpr moveable_object(const moveable_object &other) = delete;

  constexpr moveable_object &operator=(const moveable_object &) = delete;

  constexpr moveable_object(moveable_object &&other) {
    std::swap(_signals, other._signals);
    _signals->move_constructed++;
  }

  constexpr moveable_object &operator=(moveable_object &&other) {
    std::swap(_signals, other._signals);
    if (_signals != nullptr) {
      _signals->move_assigned++;
    }
    return *this;
  }

  constexpr ~moveable_object() {
    if (_signals != nullptr) {
      _signals->destructed++;
    }
  }

  target *_signals{nullptr};
};

struct copyable_object {
  constexpr copyable_object() = default;
  constexpr explicit copyable_object(std::nullptr_t) = delete;
  constexpr explicit copyable_object(target *signals) : _signals{signals} {
    _signals->constructed++;
  }

  constexpr copyable_object(const copyable_object &other)
      : _signals{other._signals} {
    if (_signals != nullptr) {
      _signals->copy_constructed++;
    }
  }

  constexpr copyable_object &operator=(const copyable_object &other) {
    _signals = other._signals;
    if (_signals != nullptr) {
      _signals->copy_assigned++;
    }

    return *this;
  }

  constexpr copyable_object(copyable_object &&other) {
    std::swap(_signals, other._signals);
    if (_signals != nullptr) {
      _signals->move_constructed++;
    }
  }

  constexpr copyable_object &operator=(copyable_object &&other) {
    std::swap(_signals, other._signals);
    if (_signals != nullptr) {
      _signals->move_assigned++;
    }
    return *this;
  }

  constexpr ~copyable_object() {
    if (_signals != nullptr) {
      _signals->destructed++;
    }
  }

  target *_signals{nullptr};
};

} // namespace loud
