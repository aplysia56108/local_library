// https://judge.yosupo.jp/problem/sort_points_by_argument
#include <iostream>
#include <vector>

#include "geometry/polar-sort.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n;
  std::vector<Point<>> points(n);
  for (auto& p : points) std::cin >> p;
  polar_sort(points);
  for (const auto& p : points) std::cout << p.x << ' ' << p.y << '\n';
}
