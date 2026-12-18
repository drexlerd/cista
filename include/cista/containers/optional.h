#pragma once

#include <optional>
#include <type_traits>
#include <utility>

#include "cista/exception.h"

namespace cista {

namespace detail {

// The flag and the storage. Trivially copyable where T is (as std::optional):
// its special members are then the implicit ones, which copy the bytes.
template <typename T, bool = std::is_trivially_copyable_v<T>>
struct optional_base {
  bool valid_{false};
  alignas(T) unsigned char storage_[sizeof(T)];
};

template <typename T>
struct optional_base<T, false> {
  optional_base() = default;
  optional_base(optional_base const& other) { copy(other); }
  optional_base(optional_base&& other) noexcept { move(std::move(other)); }

  optional_base& operator=(optional_base const& other) {
    if (this != &other) {
      reset();
      copy(other);
    }
    return *this;
  }

  optional_base& operator=(optional_base&& other) noexcept {
    if (this != &other) {
      reset();
      move(std::move(other));
    }
    return *this;
  }

  ~optional_base() { reset(); }

  void reset() noexcept {
    if (valid_) {
      reinterpret_cast<T*>(&storage_[0])->~T();
      valid_ = false;
    }
  }

  void copy(optional_base const& other) {
    if (other.valid_) {
      new (&storage_[0]) T(*reinterpret_cast<T const*>(&other.storage_[0]));
      valid_ = true;
    }
  }

  void move(optional_base&& other) {
    if (other.valid_) {
      new (&storage_[0])
          T(std::move(*reinterpret_cast<T*>(&other.storage_[0])));
      valid_ = true;
    }
  }

  bool valid_{false};
  alignas(T) unsigned char storage_[sizeof(T)];
};

}  // namespace detail

template <typename T>
struct optional : detail::optional_base<T> {
  using value_type = T;
  using detail::optional_base<T>::valid_;
  using detail::optional_base<T>::storage_;

  optional() = default;
  optional(std::nullopt_t) noexcept {}

  template <typename U,
            std::enable_if_t<
                std::is_constructible_v<T, U&&> &&
                    !std::is_same_v<std::remove_cvref_t<U>, optional<T>> &&
                    !std::is_same_v<std::remove_cvref_t<U>, std::nullopt_t>,
                int> = 0>
  optional(U&& u) noexcept(std::is_nothrow_constructible_v<T, U&&>) {
    new (&storage_[0]) T(std::forward<U>(u));
    valid_ = true;
  }

  optional& operator=(std::nullopt_t) noexcept {
    reset();
    return *this;
  }

  void reset() noexcept {
    if (valid_) {
      reinterpret_cast<T*>(&storage_[0])->~T();
      valid_ = false;
    }
  }

  template <typename... Ts>
  T& emplace(Ts&&... ts) {
    reset();
    new (&storage_[0]) T(std::forward<Ts>(ts)...);
    valid_ = true;
    return value();
  }

  T const& value() const {
    if (!valid_) {
      throw_exception(std::bad_optional_access{});
    }
    return *reinterpret_cast<T const*>(&storage_[0]);
  }

  T& value() {
    if (!valid_) {
      throw_exception(std::bad_optional_access{});
    }
    return *reinterpret_cast<T*>(&storage_[0]);
  }

  bool has_value() const noexcept { return valid_; }
  explicit operator bool() const noexcept { return valid_; }

  T* operator->() noexcept { return reinterpret_cast<T*>(&storage_[0]); }
  T const* operator->() const noexcept {
    return reinterpret_cast<T const*>(&storage_[0]);
  }

  T& operator*() noexcept { return *reinterpret_cast<T*>(&storage_[0]); }
  T const& operator*() const noexcept {
    return *reinterpret_cast<T const*>(&storage_[0]);
  }
};

}  // namespace cista