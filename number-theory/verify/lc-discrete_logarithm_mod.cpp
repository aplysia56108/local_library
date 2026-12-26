// https://judge.yosupo.jp/problem/discrete_logarithm_mod
#include <iostream>

#include "number-theory/discrete-logarithm.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t;
  std::cin >> t;
  while (t--) {
    long long a, b, m;
    std::cin >> a >> b >> m;
    std::cout << discrete_logarithm(a, b, m) << '\n';
  }
}
