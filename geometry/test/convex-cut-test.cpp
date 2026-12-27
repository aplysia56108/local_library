#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/convex-cut.hpp"
#include "geometry/segment.hpp"

using P = Point<>;
using V = std::vector<P>;
using RP = Point<long double>;
using R = std::vector<RP>;

inline bool near(long double a, long double b) {
  return std::abs(a - b) <= 1e-12L * std::max({1.0L, std::abs(a), std::abs(b)});
}

void cut_tests() {
  const V p{{0, 0}, {4, 0}, {4, 4}, {0, 4}};
  assert(convex_cut(p, Line<>{{2, 0}, {2, 1}}) ==
         (R{{0, 0}, {2, 0}, {2, 4}, {0, 4}}));
  assert(convex_cut(p, Line<>{{2, 1}, {2, 0}}) ==
         (R{{2, 0}, {4, 0}, {4, 4}, {2, 4}}));
  assert(convex_cut(p, Line<>{{0, 0}, {1, 1}}) ==
         (R{{0, 0}, {4, 4}, {0, 4}}));
  assert(convex_cut(p, Line<>{{0, 0}, {0, 1}}) == (R{{0, 0}, {0, 4}}));
  assert(convex_cut(p, Line<>{{0, 0}, {-1, 1}}) == (R{{0, 0}}));
  assert(convex_cut(p, Line<>{{-1, 0}, {-1, 1}}).empty());
  assert(convex_cut(p, Line<>{{5, 0}, {5, 1}}) ==
         (R{{0, 0}, {4, 0}, {4, 4}, {0, 4}}));

  V rev{{4, 4}, {4, 0}, {2, 0}, {0, 0}, {0, 2}, {0, 2}, {0, 4}, {4, 4}};
  assert(convex_cut(rev, Line<>{{2, 0}, {2, 1}}) ==
         (R{{0, 0}, {2, 0}, {2, 4}, {0, 4}}));
  assert(convex_cut(rev, Line<>{{0, 0}, {0, 1}}) == (R{{0, 0}, {0, 4}}));

  const Line<> l{{0, 0}, {0, 1}};
  assert(convex_cut(V{}, l).empty());
  assert(convex_cut(V{{0, 2}}, l) == (R{{0, 2}}));
  assert(convex_cut(V{{1, 2}}, l).empty());
  assert(convex_cut(V{{-2, 2}, {2, 2}}, l) == (R{{-2, 2}, {0, 2}}));
  assert(convex_cut(V{{0, 2}, {0, 4}, {0, 3}}, l) == (R{{0, 2}, {0, 4}}));
  assert(convex_cut(V{{1, 2}, {2, 2}}, l).empty());
  assert(convex_cut(V{{0, 2}, {2, 2}}, l) == (R{{0, 2}}));
  const std::vector<std::pair<double, double>> f{{0, 0}, {2, 0}, {2, 2}, {0, 2}};
  assert(near(polygon_area(convex_cut(f, Line<double>{{0.5, 0}, {0.5, 1}})), 1));
}

void intersection_tests() {
  const V p{{0, 0}, {4, 0}, {4, 4}, {0, 4}};
  const V q{{2, 2}, {6, 2}, {6, 6}, {2, 6}};
  const R expected{{2, 2}, {4, 2}, {4, 4}, {2, 4}};
  assert(convex_polygon_intersection(p, q) == expected);
  assert(convex_polygon_intersection(q, p) == expected);
  assert(convex_polygon_intersection(p, V{{1, 1}, {2, 1}, {2, 2}, {1, 2}}) ==
         (R{{1, 1}, {2, 1}, {2, 2}, {1, 2}}));
  assert(convex_polygon_intersection(p, V{{4, 0}, {6, 0}, {6, 4}, {4, 4}}) ==
         (R{{4, 0}, {4, 4}}));
  assert(convex_polygon_intersection(p, V{{4, 4}, {6, 4}, {6, 6}, {4, 6}}) ==
         (R{{4, 4}}));
  assert(convex_polygon_intersection(p, V{{5, 5}, {6, 5}, {6, 6}, {5, 6}}).empty());
  assert(convex_polygon_intersection(p, V{}).empty());
  assert(convex_polygon_intersection(p, V{{1, 1}}) == (R{{1, 1}}));
  assert(convex_polygon_intersection(p, V{{4, 2}}) == (R{{4, 2}}));
  assert(convex_polygon_intersection(p, V{{5, 2}}).empty());
  assert(convex_polygon_intersection(p, V{{-1, 2}, {5, 2}}) == (R{{0, 2}, {4, 2}}));
  assert(convex_polygon_intersection(p, V{{2, -1}, {2, 5}}) == (R{{2, 0}, {2, 4}}));
  assert(convex_polygon_intersection(p, V{{0, -1}, {0, 5}}) == (R{{0, 0}, {0, 4}}));
  assert(convex_polygon_intersection(p, V{{4, 0}, {4, 4}, {4, 2}}) == (R{{4, 0}, {4, 4}}));
  assert(convex_polygon_intersection(V{{0, 0}, {2, 2}}, V{{0, 2}, {2, 0}}) == (R{{1, 1}}));
  assert(convex_polygon_intersection(V{{0, 0}, {3, 3}}, V{{1, 1}, {4, 4}}) ==
         (R{{1, 1}, {3, 3}}));
  assert(convex_polygon_intersection(V{{0, 0}, {1, 1}}, V{{2, 2}, {3, 3}}).empty());
  assert(convex_polygon_intersection(V{{1, 1}}, V{{1, 1}}) == (R{{1, 1}}));
  // 頂点が一つも内包されず、辺同士の交差だけで出来る共通部分。
  const V a{{-4, -1}, {4, -1}, {4, 1}, {-4, 1}};
  const V b{{-1, -4}, {1, -4}, {1, 4}, {-1, 4}};
  assert(convex_polygon_intersection(a, b) == (R{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}));
  const std::vector<std::pair<long long, long long>> pair_q{{2, 2}, {2, 6}, {6, 6}, {6, 2}};
  assert(convex_polygon_intersection(p, pair_q) == expected);
  V rev{{4, 4}, {4, 0}, {2, 0}, {0, 0}, {0, 2}, {0, 4}, {4, 4}};
  assert(convex_polygon_intersection(p, rev) ==
         (R{{0, 0}, {4, 0}, {4, 4}, {0, 4}}));
}

