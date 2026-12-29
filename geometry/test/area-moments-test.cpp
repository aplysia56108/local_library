#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

#include "geometry/area-moments.hpp"

using M = AreaMoments<>;
using E = ExactAreaMoments;
using P = Point<>;
using V = std::vector<P>;

inline bool near(long double a, long double b) {
  return std::abs(a - b) <= 1e-12L * std::max(1.0L, std::abs(b));
}

void composition_tests() {
  const auto a = M::from_area_centroid(4, {1, 2});
  const auto b = M::from_area_centroid(2, {4, 5});
  const auto sum = a + b;
  assert(sum.area() == 6);
  assert((sum.centroid().value() == Point<long double>{2, 3}));
  assert(sum - b == a);
  assert(a - a == M{});
  assert(!M{}.centroid());
  assert((-a).centroid() == a.centroid());
  const auto x = M::from_area_centroid(1, {0, 0});
  const auto y = M::from_area_centroid(1, {3, 0});
  const auto z = x - y;
  assert(z.area2 == 0 && z.moment_x6 == -18);
  assert(!z.centroid());
  assert(z + y == x);
  using Monoid = AreaMomentsMonoid<>;
  assert(Monoid::op(a, Monoid::e()) == a);
  assert(Monoid::op(a, Monoid::inverse(a)) == Monoid::e());
  assert(Monoid::subtract_prefix(a, sum) == b);
  assert(Monoid::op(Monoid::op(a, b), x) == Monoid::op(a, Monoid::op(b, x)));

  // 面積 16 の正方形から面積 4 の正方形をくり抜く。
  const auto base = M::from_area_centroid(16, {2, 2});
  const auto hole = M::from_area_centroid(4, {1, 1});
  const auto rest = base - hole;
  assert(rest.area() == 12);
  assert(near(rest.centroid()->x, 7.0L / 3));
  assert(near(rest.centroid()->y, 7.0L / 3));
}

void polygon_tests() {
  const auto tri = E::from_triangle(P{0, 0}, P{3, 0}, P{0, 2});
  assert((tri == E{6, 18, 12}));
  assert(tri.area() == 3);
  assert(near(tri.centroid()->x, 1));
  assert(near(tri.centroid()->y, 2.0L / 3));
  assert(E::from_triangle(P{0, 0}, P{0, 2}, P{3, 0}) == -tri);
  assert(E::from_triangle(P{0, 0}, P{1, 1}, P{2, 2}) == E{});
  const V square{{0, 0}, {4, 0}, {4, 4}, {0, 4}};
  const auto square_m = polygon_moments(square);
  static_assert(std::same_as<std::remove_cvref_t<decltype(square_m)>, E>);
  assert((square_m == E{32, 192, 192}));
  assert(square_m.as_real() == M::from_area_centroid(16, {2, 2}));
  auto p = square;
  std::reverse(p.begin(), p.end());
  assert(polygon_signed_moments(p) == -square_m);
  assert(polygon_moments(p) == square_m);
  assert(polygon_centroid(p) == square_m.centroid());
  assert(!polygon_centroid(V{{0, 0}, {2, 2}, {4, 4}}));
  assert(!polygon_centroid(V{}));
  // 凹多角形 = 正方形 - 右上の小正方形。
  const V l{{0, 0}, {4, 0}, {4, 2}, {2, 2}, {2, 4}, {0, 4}};
  const V cut{{2, 2}, {4, 2}, {4, 4}, {2, 4}};
  assert(polygon_moments(l) == square_m - polygon_moments(cut));
  assert(near(polygon_centroid(l)->x, 5.0L / 3));
  assert(near(polygon_centroid(l)->y, 5.0L / 3));
  const std::vector<std::pair<double, double>> q{{0.5, 0.5}, {2.5, 0.5}, {0.5, 2.5}};
  const auto f = polygon_moments(q);
  static_assert(std::same_as<std::remove_cvref_t<decltype(f)>, M>);
  assert(f.area() == 2);
  assert(near(f.centroid()->x, 7.0L / 6));
  assert(near(f.centroid()->y, 7.0L / 6));
}

void extreme_tests() {
  const auto hi = std::numeric_limits<long long>::max();
  const V tri{{hi, hi}, {hi - 1, hi}, {hi, hi - 1}};
  // 巨大な座標差の打ち消しを含む面積 1/2 の三角形。
  const auto m = polygon_signed_moments(tri);
  assert(m.area2 == 1);
  assert(m.moment_x6 == static_cast<__int128>(hi) * 3 - 1);
  assert(m.moment_y6 == static_cast<__int128>(hi) * 3 - 1);
  using U = unsigned long long;
  const auto mx = std::numeric_limits<U>::max();
  const std::vector<Point<U>> p{{mx, mx}, {mx - 1, mx}, {mx, mx - 1}};
  const auto u = polygon_moments(p);
  assert(u.area2 == 1);
  assert(u.moment_x6 == static_cast<__int128>(mx) * 3 - 1);
  assert(u.moment_y6 == static_cast<__int128>(mx) * 3 - 1);
  // 各積は符号付き128bitに収まらないが、外積自体は収まる。
  const auto e = E::from_edge(Point<U>{mx, mx - 1}, Point<U>{mx - 1, mx - 2});
  assert(e.area2 == -1);
  assert(e.moment_x6 == -(static_cast<__int128>(mx) * 2 - 1));
}

void prefix_tests() {
  using Monoid = AreaMomentsMonoid<__int128>;
  // 各点が凸包の頂点となる放物線上の点列。
  std::mt19937_64 rng(472);
  for (long long t = 0; t < 100; ++t) {
    V p;
    const long long n = 4 + rng() % 24;
    const P shift{static_cast<long long>(rng() % 1000000) - 500000,
                  static_cast<long long>(rng() % 1000000) - 500000};
    for (long long i = 0; i < n; ++i) p.push_back(P{i, i * i} + shift);
    std::vector<E> pref(n + 1);
    for (long long i = 0; i < n; ++i)
      pref[i + 1] = Monoid::op(pref[i], E::from_edge(p[i], p[(i + 1) % n]));
    assert(pref[n] == polygon_signed_moments(p));
    for (long long u = 0; u < n; ++u)
      for (long long v = 0; v < n; ++v) {
        if (u == v) continue;
        auto m = u < v ? Monoid::subtract_prefix(pref[u], pref[v])
                       : pref[n] - pref[u] + pref[v];
        m += E::from_edge(p[v], p[u]);
        V sub;
        for (long long i = u; i != v; i = (i + 1) % n) sub.push_back(p[i]);
        sub.push_back(p[v]);
        assert(m == polygon_signed_moments(sub));
        const auto complement = polygon_signed_moments(p) - m;
        assert(m + complement == pref[n]);
      }
  }
}

signed main() {
  composition_tests();
  polygon_tests();
  extreme_tests();
  prefix_tests();
  std::cerr << "area moments tests all passed!\n";
}
