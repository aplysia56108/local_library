// verification-helper: PROBLEM https://judge.yosupo.jp/problem/segment_add_get_min

#include <iostream>

#include "data-structure/cht/dynamic-li-chao-tree.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  long long n, q;
  std::cin >> n >> q;
  DynamicLiChaoTree<> cht(-1000000000LL, 1000000001LL);
  for (long long i = 0; i < n; ++i) {
    long long l, r, a, b;
    std::cin >> l >> r >> a >> b;
    cht.add_segment(l, r, a, b);
  }
  while (q--) {
    long long t;
    std::cin >> t;
    if (t == 0) {
      long long l, r, a, b;
      std::cin >> l >> r >> a >> b;
      cht.add_segment(l, r, a, b);
    } else {
      long long x;
      std::cin >> x;
      const auto y = cht.query(x);
      if (y) std::cout << *y << '\n';
      else std::cout << "INFINITY\n";
    }
  }
}
