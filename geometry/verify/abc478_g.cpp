// https://atcoder.jp/contests/abc478/tasks/abc478_g

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"
#include "geometry/minkowski-sum.hpp"
#include "geometry/polygon.hpp"

using P = Point<>;
using V = std::vector<P>;

// points は元の点の凸包、divisions は (p+q) 倍した内分点の凸包。
struct Hulls {
  V points, divisions;
};

Hulls solve(const V& a, std::size_t l, std::size_t r, long long p, long long q) {
  if (r - l == 1) return {{a[l]}, {}};
  const auto m = l + (r - l) / 2;
  auto left = solve(a, l, m, p, q);
  auto right = solve(a, m, r, p, q);

  V x = left.points, y = right.points;
  for (auto& v : x) v *= q;
  for (auto& v : y) v *= p;
  auto h = minkowski_sum(x, y);
  h.insert(h.end(), left.divisions.begin(), left.divisions.end());
  h.insert(h.end(), right.divisions.begin(), right.divisions.end());

  left.points.insert(left.points.end(), right.points.begin(), right.points.end());
  return {convex_hull(std::move(left.points)), convex_hull(std::move(h))};
}

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, p, q;
  std::cin >> n >> p >> q;
  V a(n);
  for (auto& v : a) std::cin >> v;
  const auto h = solve(a, 0, a.size(), p, q).divisions;
  // 全座標の絶対値が (p+q) * 10^7 以下なので面積の 2 倍は 64 bit に収まる。
  const auto num = static_cast<long long>(polygon_area2(h));
  const auto den = 2 * (p + q) * (p + q);
  const auto g = std::gcd(num, den);
  std::cout << num / g << ' ' << den / g << '\n';
}
