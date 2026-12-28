#pragma once

#include <cassert>
#include <utility>
#include <vector>

#include "number-theory/osa_k.hpp"
#include "number-theory/pollard_rho.hpp"
#include "number-theory/miller_rabin.hpp"

/**
 * @brief Osa-K と Pollard's Rho を自動で使い分ける。
 *
 * @par ユースケース
 * 入力の大きさがばらばらで、素数判定・素因数分解・約数列挙の手法を自動で切り替えたい場合に使う。
 * Prime の Threshold で篩を使う上限を調整できる。既定値で必要になった篩のメモリ量にも注意する。
 *
 * 実装例（Verify）: `number-theory/verify/lc-primality_test.cpp`、`number-theory/verify/lc-factorize.cpp`。
 */
template <std::size_t Threshold = 100000000>
struct Prime {
  static constexpr long long kThreshold = Threshold;
  OsaK osa;

  explicit Prime(long long n = 16) : osa(n) {}

  /** @brief 素数判定。小さい整数は篩を自動拡張する。 */
  bool is_prime(long long n) {
    if (n < 2) return false;
    if (n <= osa.limit() || n <= kThreshold) return osa.is_prime(n);
    return MillerRabin::is_prime(n);
  }

  /** @brief 素因数分解結果を昇順で返す。 */
  struct FactorizeResult {
    long long prime, count;
  };
  std::vector<FactorizeResult> factorize(long long n) {
    assert(n >= 1);
    std::vector<FactorizeResult> res;

    if (n <= osa.limit() || n <= kThreshold) {
      auto v = osa.factorize(n);
      res.reserve(v.size());
      for (auto [p, c] : v) res.emplace_back(p, c);
      return res;
    }
    auto v = PollardRho::factorize(n);
    res.reserve(v.size());
    for (auto [p, c] : v) res.emplace_back(p, c);
    return res;
  }

  /** @brief 約数を列挙する（昇順とは限らない）。 */
  std::vector<long long> divisors(long long n) {
    assert(n >= 1);
    if (n <= osa.limit() || n <= kThreshold) return osa.divisors(n);
    return PollardRho::divisors(n);
  }
};
