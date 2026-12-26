// https://judge.yosupo.jp/problem/furthest_pair
#include <iostream>
#include <vector>

#include "geometry/farthest-pair.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long t;
  std::cin >> t;
  while (t--) {
    long long n;
    std::cin >> n;
    std::vector<Point<>> p(n);
    for (auto& q : p) std::cin >> q;
    const auto [i, j] = farthest_pair(p).value();
    std::cout << i << ' ' << j << '\n';
  }
}
