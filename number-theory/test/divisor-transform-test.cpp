#include <atcoder/modint>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

#include "number-theory/divisor-transform.hpp"

signed main() {
  std::mt19937_64 gen(20261226);
  for (long long n = 0; n <= 100; ++n) {
    std::vector<long long> a(n + 1), b(n + 1);
    for (auto& x : a) x = static_cast<long long>(gen() % 21) - 10;
    for (auto& x : b) x = static_cast<long long>(gen() % 21) - 10;
    auto d = a, m = a;
    divisor_zeta_transform(d);
    multiple_zeta_transform(m);
    assert(d[0] == a[0] && m[0] == a[0]);
    for (long long i = 1; i <= n; ++i) {
      long long sum_d = 0, sum_m = 0;
      for (long long j = 1; j <= n; ++j) {
        if (i % j == 0) sum_d += a[j];
        if (j % i == 0) sum_m += a[j];
      }
      assert(d[i] == sum_d && m[i] == sum_m);
    }
    divisor_mobius_transform(d);
    multiple_mobius_transform(m);
    assert(d == a && m == a);
    std::vector<long long> g(n + 1), l(n + 1);
    for (long long i = 1; i <= n; ++i)
      for (long long j = 1; j <= n; ++j) {
        g[std::gcd(i, j)] += a[i] * b[j];
        if (std::lcm(i, j) <= n) l[std::lcm(i, j)] += a[i] * b[j];
      }
    assert(gcd_convolution(a, b) == g);
    assert(lcm_convolution(a, b) == l);
  }
  using mint = atcoder::modint998244353;
  const std::vector<mint> a{0, 998244352, 2}, b{0, 3, 4};
  assert(gcd_convolution(a, b) == std::vector<mint>({0, -1, 8}));
  assert(lcm_convolution(a, b) == std::vector<mint>({0, -3, 10}));
  std::cerr << "divisor transforms and convolutions tests all passed!\n";
}
