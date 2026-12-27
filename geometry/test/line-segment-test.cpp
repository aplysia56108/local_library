#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

#include "geometry/line.hpp"
#include "geometry/segment.hpp"

using P = Point<>;
using L = Line<>;
using S = Segment<>;
using R = Point<long double>;
using K = IntersectionKind;

bool near(long double a, long double b) {
  return std::abs(a - b) <= 1e-12L * std::max(1.0L, std::abs(b));
}

bool near(R a, R b) {
  return near(a.x, b.x) && near(a.y, b.y);
}

void line_tests() {
  constexpr L l{{0, 0}, {3, 0}}, m{{1, 1}, {1, 4}};
  constexpr L p{{0, 2}, {3, 2}}, q{{3, 0}, {-1, 0}};
  static_assert(l.valid() && !L{}.valid());
  static_assert(contains(l, P{9, 0}) && !contains(l, P{0, 1}));
  static_assert(is_parallel(l, p) && is_parallel(l, q));
  static_assert(!is_parallel(l, m) && is_orthogonal(l, m));
  static_assert(!is_orthogonal(l, p));
  static_assert(intersection_kind(l, p) == K::None);
  static_assert(intersection_kind(l, q) == K::Overlap);
  static_assert(intersection_kind(l, m) == K::Point);
  static_assert(intersects(l, q) && !intersects(l, p));
  assert(!intersection_point(l, p));
  assert(!intersection_point(l, q));
  assert(near(*intersection_point(l, m), {1, 0}));
  assert(near(*intersection_point(m, l), {1, 0}));
  assert(near(projection(l, P{-1, 1}), {-1, 0}));
  assert(near(reflection(l, P{-1, 1}), {-1, -1}));
  constexpr L d{{0, 0}, {3, 4}};
  assert(near(projection(d, P{2, 5}), {3.12L, 4.16L}));
  assert(near(reflection(d, P{2, 5}), {4.24L, 3.32L}));
  assert(near(distance(d, P{2, 5}), 1.4L));
  assert(near(distance(P{2, 5}, d), 1.4L));
  assert(near(distance(l, p), 2));
  assert(distance(l, m) == 0 && distance(l, q) == 0);
  const Line<double> fl{{0, 0}, {0.5, 0.5}}, fm{{0, 0.5}, {0.5, 0}};
  assert(is_orthogonal(fl, fm));
  assert(near(*intersection_point(fl, fm), {0.25L, 0.25L}));
  std::cerr << "line tests all passed!\n";
}

void segment_tests() {
  constexpr S s{{0, 0}, {4, 0}};
  constexpr S cross_s{{1, -1}, {1, 1}};
  constexpr S touch{{4, 0}, {5, 0}}, overlap{{3, 0}, {1, 0}};
  constexpr S outside{{5, 0}, {6, 0}}, endpoint{{4, 0}, {4, 0}};
  constexpr S point{{2, 0}, {2, 0}}, off{{2, 1}, {2, 1}};
  static_assert(!s.degenerate() && point.degenerate());
  static_assert(s.line().valid());
  static_assert(contains(s, P{0, 0}) && contains(s, P{4, 0}));
  static_assert(!contains(s, P{5, 0}) && !contains(s, P{2, 1}));
  static_assert(contains(point, P{2, 0}) && !contains(point, P{0, 0}));
  static_assert(intersection_kind(s, cross_s) == K::Point);
  static_assert(intersection_kind(s, touch) == K::Point);
  static_assert(intersection_kind(s, overlap) == K::Overlap);
  static_assert(intersection_kind(s, outside) == K::None);
  static_assert(intersection_kind(s, point) == K::Point);
  static_assert(intersection_kind(s, off) == K::None);
  static_assert(intersection_kind(point, point) == K::Point);
  static_assert(intersection_kind(point, off) == K::None);
  static_assert(intersection_kind(s, s) == K::Overlap);
  static_assert(intersects(s, endpoint) && !intersects(s, outside));
  static_assert(overlap_segment(s, overlap)->a == P{1, 0});
  static_assert(overlap_segment(s, overlap)->b == P{3, 0});
  static_assert(!overlap_segment(s, touch) && !overlap_segment(s, outside));
  assert(near(*intersection_point(s, cross_s), {1, 0}));
  assert(near(*intersection_point(s, touch), {4, 0}));
  assert(near(*intersection_point(s, endpoint), {4, 0}));
  assert(near(*intersection_point(s, point), {2, 0}));
  assert(!intersection_point(s, overlap) && !intersection_point(s, outside));
  constexpr L l{{1, -1}, {1, 1}}, h{{0, 0}, {1, 0}}, p{{0, 1}, {1, 1}};
  static_assert(intersection_kind(l, s) == K::Point);
  static_assert(intersection_kind(s, h) == K::Overlap);
  static_assert(intersection_kind(p, s) == K::None);
  static_assert(intersection_kind(h, endpoint) == K::Point);
  static_assert(intersection_kind(l, endpoint) == K::None);
  static_assert(intersects(s, l) && intersects(h, s) && !intersects(s, p));
  assert(near(*intersection_point(s, l), {1, 0}));
  assert(near(*intersection_point(h, endpoint), {4, 0}));
  assert(!intersection_point(h, s) && !intersection_point(p, s));
  assert(near(closest_point(s, P{-1, 2}), {0, 0}));
  assert(near(closest_point(s, P{6, 2}), {4, 0}));
  assert(near(closest_point(s, P{2, 3}), {2, 0}));
  assert(near(closest_point(point, P{2, 3}), {2, 0}));
  assert(near(length(s), 4) && length(point) == 0);
  assert(near(distance(s, P{-1, 2}), std::sqrt(5.0L)));
  assert(near(distance(P{6, 2}, s), std::sqrt(8.0L)));
  assert(near(distance(s, P{2, 3}), 3));
  assert(near(distance(point, off), 1));
  assert(distance(s, cross_s) == 0 && distance(s, overlap) == 0);
  assert(near(distance(s, outside), 1));
  assert(near(distance(s, p), 1) && distance(s, l) == 0);
  assert(near(distance(p, s), 1));
  std::cerr << "segment tests all passed!\n";
}

