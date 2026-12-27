#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "geometry/minimum-enclosing-circle.hpp"

using P = Point<>;
using RP = Point<long double>;
using C = Circle<>;

inline bool near(long double a, long double b) {
  return std::abs(a - b) <= 1e-12L * std::max({1.0L, std::abs(a), std::abs(b)});
}

inline void verify_on(const C& c, const RP& p) {
  assert(near(distance(p, c.center.cast<long double>()), c.r));
}

void circle_tests() {
  using enum CircleRelation;
  const C a{{0, 0}, 5};
  assert(contains(a, {0, 0}));
  assert(contains(a, {3, 4}));
  assert(!contains(a, {5, 1}));
  assert(circle_point_relation(a, {3, 4}) == CirclePointRelation::On);
  assert(near(circle_area(a), 25 * std::acos(-1.0L)));
  assert(near(circumference(a), 10 * std::acos(-1.0L)));

  for (const C& b : {C{{10, 0}, 3}, C{{8, 0}, 3}, C{{6, 0}, 3},
                      C{{2, 0}, 3}, C{{1, 0}, 3}, a, C{{0, 0}, 3}}) {
    const auto rel = circle_relation(a, b);
    const auto pts = intersection_points(a, b);
    const auto tangents = common_tangents(a, b);
    assert(circle_relation(b, a) == rel);
    assert(intersects(a, b) == (rel != Separate && rel != Contained));
    assert(pts.size() == (rel == Intersecting ? 2U :
                          rel == InternallyTangent || rel == ExternallyTangent ? 1U : 0U));
    assert(tangents.size() == (rel == Coincident ? 0U : static_cast<std::size_t>(rel)));
    for (const auto& p : pts) {
      verify_on(a, p);
      verify_on(b, p);
    }
    for (const auto& t : tangents) {
      verify_on(a, t.a);
      verify_on(b, t.b);
      assert(near(norm(t.normal), 1));
      assert(near(dot(t.normal, t.a - t.b), 0));
      assert(near(dot(t.normal, t.a - a.center.cast<long double>()), a.r));
      assert(near(dot(t.normal, t.b - b.center.cast<long double>()),
                  t.inner ? -b.r : b.r));
    }
  }
  assert(circle_relation(a, C{{10, 0}, 3}) == Separate);
  assert(circle_relation(a, C{{8, 0}, 3}) == ExternallyTangent);
  assert(circle_relation(a, C{{6, 0}, 3}) == Intersecting);
  assert(circle_relation(a, C{{2, 0}, 3}) == InternallyTangent);
  assert(circle_relation(a, C{{1, 0}, 3}) == Contained);
  assert(circle_relation(a, a) == Coincident);
  assert(intersection_points(a, C{{5, 0}, 0}).size() == 1);
  assert(intersection_points(C{{3, 2}, 0}, C{{3, 2}, 0}).size() == 1);
  assert(intersection_points(a, C{{0, 0}, 0}).empty());
  assert(tangent_points(a, {0, 0}).empty());
  assert(tangent_points(a, {5, 0}).size() == 1);
  for (const auto p : tangent_points(a, {9, 3})) {
    verify_on(a, p);
    assert(near(dot(p, RP{9, 3} - p), 0));
  }

  for (long long y = -6; y <= 6; ++y) {
    const Line<> l{{-10, y}, {10, y}};
    const auto pts = intersection_points(a, l);
    assert(circle_line_intersection_count(a, l) ==
           (std::abs(y) > 5 ? 0 : std::abs(y) == 5 ? 1 : 2));
    assert(intersects(a, l) == !pts.empty());
    assert(intersects(l, a) == !pts.empty());
    assert(pts.size() == static_cast<std::size_t>(circle_line_intersection_count(a, l)));
    for (const auto p : pts) {
      verify_on(a, p);
      assert(near(p.y, y));
    }
  }
  assert(intersection_points(C{{3, 2}, 0}, Line<>{{0, 2}, {5, 2}}).size() == 1);
  assert(intersection_points(C{{3, 2}, 0}, Line<>{{0, 1}, {5, 1}}).empty());
  const Circle<long double> f{{0.5L, 0.5L}, 1.5L};
  const Circle<long double> g{{3.5L, 0.5L}, 1.5L};
  assert(circle_relation(f, g) == ExternallyTangent);
  assert(intersection_points(f, g).size() == 1);
  assert(common_tangents(f, g).size() == 3);
  assert(tangent_points(f, {3.5L, 0.5L}).size() == 2);
  assert(circle_line_intersection_count(f, Line<long double>{{0, 2}, {1, 2}}) == 1);
}

