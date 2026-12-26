// https://onlinejudge.u-aizu.ac.jp/problems/CGL_1_B
#include <iomanip>
#include <iostream>

#include "geometry/line.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  Line<> l;
  long long q;
  std::cin >> l >> q;
  std::cout << std::fixed << std::setprecision(12);
  while (q--) {
    Point<> p;
    std::cin >> p;
    const auto r = reflection(l, p);
    std::cout << r.x << ' ' << r.y << '\n';
  }
}
