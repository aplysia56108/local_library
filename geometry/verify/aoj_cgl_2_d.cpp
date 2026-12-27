// https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_D
#include <iomanip>
#include <iostream>

#include "geometry/segment.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long q;
  std::cin >> q;
  std::cout << std::fixed << std::setprecision(12);
  while (q--) {
    Segment<> s, t;
    std::cin >> s >> t;
    std::cout << distance(s, t) << '\n';
  }
}
