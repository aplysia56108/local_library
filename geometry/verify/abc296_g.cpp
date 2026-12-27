// https://atcoder.jp/contests/abc296/tasks/abc296_g
#include <iostream>
#include <vector>

#include "geometry/convex-polygon.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n;
  std::vector<Point<>> p(n);
  for (auto& a : p) std::cin >> a;
  long long q;
  std::cin >> q;
  while (q--) {
    Point<> a;
    std::cin >> a;
    const auto loc = point_in_convex_polygon(p, a);
    std::cout << (loc == PointLocation::Inside ? "IN" :
                  loc == PointLocation::Boundary ? "ON" : "OUT") << '\n';
  }
}
