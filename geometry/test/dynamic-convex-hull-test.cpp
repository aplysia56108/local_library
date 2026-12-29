#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"
#include "geometry/dynamic-convex-hull.hpp"

using P = Point<>;
using V = std::vector<P>;
using enum PointLocation;

void basic_tests() {
  DynamicConvexHull<> h;
  assert(h.empty() && h.size() == 0 && h.hull().empty());
  assert(h.area2() == 0 && h.area() == 0);
  assert(h.point_location({0, 0}) == Outside);
  assert(!h.is_vertex({0, 0}));
  assert(h.insert({0, 0}));
  assert(!h.insert({0, 0}));
  assert(h.size() == 1 && h.contains({0, 0}) && h.is_vertex({0, 0}));
  assert(h.point_location({0, 1}) == Outside);
  assert(h.point_location({0, 0}) == Boundary);
  assert(h.insert({0, 2}));
  assert(!h.insert({0, 1}));
  assert(h.hull() == (V{{0, 0}, {0, 2}}));
  assert(h.point_location({0, 1}) == Boundary && !h.is_vertex({0, 1}));
  assert(h.point_location({0, -1}) == Outside);
  assert(h.point_location({1, 1}) == Outside);

  assert(h.insert({2, 2}));
  assert(h.area2() == 4 && h.size() == 3);
  assert(h.point_location({1, 1}) == Boundary);
  assert(h.insert({2, 0}));
  assert(h.hull() == (V{{0, 0}, {2, 0}, {2, 2}, {0, 2}}));
  assert(h.area2() == 8 && h.area() == 4);
  assert(!h.insert({1, 1}));
  assert(!h.insert({2, 1}));
  assert(h.point_location({1, 1}) == Inside);
  assert(h.point_location({2, 1}) == Boundary);
  assert(h.point_location({3, 1}) == Outside);
  assert(h.lower_hull().size() == 3 && h.upper_hull().size() == 3);

  // 両端点の更新、複数の頂点の除去。
  assert(h.insert({0, -2}));
  assert(!h.is_vertex({0, 0}));
  assert(h.insert({0, 4}));
  assert(!h.is_vertex({0, 2}));
  assert(h.hull() == (V{{0, -2}, {2, 0}, {2, 2}, {0, 4}}));
  assert(h.area2() == 16);

  const std::pair<long long, long long> query{1, 1};
  assert(h.contains(query) && h.point_location(query) == Inside && !h.is_vertex(query));
  assert(!h.insert(query));
  auto copy = h;
  const auto expected = h.hull();
  auto moved = std::move(h);
  assert(h.empty() && h.area2() == 0);
  assert(moved.hull() == expected && moved.area2() == 16);
  assert(h.insert({1, 1}));
  h = std::move(moved);
  assert(moved.empty() && moved.area2() == 0);
  assert(h.hull() == expected && copy.hull() == expected);
  h.clear();
  assert(h.empty() && h.area2() == 0 && h.hull().empty());
  assert(h.insert({3, 4}) && h.size() == 1 && h.area2() == 0);

  const std::vector<std::pair<long long, long long>> v{{1, 1}, {0, 0}, {2, 2}, {3, 3}};
  DynamicConvexHull p(v);
  assert(p.hull() == (V{{0, 0}, {3, 3}}));
  assert(p.area2() == 0 && p.point_location({1, 1}) == Boundary);
  DynamicConvexHull q(expected);
  assert(q.hull() == expected && q.area2() == 16);
}

template <geometry_impl::Coordinate T>
void compare(const DynamicConvexHull<T>& h, const std::vector<Point<T>>& points) {
  const auto expected = convex_hull(points);
  assert(h.hull() == expected);
  assert(h.size() == static_cast<long long>(expected.size()));
  assert(h.area() == polygon_area(expected));
  for (const auto& p : points) {
    assert(h.contains(p));
    assert(h.is_vertex(p) == (std::find(expected.begin(), expected.end(), p) != expected.end()));
  }
}

void extreme_tests() {
  const auto lo = std::numeric_limits<long long>::min();
  const auto hi = std::numeric_limits<long long>::max();
  const V huge{{lo, lo}, {hi, hi}, {lo, hi}, {hi, lo}, {0, 0}};
  DynamicConvexHull<> h;
  V seen;
  for (const auto& p : huge) {
    h.insert(p);
    seen.push_back(p);
    compare(h, seen);
  }
  assert(h.point_location({0, 0}) == Inside);
  assert(h.point_location({hi, 0}) == Boundary);

  // 極端に大きな平行移動を行っても小面積は厳密。
  DynamicConvexHull<> small(V{{hi - 1, hi - 1}, {hi, hi - 1}, {hi, hi}, {hi - 1, hi}});
  assert(small.area2() == 2);
  DynamicConvexHull<> thin(V{{0, 0}, {hi, hi - 1}, {hi - 1, hi - 2}});
  assert(thin.area2() == 1);

  using U = unsigned long long;
  const auto mx = std::numeric_limits<U>::max();
  using PU = Point<U>;
  const std::vector<PU> big{{mx, mx}, {0, 0}, {mx, 0}, {0, mx}, {1, 1}};
  const DynamicConvexHull<U> u(big);
  compare(u, big);
  assert(u.point_location({1, 1}) == Inside);
  const DynamicConvexHull<U> us(std::vector<PU>{{mx - 1, mx - 1}, {mx, mx},
                                               {mx, mx - 1}, {mx - 1, mx}});
  assert(us.area2() == 2);

  using F = Point<long double>;
  constexpr long double d = 1e16L;
  const std::vector<F> f{{d, d}, {d + 2, d + 2}, {d, d + 2}, {d + 2, d}, {d + 1, d}};
  DynamicConvexHull<long double> real(f);
  assert(real.area2() == 8 && real.area() == 4);
  assert(real.point_location({d + 1, d + 1}) == Inside);
  assert(real.point_location({d + 1, d}) == Boundary);
  assert(real.point_location({d + 3, d}) == Outside);
}

void random_tests() {
  std::mt19937_64 rng(69420);
  const auto point = [&] {
    return P{static_cast<long long>(rng() % 23) - 11,
             static_cast<long long>(rng() % 23) - 11};
  };
  for (long long t = 0; t < 100; ++t) {
    DynamicConvexHull<> h;
    V seen, expected;
    for (long long i = 0; i < 70; ++i) {
      auto p = point();
      if (t % 4 == 0) p.x = 0;
      if (t % 4 == 1) p.y = 2 * p.x + 1;
      seen.push_back(p);
      const auto next = convex_hull(seen);
      assert(h.insert(p) == (next != expected));
      expected = next;
      assert(h.hull() == expected);
      assert(h.size() == static_cast<long long>(expected.size()));
      assert(h.area2() == polygon_area2(expected));
      assert(h.area() == polygon_area(expected));
      for (long long j = 0; j < 8; ++j) {
        P q = point();
        if (j == 0) q = p;
        if (j == 1) q = seen[rng() % seen.size()];
        assert(h.point_location(q) == point_in_polygon(expected, q));
        assert(h.contains(q) == (point_in_polygon(expected, q) != Outside));
        assert(h.is_vertex(q) ==
               (std::find(expected.begin(), expected.end(), q) != expected.end()));
      }
    }
  }
}

signed main() {
  basic_tests();
  extreme_tests();
  random_tests();
  std::cerr << "dynamic convex hull tests all passed!\n";
}
