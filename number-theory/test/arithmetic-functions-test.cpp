#include <cassert>
#include <iostream>
#include <numeric>
#include <vector>

#include "number-theory/arithmetic-functions.hpp"

signed main() {
  const long long n = 500;
  const auto phi = euler_phi_table(n), mu = mobius_table(n);
  assert(euler_phi_table(0) == std::vector<long long>{0});
  assert(mobius_table(0) == std::vector<long long>{0});
  for (long long i = 1; i <= n; ++i) {
    long long count = 0, sum_mu = 0, sum_phi = 0;
    for (long long j = 1; j <= i; ++j) {
      count += std::gcd(i, j) == 1;
      if (i % j == 0) {
        sum_mu += mu[j];
        sum_phi += phi[j];
      }
    }
    assert(phi[i] == count && euler_phi(i) == phi[i]);
    assert(mobius(i) == mu[i]);
    assert(sum_mu == (i == 1));
    assert(sum_phi == i);
  }
  constexpr long long p = 1000000007, q = 1000000009;
  assert(euler_phi(p * q) == (p - 1) * (q - 1));
  assert(mobius(p * q) == 1 && mobius(p * p) == 0);
  std::cerr << "arithmetic functions tests all passed!\n";
}
