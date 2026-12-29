#pragma once

/**
 * @file
 * @par ユースケース
 * 最小値・最大値などで都合のよい単位元を実値型に用意できない場合、空という状態を追加する。
 * MonoidWithoutE がこれを使う。空区間などは has_value() で確認してから val() を呼ぶ。
 */

#include <optional>

template <class T>
struct IdentityValue {
  using io_via_val = void;
  using unwrap_via_val = void;

 private:
  std::optional<T> value;

 public:
  IdentityValue() = default;
  IdentityValue(const T& value) : value(value) {}

  const T& val() const {
    assert(has_value());
    return value.value();
  }

  operator T() const {
    return val();
  }
  bool has_value() const {
    return value.has_value();
  }

  friend bool operator==(const IdentityValue& x, const IdentityValue& y) {
    if (!x.has_value() || !y.has_value()) {
      if (!x.has_value() && !y.has_value()) return true;
      return false;
    }
    return x.val() == y.val();
  }
};