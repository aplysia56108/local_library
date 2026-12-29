#pragma once

/**
 * @file
 * @par ユースケース
 * 剰余上の繰り返し乗算の周期や原始根が必要な問題に使う。
 * multiplicative_order は a^k=1 になる最小正整数 k、primitive_root は素数法の生成元の取得用。
 *
 * 実装例（Verify）: `number-theory/verify/lc-primitive_root.cpp`。
 */

#include <cassert>
#include <numeric>

#include "number-theory/arithmetic-functions.hpp"
#include "number-theory/miller_rabin.hpp"
#include "number-theory/pollard_rho.hpp"

/**
 * @brief a^k == 1 (mod m) を満たす最小の正整数 k（乗法位数）。
 * @param a 底（負数も可）
 * @param m 正整数
 * @return gcd(a, m) != 1 の場合 -1。m == 1 の場合 1。
 *
 * ### 計算量
 * m と phi(m) の素因数分解 + O(log^2(m)) 回の剰余乗算。
 */
inline long long multiplicative_order(long long a, long long m) {
  assert(m >= 1);
  if (m == 1) return 1;
  a %= m;
  if (a < 0) a += m;
  if (std::gcd(a, m) != 1) return -1;
  long long order = euler_phi(m);
  for (const auto& [p, e] : PollardRho::factorize(order)) {
    while (order % p == 0 &&
           MillerRabin::pow_mod(a, order / p, m) == 1)
      order /= p;
  }
  return order;
}

/**
 * @brief 素数 p を法とする最小の正の原始根。
 * @param p 素数（2 以上）
 *
 * ### 計算量
 * p-1 の素因数分解 + 候補 g ごとに O(omega(p-1) log(p)) 回の剰余乗算。
 * 候補を 2 から順に探索する。
 */
inline long long primitive_root(long long p) {
  assert(p >= 2 && MillerRabin::is_prime(p));
  if (p == 2) return 1;
  const auto factors = PollardRho::factorize(p - 1);
  for (long long g = 2; g < p; ++g) {
    bool ok = true;
    for (const auto& [q, e] : factors) {
      if (MillerRabin::pow_mod(g, (p - 1) / q, p) == 1) {
        ok = false;
        break;
      }
    }
    if (ok) return g;
  }
  return -1;  // p が素数なら到達しない。
}
