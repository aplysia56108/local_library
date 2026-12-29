// https://onlinejudge.org/external/1/137.pdf
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/convex-cut.hpp"

signed main() {
  std::cout << std::fixed << std::setprecision(2);
  long long n, m;
  while (std::cin >> n && n != 0) {
    std::vector<Point<>> p(n);
    for (auto& v : p) std::cin >> v;
    std::cin >> m;
    std::vector<Point<>> q(m);
    for (auto& v : q) std::cin >> v;
    const auto area = polygon_area(p) + polygon_area(q) -
                      2 * polygon_area(convex_polygon_intersection(p, q));
    std::cout << std::setw(8) << std::max(0.0L, area);
  }
  std::cout << '\n';
}
