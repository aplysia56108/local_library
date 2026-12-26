// https://judge.yosupo.jp/problem/kth_root_integer
#include <iostream>

#include "number-theory/integer-root.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t;
  std::cin >> t;
  while (t--) {
    unsigned long long a;
    long long k;
    std::cin >> a >> k;
    std::cout << kth_root_integer(a, k) << '\n';
  }
}
