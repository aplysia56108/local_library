// https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_C
#include <iostream>
#include <vector>

#include "geometry/polygon.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<Point<>> p(n);
  for (auto& a : p) std::cin >> a;
  long long q;
  std::cin >> q;
  while (q--) {
    Point<> a;
    std::cin >> a;
    std::cout << static_cast<long long>(point_in_polygon(p, a)) << '\n';
  }
}
