// https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_C
#include <iomanip>
#include <iostream>

#include "geometry/segment.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long q;
  std::cin >> q;
  std::cout << std::fixed << std::setprecision(12);
  while (q--) {
    Segment<> s, t;
    std::cin >> s >> t;
    const auto p = intersection_point(s, t).value();
    std::cout << p.x << ' ' << p.y << '\n';
  }
}
