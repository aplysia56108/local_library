// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_C
#include <iomanip>
#include <iostream>

#include "geometry/triangle.hpp"

signed main() {
  Point<> a, b, c;
  std::cin >> a >> b >> c;
  const auto circle = circumcircle(a, b, c).value();
  std::cout << std::fixed << std::setprecision(15)
            << circle.center.x << ' ' << circle.center.y << ' ' << circle.r << '\n';
}
