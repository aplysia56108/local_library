// https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_B
#include <iostream>

#include "geometry/segment.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long q;
  std::cin >> q;
  while (q--) {
    Segment<> s, t;
    std::cin >> s >> t;
    std::cout << intersects(s, t) << '\n';
  }
}
