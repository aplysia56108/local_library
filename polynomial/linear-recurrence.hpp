#pragma once

/**
 * @file
 * @par ユースケース
 * 既知の線形漸化式の非常に大きな k 番目の項を高速に求める、または有限列から漸化式を推定する。
 * 有理母関数 P/Q の係数には bostan_mori、未知の漸化式の推定には berlekamp_massey を使う。推定は与えた項の範囲での適合。
 *
 * 実装例（Verify）: `polynomial/verify/lc-find-linear-recurrence.cpp`、`polynomial/verify/lc-kth-term-of-linearly-recurrent-sequence.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

#include <atcoder/convolution>

/**
 * @brief Bostan–Mori 法で有理型FPS P(x)/Q(x) の x^k の係数を求める。
 * @pre k>=0、Q[0]!=0。ACL static_modint と NTT 可能な変換長が必要。
 * P の次数が Q 以上でも可。空の P は零。
 * ### 計算量
 * D=max(P.size(),Q.size()) として O(D log(D+2) log(k+2)) 時間、
 * O(D) 空間。
 */
template <class Mint>
inline Mint bostan_mori(std::vector<Mint> p, std::vector<Mint> q, long long k) {
  assert(k >= 0 && !q.empty() && q[0] != Mint{});
  auto trim = [](auto& v) {
    while (!v.empty() && v.back() == Mint{}) v.pop_back();
  };
  trim(p); trim(q);
  while (k > 0 && !p.empty() && q.size() > 1) {
    if (k < static_cast<long long>(p.size()) - 1) p.resize(k + 1);
    if (k < static_cast<long long>(q.size()) - 1) q.resize(k + 1);
    auto r = q;
    for (std::size_t i = 1; i < r.size(); i += 2) r[i] = -r[i];
    auto a = atcoder::convolution(p, r);
    auto b = atcoder::convolution(q, r);
    p.clear(); q.clear();
    for (std::size_t i = k & 1; i < a.size(); i += 2) p.push_back(a[i]);
    for (std::size_t i = 0; i < b.size(); i += 2) q.push_back(b[i]);
    trim(p); trim(q);
    k >>= 1;
  }
  return k < static_cast<long long>(p.size()) ? p[k] / q[0] : Mint{};
}

/**
 * @brief a[n] = c[0]a[n-1]+...+c[d-1]a[n-d] の k 番目を求める。
 * @param initial 先頭 d 項（0-indexed）
 * @param c 漸化式の係数（直前の項から順）
 * @param k 0-indexed の項番号
 * @note d=0 は全項0の列とする。
 * ### 計算量
 * O(d log(d+2) log(k+2)) 時間、O(d) 空間
 */
template <class Mint>
inline Mint linear_recurrence(const std::vector<Mint>& initial,
                              const std::vector<Mint>& c, long long k) {
  assert(k >= 0 && initial.size() == c.size());
  const long long d = c.size();
  if (k < d) return initial[k];
  if (d == 0) return Mint{};
  std::vector<Mint> q(d+1);
  q[0] = 1;
  for (long long i = 0; i < d; ++i) q[i+1] = -c[i];
  auto p = atcoder::convolution(initial, q);
  p.resize(d);
  return bostan_mori(std::move(p), std::move(q), k);
}

/**
 * @brief Berlekamp–Massey 法で有限列に適合する最小次数の線形漸化式を求める。
 * 返す係数は linear_recurrence と同じ順序。全零列は空。
 * @pre Mint は体（素数 modint 等）として四則演算できる。
 * ### 計算量
 * O(N^2) 時間、O(N) 空間
 */
template <class Mint>
inline std::vector<Mint> berlekamp_massey(const std::vector<Mint>& a) {
  std::vector<Mint> c{Mint(1)}, b{Mint(1)};
  Mint prev = 1;
  long long len = 0, shift = 1;
  for (long long i = 0; i < static_cast<long long>(a.size()); ++i) {
    Mint delta = a[i];
    for (long long j = 1; j <= len; ++j) delta += c[j] * a[i-j];
    if (delta == Mint{}) {
      ++shift;
      continue;
    }
    auto old = c;
    const Mint x = delta / prev;
    if (c.size() < b.size() + shift) c.resize(b.size() + shift);
    for (std::size_t j = 0; j < b.size(); ++j) c[j+shift] -= x * b[j];
    if (len <= i - len) {
      len = i + 1 - len;
      b = std::move(old);
      prev = delta;
      shift = 1;
    } else {
      ++shift;
    }
    c.resize(std::max(static_cast<long long>(c.size()), len + 1));
  }
  c.resize(len+1);
  std::vector<Mint> res(len);
  for (long long i = 0; i < len; ++i) res[i] = -c[i+1];
  return res;
}