void extreme_tests() {
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  constexpr L l{{lo, lo}, {hi, hi - 1}};
  constexpr L near_parallel{{lo, lo}, {hi - 1, hi - 2}};
  constexpr L orthogonal{{hi, lo}, {lo + 1, hi}};
  static_assert(!is_parallel(l, near_parallel));
  static_assert(is_orthogonal(l, orthogonal));
  static_assert(intersection_kind(l, near_parallel) == K::Point);
  assert(*intersection_point(l, near_parallel) == (R{lo, lo}));
  // 差が 1 の巨大な積の引き算で交点や距離が失われないこと。
  assert(near(distance(l, near_parallel.b) *
                  std::hypot(static_cast<long double>(hi) - lo,
                             static_cast<long double>(hi - 1) - lo),
              1));
  constexpr L a{{0, 0}, {hi, hi - 1}}, b{{0, 1}, {hi - 1, hi - 1}};
  static_assert(!is_parallel(a, b));
  const auto x = static_cast<long double>(hi);
  assert(near(*intersection_point(a, b), {x * (x - 1), (x - 1) * (x - 1)}));
  constexpr S s{{lo, lo}, {hi, hi}}, t{{lo, hi}, {hi, lo}};
  static_assert(intersection_kind(s, t) == K::Point);
  static_assert(intersection_kind(s, S{{hi, hi}, {hi, hi}}) == K::Point);
  assert(near(*intersection_point(s, t), {-0.5L, -0.5L}));
  constexpr S horizontal{{lo, 0}, {hi, 0}};
  assert(near(distance(horizontal, P{hi, 1}), 1));
  using U = unsigned long long;
  using UL = Line<U>;
  using US = Segment<U>;
  using UP = Point<U>;
  constexpr auto mx = std::numeric_limits<U>::max();
  constexpr UL u{{0, 0}, {mx, mx - 1}}, v{{mx, 0}, {1, mx}};
  static_assert(is_orthogonal(u, v));
  constexpr US us{{0, 0}, {mx, mx}}, ut{{mx, 0}, {0, mx}};
  static_assert(intersection_kind(us, ut) == K::Point);
  static_assert(contains(us, UP{mx - 1, mx - 1}));
  assert(near(*intersection_point(us, ut),
              {static_cast<long double>(mx) / 2, static_cast<long double>(mx) / 2}));
  std::cerr << "extreme tests all passed!\n";
}

// 小さい整数座標で、実装と異なるパラメトリック交差判定を参照にする。
long long det(P a, P b) { return a.x * b.y - a.y * b.x; }

bool reference_contains(S s, P p) {
  const auto between = [](long long a, long long b, long long p) {
    return std::min(a, b) <= p && p <= std::max(a, b);
  };
  return det(s.b - s.a, p - s.a) == 0 &&
         between(s.a.x, s.b.x, p.x) && between(s.a.y, s.b.y, p.y);
}

std::pair<K, std::optional<R>> reference(S s, S t) {
  const auto d = s.b - s.a, e = t.b - t.a, v = t.a - s.a;
  const auto den = det(d, e);
  if (den != 0) {
    const auto i = det(v, e), j = det(v, d);
    const auto valid = [&](long long n) {
      return std::min(0LL, den) <= n && n <= std::max(0LL, den);
    };
    if (!valid(i) || !valid(j)) return {K::None, std::nullopt};
    const auto c = static_cast<long double>(i) / den;
    return {K::Point, R{s.a.x + c * d.x, s.a.y + c * d.y}};
  }
  std::vector<P> common;
  for (auto p : {s.a, s.b, t.a, t.b}) {
    if (reference_contains(s, p) && reference_contains(t, p) &&
        std::find(common.begin(), common.end(), p) == common.end())
      common.push_back(p);
  }
  if (common.empty()) return {K::None, std::nullopt};
  if (common.size() == 1) return {K::Point, common.front().cast<long double>()};
  return {K::Overlap, std::nullopt};
}

void exhaustive_tests() {
  std::vector<P> p;
  for (long long x = -1; x <= 1; ++x)
    for (long long y = -1; y <= 1; ++y) p.push_back({x, y});
  for (auto a : p) for (auto b : p) for (auto c : p) for (auto d : p) {
    const S s{a, b}, t{c, d};
    const auto [k, r] = reference(s, t);
    assert(intersection_kind(s, t) == k);
    assert(intersection_kind(t, s) == k);
    assert(intersects(s, t) == (k != K::None));
    const auto q = intersection_point(s, t);
    assert(q.has_value() == r.has_value());
    if (q) assert(near(*q, *r));
    const auto o = overlap_segment(s, t);
    assert(o.has_value() == (k == K::Overlap));
    if (o) {
      assert(o->a < o->b);
      assert(reference_contains(s, o->a) && reference_contains(t, o->a));
      assert(reference_contains(s, o->b) && reference_contains(t, o->b));
    }
    assert(near(distance(s, t), distance(t, s)));
    assert((distance(s, t) == 0) == (k != K::None));
  }
  std::cerr << "exhaustive tests all passed!\n";
}

signed main() {
  line_tests();
  segment_tests();
  extreme_tests();
  exhaustive_tests();
  std::cerr << "line and segment tests all passed!\n";
}
