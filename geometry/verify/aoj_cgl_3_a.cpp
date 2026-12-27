// https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_A
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/polygon.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<Point<>> p(n);
  for (auto& a : p) std::cin >> a;
  std::cout << std::fixed << std::setprecision(1) << polygon_area(p) << '\n';
}
