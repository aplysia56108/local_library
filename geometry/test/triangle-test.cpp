#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>

#include "geometry/triangle.hpp"

using P = Point<>;
using R = Point<long double>;
using enum TriangleAngleType;

inline bool near(long double a, long double b, long double eps = 1e-12L) {
  return std::abs(a - b) <= eps * std::max(1.0L, std::abs(b));
}

inline bool near_point(R a, R b) {
  return near(a.x, b.x) && near(a.y, b.y);
}

void basic_tests() {
  const P a{0, 0}, b{4, 0}, c{0, 3};
  assert(triangle_area(a, b, c) == 6);
  assert(triangle_perimeter(a, b, c) == 12);
  assert(triangle_angle_type(a, b, c) == Right);
  assert(triangle_angle_type(a, b, P{2, 4}) == Acute);
  assert(triangle_angle_type(a, b, P{1, 1}) == Obtuse);
  assert(near_point(triangle_centroid(a, b, c), {4.0L / 3, 1}));

  const auto o = circumcircle(a, b, c).value();
  assert((o.center == R{2, 1.5L}));
  assert(o.r == 2.5L);
  assert(circumcenter(a, b, c).value() == o.center);
  const auto i = incircle(a, b, c).value();
  assert(near_point(i.center, {1, 1}));
  assert(near(i.r, 1));
  assert(incenter(a, b, c).value() == i.center);
  assert((orthocenter(a, b, c).value() == R{0, 0}));

  for (const P& q : {a, b, P{2, 0}}) {
    assert(triangle_angle_type(a, b, q) == Degenerate);
    assert(triangle_area(a, b, q) == 0);
    assert(!circumcenter(a, b, q));
    assert(!circumcircle(a, b, q));
    assert(!orthocenter(a, b, q));
    assert(!incenter(a, b, q));
    assert(!incircle(a, b, q));
  }
  assert((triangle_centroid(P{3, 5}, P{3, 5}, P{3, 5}) == R{3, 5}));
  const Point<double> x{0.5, 0.5}, y{4.5, 0.5}, z{0.5, 3.5};
  assert(near_point(circumcenter(x, y, z).value(), {2.5, 2}));
  assert(near_point(incenter(x, y, z).value(), {1.5, 1.5}));
  assert(near_point(orthocenter(x, y, z).value(), {0.5, 0.5}));
  assert(!circumcircle(x, y, Point<double>{2.5, 0.5}));
}

void extreme_tests() {
  const auto lo = std::numeric_limits<long long>::min();
  const auto hi = std::numeric_limits<long long>::max();
  const P a{lo, lo}, b{hi, lo}, c{lo, hi};
  assert(triangle_angle_type(a, b, c) == Right);
  assert(!circumcircle(a, P{0, 0}, P{hi, hi}));
  const auto o = circumcircle(a, b, c).value();
  assert(near_point(o.center, {-0.5L, -0.5L}));
  assert(near(o.r, std::hypot(static_cast<long double>(hi) + 0.5L,
                             static_cast<long double>(hi) + 0.5L)));
  assert(orthocenter(a, b, c).value() == a.cast<long double>());

  // 大きな積が相殺して外積が -1 となる、非常に細長い整数三角形。
  const P p{0, 0}, q{hi, hi - 1}, r{hi - 1, hi - 2};
  assert(orientation(p, q, r) == -1);
  assert(triangle_area(p, q, r) == 0.5L);
  assert(triangle_angle_type(p, q, r) == Obtuse);
  const auto in = incircle(p, q, r).value();
  const auto expected_r = 1 / triangle_perimeter(p, q, r);
  assert(std::abs(in.r / expected_r - 1) < 1e-15L);
  const auto out = circumcircle(p, q, r).value();
  assert(std::isfinite(out.r) && out.r > 1e37L);
  assert(std::abs(out.r / distance(out.center, R{}) - 1) < 1e-15L);
  assert((triangle_centroid(P{lo, hi}, P{hi, lo}, P{1, 1}) == R{0, 0}));

  using U = unsigned long long;
  using Q = Point<U>;
  const auto mx = std::numeric_limits<U>::max();
  const Q u{0, 0}, v{mx, 0}, w{0, mx};
  assert(triangle_angle_type(u, v, w) == Right);
  assert(near_point(circumcenter(u, v, w).value(),
                    {static_cast<long double>(mx) / 2, static_cast<long double>(mx) / 2}));
  assert((orthocenter(u, v, w).value() == R{0, 0}));

  // 外積の直接計算が overflow / underflow するスケールでも、
  // 外心・内心・垂心は正規化して求められる。
  const auto exponent = std::numeric_limits<long double>::max_exponent * 3 / 4;
  for (const auto e : {exponent, -exponent}) {
    const auto scale = std::ldexp(1.0L, e);
    const R x{0, 0}, y{4 * scale, 0}, z{0, 3 * scale};
    const auto outer = circumcircle(x, y, z).value();
    const auto inner = incircle(x, y, z).value();
    assert(near_point(outer.center / scale, {2, 1.5L}));
    assert(near(outer.r / scale, 2.5L));
    assert(near_point(inner.center / scale, {1, 1}));
    assert(near(inner.r / scale, 1));
    assert(near_point(orthocenter(x, y, z).value() / scale, {0, 0}));
    assert(!circumcircle(x, y, R{2 * scale, 0}));
    assert(!incircle(x, y, R{2 * scale, 0}));
  }
}

void random_tests() {
  std::mt19937_64 rng(71637);
  for (long long t = 0; t < 500; ++t) {
    std::array<P, 3> p;
    for (auto& v : p)
      v = {static_cast<long long>(rng() % 101) - 50,
           static_cast<long long>(rng() % 101) - 50};
    const auto a = p[0], b = p[1], c = p[2];
    if (orientation(a, b, c) == 0) continue;
    const auto o = circumcircle(a, b, c).value();
    const auto i = incircle(a, b, c).value();
    const auto h = orthocenter(a, b, c).value();
    const auto g = triangle_centroid(a, b, c);
    assert(near_point((2 * o.center + h) / 3.0L, g));
    assert(near(i.r * triangle_perimeter(a, b, c) / 2, triangle_area(a, b, c)));
    for (std::size_t j = 0; j < p.size(); ++j) {
      const auto x = p[j].cast<long double>();
      const auto y = p[(j + 1) % 3].cast<long double>();
      const auto z = p[(j + 2) % 3].cast<long double>();
      assert(near(distance(x, o.center), o.r));
      assert(near(distance(Line<long double>{x, y}, i.center), i.r));
      assert(std::abs(dot(h - x, z - y)) <= 1e-9L);
    }
    for (long long j = 0; j < 6; ++j) {
      const auto x = p[0], y = p[1], z = p[2];
      assert(near_point(circumcenter(x, y, z).value(), o.center));
      assert(near_point(incenter(x, y, z).value(), i.center));
      assert(near_point(orthocenter(x, y, z).value(), h));
      assert(triangle_angle_type(x, y, z) == triangle_angle_type(a, b, c));
      std::rotate(p.begin(), p.begin() + 1, p.end());
      if (j == 2) std::swap(p[1], p[2]);
    }
  }
}

signed main() {
  basic_tests();
  extreme_tests();
  random_tests();
  std::cerr << "triangle tests all passed!\n";
}
