#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"

using P = std::pair<long long, long long>;
using V = std::vector<P>;

void degenerate_tests() {
  assert(convex_hull(V{}).empty());
  assert(convex_hull(V{}, true).empty());
  assert(convex_hull<long long>({{1, 1}, {0, 0}}) == (V{{0, 0}, {1, 1}}));
  assert(convex_hull(std::vector<Point<>>{}).empty());
  assert(convex_hull(V{{1, 2}, {1, 2}}) == (V{{1, 2}}));
  assert(convex_hull(V{{1, 2}, {1, 2}}, true) == (V{{1, 2}}));
  assert(convex_hull(V{{3, 1}, {1, 4}}) == (V{{1, 4}, {3, 1}}));
  for (V p : {V{{2, 2}, {0, 0}, {1, 1}, {1, 1}},
              V{{0, 2}, {0, 0}, {0, 1}, {0, 1}},
              V{{2, 0}, {0, 2}, {1, 1}, {1, 1}},
              V{{2, 0}, {0, 0}, {1, 0}, {1, 0}}}) {
    std::sort(p.begin(), p.end());
    p.erase(std::unique(p.begin(), p.end()), p.end());
    assert(convex_hull(p) == (V{p.front(), p.back()}));
    assert(convex_hull(p, true) == p);
  }
  std::cerr << "degenerate tests all passed!\n";
}

void boundary_tests() {
  V p{{2, 1}, {1, 1}, {0, 0}, {2, 2}, {0, 1}, {1, 0},
      {0, 2}, {1, 2}, {2, 0}, {0, 0}, {2, 1}};
  const auto original = p;
  assert(convex_hull(p) == (V{{0, 0}, {2, 0}, {2, 2}, {0, 2}}));
  assert(convex_hull(p, true) ==
         (V{{0, 0}, {1, 0}, {2, 0}, {2, 1}, {2, 2}, {1, 2}, {0, 2}, {0, 1}}));
  assert(p == original);
  using F = std::vector<std::pair<double, double>>;
  assert(convex_hull(F{{0.5, 0.5}, {0, 0}, {1, 0}, {1, 1}, {0, 1}}) ==
         (F{{0, 0}, {1, 0}, {1, 1}, {0, 1}}));
  using PF = std::vector<Point<double>>;
  assert(convex_hull(PF{{0.5, 0.5}, {0, 0}, {1, 0}, {1, 1}, {0, 1}}) ==
         (PF{{0, 0}, {1, 0}, {1, 1}, {0, 1}}));
  std::cerr << "boundary tests all passed!\n";
}

void extreme_tests() {
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  assert(convex_hull(V{{hi, hi}, {lo, hi}, {0, 0}, {hi, lo}, {lo, lo}}) ==
         (V{{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}}));
  // ほぼ等しい巨大な積の差が 1 になる三角形。
  assert(convex_hull(V{{lo, lo}, {hi, hi - 1}, {hi - 1, hi - 2}}) ==
         (V{{lo, lo}, {hi - 1, hi - 2}, {hi, hi - 1}}));
  using U = unsigned long long;
  using UV = std::vector<std::pair<U, U>>;
  constexpr auto max = std::numeric_limits<U>::max();
  assert(convex_hull(UV{{max, max}, {0, max}, {max, 0}, {0, 0}, {1, 1}}) ==
         (UV{{0, 0}, {max, 0}, {max, max}, {0, max}}));
  std::vector<Point<>> points{{lo, lo}, {hi, hi - 1}, {hi - 1, hi - 2}};
  assert(convex_hull(std::move(points)) ==
         (std::vector<Point<>>{{lo, lo}, {hi - 1, hi - 2}, {hi, hi - 1}}));
  std::cerr << "extreme tests all passed!\n";
}

// 小さい座標でのみ使う独立した Jarvis march による参照実装。
long long cross(P a, P b, P c) {
  return (b.first - a.first) * (c.second - a.second) -
         (b.second - a.second) * (c.first - a.first);
}
long long dist2(P a, P b) {
  const auto dx = a.first - b.first, dy = a.second - b.second;
  return dx * dx + dy * dy;
}
V reference(V p, bool include_collinear) {
  std::sort(p.begin(), p.end());
  p.erase(std::unique(p.begin(), p.end()), p.end());
  if (p.size() <= 1) return p;
  V corners;
  P a = p.front();
  do {
    corners.push_back(a);
    P b = a;
    for (auto c : p) {
      if (cross(a, b, c) < 0 ||
          (cross(a, b, c) == 0 && dist2(a, b) < dist2(a, c))) b = c;
    }
    a = b;
  } while (a != p.front());

  if (!include_collinear) return corners;
  if (corners.size() == 2) return p;

  V boundary;
  for (std::size_t i = 0; i < corners.size(); ++i) {
    a = corners[i];
    const auto b = corners[(i + 1) % corners.size()];
    V edge;
    for (auto c : p) {
      if (cross(a, b, c) == 0 && c != b &&
          dist2(a, c) <= dist2(a, b) && dist2(b, c) <= dist2(a, b)) {
        edge.push_back(c);
      }
    }
    std::sort(edge.begin(), edge.end(), [&](P x, P y) {
      return dist2(a, x) < dist2(a, y);
    });
    boundary.insert(boundary.end(), edge.begin(), edge.end());
  }
  return boundary;
}

void randomized_tests() {
  std::mt19937_64 rng(123456);
  for (long long t = 0; t < 300; ++t) {
    V p;
    const auto n = rng() % 35;
    for (std::size_t i = 0; i < n; ++i) {
      p.emplace_back(static_cast<long long>(rng() % 11) - 5,
                     static_cast<long long>(rng() % 11) - 5);
    }
    for (bool include : {false, true}) {
      const auto expected = reference(p, include);
      assert(convex_hull(p, include) == expected);
      std::vector<Point<>> points;
      for (const auto& [x, y] : p) points.push_back({x, y});
      const auto hull = convex_hull(std::move(points), include);
      V actual;
      for (const auto& q : hull) actual.push_back(q.val());
      assert(actual == expected);
    }
  }
  std::cerr << "randomized tests all passed!\n";
}

signed main() {
  degenerate_tests();
  boundary_tests();
  extreme_tests();
  randomized_tests();
  std::cerr << "convex hull tests all passed!\n";
}
