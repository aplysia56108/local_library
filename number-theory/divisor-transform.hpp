#pragma once

/**
 * @file
 * @par ユースケース
 * 各整数の約数・倍数に関する寄与を一括集計し、GCD や LCM が指定値になる組の重み・個数を求める。
 * 添字は正整数で0番は対象外。gcd_convolution / lcm_convolution は値域が小さい頻度列から全結果を求めるのに向く。
 *
 * 実装例（Verify）: `number-theory/verify/lc-gcd_convolution.cpp`、`number-theory/verify/lc-lcm_convolution.cpp`。
 */

#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

namespace divisor_transform_detail {
inline std::vector<long long> primes_up_to(long long n) {
  std::vector<bool> composite(static_cast<std::size_t>(n) + 1);
  std::vector<long long> primes;
  for (long long p = 2; p <= n; ++p) {
    if (composite[p]) continue;
    primes.push_back(p);
    if (p <= n / p)
      for (long long j = p * p; j <= n; j += p) composite[j] = true;
  }
  return primes;
}

template <bool Multiple, bool Inverse, class T>
inline void apply(std::vector<T>& a, const std::vector<long long>& primes) {
  const long long n = static_cast<long long>(a.size()) - 1;
  for (const long long p : primes) {
    if constexpr (Multiple == Inverse) {
      for (long long i = 1; i <= n / p; ++i) {
        if constexpr (Multiple)
          a[i] -= a[i * p];
        else
          a[i * p] += a[i];
      }
    } else {
      for (long long i = n / p; i >= 1; --i) {
        if constexpr (Multiple)
          a[i] += a[i * p];
        else
          a[i * p] -= a[i];
      }
    }
  }
}

template <bool Multiple, bool Inverse, class T>
inline void transform(std::vector<T>& a) {
  if (a.size() <= 1) return;
  apply<Multiple, Inverse>(a, primes_up_to(static_cast<long long>(a.size()) - 1));
}

template <bool Multiple, class T>
inline std::vector<T> convolution(std::vector<T> a, std::vector<T> b) {
  assert(a.size() == b.size());
  if (a.empty()) return a;
  const auto primes = primes_up_to(static_cast<long long>(a.size()) - 1);
  apply<Multiple, false>(a, primes);
  apply<Multiple, false>(b, primes);
  for (std::size_t i = 1; i < a.size(); ++i) a[i] *= b[i];
  apply<Multiple, true>(a, primes);
  a[0] = T{};
  return a;
}
}  // namespace divisor_transform_detail

/**
 * @brief 約数ゼータ変換 a[i] <- sum_{d|i} a[d]。添字 0 は変更しない。
 *
 * ### 計算量
 * O(n log log n) 時間、O(n) 追加空間（n = a.size()-1）。
 */
template <class T>
inline void divisor_zeta_transform(std::vector<T>& a) {
  divisor_transform_detail::transform<false, false>(a);
}

/**
 * @brief 約数ゼータ変換の逆変換。添字 0 は変更しない。
 *
 * ### 計算量
 * O(n log log n) 時間、O(n) 追加空間。
 */
template <class T>
inline void divisor_mobius_transform(std::vector<T>& a) {
  divisor_transform_detail::transform<false, true>(a);
}

/**
 * @brief 倍数ゼータ変換 a[i] <- sum_{i|j} a[j]。添字 0 は変更しない。
 *
 * ### 計算量
 * O(n log log n) 時間、O(n) 追加空間。
 */
template <class T>
inline void multiple_zeta_transform(std::vector<T>& a) {
  divisor_transform_detail::transform<true, false>(a);
}

/**
 * @brief 倍数ゼータ変換の逆変換。添字 0 は変更しない。
 *
 * ### 計算量
 * O(n log log n) 時間、O(n) 追加空間。
 */
template <class T>
inline void multiple_mobius_transform(std::vector<T>& a) {
  divisor_transform_detail::transform<true, true>(a);
}

/**
 * @brief c[k] = sum_{gcd(i,j)=k} a[i]*b[j] (1 <= i,j <= n)。
 * @note a と b は同じサイズ n+1。添字 0 は無視し、c[0] は T{}。
 *
 * ### 計算量
 * O(n log log n) 時間、O(n) 空間。
 */
template <class T>
inline std::vector<T> gcd_convolution(std::vector<T> a, std::vector<T> b) {
  return divisor_transform_detail::convolution<true>(std::move(a), std::move(b));
}

/**
 * @brief c[k] = sum_{lcm(i,j)=k} a[i]*b[j] (1 <= i,j <= n, 1 <= k <= n)。
 * @note a と b は同じサイズ n+1。添字 0 と lcm > n の項は無視する。
 *
 * ### 計算量
 * O(n log log n) 時間、O(n) 空間。
 */
template <class T>
inline std::vector<T> lcm_convolution(std::vector<T> a, std::vector<T> b) {
  return divisor_transform_detail::convolution<false>(std::move(a), std::move(b));
}
