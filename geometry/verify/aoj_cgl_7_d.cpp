// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_D
#include <algorithm>
#include <iomanip>
#include <iostream>

#include "geometry/circle.hpp"

signed main() {
  Circle<> c;
  std::cin >> c;
  long long q;
  std::cin >> q;
  std::cout << std::fixed << std::setprecision(12);
  while (q--) {
    Line<> l;
    std::cin >> l;
    auto p = intersection_points(c, l);
    std::sort(p.begin(), p.end());
    std::cout << p.front().x << ' ' << p.front().y << ' '
              << p.back().x << ' ' << p.back().y << '\n';
  }
}
