#include <cassert>
#include <iostream>
#include <limits>
#include <vector>

#include "number-theory/arbitrary-mod-binomial.hpp"

void test_small() {
  constexpr long long n_max = 80;
  for (long long m = 1; m <= 200; ++m) {
    ArbitraryModBinomial precomputed(m), direct(m, 0);
    std::vector<long long> row(n_max + 1);
    row[0] = 1 % m;
    for (long long n = 0; n <= n_max; ++n) {
      for (long long k = 0; k <= n; ++k) {
        assert(precomputed.C(n, k) == row[k]);
        assert(direct(n, k) == row[k]);
      }
      for (long long k = n + 1; k >= 1 && k <= n_max; --k)
        row[k] = (row[k] + row[k - 1]) % m;
    }
    assert(precomputed.C(1, 2) == 0 && precomputed.C(1, -1) == 0);
  }
  std::cerr << "arbitrary modulus binomial small tests all passed!\n";
}

void test_large() {
  const long long n = std::numeric_limits<long long>::max();
  for (long long m : {8LL, 9LL, 72LL, 998244353LL, 1000000016000000063LL,
                      std::numeric_limits<long long>::max()}) {
    ArbitraryModBinomial choose(m, 1000);
    assert(choose(n, 0) == 1 && choose(n, n) == 1);
    assert(choose(n, 1) == n % m);
    const auto expected = static_cast<__int128>(n) * (n - 1) / 2 % m;
    assert(choose(n, 2) == expected && choose(n, n - 2) == expected);
    for (long long k = 1; k <= 30; ++k) {
      const auto sum = static_cast<__int128>(choose(n - 1, k)) + choose(n - 1, k - 1);
      assert(choose(n, k) == sum % m);
    }
  }
  std::cerr << "arbitrary modulus binomial large tests all passed!\n";
}

signed main() {
  test_small();
  test_large();
  std::cerr << "arbitrary modulus binomial tests all passed!\n";
}
