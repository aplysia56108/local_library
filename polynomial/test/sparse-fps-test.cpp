#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include <atcoder/modint>

#define int long long
#include "polynomial/sparse-fps.hpp"
#undef int

using ll = long long;
using mint = atcoder::modint998244353;
using V = std::vector<mint>;

V mul(const V& a, const V& b, ll n) {
  V c(n);
  for (ll i = 0; i < static_cast<ll>(a.size()) && i < n; ++i)
    for (ll j = 0; j < static_cast<ll>(b.size()) && i + j < n; ++j)
      c[i+j] += a[i] * b[j];
  return c;
}

V power(V a, ll k, ll n) {
  V g(n);
  if (n) g[0] = 1;
  while (k) {
    if (k & 1) g = mul(g, a, n);
    k >>= 1;
    if (k) a = mul(a, a, n);
  }
  return g;
}

int main() {
  std::mt19937_64 rng(91832);
  for (ll rep = 0; rep < 250; ++rep) {
    const ll n = rng()%65;
    V f(n+5), b(n+3);
    std::vector<SparseFPS<mint>::Term> terms;
    for (ll j = 0; j < 12; ++j) {
      ll d = rng()%f.size();
      mint c = rng()%100;
      f[d] += c;
      terms.emplace_back(d,c);
    }
    for (auto& x : b) x = rng()%100;
    SparseFPS s(terms);
    assert(s.mul_trunc(b,n)==mul(f,b,n));
    ll k = rep%2 ? rng()%12 : rng()>>1;
    assert(s.pow(k,n)==power(f,k,n));
    terms.emplace_back(0, mint(1)-f[0]); f[0]=1;
    SparseFPS<mint> unit(terms);
    V id(n); if (n) id[0]=1;
    assert(mul(unit.inv(n),f,n)==id);
    b.resize(n);
    assert(mul(unit.div(b,n),f,n)==b);
    auto g = unit.log(n);
    // f*(log f)'=f'
    V df(n),dg(n);
    for (ll i=1;i<n;++i) { df[i-1]=f[i]*mint(i); dg[i-1]=g[i]*mint(i); }
    auto lhs=mul(f,dg,n);
    for (ll i=0;i+1<n;++i) assert(lhs[i]==df[i]);
    terms.emplace_back(0,-mint(1)); f[0]=0;
    SparseFPS<mint> zero(terms);
    auto e=zero.exp(n);
    if(n)assert(e[0]==1);
    lhs=mul(e,df,n);
    for(ll i=1;i<n;++i)assert(e[i]*mint(i)==lhs[i-1]);
  }
  for (ll rep=0; rep<250; ++rep) {
    const ll n=rng()%100;
    V f(n);
    // 任意の密な平方根を生成。先頭の零と精度で決まらない項も検証。
    const ll lead=rng()%12;
    for(ll i=lead; i<n; ++i) if(rng()%3==0) f[i]=rng()%mint::mod();
    auto square=mul(f,f,n);
    std::vector<SparseFPS<mint>::Term> terms;
    for(ll i=0;i<n;++i)if(square[i]!=mint(0))terms.emplace_back(i,square[i]);
    const auto r=SparseFPS<mint>(terms).sqrt(n);
    assert(r && mul(*r,*r,n)==square);
    if(!terms.empty()) {
      const auto [d,c]=terms.front();
      assert((*r)[d/2].val()<=mint::mod()-(*r)[d/2].val());
      for(ll i=n-d/2;i<n;++i)assert((*r)[i]==mint(0));
    }
  }
  assert(!SparseFPS<mint>({{1,1}}).sqrt(5));
  assert(!SparseFPS<mint>({{0,3}}).sqrt(5));
  assert((SparseFPS<mint>({{4,4}}).sqrt(7)==V{0,0,2,0,0,0,0}));
  assert(SparseFPS<mint>({{17,3}}).sqrt(15)==V(15));
  using tiny=atcoder::static_modint<7>;
  assert((SparseFPS<tiny>({{0,1}}).sqrt(7)==std::vector<tiny>{1,0,0,0,0,0,0}));
  SparseFPS<mint> empty;
  assert(empty.exp(4)==V({1,0,0,0}));
  assert(empty.pow(0,4)==V({1,0,0,0}));
  assert(empty.pow(8,4)==V(4));
  SparseFPS<mint> huge({{std::numeric_limits<ll>::max(),1}});
  assert(huge.pow(std::numeric_limits<ll>::max(),10)==V(10));
  assert(huge.terms().size()==1);
  assert((SparseFPS<mint>({{4,1},{4,-1},{3,0}}).terms().empty()));
  std::cerr << "Sparse FPS tests all passed!\n";
}
