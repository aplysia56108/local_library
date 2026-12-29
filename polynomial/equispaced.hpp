#pragma once

/**
 * @file
 * @par ユースケース
 * 次数が分かる多項式の f(0),...,f(N-1) を使って巨大な x での値を求める。例えばべき和の補間。
 * 1点なら lagrange_evaluate、多数の連続点 f(c)...f(c+m-1) をまとめて得るなら shift_sample_points。
 *
 * 実装例（Verify）: `polynomial/verify/lc-shift-of-sampling-points-of-polynomial.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <vector>

#include "polynomial/formal-power-series.hpp"

namespace equispaced_detail {
template <class Mint>
inline std::vector<Mint> weights(const std::vector<Mint>& ys) {
  const long long n = ys.size();
  if (n == 0) return {};
  std::vector<Mint> ifact(n), w(n);
  Mint fact = 1;
  for (long long i = 1; i < n; ++i) fact *= Mint(i);
  ifact[n-1] = fact.inv();
  for (long long i = n-1; i > 0; --i) ifact[i-1] = ifact[i]*Mint(i);
  for (long long i = 0; i < n; ++i) {
    w[i] = ys[i]*ifact[i]*ifact[n-1-i];
    if ((n-1-i)&1) w[i] = -w[i];
  }
  return w;
}
}

/**
 * @brief f(i)=ys[i] (0<=i<N) を満たす次数 N 未満の多項式を x で評価。
 * 空列は零多項式とみなす。
 * @pre N<=mod、素数mod。
 * ### 計算量
 * O(N) 時間、O(N) 空間
 */
template <class Mint>
inline Mint lagrange_evaluate(const std::vector<Mint>& ys, Mint x) {
  const long long n = ys.size();
  assert(n <= Mint::mod());
  if (n == 0) return Mint(0);
  if (static_cast<long long>(x.val()) < n) return ys[x.val()];
  auto w = equispaced_detail::weights(ys);
  std::vector<Mint> prefix(n+1, Mint(1));
  for (long long i = 0; i < n; ++i) prefix[i+1] = prefix[i]*(x-Mint(i));
  Mint suffix=1, ans=0;
  for (long long i=n; i-- > 0;) {
    ans += w[i]*prefix[i]*suffix;
    suffix *= x-Mint(i);
  }
  return ans;
}

/**
 * @brief f(i)=ys[i] (0<=i<N) を満たす次数 N 未満の多項式の
 * f(c),...,f(c+m-1) を返す。mod をまたいでもよい。
 * @pre N<=mod、m>=0、素数mod、畳み込みの長さ制約。
 * 空列は零多項式とみなす。
 * ### 計算量
 * O(M(N+m)) 時間、O(N+m) 空間
 */
template <class Mint, auto Convolution = fps_ntt_convolution<Mint>>
inline std::vector<Mint> shift_sample_points(const std::vector<Mint>& ys, Mint c,
                                             long long m) {
  using F = FPS<Mint, Convolution>;
  const long long n = ys.size();
  assert(n <= Mint::mod() && m >= 0);
  if (m==0 || n==0) return std::vector<Mint>(m);
  const long long len = n+m-1;
  F z(len), invz(len);
  std::vector<Mint> prefix(len+1, Mint(1));
  for (long long j=0;j<len;++j) {
    z[j] = c-Mint(n-1)+Mint(j);
    prefix[j+1] = prefix[j]*(z[j]==Mint(0)?Mint(1):z[j]);
  }
  // 非零の分母を batch inverse。零分母は後で元の点を直接返す。
  Mint inv = prefix.back().inv();
  for (long long j=len;j-- > 0;) {
    if (z[j]==Mint(0)) continue;
    invz[j] = inv*prefix[j];
    inv *= z[j];
  }
  F w(equispaced_detail::weights(ys));
  auto conv = w.mul_trunc(invz,len);
  Mint prod=1;
  long long zeros=0;
  for (long long j=0;j<n;++j) {
    if (z[j]==Mint(0)) ++zeros;
    else prod *= z[j];
  }
  std::vector<Mint> res(m);
  for (long long i=0;i<m;++i) {
    res[i] = zeros ? ys[(c+Mint(i)).val()] : prod*conv[n-1+i];
    if (i+1==m) break;
    if (z[i]==Mint(0)) --zeros;
    else prod *= invz[i];
    if (z[i+n]==Mint(0)) ++zeros;
    else prod *= z[i+n];
  }
  return res;
}
