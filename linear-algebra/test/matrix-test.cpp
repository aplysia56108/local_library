#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include <atcoder/modint>

#include "linear-algebra/matrix.hpp"

using ll = long long;
using mint = atcoder::modint998244353;

struct XorAnd {
  using U = unsigned long long;
  static U zero() { return 0; }
  static U one() { return ~U{0}; }
  static U add(U a, U b) { return a ^ b; }
  static U mul(U a, U b) { return a & b; }
};

signed main() {
  const Matrix<ll> fib({{1,1},{1,0}});
  assert(fib.pow(10)[0][1] == 55);
  assert(Matrix<ll>().pow(100).size() == 0);
  assert(Matrix<ll>().apply({}).empty());
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 100; ++t) {
    ll n = 1 + rng() % 8;
    Matrix<mint> a(n), b(n);
    std::vector<mint> v(n);
    for (ll i = 0; i < n; ++i) {
      v[i] = rng() % 100;
      for (ll j = 0; j < n; ++j) {
        a[i][j] = rng() % 100;
        b[i][j] = rng() % 100;
      }
    }
    assert((a*b).apply(v) == a.apply(b.apply(v)));
    auto naive = v;
    for (ll k = 0; k <= 20; ++k) {
      assert(a.pow(k).apply(v) == naive);
      naive = a.apply(naive);
    }
  }
  using U = unsigned long long;
  for (ll t = 0; t < 50; ++t) {
    Matrix<U, XorAnd> m(4);
    std::vector<U> v(4);
    for (ll i = 0; i < 4; ++i) {
      v[i] = rng();
      for (ll j = 0; j < 4; ++j) m[i][j] = rng();
    }
    auto a = v;
    for (ll k = 0; k < 20; ++k) {
      assert(m.pow(k).apply(v) == a);
      std::vector<U> b(4);
      for (ll i = 0; i < 4; ++i)
        for (ll j = 0; j < 4; ++j) b[i] ^= m[i][j] & a[j];
      a.swap(b);
    }
  }
  std::cerr << "Matrix tests all passed!\n";
}
