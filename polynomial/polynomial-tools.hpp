#pragma once

/**
 * @file
 * @par ユースケース
 * 1本の多項式を多数の点で評価する、値から係数を復元する、変数を x+c に平行移動する。
 * PolynomialProductTree を複数の多項式の評価に再利用できる。補間点は相異なる必要があり、等間隔の点には equispaced.hpp も検討する。
 *
 * 実装例（Verify）: `polynomial/verify/lc-multipoint-evaluation.cpp`、`polynomial/verify/lc-polynomial-interpolation.cpp`。
 */

#include <cassert>
#include <utility>
#include <vector>

#include "polynomial/formal-power-series.hpp"

/**
 * @brief 多項式 f(x+c) を計算する（Taylor Shift）。
 * @pre 係数数 N <= mod、素数mod。
 * ### 計算量
 * O(N log(N+2)) 時間、O(N) 空間
 */
template <class Mint, auto Convolution>
inline FPS<Mint, Convolution> taylor_shift(const FPS<Mint, Convolution>& f,Mint c) {
  using F=FPS<Mint, Convolution>;
  const long long n=f.size();
  assert(n<=Mint::mod());
  if(n==0)return {};
  std::vector<Mint> fact(n),ifact(n);
  fact[0]=1;
  for(long long i=1;i<n;++i)fact[i]=fact[i-1]*Mint(i);
  ifact[n-1]=fact[n-1].inv();
  for(long long i=n-1;i>0;--i)ifact[i-1]=ifact[i]*Mint(i);
  F a(n),b(n);
  Mint power=1;
  for(long long i=0;i<n;++i) {
    a[n-1-i]=f[i]*fact[i];
    b[i]=power*ifact[i];
    power*=c;
  }
  const auto prod=a.mul_trunc(b,n);
  F res(n);
  for(long long i=0;i<n;++i)res[i]=prod[n-1-i]*ifact[i];
  return res;
}

/**
 * @brief 積木（product tree）による多点評価と多項式補間。
 * @details 同じ評価点で複数の多項式を処理するため積木を再利用できる。
 * 評価点の重複は evaluate で許可するが interpolate では禁止。
 *
 * ### 計算量
 * K 点に対して構築 O(K log²(K+2)) 時間、O(K log(K+2)) 空間。
 * N係数の evaluate は O((N+K) log(N+K+2)+K log²(K+2)) 時間、
 * interpolate は O(K log²(K+2)) 時間。追加空間 O(N+K log(K+2))。
 * FPS と同じ NTT 長制約がある。
 */
template <class Mint, auto Convolution = fps_ntt_convolution<Mint>>
class PolynomialProductTree {
  using F=FPS<Mint, Convolution>;
  long long k,base=1;
  std::vector<F> tree;

 public:
  explicit PolynomialProductTree(const std::vector<Mint>& xs):k(xs.size()) {
    while(base<k)base*=2;
    tree.resize(2*base);
    for(long long i=0;i<base;++i)
      tree[base+i]=i<k ? F{-xs[i],Mint(1)} : F{Mint(1)};
    for(long long i=base;i-- >1;)tree[i]=tree[2*i]*tree[2*i+1];
  }

  long long size()const{return k;}
  /** @brief 全評価点での積 P(x)=prod_i (x-xs[i])。 */
  const F& product()const{return tree[1];}

  /** @brief 全点で f を評価し、入力順の値を返す。 */
  std::vector<Mint> evaluate(const F& f)const {
    if(k==0)return {};
    std::vector<F> rem(2*base);
    rem[1]=f%tree[1];
    for(long long i=1;i<base;++i) {
      if(!rem[i].empty()) {
        rem[2*i]=rem[i]%tree[2*i];
        rem[2*i+1]=rem[i]%tree[2*i+1];
      }
      // 親の余りは以後不要。
      F().swap(rem[i]);
    }
    std::vector<Mint> res(k);
    for(long long i=0;i<k;++i)
      if(!rem[base+i].empty())res[i]=rem[base+i][0];
    return res;
  }

  /**
   * @brief f(xs[i])=ys[i] を満たす次数<Kの多項式をK係数で返す。
   * @pre 評価点は相異なり、ys.size()==K。
   */
  F interpolate(const std::vector<Mint>& ys)const {
    assert(static_cast<long long>(ys.size())==k);
    if(k==0)return {};
    const auto denom=evaluate(product().diff());
    std::vector<F> poly(2*base);
    for(long long i=0;i<k;++i) {
      assert(denom[i]!=Mint{});
      poly[base+i]=F{ys[i]/denom[i]};
    }
    for(long long i=base;i-- >1;) {
      poly[i]=poly[2*i]*tree[2*i+1]+poly[2*i+1]*tree[2*i];
      F().swap(poly[2*i]);
      F().swap(poly[2*i+1]);
    }
    return poly[1].pre(k);
  }
};

template <class Mint, auto Convolution>
inline std::vector<Mint> multipoint_evaluation(const FPS<Mint, Convolution>& f,
                                                const std::vector<Mint>& xs) {
  return PolynomialProductTree<Mint, Convolution>(xs).evaluate(f);
}

template <class Mint, auto Convolution = fps_ntt_convolution<Mint>>
inline FPS<Mint, Convolution> polynomial_interpolation(const std::vector<Mint>& xs,
                                           const std::vector<Mint>& ys) {
  return PolynomialProductTree<Mint, Convolution>(xs).interpolate(ys);
}

