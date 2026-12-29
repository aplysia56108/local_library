#pragma once

#include <bit>
#include <cassert>
#include <limits>
#include <type_traits>

/**
 * @brief n の k 乗根の床、すなわち x^k <= n を満たす最大の整数 x。
 * @param n 非負整数（符号付き・符号なしの整数型、128bit 整数も可）
 * @param k 正整数
 * @note 浮動小数点演算を使用せず、途中の乗算もオーバーフローしない。
 *
 * ### 計算量
 * O(log(n + 1) + 1) 回の整数演算、O(1) 空間。
 *
 * @par ユースケース
 * 完全 k 乗数の個数を数えたり、巨大整数が k 乗数か判定するときに使う。
 * 浮動小数点の pow や sqrt の丸めを避け、kth_root_integer(n,k) で床を取得する。
 *
 * 実装例（Verify）: `number-theory/verify/lc-kth_root_integer.cpp`。
 */
template <class T>
inline T kth_root_integer(T n, long long k) {
  static_assert(std::numeric_limits<T>::is_integer && !std::is_same_v<T, bool>);
  assert(n >= 0 && k >= 1);
  if (n <= 1 || k == 1) return n;
  long long bits = 0;
  if constexpr (std::numeric_limits<T>::digits <= 64) {
    bits = std::bit_width(static_cast<unsigned long long>(n));
  } else {
    for (T v = n; v; v >>= 1) ++bits;
  }
  if (k >= bits) return 1;
  T lo = 1, hi = T{1} << ((bits + k - 1) / k);
  const auto ok = [n, k](T x) {
    T v = 1;
    for (long long i = 0; i < k; ++i) {
      if (v > n / x) return false;
      v *= x;
    }
    return true;
  };
  while (hi - lo > 1) {
    const T mid = lo + (hi - lo) / 2;
    if (ok(mid))
      lo = mid;
    else
      hi = mid;
  }
  return lo;
}
