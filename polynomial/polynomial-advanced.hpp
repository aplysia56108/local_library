#pragma once

/**
 * @file
 * @par ユースケース
 * 母関数の変数の置換、合成逆関数、多項式同士の最大公約数・剰余環での逆元が必要な問題に使う。
 * 単なる積・通常の FPS 逆元なら formal-power-series.hpp。合成逆元には f(0)=0、一次係数非零が基本条件。
 *
 * 実装例（Verify）: `polynomial/verify/lc-composition-of-formal-power-series.cpp`、`polynomial/verify/lc-inv-of-polynomials.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <cmath>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "polynomial/formal-power-series.hpp"

namespace polynomial_advanced_detail {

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
inline FPS<Mint, Convolution> compose_bsgs(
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

// Only the standard ACL backend permits direct access to NTT.
template<class Mint,auto Convolution>
inline constexpr bool compose_acl_ntt=[] {
  if constexpr (atcoder::internal::is_static_modint<Mint>::value &&
                std::is_same_v<decltype(Convolution),decltype(&fps_ntt_convolution<Mint>)>)
    return Convolution==&fps_ntt_convolution<Mint>;
  else return false;
}();

// Transpose of power projection computed by Bostan-Mori in x.
// P starts at sum a_i x^(n-1-i), Q at 1-y*g(x).
// [x^(n-1)] P/Q = sum_i a_i [x^i] sum_j g(x)^j y^j.
// Q(0,y)=1 is preserved after each reduction because g(0)=0.
// At each level x length halves, y length doubles, hence O(n) encoded
// coefficients. The reverse pass applies the transposed numerator maps.
template<class Mint, auto Convolution>
inline FPS<Mint,Convolution> compose_transposed(
    const FPS<Mint,Convolution>& f,const FPS<Mint,Convolution>& g,long long n) {
  using F=FPS<Mint,Convolution>;
  assert(n>=0 && (g.empty()||g[0]==Mint(0)));
  if(n==0)return {};
  if(f.empty() || n==1)return f.pre(n);
  // y-major encoding with a stride large enough for the full x product.
  struct Stage {
    long long h,w;
    F qneg;
  };
  std::vector<Stage> stages;
  long long h=n,w=1,stride=2*h-1;
  F q(stride+h);
  q[0]=1;
  const long long available=std::min(n,static_cast<long long>(g.size()));
  for(long long x=1;x<available;++x)q[stride+x]=-g[x];
  while(h>1) {
    stride=2*h-1;
    q.trim();
    F qneg=q;
    // Q(-x,y), not Q(x,-y).
    for(long long y=0;y<=w;++y)
      for(long long x=1;x<h && y*stride+x<static_cast<long long>(qneg.size());x+=2)
        qneg[y*stride+x]=-qneg[y*stride+x];
    const long long nh=(h+1)/2,nw=2*w,ns=2*nh-1;
    F next(nw*ns+nh);
    if(w==1) {
      // (1-y*g(x))(1-y*g(-x)) has only three y coefficients.
      // Avoid the large padded one-dimensional product in the first step.
      F a(g.begin(),g.begin()+available),b=a;
      for(long long x=1;x<available;x+=2)b[x]=-b[x];
      const auto prod=a.mul_trunc(b,h);
      next[0]=1;
      for(long long x=0;x<nh;++x) {
        if(2*x<available)next[ns+x]=-Mint(2)*a[2*x];
        next[2*ns+x]=prod[2*x];
      }
    } else {
      const auto prod=q*qneg;
      for(long long y=0;y<=nw;++y) {
        for(long long x=0;x<nh;++x) {
          const long long at=y*stride+2*x;
          if(at<static_cast<long long>(prod.size())) next[y*ns+x]=prod[at];
        }
      }
    }
    stages.push_back({h,w,std::move(qneg)});
    q=std::move(next);
    h=nh;w=nw;
  }

  // At the end P has x-degree 0; weight its y-coefficients by f.
  F adj(w);
  std::copy_n(f.begin(),std::min(n,static_cast<long long>(f.size())),adj.begin());
  for(long long level=static_cast<long long>(stages.size());level-- > 0;) {
    auto& stage=stages[level];
    h=stage.h;w=stage.w;stride=2*h-1;
    const long long nh=(h+1)/2,parity=(h-1)%2;
    // Adjoint of selecting the parity of the x coefficients.
    F expanded((2*w-1)*stride+2*(nh-1)+parity+1);
    for(long long y=0;y<2*w;++y)
      for(long long x=0;x<nh;++x)
        expanded[y*stride+2*x+parity]=adj[y*nh+x];
    expanded.trim();
    // Transposed multiplication = convolution with reversed Q(-x,y).
    const long long offset=static_cast<long long>(stage.qneg.size())-1;
    std::reverse(stage.qneg.begin(),stage.qneg.end());
    F prod;
    Mint scale=1;
    if constexpr (compose_acl_ntt<Mint,Convolution>) {
      // Middle product via cyclic convolution. With L>=expanded.size(),
      // wrapped terms have indices <=offset-1, outside the queried range.
      const long long need=std::max({static_cast<long long>(expanded.size()),
                                    offset+1,offset+(w-1)*stride+h});
      long long len=1;
      while(len<need)len*=2;
      if(std::min(expanded.size(),stage.qneg.size())>60 &&
         (Mint::mod()-1)%len==0) {
        expanded.resize(len);
        stage.qneg.resize(len);
        atcoder::internal::butterfly<Mint>(expanded);
        atcoder::internal::butterfly<Mint>(stage.qneg);
        for(long long i=0;i<len;++i)expanded[i]*=stage.qneg[i];
        atcoder::internal::butterfly_inv<Mint>(expanded);
        prod=std::move(expanded);
        scale=Mint(len).inv();
      }
    }
    if(prod.empty())prod=expanded*stage.qneg;
    F next(h*w);
    for(long long y=0;y<w;++y)
      for(long long x=0;x<h;++x) {
        const long long at=offset+y*stride+x;
        if(at<static_cast<long long>(prod.size()))next[y*h+x]=prod[at]*scale;
      }
    adj=std::move(next);
  }
  std::reverse(adj.begin(),adj.end());
  return adj;
}

// A conservative bound for the convolution lengths used by the transpose.
// For ACL's default policy, only enter when the corresponding NTT is supported.
template<class Mint,auto Convolution>
inline bool compose_ntt_fits(long long n) {
  if constexpr (compose_acl_ntt<Mint,Convolution>) {
    const long long p=Mint::mod()-1,rank_limit=p&-p;
    long long h=n,w=1;
    while(h>1) {
      const long long stride=2*h-1,nh=(h+1)/2;
      const long long q=w*stride+h;
      const long long e=(2*w-1)*stride+2*(nh-1)+(h-1)%2+1;
      const long long norm=w==1?2*h-1:2*q-1;
      const long long middle=std::max({q,e,q-1+(w-1)*stride+h});
      if(norm>rank_limit || middle>rank_limit)return false;
      h=nh;w*=2;
    }
  }
  return true;
}

} // namespace polynomial_advanced_detail

/**
 * @brief f(g(x)) mod x^n を計算する。
 * @pre g[0]=0（空列も可）、n>=0。
 * 小規模・有効次数が小さい場合は baby-step giant-step、
 * 大規模では二変数 Bostan-Mori による power projection の転置を使う。
 * ### 計算量
 * 高速経路: O(M(n) log(n+2)) 時間、O(n log(n+2)) 空間。
 * BSGS: O(n(K+1)+sqrt(K)*M(n)) 時間、O(n(sqrt(K)+1)) 空間。
 * K=min(f.size(),ceil(n/ord(g)))。既定 ACL では必要な NTT 長が
 * mod-1 を割り切れない場合も BSGS に戻す。
 */
