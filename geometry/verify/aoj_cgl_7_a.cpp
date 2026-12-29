// https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_A
#include <iostream>

#include "geometry/circle.hpp"

signed main() {
  Circle<> a, b;
  std::cin >> a >> b;
  std::cout << static_cast<long long>(circle_relation(a, b)) << '\n';
}
