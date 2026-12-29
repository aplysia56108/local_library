// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_F
#include <algorithm>
#include <iomanip>
#include <iostream>

#include "geometry/circle.hpp"

signed main() {
  Point<> p;
  Circle<> c;
  std::cin >> p >> c;
  auto t = tangent_points(c, p);
  std::sort(t.begin(), t.end());
  std::cout << std::fixed << std::setprecision(12);
  for (const auto& q : t) std::cout << q.x << ' ' << q.y << '\n';
}
