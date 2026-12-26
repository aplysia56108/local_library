#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include <atcoder/modint>
#include "algorithm/subset.hpp"

using ll = long long;
using U = unsigned long long;
using mint = atcoder::modint998244353;

signed main() {
  for (U mask = 0; mask < 256; ++mask) {
    std::vector<U> got, exp, nonempty;
    for_each_submask(mask, [&](U x) { got.push_back(x); });
    for (U x = mask;; --x) {
      if ((x & mask) == x) exp.push_back(x);
      if (x == 0) break;
    }
    assert(got == exp);
    for_each_submask(mask, [&](U x) { nonempty.push_back(x); }, false);
    exp.pop_back();
    assert(nonempty == exp);
  }
  const U high = (1ULL << 63) | 1;
  std::vector<U> got;
  for_each_submask(high, [&](U x) { got.push_back(x); });
  assert((got == std::vector<U>{high, 1ULL << 63, 1, 0}));

  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 120; ++t) {
    ll n = 1LL << (rng() % 8);
    std::vector<mint> a(n), b(n), sub(n), sup(n), o(n), d(n);
    for (ll i = 0; i < n; ++i) {
      a[i] = static_cast<ll>(rng() % 100) - 50;
      b[i] = static_cast<ll>(rng() % 100) - 50;
    }
    for (ll i = 0; i < n; ++i)
      for (ll j = 0; j < n; ++j) {
        if ((i & j) == j) sub[i] += a[j];
        if ((i & j) == i) sup[i] += a[j];
        o[i | j] += a[i] * b[j];
        d[i & j] += a[i] * b[j];
      }
    auto x = a, y = a;
    subset_zeta(x); superset_zeta(y);
    assert(x == sub && y == sup);
    subset_mobius(x); superset_mobius(y);
    assert(x == a && y == a);
    assert(or_convolution(a, b) == o && and_convolution(a, b) == d);
  }
  std::cerr << "Subset enumeration and transforms tests all passed!\n";
}
