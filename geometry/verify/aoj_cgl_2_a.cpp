// https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_A
#include <iostream>

#include "geometry/line.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long q;
  std::cin >> q;
  while (q--) {
    Line<> s, t;
    std::cin >> s >> t;
    std::cout << (is_parallel(s, t) ? 2 : is_orthogonal(s, t) ? 1 : 0) << '\n';
  }
}
