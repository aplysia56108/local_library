// https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_A
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n;
  std::vector<std::pair<long long, long long>> p(n);
  for (auto& [x, y] : p) std::cin >> x >> y;
  auto hull = convex_hull(std::move(p), true);
  auto it = std::min_element(hull.begin(), hull.end(), [](const auto& a, const auto& b) {
    return std::pair{a.second, a.first} < std::pair{b.second, b.first};
  });
  std::rotate(hull.begin(), it, hull.end());
  std::cout << hull.size() << '\n';
  for (const auto& [x, y] : hull) std::cout << x << ' ' << y << '\n';
}
