#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include <atcoder/modint>
#include "polynomial/linear-recurrence.hpp"

using mint = atcoder::modint998244353;
using ll = long long;
using V = std::vector<mint>;

V extend(V a, const V& c, ll n) {
  for (ll t = a.size(); t < n; ++t) {
    mint x{};
    for (ll j = 0; j < static_cast<ll>(c.size()); ++j) x += c[j]*a[t-1-j];
    a.push_back(x);
  }
  return a;
}

signed main() {
  assert(linear_recurrence(V{0,1}, V{1,1}, 20) == mint(6765));
  assert(linear_recurrence(V{3}, V{2}, 9223372036854775807LL) ==
         mint(3)*mint(2).pow(9223372036854775807LL));
  assert(linear_recurrence(V{},V{},100) == mint(0));
  assert(berlekamp_massey(V(10)).empty());
  assert(berlekamp_massey(V{0,1,1,2,3,5,8,13}) == V({1,1}));
  assert(bostan_mori(V{1,2,3},V{2},2) == mint(3)/2);
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 100; ++t) {
    ll d = 1 + rng() % 70;
    V a(d), c(d);
    for (auto& x : a) x = rng() % 100;
    for (auto& x : c) x = rng() % 100;
    const auto naive = extend(a,c,4*d+30);
    for (ll k : {0LL,d-1,d,2*d+3,4*d+29})
      assert(linear_recurrence(a,c,k) == naive[k]);
    V sample(naive.begin(),naive.begin()+2*d);
    const auto found = berlekamp_massey(sample);
    assert(found.size() <= c.size());
    V init(sample.begin(),sample.begin()+found.size());
    assert(extend(init,found,naive.size()) == naive);
  }
  for (ll t = 0; t < 100; ++t) {
    V p(1+rng()%25), q(1+rng()%15), expected(60);
    for (auto& x : p) x = rng()%10;
    for (auto& x : q) x = rng()%10;
    q[0] = 1+rng()%20;
    for (ll i = 0; i < 60; ++i) {
      mint x = i < static_cast<ll>(p.size()) ? p[i] : mint{};
      for (ll j = 1; j <= i && j < static_cast<ll>(q.size()); ++j)
        x -= q[j]*expected[i-j];
      expected[i] = x/q[0];
      assert(bostan_mori(p,q,i) == expected[i]);
    }
  }
  std::cerr << "Bostan-Mori and Berlekamp-Massey tests all passed!\n";
}
