#include <bits/stdc++.h>
#include <atcoder/convolution>
#include <atcoder/modint>
#define int long long
#include "polynomial/polynomial-advanced.hpp"
#undef int
using ll=long long;
using mint=atcoder::modint998244353;
using F=FPS<mint>;
F naive(const F& f, const F& g,ll n) {
  F r(n),p{1};
  for(auto c:f) {
    for(ll i=0;i<static_cast<ll>(p.size()) && i<n;++i) r[i]+=p[i]*c;
    p=p.mul_trunc(g,n);
  }
  return r;
}
int main() {
  std::mt19937_64 rng(86712);
  for(ll it=0;it<100;++it) {
    ll n=rng()%75;
    F f(rng()%80),g(rng()%80);
    for(auto& x:f)x=rng()%17;
    for(auto& x:g)x=rng()%17;
    if(!g.empty())g[0]=0;
    if(it%3==0 && g.size()>1)g[1]=0;
    assert(fps_compose(f,g,n)==naive(f,g,n));
    f.resize(2+rng()%40); f[0]=0; f[1]=1+rng()%17;
    auto h=fps_revert(f,n);
    F x(n);if(n>1)x[1]=1;
    assert(naive(f,h,n)==x);
    assert(naive(h,f,n)==x);
    F a(rng()%20),b(rng()%20),d(rng()%10);
    for(auto* p:{&a,&b,&d})for(auto& v:*p)v=rng()%7;
    if(it%2){a*=d;b*=d;}
    auto [r,s,t]=polynomial_extgcd(a,b);
    auto lhs=s*a+t*b;lhs.trim();
    assert(lhs==r);
    assert(polynomial_gcd(a,b)==r);
    if(!r.empty()) {
      assert(r.back()==1 && (a%r).empty() && (b%r).empty());
      auto [aa,bb]=std::pair{a/r,b/r};
      assert(polynomial_gcd(aa,bb)==F{1});
    }
    b.trim();
    if(!b.empty()) {
      auto w=polynomial_inv_mod(a,b);
      assert(w.has_value()==(r.size()==1));
      if(w)assert((a*(*w))%b==F{1}%b);
    }
  }
  std::cerr<<"Polynomial advanced tests all passed!\n";
}
