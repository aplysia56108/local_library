// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_H
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/circle-intersection-area.hpp"

signed main() {
  long long n, r;
  std::cin >> n >> r;
  std::vector<Point<>> p(n);
  for (auto& v : p) std::cin >> v;
  std::cout << std::fixed << std::setprecision(15)
            << intersection_area(Circle<>{{0, 0}, r}, p) << '\n';
}
