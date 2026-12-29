// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_E
#include <algorithm>
#include <iomanip>
#include <iostream>

#include "geometry/circle.hpp"

signed main() {
  Circle<> a, b;
  std::cin >> a >> b;
  auto p = intersection_points(a, b);
  std::sort(p.begin(), p.end());
  std::cout << std::fixed << std::setprecision(12)
            << p.front().x << ' ' << p.front().y << ' '
            << p.back().x << ' ' << p.back().y << '\n';
}
