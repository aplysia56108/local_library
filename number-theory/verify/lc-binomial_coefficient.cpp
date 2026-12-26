// https://judge.yosupo.jp/problem/binomial_coefficient
#include <iostream>

#include "number-theory/arbitrary-mod-binomial.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t, m;
  std::cin >> t >> m;
  const ArbitraryModBinomial choose(m);
  while (t--) {
    long long n, k;
    std::cin >> n >> k;
    std::cout << choose(n, k) << '\n';
  }
}