void extreme_tests() {
  const auto lo = std::numeric_limits<long long>::min();
  const auto hi = std::numeric_limits<long long>::max();
  const V p{{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}};
  const auto h = convex_cut(p, Line<>{{0, lo}, {0, hi}});
  assert(h == (R{{static_cast<long double>(lo), static_cast<long double>(lo)},
                {0, static_cast<long double>(lo)},
                {0, static_cast<long double>(hi)},
                {static_cast<long double>(lo), static_cast<long double>(hi)}}));
  assert(convex_polygon_intersection(p, V{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) ==
         (R{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}));

  // ほぼ共線でも整数の向き判定で正確に切断側を選ぶ。
  const Line<> l{{0, 0}, {hi, hi - 1}};
  assert(orientation(l.a, l.b, P{hi - 1, hi - 2}) == -1);
  assert(convex_cut(V{{hi - 1, hi - 2}}, l).empty());
  assert(convex_cut(V{{hi, hi - 1}}, l).size() == 1);
  using U = unsigned long long;
  const auto mx = std::numeric_limits<U>::max();
  const std::vector<Point<U>> q{{0, 0}, {mx, 0}, {mx, mx}, {0, mx}};
  assert(convex_cut(q, Line<U>{{mx, 0}, {mx, mx}}).size() == 4);
}

// 全辺ペアを調べる素朴な独立参照実装。
R brute_intersection(const V& p, const V& q) {
  R cand;
  for (const auto& v : p)
    if (point_in_polygon(q, v) != PointLocation::Outside)
      cand.push_back(v.cast<long double>());
  for (const auto& v : q)
    if (point_in_polygon(p, v) != PointLocation::Outside)
      cand.push_back(v.cast<long double>());
  for (std::size_t i = 0; i < p.size(); ++i) {
    const Segment<> a{p[i], p[(i + 1) % p.size()]};
    for (std::size_t j = 0; j < q.size(); ++j) {
      const Segment<> b{q[j], q[(j + 1) % q.size()]};
      if (const auto v = intersection_point(a, b)) cand.push_back(*v);
    }
  }
  return convex_hull(std::move(cand));
}

void compare_sets(const R& a, const R& b) {
  assert(near(polygon_area(a), polygon_area(b)));
  assert(a.empty() == b.empty());
  const auto same = [](const R& x, const R& y) {
    for (const auto& v : x) {
      bool found = false;
      for (const auto& w : y)
        found |= near(v.x, w.x) && near(v.y, w.y);
      // 丸めで中間の共線点が残っても、線分上にあれば同じ集合。
      for (std::size_t i = 0; i < y.size() && !found; ++i) {
        const Segment<long double> s{y[i], y[(i + 1) % y.size()]};
        found |= distance(s, v) <= 1e-10L;
      }
      assert(found);
    }
  };
  same(a, b);
  same(b, a);
}

void random_tests() {
  std::mt19937_64 rng(93017);
  const auto make = [&] {
    V p(rng() % 24);
    for (auto& v : p)
      v = {static_cast<long long>(rng() % 41) - 20,
           static_cast<long long>(rng() % 41) - 20};
    return convex_hull(p, rng() % 2);
  };
  for (long long t = 0; t < 700; ++t) {
    auto p = make(), q = make();
    for (auto* v : {&p, &q}) {
      if (!v->empty()) std::rotate(v->begin(), v->begin() + rng() % v->size(), v->end());
      if (rng() % 2) std::reverse(v->begin(), v->end());
    }
    compare_sets(convex_polygon_intersection(p, q), brute_intersection(p, q));
    const auto l = Line<>{{static_cast<long long>(rng() % 41) - 20, -30},
                           {static_cast<long long>(rng() % 41) - 20, 30}};
    const auto left = convex_cut(p, l);
    const auto right = convex_cut(p, Line<>{l.b, l.a});
    assert(near(polygon_area(left) + polygon_area(right), polygon_area(p)));
    for (const auto& a : left)
      assert(cross(l.a.cast<long double>(), l.b.cast<long double>(), a) >= -1e-10L);
  }
}

signed main() {
  cut_tests();
  intersection_tests();
  extreme_tests();
  random_tests();
  std::cerr << "convex cut tests all passed!\n";
}
