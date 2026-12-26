#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <vector>

#include "number-theory/mod-sqrt.hpp"
#include "number-theory/multiplicative-order.hpp"

void test_order() {
  for (long long m = 1; m <= 64; ++m) {
    for (long long a = -m; a <= m; ++a) {
      long long expected = -1;
      if (std::gcd(a, m) == 1) {
        const long long b = (a % m + m) % m;
        long long v = b, order = 1;
        while (v != 1 % m) {
          v = v * b % m;
          ++order;
        }
        expected = order;
      }
      assert(multiplicative_order(a, m) == expected);
    }
  }
  for (long long p = 2; p <= 300; ++p) {
    if (!MillerRabin::is_prime(p)) continue;
    const auto g = primitive_root(p);
    assert(multiplicative_order(g, p) == p - 1);
    for (long long a = 1; a < g; ++a)
      assert(multiplicative_order(a, p) != p - 1);
  }
  assert(primitive_root(998244353) == 3);
  assert(multiplicative_order(3, 998244353) == 998244352);
  std::cerr << "multiplicative order and primitive root tests all passed!\n";
}

void test_sqrt() {
  for (long long p = 2; p <= 500; ++p) {
    if (!MillerRabin::is_prime(p)) continue;
    std::vector<long long> expected(p, -1);
    for (long long x = 0; x < p; ++x) {
      const long long a = x * x % p;
      if (expected[a] == -1) expected[a] = x;
    }
    for (long long a = 0; a < p; ++a) {
      assert(mod_sqrt(a, p) == expected[a]);
      assert(mod_sqrt(a - p, p) == expected[a]);
    }
  }
  for (long long p : {998244353LL, 2305843009213693951LL, 9223372036854775783LL}) {
    assert(MillerRabin::is_prime(p));
    for (long long x : {1LL, 12345LL, 9982443LL, p / 2, p - 1}) {
      const auto a = static_cast<__int128>(x) * x % p;
      assert(mod_sqrt(a, p) == std::min(x, p - x));
    }
  }
  std::cerr << "mod sqrt tests all passed!\n";
}

signed main() {
  test_order();
  test_sqrt();
  std::cerr << "order and sqrt tests all passed!\n";
}
