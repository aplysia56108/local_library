// https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_C
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/convex-cut.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<Point<>> p(n);
  for (auto& v : p) std::cin >> v;
  long long q;
  std::cin >> q;
  std::cout << std::fixed << std::setprecision(12);
  while (q--) {
    Line<> l;
    std::cin >> l;
    std::cout << polygon_area(convex_cut(p, l)) << '\n';
  }
}
