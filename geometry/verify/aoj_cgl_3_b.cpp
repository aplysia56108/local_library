// https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_B
#include <iostream>
#include <vector>

#include "geometry/polygon.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<Point<>> p(n);
  for (auto& a : p) std::cin >> a;
  std::cout << is_convex_polygon(p) << '\n';
}