void extreme_tests() {
  using U = unsigned long long;
  const U hi = std::numeric_limits<U>::max();
  using UC = Circle<U>;
  const UC a{{0, 0}, hi};
  assert(circle_point_relation(a, {hi, 0}) == CirclePointRelation::On);
  assert(circle_point_relation(a, {hi, 1}) == CirclePointRelation::Outside);
  assert(circle_relation(a, UC{{hi, hi}, hi}) == CircleRelation::Intersecting);
  assert(circle_relation(a, UC{{hi, 0}, hi}) == CircleRelation::Intersecting);
  assert(common_tangents(a, UC{{hi, hi}, hi}).size() == 2);
  const Line<U> tangent{{0, hi}, {hi, hi}};
  const Line<U> diagonal{{0, hi}, {hi, 0}};
  assert(circle_line_intersection_count(a, tangent) == 1);
  assert(circle_line_intersection_count(a, diagonal) == 2);
  assert(intersection_points(a, tangent).size() == 1);
  assert(intersection_points(a, diagonal).size() == 2);
  const UC small{{0, 0}, hi - 1};
  assert(circle_line_intersection_count(small, tangent) == 0);
  const UC corner{{hi, hi}, 1};
  assert(circle_line_intersection_count(corner, diagonal) == 0);
  assert(tangent_points(a, {hi, 1}).size() == 2);
  const auto lo = std::numeric_limits<long long>::min();
  const auto mx = std::numeric_limits<long long>::max();
  const C c{{lo, lo}, mx};
  assert(circle_point_relation(c, {-1, lo}) == CirclePointRelation::On);
  assert(circle_point_relation(c, {mx, mx}) == CirclePointRelation::Outside);
  assert(circle_line_intersection_count(c, Line<>{{lo, mx}, {mx, lo}}) == 0);
  assert(circle_line_intersection_count(c, Line<>{{lo, -1}, {mx, -1}}) == 1);
  assert(circle_relation(c, C{{mx, mx}, mx}) == CircleRelation::Separate);
}

// 小さい入力を、1/2/3 点で決まるすべての円を列挙する素朴解と比較する。
long double brute_radius(const std::vector<P>& p) {
  long double best = std::numeric_limits<long double>::infinity();
  const auto consider = [&](RP c, long double r) {
    for (const auto& q : p)
      if (distance(c, q.cast<long double>()) > r + 1e-11L) return;
    best = std::min(best, r);
  };
  for (const auto a : p) consider(a.cast<long double>(), 0);
  for (const auto a : p)
    for (const auto b : p) {
      const auto x = a.cast<long double>(), y = b.cast<long double>();
      consider((x + y) / 2.0L, distance(x, y) / 2);
      for (const auto c : p) {
        if (orientation(a, b, c) == 0) continue;
        const auto z = c.cast<long double>();
        const auto na = norm2(x), nb = norm2(y), nc = norm2(z);
        const auto den = 2 * cross(x, y, z);
        const RP center{(na * (y.y - z.y) + nb * (z.y - x.y) + nc * (x.y - y.y)) / den,
                        (na * (z.x - y.x) + nb * (x.x - z.x) + nc * (y.x - x.x)) / den};
        consider(center, distance(center, x));
      }
    }
  return best;
}

void mec_tests() {
  assert(!minimum_enclosing_circle(std::vector<P>{}));
  const auto single = minimum_enclosing_circle(std::vector<P>{{2, 3}, {2, 3}}).value();
  assert((single.center == RP{2, 3} && single.r == 0));
  const auto line = minimum_enclosing_circle(std::vector<P>{{-5, 0}, {0, 0}, {9, 0}}).value();
  assert((line.center == RP{2, 0} && line.r == 7));
  const auto f = minimum_enclosing_circle(std::vector<std::pair<double, double>>{
      {0.5, 0.5}, {2.5, 0.5}, {0.5, 2.5}}).value();
  assert(near(f.r, std::sqrt(2.0L)));
  std::mt19937_64 rng(78517);
  for (long long trial = 0; trial < 300; ++trial) {
    std::vector<P> p(1 + rng() % 10);
    for (auto& q : p)
      q = {static_cast<long long>(rng() % 31) - 15,
           static_cast<long long>(rng() % 31) - 15};
    const auto best = brute_radius(p);
    const auto c = minimum_enclosing_circle(p, rng()).value();
    assert(near(c.r, best));
    for (const auto& q : p)
      assert(distance(c.center, q.cast<long double>()) <= c.r);
  }
}

signed main() {
  circle_tests();
  extreme_tests();
  mec_tests();
  std::cerr << "circle tests all passed!\n";
}
