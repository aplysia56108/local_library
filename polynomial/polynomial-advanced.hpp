#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

#include "polynomial/formal-power-series.hpp"

/**
 * @brief f(g(x)) mod x^n を計算する。
 * @pre g[0]=0（空列も可）、n>=0。
 * baby-step giant-step。g の最低次数から不要な f の係数を省く。
 * ### 計算量
 * K=min(f.size(), ceil(n/ord(g))) とし、
 * O(n(K+1)+sqrt(K)*M(n)) 時間、O(n(sqrt(K)+1)) 空間。
 * M(n) は畳み込みの計算量。大規模用の高速合成ではない。
 */
template <class Mint, auto Convolution>
inline FPS<Mint, Convolution> fps_compose(
    const FPS<Mint, Convolution>& f, const FPS<Mint, Convolution>& g,
    long long n) {
  using F = FPS<Mint, Convolution>;
  assert(n >= 0);
  if (n == 0) return {};
  assert(g.empty() || g[0] == Mint(0));
  if (f.empty()) return F(n);
  F h = g.pre(n);
  h.trim();
  if (h.empty()) return F{f[0]}.pre(n);
  long long lead = 1;
  while (h[lead] == Mint(0)) ++lead;
  const long long k = std::min(static_cast<long long>(f.size()), (n-1)/lead+1);
  const long long b = std::max(1LL, static_cast<long long>(std::sqrt(k)));
  std::vector<F> baby(b);
  baby[0] = {Mint(1)};
  for (long long i = 1; i < b; ++i) {
    baby[i] = baby[i-1].mul_trunc(h, n);
    baby[i].trim();
  }
  F giant = baby.back().mul_trunc(h, n);
  giant.trim();
  F res;
  for (long long block = (k-1)/b+1; block-- > 0;) {
    if (!res.empty()) res = res.mul_trunc(giant, n);
    for (long long i = 0; i < b && block*b+i < k; ++i) {
      const Mint c = f[block*b+i];
      if (c == Mint(0)) continue;
      if (res.size() < baby[i].size()) res.resize(baby[i].size());
      for (long long j = 0; j < static_cast<long long>(baby[i].size()); ++j)
        res[j] += c * baby[i][j];
    }
    res.trim();
  }
  return res.pre(n);
}

/**
 * @brief f(g(x))=x mod x^n となる合成逆元 g を求める。
 * @pre f[0]=0, f[1]!=0 (n>=2)、n>=0。
 * ### 計算量
 * O(n^2+sqrt(n)*M(n)) 時間、O(n sqrt(n)) 空間（合成に依存）。
 */
template <class Mint, auto Convolution>
inline FPS<Mint, Convolution> fps_revert(
    const FPS<Mint, Convolution>& f, long long n) {
  using F = FPS<Mint, Convolution>;
  assert(n >= 0 && (f.empty() || f[0] == Mint(0)));
  if (n <= 1) return F(n);
  assert(f.size() >= 2 && f[1] != Mint(0));
  F g{Mint(0), f[1].inv()};
  const F df = f.pre(n).diff();
  for (long long k=2; k<n;) {
    const long long m = k + std::min(k, n-k);
    auto err = fps_compose(f, g, m);
    err[1] -= Mint(1);
    auto d = fps_compose(df, g, m);
    g = g.pre(m) - err.mul_trunc(d.inv(m), m);
    k = m;
  }
  return g;
}

/**
 * @brief モニックな多項式 GCD。gcd(0,0) は空列。
 * ### 計算量
 * 最悪 O(N*M(N)) 時間、O(N) 空間。N は最大係数数。
 * 通常の Euclid 法であり half-GCD ではない。
 */
template <class Mint, auto Convolution>
inline FPS<Mint, Convolution> polynomial_gcd(
    FPS<Mint, Convolution> a, FPS<Mint, Convolution> b) {
  a.trim(); b.trim();
  while (!b.empty()) {
    auto r = a % b;
    a = std::move(b); b = std::move(r);
  }
  if (!a.empty()) a /= a.back();
  return a;
}

/**
 * @brief (g,s,t) を返す。g=s*a+t*b はモニックな GCD。
 * ### 計算量
 * 最悪 O(N*M(N)) 時間、O(N) 空間。通常の拡張 Euclid 法。
 */
template <class Mint, auto Convolution>
inline std::tuple<FPS<Mint, Convolution>, FPS<Mint, Convolution>, FPS<Mint, Convolution>>
polynomial_extgcd(FPS<Mint, Convolution> a, FPS<Mint, Convolution> b) {
  using F = FPS<Mint, Convolution>;
  a.trim(); b.trim();
  if (a.empty() && b.empty()) return {F{},F{},F{}};
  F s{Mint(1)}, t, u, v{Mint(1)};
  while (!b.empty()) {
    auto [q,r] = a.divmod(b);
    a = std::move(b); b = std::move(r);
    auto ns = s-q*u; ns.trim();
    auto nt = t-q*v; nt.trim();
    s = std::move(u); u = std::move(ns);
    t = std::move(v); v = std::move(nt);
  }
  const Mint c = a.back().inv();
  a *= c; s *= c; t *= c;
  return {std::move(a),std::move(s),std::move(t)};
}

/** @brief a の mod m における逆元。存在しなければ nullopt。m は非零。 */
template <class Mint, auto Convolution>
inline std::optional<FPS<Mint, Convolution>> polynomial_inv_mod(
    const FPS<Mint, Convolution>& a, FPS<Mint, Convolution> m) {
  m.trim();
  assert(!m.empty());
  auto [g,s,t] = polynomial_extgcd(a,m);
  if (g.size()!=1) return std::nullopt;
  return s % m;
}
