#pragma once

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

#include "number-theory/miller_rabin.hpp"
#include "number-theory/pollard_rho.hpp"

/**
 * @brief 素数・合成数を問わず任意の正整数の法で二項係数を求める。
 *
 * 法を素数冪 q = p^e に分解し、p の因子を除いた階乗と中国剰余定理を用いる。
 * q が max_table_size 以下なら前計算を行い、大きい素数冪については
 * min(k, n-k) 項の直接計算にフォールバックする。
 *
 * @par ユースケース
 * 法が合成数、または n が法以上で通常の階乗と逆元をそのまま使えない二項係数問題に使う。
 * 同じ法で多数回 C(n,k) を問い合わせる。大きな素数冪で前計算しない場合は min(k,n-k) に比例する処理があるので制約を確認する。
 *
 * 実装例（Verify）: `number-theory/verify/lc-binomial_coefficient.cpp`。
 */
class ArbitraryModBinomial {
  struct PrimePower {
    long long p, e, q, crt;
    std::vector<long long> prefix;
  };
  long long m;
  std::vector<PrimePower> factors;

  static long long mul(long long a, long long b, long long mod) {
    return MillerRabin::mul_mod(a, b, mod);
  }

  // gcd(a, mod) == 1。
  static long long inv(long long a, long long mod) {
    long long r = mod, s = a;
    __int128 x = 0, y = 1;
    while (s != 0) {
      const long long k = r / s;
      const long long t = r - k * s;
      r = s;
      s = t;
      const __int128 z = x - k * y;
      x = y;
      y = z;
    }
    assert(r == 1);
    x %= mod;
    if (x < 0) x += mod;
    return static_cast<long long>(x);
  }

  static long long valuation(long long n, long long p) {
    long long res = 0;
    for (n /= p; n; n /= p) res += n;
    return res;
  }

  static long long unit_factorial(long long n, const PrimePower& f) {
    long long res = 1;
    while (n > 0) {
      // 完全な剰余系の単元の積は自分自身の逆元なので、偶数乗は 1。
      if ((n / f.q) & 1) res = mul(res, f.prefix.back(), f.q);
      res = mul(res, f.prefix[n % f.q], f.q);
      n /= f.p;
    }
    return res;
  }

  static long long choose_prime_power(long long n, long long k,
                                      const PrimePower& f) {
    const long long exp = valuation(n, f.p) - valuation(k, f.p) -
                          valuation(n - k, f.p);
    if (exp >= f.e) return 0;
    long long num = 1, den = 1;
    if (!f.prefix.empty()) {
      num = unit_factorial(n, f);
      den = mul(unit_factorial(k, f), unit_factorial(n - k, f), f.q);
    } else {
      for (long long i = 1; i <= k; ++i) {
        long long x = n - k + i, y = i;
        while (x % f.p == 0) x /= f.p;
        while (y % f.p == 0) y /= f.p;
        num = mul(num, x % f.q, f.q);
        den = mul(den, y % f.q, f.q);
      }
    }
    long long res = mul(num, inv(den, f.q), f.q);
    return mul(res, MillerRabin::pow_mod(f.p, exp, f.q), f.q);
  }

 public:
  /**
   * @brief 法 m に対して前計算する。
   * @param m 正整数
   * @param max_table_size 前計算を許容する各素数冪の最大値（0 なら前計算なし）。
   *
   * ### 計算量
   * m の素因数分解と、前計算対象の素数冪 q の総和に比例する時間・空間。
   */
  explicit ArbitraryModBinomial(long long m, long long max_table_size = 10000000)
      : m(m) {
    assert(m >= 1 && max_table_size >= 0);
    for (const auto& [p, e] : PollardRho::factorize(m)) {
      long long q = 1;
      for (long long i = 0; i < e; ++i) q *= p;
      const long long other = m / q;
      PrimePower f{p, e, q, other * inv(other % q, q), {}};
      if (q <= max_table_size) {
        f.prefix.resize(q);
        f.prefix[0] = 1;
        for (long long i = 1; i < q; ++i)
          f.prefix[i] = i % p ? mul(f.prefix[i - 1], i, q) : f.prefix[i - 1];
      }
      factors.push_back(std::move(f));
    }
  }

  /** @brief 構築時に指定した法。 */
  long long mod() const { return m; }

  /**
   * @brief nCk mod m。n < 0, k < 0, n < k の場合は 0。
   *
   * ### 計算量
   * 前計算済みの素数冪ごとに O(log(n+1) + log(q)) 回の整数演算。
   * 未前計算の素数冪ではさらに O(min(k,n-k)) 回の整数演算（償却）。
   */
  long long C(long long n, long long k) const {
    if (n < 0 || k < 0 || n < k || m == 1) return 0;
    k = std::min(k, n - k);
    if (k == 0) return 1;
    long long res = 0;
    for (const auto& f : factors) {
      const auto v = choose_prime_power(n, k, f);
      res = (static_cast<__int128>(res) + mul(v, f.crt, m)) % m;
    }
    return res;
  }

  long long operator()(long long n, long long k) const { return C(n, k); }
};
