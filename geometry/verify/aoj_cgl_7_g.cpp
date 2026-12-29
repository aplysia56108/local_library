// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_G
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/circle.hpp"

signed main() {
  Circle<> a, b;
  std::cin >> a >> b;
  std::vector<Point<long double>> p;
  for (const auto& t : common_tangents(a, b)) p.push_back(t.a);
  std::sort(p.begin(), p.end());
  std::cout << std::fixed << std::setprecision(12);
  for (const auto& q : p) std::cout << q.x << ' ' << q.y << '\n';
}
