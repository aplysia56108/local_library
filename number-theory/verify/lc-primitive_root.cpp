// https://judge.yosupo.jp/problem/primitive_root
#include <iostream>

#include "number-theory/multiplicative-order.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t;
  std::cin >> t;
  while (t--) {
    long long p;
    std::cin >> p;
    std::cout << primitive_root(p) << '\n';
  }
}
