// https://judge.yosupo.jp/problem/static_convex_hull
#include <iostream>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t;
  std::cin >> t;
  while (t--) {
    long long n;
    std::cin >> n;
    std::vector<std::pair<long long, long long>> p(n);
    for (auto& [x, y] : p) std::cin >> x >> y;
    auto hull = convex_hull(std::move(p));
    std::cout << hull.size() << '\n';
    for (const auto& [x, y] : hull) std::cout << x << ' ' << y << '\n';
  }
}
