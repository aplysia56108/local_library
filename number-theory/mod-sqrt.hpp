#pragma once

#include <cassert>

#include "number-theory/miller_rabin.hpp"

/**
 * @brief Tonelli-Shanks 法により x^2 == a (mod p) の最小の非負解を求める。
 * @param a 目標値（負数も可）
 * @param p 素数（2 以上）
 * @return 解なしなら -1。
 *
 * ### 計算量
 * O(log^2(p)) 回の剰余乗算 + 二次非剰余の探索。
 * p == 3 (mod 4) では O(log(p))。
 *
 * @par ユースケース
 * 素数法で二次方程式を解いたり、形式的冪級数の定数項の平方根を求めるときに使う。
 * mod_sqrt(a,p) は解がなければ -1。もう一方の根は p-x を法 p で正規化して得られる。
 *
 * 実装例（Verify）: `number-theory/verify/lc-sqrt_mod.cpp`。
 */
inline long long mod_sqrt(long long a, long long p) {
  assert(p >= 2 && MillerRabin::is_prime(p));
  a %= p;
  if (a < 0) a += p;
  if (p == 2 || a == 0) return a;
  using U = MillerRabin::u64;
  const U mod = p;
  const auto pow = [mod](U x, U e) { return MillerRabin::pow_mod(x, e, mod); };
  const auto mul = [mod](U x, U y) { return MillerRabin::mul_mod(x, y, mod); };
  if (pow(a, (mod - 1) / 2) != 1) return -1;
  const auto minimum = [mod](U x) -> long long {
    return x <= mod - x ? x : mod - x;
  };
  if (mod % 4 == 3) return minimum(pow(a, mod / 4 + 1));

  U q = mod - 1;
  long long s = 0;
  while (q % 2 == 0) {
    q /= 2;
    ++s;
  }
  U z = 2;
  while (pow(z, (mod - 1) / 2) != mod - 1) ++z;
  U c = pow(z, q), x = pow(a, (q + 1) / 2), t = pow(a, q);
  while (t != 1) {
    long long i = 1;
    U v = mul(t, t);
    while (v != 1) {
      v = mul(v, v);
      ++i;
    }
    U b = pow(c, U{1} << (s - i - 1));
    x = mul(x, b);
    c = mul(b, b);
    t = mul(t, c);
    s = i;
  }
  return minimum(x);
}
