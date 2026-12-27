#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <type_traits>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

#define int long long
#include "polynomial/polynomial-advanced.hpp"
#undef int

using ll=long long;
using mint=atcoder::modint998244353;
using F=FPS<mint>;

template<class P>
P random_poly(ll n,std::mt19937_64& rng) {
  using M=typename P::value_type;
  P f(n);
  for(auto& x:f)x=rng()%M::mod();
  return f;
}

template<class P>
void compose_case(ll n,ll a,ll b,std::mt19937_64& rng) {
  auto f=random_poly<P>(a,rng),g=random_poly<P>(b,rng);
  if(!g.empty())g[0]=0;
  if(n%3==0 && g.size()>1)g[1]=0;
  const auto ref=polynomial_advanced_detail::compose_bsgs(f,g,n);
  assert(polynomial_advanced_detail::compose_transposed(f,g,n)==ref);
  assert(fps_compose(f,g,n)==ref);
}

template<class P>
P gcd_reference(P a,P b) {
  a.trim();b.trim();
  while(!b.empty()) {
    auto r=a%b;
    a=std::move(b);b=std::move(r);
  }
  if(!a.empty())a/=a.back();
  return a;
}

template<class P>
void gcd_case(P a,P b) {
  const auto ref=gcd_reference(a,b);
  auto [g,s,t]=polynomial_extgcd(a,b);
  auto lhs=s*a+t*b;lhs.trim();
  assert(g==ref && polynomial_gcd(a,b)==ref && lhs==g);
  if(!g.empty())assert((a%g).empty() && (b%g).empty());
  b.trim();
  if(!b.empty()) {
    const auto inv=polynomial_inv_mod(a,b);
    assert(inv.has_value()==(g.size()==1));
    if(inv)assert((a*(*inv))%b==P{1}%b);
  }
}

// Directly validate the recursive prefix, not only the complete GCD.
void half_case(F a,F b) {
  a.trim();b.trim();
  if(a.size()<=b.size() || a.empty())return;
  ll m=static_cast<ll>(a.size())/2;
  const auto mat=polynomial_advanced_detail::half_gcd(a,b);
  auto [x,y]=mat.apply(a,b);
  while(static_cast<ll>(b.size())>m) {
    auto r=a%b;a=std::move(b);b=std::move(r);
  }
  assert(x==a && y==b);
}

using dyn=atcoder::dynamic_modint<53>;
inline std::vector<dyn> naive_convolution(std::vector<dyn> a,std::vector<dyn> b) {
  if(a.empty()||b.empty())return {};
  std::vector<dyn> c(a.size()+b.size()-1);
  for(ll i=0;i<static_cast<ll>(a.size());++i)
    for(ll j=0;j<static_cast<ll>(b.size());++j)c[i+j]+=a[i]*b[j];
  return c;
}

signed main() {
  std::mt19937_64 rng(720315);
  for(ll n=0;n<130;++n) {
    compose_case<F>(n,rng()%160,rng()%160,rng);
    compose_case<F>(n,n,n,rng);
  }
  for(ll n:{255LL,256LL,257LL,511LL,513LL,1024LL,2047LL,2048LL,4097LL})
    compose_case<F>(n,n,n,rng);
  for(ll n:{0LL,1LL,128LL,1024LL,2048LL,4097LL}){
    F f=random_poly<F>(std::max(2LL,n),rng);
    f[0]=0;f[1]=1+rng()%(mint::mod()-1);
    const auto g=fps_revert(f,n);
    F x(n);if(n>=2)x[1]=1;
    assert(polynomial_advanced_detail::compose_bsgs(f,g,n)==x);
    assert(fps_compose(g,f,n)==x);
  }
  for(ll i=0;i<120;++i) {
    auto a=random_poly<F>(rng()%300,rng),b=random_poly<F>(rng()%300,rng);
    if(i%3==0) {
      const auto c=random_poly<F>(rng()%50,rng);a*=c;b*=c;
    }
    if(i%5==0){a.resize(a.size()+3);b.resize(b.size()+7);}
    half_case(a,b);gcd_case(a,b);
  }
  for(ll n:{1024LL,1025LL,1026LL,2048LL,3073LL}){
    auto a=random_poly<F>(n,rng),b=random_poly<F>(n-1,rng);
    const auto c=random_poly<F>(n/5,rng);
    half_case(a,b);gcd_case(a,b);
    gcd_case(a*c,b*c);
  }
  // Long Euclidean quotient sequence.
  F a{1},b{1,1};
  for(ll i=0;i<1200;++i) {
    auto c=b*F{mint(i+2),1}+a;c.trim();
    a=std::move(b);b=std::move(c);
  }
  half_case(b,a);gcd_case(b,a);
  gcd_case(F{},F{});gcd_case(F{},b);gcd_case(a,F{});
  dyn::set_mod(1000000007);
  using D=FPS<dyn,naive_convolution>;
  for(ll n:{1LL,17LL,65LL,128LL})compose_case<D>(n,n,n,rng);
  gcd_case(random_poly<D>(300,rng),random_poly<D>(290,rng));
  std::cerr<<"Polynomial fast tests all passed!\n";
}
