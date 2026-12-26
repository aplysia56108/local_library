// verification-helper: PROBLEM https://judge.yosupo.jp/problem/line_add_get_min

#include <iostream>

#include "data-structure/cht/dynamic-li-chao-tree.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  long long n, q;
  std::cin >> n >> q;
  DynamicLiChaoTree<> cht(-1000000000LL, 1000000001LL);
  cht.reserve(n + q);
  for (long long i = 0; i < n; ++i) {
    long long a, b;
    std::cin >> a >> b;
    cht.add_line(a, b);
  }
  while (q--) {
    long long t;
    std::cin >> t;
    if (t == 0) {
      long long a, b;
      std::cin >> a >> b;
      cht.add_line(a, b);
    } else {
      long long x;
      std::cin >> x;
      std::cout << *cht.query(x) << '\n';
    }
  }
}