template<class Mint,auto Convolution>
inline FPS<Mint,Convolution> fps_compose(
    const FPS<Mint,Convolution>& f,const FPS<Mint,Convolution>& g,long long n) {
  using F=FPS<Mint,Convolution>;
  assert(n>=0 && (g.empty() || g[0]==Mint(0)));
  if(n==0 || f.empty())return F(n);
  long long lead=1,available=std::min(n,static_cast<long long>(g.size()));
  while(lead<available && g[lead]==Mint(0))++lead;
  if(lead>=available)return F{f[0]}.pre(n);
  const long long k=std::min(static_cast<long long>(f.size()),(n-1)/lead+1);
  if(n>=2048 && k>=1024 &&
     polynomial_advanced_detail::compose_ntt_fits<Mint,Convolution>(n))
    return polynomial_advanced_detail::compose_transposed(f,g,n);
  return polynomial_advanced_detail::compose_bsgs(f,g,n);
}

/**
 * @brief f(g(x))=x mod x^n となる合成逆元 g を求める。
 * @pre f[0]=0, f[1]!=0 (n>=2)、n>=0。
 * ### 計算量
 * 高速経路では O(M(n) log(n+2)) 時間、O(n log(n+2)) 空間。
 * 小規模では合成の BSGS 経路に依存する。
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
    // 低次 k 係数は確定済み。Newton 補正に必要な導関数の
    // 合成・逆元は精度 m-k だけでよい。
    const auto err = fps_compose(f,g,m).shift_right(k);
    const auto d = fps_compose(df,g,m-k);
    const auto correction = err.mul_trunc(d.inv(m-k),m-k);
    g.resize(m);
    for(long long i=k;i<m;++i) g[i]=-correction[i-k];
    k = m;
  }
  return g;
}

namespace polynomial_advanced_detail {

template<class F>
inline long long degree(const F& f) {
  return static_cast<long long>(f.size())-1;
}

// Short quotients are common during Euclid. Avoid reversing, Newton
// inversion and convolution when direct long division is cheaper.
template<class F>
inline std::pair<F,F> euclid_divmod(const F& a,const F& b) {
  using Mint=typename F::value_type;
  assert(!b.empty());
  if(a.size()<b.size())return {F{},a};
  const long long k=degree(a)-degree(b)+1;
  if(std::min(k,static_cast<long long>(b.size()))>24)return a.divmod(b);
  F r=a,q(k);
  const Mint inv=b.back().inv();
  for(long long i=k;i-- > 0;) {
    q[i]=r[i+b.size()-1]*inv;
    for(long long j=0;j<static_cast<long long>(b.size());++j)
      r[i+j]-=q[i]*b[j];
  }
  r.resize(b.size()-1);
  q.trim();r.trim();
  return {std::move(q),std::move(r)};
}

// A sequence of Euclidean steps is a 2x2 polynomial matrix with
// determinant +/-1. The empty polynomial denotes zero.
template<class F>
struct EuclidMatrix {
  using Mint=typename F::value_type;
  F a{Mint(1)},b,c,d{Mint(1)};

  std::pair<F,F> apply(const F& x,const F& y)const {
    F u=a*x+b*y,v=c*x+d*y;
    u.trim();v.trim();
    return {std::move(u),std::move(v)};
  }

  // Left multiply by [[0,1],[1,-q]].
  void step(const F& q) {
    F u=a-q*c,v=b-q*d;
    u.trim();v.trim();
    a=std::move(c);b=std::move(d);
    c=std::move(u);d=std::move(v);
  }

  // Left multiplication: this <- lhs * this.
  void left_multiply(const EuclidMatrix& lhs) {
    F na=lhs.a*a+lhs.b*c,nb=lhs.a*b+lhs.b*d;
    F nc=lhs.c*a+lhs.d*c,nd=lhs.c*b+lhs.d*d;
    na.trim();nb.trim();nc.trim();nd.trim();
    a=std::move(na);b=std::move(nb);c=std::move(nc);d=std::move(nd);
  }
};

// a,b are trimmed, deg(a)>deg(b).
// Return the Euclidean prefix for which deg(second)<ceil(deg(a)/2).
// Its first polynomial still has degree >= the target.
template<class F>
inline EuclidMatrix<F> half_gcd(const F& a,const F& b) {
  const long long n=degree(a),m=(n+1)/2;
  assert(n>degree(b));
  if(degree(b)<m)return {};
  if(n<=64) {
    EuclidMatrix<F> mat;
    F x=a,y=b;
    while(degree(y)>=m) {
      auto [q,r]=euclid_divmod(x,y);
      x=std::move(y);y=std::move(r);
      mat.step(q);
    }
    return mat;
  }
  // The leading halves determine the first sequence of quotients.
  auto mat=half_gcd(a.shift_right(m),b.shift_right(m));
  auto [c,d]=mat.apply(a,b);
  if(degree(d)<m)return mat;
  auto [q,r]=euclid_divmod(c,d);
  mat.step(q);
  if(degree(r)<m)return mat;
  // Choose the shift so the target of the second recursion is m
  // in the original degree coordinates.
  const long long shift=2*m-degree(d);
  assert(shift>=0);
  const auto next=half_gcd(d.shift_right(shift),r.shift_right(shift));
  mat.left_multiply(next);
  return mat;
}

// Need_matrix=false avoids accumulating the global Bezout coefficients.
template<bool Need_matrix,class F>
inline std::pair<F,EuclidMatrix<F>> gcd_impl(F a,F b) {
  a.trim();b.trim();
  EuclidMatrix<F> mat;
  while(!b.empty()) {
    if(degree(a)>1024 && degree(a)>degree(b) && degree(b)>=(degree(a)+1)/2) {
      auto h=half_gcd(a,b);
      auto [c,d]=h.apply(a,b);
      a=std::move(c);b=std::move(d);
      if constexpr (Need_matrix)mat.left_multiply(h);
      if(b.empty())break;
    }
    auto [q,r]=euclid_divmod(a,b);
    a=std::move(b);b=std::move(r);
    if constexpr (Need_matrix)mat.step(q);
  }
  return {std::move(a),std::move(mat)};
}

} // namespace polynomial_advanced_detail

/**
 * @brief モニックな多項式 GCD。gcd(0,0) は空列。
 * ### 計算量
 * O(M(N) log(N+2)) 時間、O(N) 空間。N は最大係数数。
 * 小規模は Euclid 法、大規模は half-GCD。
 */
