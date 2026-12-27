#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"
#include "geometry/convex-polygon.hpp"

using P = Point<>;
using V = std::vector<P>;
using enum PointLocation;

void basic_tests() {
  const V l{{0, 0}, {4, 0}, {4, 2}, {2, 2}, {2, 4}, {0, 4}};
  auto p = l;
  for (long long rev = 0; rev < 2; ++rev) {
    assert(polygon_signed_area2(p) == (rev ? -24 : 24));
    assert(polygon_area2(p) == 24);
    assert(polygon_area(p) == 12);
    assert(polygon_orientation(p) == (rev ? -1 : 1));
    assert(!is_convex_polygon(p));
    assert(point_in_polygon(p, {1, 1}) == Inside);
    assert(point_in_polygon(p, {1, 3}) == Inside);
    assert(point_in_polygon(p, {3, 3}) == Outside);
    assert(point_in_polygon(p, {2, 3}) == Boundary);
    assert(point_in_polygon(p, {3, 2}) == Boundary);
    assert(point_in_polygon(p, {2, 2}) == Boundary);
    assert(point_in_polygon(p, {4, 4}) == Outside);
    assert(point_in_polygon(p, {-1, 2}) == Outside);
    assert(point_in_polygon(p, {0, 0}) == Boundary);
    const auto [i, b] = lattice_point_counts(p);
    assert(i == 5 && b == 16);
    assert(lattice_interior_points(p) == i);
    assert(lattice_boundary_points(p) == b);
    std::reverse(p.begin(), p.end());
  }
  const V collinear{{0, 0}, {1, 0}, {2, 0}, {2, 2}, {0, 2}};
  assert(is_convex_polygon(collinear));
  assert(!is_convex_polygon(collinear, true));
  assert(is_convex_polygon(convex_hull(collinear), true));
  assert(!is_convex_polygon(V{{0, 0}, {1, 0}, {2, 0}}));
  const V tri{{0, 0}, {1, 0}, {0, 1}};
  assert(polygon_area(tri) == 0.5L);
  assert(lattice_interior_points(tri) == 0);
  assert(lattice_boundary_points(tri) == 3);
  std::vector<std::pair<long long, long long>> pairs{{0, 0}, {2, 0}, {2, 2}, {0, 2}};
  assert(polygon_area2(pairs) == 8);
  assert(point_in_polygon(pairs, {1, 1}) == Inside);
  assert(point_in_convex_polygon(pairs, {1, 0}) == Boundary);
  assert(lattice_interior_points(pairs) == 1);
  const std::vector<Point<double>> f{{0.5, 0.5}, {2.5, 0.5}, {0.5, 2.5}};
  assert(polygon_area2(f) == 4);
  assert(point_in_polygon(f, {1, 1}) == Inside);
  assert(point_in_convex_polygon(f, {1.5, 1.5}) == Boundary);
  assert(point_in_convex_polygon(f, {2, 2}) == Outside);
}

void degenerate_tests() {
  for (const V& p : {V{}, V{{2, 3}}, V{{2, 3}, {4, 5}}, V{{2, 3}, {2, 3}}}) {
    assert(polygon_signed_area2(p) == 0);
    assert(polygon_area2(p) == 0);
    assert(polygon_area(p) == 0);
    assert(polygon_orientation(p) == 0);
    assert(!is_convex_polygon(p));
    assert(point_in_polygon(p, {2, 3}) == (p.empty() ? Outside : Boundary));
    for (long long x = 0; x <= 6; ++x)
      for (long long y = 0; y <= 6; ++y)
        assert(point_in_polygon(p, {x, y}) == point_in_convex_polygon(p, {x, y}));
  }
  assert(point_in_polygon(V{{2, 3}, {4, 5}}, {3, 4}) == Boundary);
  assert(point_in_polygon(V{{2, 3}, {4, 5}}, {5, 6}) == Outside);
}

template <class T>
void extreme_tests() {
  using Q = Point<T>;
  using U = unsigned __int128;
  const T low = std::numeric_limits<T>::lowest(), high = std::numeric_limits<T>::max();
  const U width = std::numeric_limits<unsigned long long>::max();
  std::vector<Q> p{{low, low}, {high, low}, {high, high}, {low, high}};
  for (long long rev = 0; rev < 2; ++rev) {
    assert(polygon_orientation(p) == (rev ? -1 : 1));
    const auto [i, b] = lattice_point_counts(p);
    assert(i == (width - 1) * (width - 1));
    assert(b == 4 * width);
    assert(std::abs(polygon_area(p) / static_cast<long double>(width * width) - 1) < 1e-15L);
    assert(point_in_polygon(p, {1, 1}) == Inside);
    assert(point_in_convex_polygon(p, {1, 1}) == Inside);
    assert(point_in_polygon(p, {low, high}) == Boundary);
    assert(point_in_convex_polygon(p, {low, high}) == Boundary);
    std::reverse(p.begin(), p.end());
  }
  // 巨大な積の差と符号反転で、最終結果は 1。
  const T prev = high - 1;
  p = {{high, high}, {prev, high}, {high, prev}};
  assert(polygon_signed_area2(p) == 1);
  assert(polygon_area2(p) == 1);
  std::reverse(p.begin(), p.end());
  assert(polygon_signed_area2(p) == -1);
  assert(lattice_interior_points(p) == 0);
  assert(lattice_boundary_points(p) == 3);
}

void signed_area_limit_test() {
  const long long low = std::numeric_limits<long long>::lowest();
  const V p{{low, low}, {low, 0}, {0, 0}, {0, low}};
  const __int128 min128 = -(__int128(1) << 126) - (__int128(1) << 126);
  assert(polygon_signed_area2(p) == min128);
  assert(polygon_orientation(p) == -1);
}

void random_tests() {
  std::mt19937_64 rng(23456);
  for (long long t = 0; t < 150; ++t) {
    V p;
    const auto n = 1 + rng() % 20;
    for (std::size_t k = 0; k < n; ++k)
      p.push_back({static_cast<long long>(rng() % 21) - 10,
                   static_cast<long long>(rng() % 21) - 10});
    p = convex_hull(p);
    std::rotate(p.begin(), p.begin() + rng() % p.size(), p.end());
    if (t % 2) std::reverse(p.begin(), p.end());
    unsigned __int128 i = 0, b = 0;
    for (long long x = -11; x <= 11; ++x)
      for (long long y = -11; y <= 11; ++y) {
        const auto loc = point_in_polygon(p, {x, y});
        assert(loc == point_in_convex_polygon(p, {x, y}));
        i += loc == Inside;
        b += loc == Boundary;
      }
    if (p.size() >= 3) {
      assert(is_convex_polygon(p, true));
      const auto counts = lattice_point_counts(p);
      assert(counts.interior == i && counts.boundary == b);
    }
  }
}

signed main() {
  basic_tests();
  degenerate_tests();
  extreme_tests<long long>();
  extreme_tests<unsigned long long>();
  signed_area_limit_test();
  random_tests();
  std::cerr << "polygon tests all passed!\n";
}
