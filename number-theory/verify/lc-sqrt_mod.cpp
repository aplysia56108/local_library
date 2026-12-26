// https://judge.yosupo.jp/problem/sqrt_mod
#include <iostream>

#include "number-theory/mod-sqrt.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t;
  std::cin >> t;
  while (t--) {
    long long a, p;
    std::cin >> a >> p;
    std::cout << mod_sqrt(a, p) << '\n';
  }
}