template<class Mint,auto Convolution>
inline FPS<Mint,Convolution> polynomial_gcd(
    FPS<Mint,Convolution> a,FPS<Mint,Convolution> b) {
  auto [g,mat]=polynomial_advanced_detail::gcd_impl<false>(std::move(a),std::move(b));
  if(!g.empty())g/=g.back();
  return g;
}

/**
 * @brief (g,s,t) を返す。g=s*a+t*b はモニックな GCD。
 * ### 計算量
 * O(M(N) log(N+2)) 時間、O(N) 空間。
 * half-GCD の変換行列を合成して Bezout 係数を求める。
 */
template<class Mint,auto Convolution>
inline std::tuple<FPS<Mint,Convolution>,FPS<Mint,Convolution>,FPS<Mint,Convolution>>
polynomial_extgcd(FPS<Mint,Convolution> a,FPS<Mint,Convolution> b) {
  using F=FPS<Mint,Convolution>;
  auto [g,mat]=polynomial_advanced_detail::gcd_impl<true>(std::move(a),std::move(b));
  if(g.empty())return {F{},F{},F{}};
  const Mint scale=g.back().inv();
  g*=scale;mat.a*=scale;mat.b*=scale;
  return {std::move(g),std::move(mat.a),std::move(mat.b)};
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
