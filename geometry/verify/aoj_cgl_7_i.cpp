// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_I
#include <iomanip>
#include <iostream>

#include "geometry/circle-intersection-area.hpp"

signed main() {
  Circle<> a, b;
  std::cin >> a >> b;
  std::cout << std::fixed << std::setprecision(15)
            << intersection_area(a, b) << '\n';
}
