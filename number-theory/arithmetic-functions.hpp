#pragma once

/**
 * @file
 * @par ユースケース
 * 互いに素な整数の個数や、包除・約数上の Möbius 反転で φ(n), μ(n) が必要なときに使う。
 * 少数の n なら単発版、多数の小さい n についてまとめて計算するなら table 版を選ぶ。
 */

#include <cassert>
#include <cstddef>
#include <vector>

#include "number-theory/pollard_rho.hpp"

/**
 * @brief 正整数 n の Euler のトーシェント関数 phi(n)。
 *
 * ### 計算量
 * 素因数分解 + O(omega(n))（omega は相異なる素因数の個数）。
 */
inline long long euler_phi(long long n) {
  assert(n >= 1);
  long long res = n;
  for (const auto& [p, e] : PollardRho::factorize(n)) res -= res / p;
  return res;
}

/**
 * @brief 正整数 n の Mobius 関数 mu(n)。
 *
 * ### 計算量
 * 素因数分解 + O(omega(n))。
 */
inline long long mobius(long long n) {
  assert(n >= 1);
  long long res = 1;
  for (const auto& [p, e] : PollardRho::factorize(n)) {
    if (e > 1) return 0;
    res = -res;
  }
  return res;
}

namespace arithmetic_functions_detail {
template <bool Phi>
inline std::vector<long long> table(long long n) {
  assert(n >= 0);
  const auto size = static_cast<std::size_t>(n) + 1;
  std::vector<long long> res(size), primes;
  std::vector<bool> composite(size);
  if (n >= 1) res[1] = 1;
  for (long long i = 2; i <= n; ++i) {
    if (!composite[i]) {
      primes.push_back(i);
      res[i] = Phi ? i - 1 : -1;
    }
    for (const long long p : primes) {
      if (p > n / i) break;
      const long long j = i * p;
      composite[j] = true;
      if (i % p == 0) {
        if constexpr (Phi) res[j] = res[i] * p;
        break;
      }
      if constexpr (Phi)
        res[j] = res[i] * (p - 1);
      else
        res[j] = -res[i];
    }
  }
  return res;
}
}  // namespace arithmetic_functions_detail

/**
 * @brief phi(1), ..., phi(n) を線形篩で計算する。要素 0 は 0。
 *
 * ### 計算量
 * O(n) 時間・空間（n >= 1）。
 */
inline std::vector<long long> euler_phi_table(long long n) {
  return arithmetic_functions_detail::table<true>(n);
}

/**
 * @brief mu(1), ..., mu(n) を線形篩で計算する。要素 0 は 0。
 *
 * ### 計算量
 * O(n) 時間・空間（n >= 1）。
 */
inline std::vector<long long> mobius_table(long long n) {
  return arithmetic_functions_detail::table<false>(n);
}
