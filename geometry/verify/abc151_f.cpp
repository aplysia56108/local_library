// https://atcoder.jp/contests/abc151/tasks/abc151_f
#include <iomanip>
#include <iostream>
#include <vector>

#include "geometry/minimum-enclosing-circle.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<Point<>> p(n);
  for (auto& q : p) std::cin >> q;
  std::cout << std::fixed << std::setprecision(12)
            << minimum_enclosing_circle(p)->r << '\n';
}
