#pragma once

/**
 * @file
 * @par ユースケース
 * 集合の分割・置換の巡回置換の個数や、べき和公式などで Stirling 数・Bell 数・Bernoulli 数をまとめて求める。
 * 必要な一行・係数列を一括取得できる。階乗の逆元が必要なため、各関数の素数法と n の前提を確認する。
 *
 * 実装例（Verify）: `polynomial/verify/lc-bell-number.cpp`、`polynomial/verify/lc-bernoulli-number.cpp`。
 */

#include <cassert>
#include <utility>
#include <vector>

#include "polynomial/polynomial-tools.hpp"

namespace combinatorial_numbers_detail {
template<class Mint>
inline std::pair<std::vector<Mint>,std::vector<Mint>> factorials(long long n) {
  assert(n>=0 && n<Mint::mod());
  std::vector<Mint> fact(n+1,Mint(1)),ifact(n+1,Mint(1));
  for(long long i=1;i<=n;++i)fact[i]=fact[i-1]*Mint(i);
  ifact[n]=fact[n].inv();
  for(long long i=n;i>0;--i)ifact[i-1]=ifact[i]*Mint(i);
  return {std::move(fact),std::move(ifact)};
}

template<class Mint,auto Convolution>
inline FPS<Mint,Convolution> rising(long long n) {
  using F=FPS<Mint,Convolution>;
  if(n==0)return F{Mint(1)};
  const long long h=n/2;
  auto p=rising<Mint,Convolution>(h);
  p*=taylor_shift(p,Mint(h));
  if(n&1)p*=F{Mint(n-1),Mint(1)};
  return p;
}
}

/**
 * @brief 第1種 Stirling 数 s(n,k) の一行 (0<=k<=n)。
 * signed_values=false（既定）で符号なし、true で符号付き。
 * @pre 0<=n<mod、素数mod。
 * ### 計算量
 * O(M(n+1)) 時間、O(n+1) 空間
 */
template<class Mint=atcoder::modint998244353,auto Convolution=fps_ntt_convolution<Mint>>
inline std::vector<Mint> stirling_first(long long n,bool signed_values=false) {
  assert(n>=0 && n<Mint::mod());
  auto p=combinatorial_numbers_detail::rising<Mint,Convolution>(n);
  if(signed_values)
    for(long long k=0;k<=n;++k)if((n-k)&1)p[k]=-p[k];
  return p;
}

/**
 * @brief 第2種 Stirling 数 S(n,k) の一行 (0<=k<=n)。
 * @pre 0<=n<mod、素数mod。
 * ### 計算量
 * O(M(n+1)+(n+1) log(n+2)) 時間、O(n+1) 空間
 */
template<class Mint=atcoder::modint998244353,auto Convolution=fps_ntt_convolution<Mint>>
inline std::vector<Mint> stirling_second(long long n) {
  auto [fact,ifact]=combinatorial_numbers_detail::factorials<Mint>(n);
  FPS<Mint,Convolution> a(n+1),b(n+1);
  for(long long i=0;i<=n;++i){
    a[i]=Mint(i).pow(n)*ifact[i];
    b[i]=(i&1)?-ifact[i]:ifact[i];
  }
  return a.mul_trunc(b,n+1);
}

/**
 * @brief Bell 数 B_0,...,B_n。EGF exp(exp(x)-1) を用いる。
 * @pre 0<=n<mod、素数mod。
 * ### 計算量
 * O(M(n+1)) 時間、O(n+1) 空間
 */
template<class Mint=atcoder::modint998244353,auto Convolution=fps_ntt_convolution<Mint>>
inline std::vector<Mint> bell_numbers(long long n) {
  auto [fact,ifact]=combinatorial_numbers_detail::factorials<Mint>(n);
  FPS<Mint,Convolution> f(std::move(ifact));
  f[0]=0;
  auto res=f.exp();
  for(long long i=0;i<=n;++i)res[i]*=fact[i];
  return res;
}

/**
 * @brief Bernoulli 数 B_0,...,B_n。規約 B_1=-1/2。
 * @pre 0<=n、n+1<mod、素数mod。
 * ### 計算量
 * O(M(n+1)) 時間、O(n+1) 空間
 */
template<class Mint=atcoder::modint998244353,auto Convolution=fps_ntt_convolution<Mint>>
inline std::vector<Mint> bernoulli_numbers(long long n) {
  assert(n>=0 && n<Mint::mod()-1);
  auto [fact,ifact]=combinatorial_numbers_detail::factorials<Mint>(n+1);
  FPS<Mint,Convolution> f(ifact.begin()+1,ifact.end());
  auto res=f.inv();
  for(long long i=0;i<=n;++i)res[i]*=fact[i];
  return res;
}
