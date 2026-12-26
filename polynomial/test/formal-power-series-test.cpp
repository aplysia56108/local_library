#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

#define int long long
#include "polynomial/formal-power-series.hpp"
#undef int

using ll = long long;
using mint = atcoder::modint998244353;
using F = FPS<mint>;

F mul(const F& a, const F& b, ll n) {
  F c(n);
  for (ll i = 0; i < static_cast<ll>(a.size()); ++i)
    for (ll j = 0; j < static_cast<ll>(b.size()) && i+j < n; ++j)
      c[i+j] += a[i]*b[j];
  return c;
}

F exp_naive(const F& f, ll n) {
  F g(n);
  if (n) g[0] = 1;
  for (ll i = 1; i < n; ++i) {
    for (ll j = 1; j <= i && j < static_cast<ll>(f.size()); ++j)
      g[i] += mint(j)*f[j]*g[i-j];
    g[i] /= mint(i);
  }
  return g;
}

signed main() {
  assert(F().pre(3) == F(3));
  assert(F().pow(0,3) == F({1,0,0}));
  assert(F().exp(3) == F({1,0,0}));
  assert(F().inv(0).empty() && F().sqrt(0)->empty());
  assert(F().sqrt(5) == F(5));
  assert(!F({0,1}).sqrt(2));
  assert(!F({3}).sqrt(1)); // 3 is a quadratic nonresidue modulo 998244353
  F f{1,2,3}, g{3,4};
  assert(f*g == F({3,10,17,12}));
  assert(f.diff() == F({2,6}));
  assert(f.diff().integral() == F({0,2,3}));
  assert((f + mint(5)) == F({6,2,3}));
  assert((mint(5) - f) == F({4,-2,-3}));
  assert(f.shift_left(2).shift_right(2) == f);
  assert(f.eval(2) == mint(17));
  std::mt19937_64 rng(1234);
  auto make = [&](ll n) {
    F a(n);
    for (auto& x : a) x = rng() % mint::mod();
    return a;
  };
  for (ll n : {1LL,2LL,3LL,5LL,17LL,61LL,127LL,129LL,257LL,511LL}) {
    for (ll t = 0; t < 5; ++t) {
      auto a = make(n), b = make(n);
      assert(a.mul_trunc(b,n) == mul(a,b,n));
      a[0] = 1;
      assert(mul(a,a.inv(n),n) == F({1}).pre(n));
      assert(a.log(n).exp(n) == a);
      b[0] = 0;
      assert(b.exp(n) == exp_naive(b,n));
      assert(b.exp(n).log(n) == b);

      ll k = rng() % 7;
      auto p = F({1}).pre(n);
      if (t % 2 == 0) a[0] = 0;
      for (ll i = 0; i < k; ++i) p = mul(p,a,n);
      assert(a.pow(k,n) == p);
      auto sq = mul(a,a,n);
      auto root = sq.sqrt(n);
      assert(root && mul(*root,*root,n) == sq);

      auto divisor = make(std::max(1LL, n/3));
      divisor.back() = 1;
      auto [q,r] = b.divmod(divisor);
      assert((q*divisor+r).trim() == F(b).trim());
      assert(r.size() < divisor.size());
      assert(b/divisor == q && b%divisor == r);
    }
  }
  assert(F({0,1}).pow(9223372036854775807LL,5) == F(5));
  const F shifted{0,0,4,4,1};
  assert(shifted.sqrt(7) && shifted.sqrt(7)->mul_trunc(*shifted.sqrt(7),7) == shifted.pre(7));
  const F short_f{2,1};
  assert(short_f.mul_trunc(short_f.inv(101),101) == F({1}).pre(101));
  std::cerr << "Formal power series tests all passed!\n";
}
