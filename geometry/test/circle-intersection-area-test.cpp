#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <random>
#include <utility>
#include <vector>

#include "geometry/circle-intersection-area.hpp"

using C = Circle<>;
using P = Point<>;
using V = std::vector<P>;
inline constexpr long double pi = std::numbers::pi_v<long double>;

inline bool near(long double actual, long double expected, long double eps = 1e-12L) {
  return std::abs(actual - expected) <= eps * std::max(1.0L, std::abs(expected));
}

void disk_tests() {
  const C a{{0, 0}, 2};
  assert(intersection_area(a, C{{5, 0}, 2}) == 0);
  assert(intersection_area(a, C{{4, 0}, 2}) == 0);
  assert(intersection_area(a, C{{1, 0}, 1}) == pi);
  assert(intersection_area(a, C{{0, 0}, 1}) == pi);
  assert(intersection_area(a, a) == 4 * pi);
  assert(intersection_area(a, C{{2, 0}, 0}) == 0);
  assert(near(intersection_area(a, C{{2, 0}, 2}), 8 * pi / 3 - 2 * std::sqrt(3.0L)));
  const Circle<double> b{{0.5, -0.5}, 0.5}, c{{1, -0.5}, 0.5};
  assert(near(intersection_area(b, c), pi / 6 - std::sqrt(3.0L) / 8));
  std::mt19937_64 rng(45079);
  for (long long i = 0; i < 500; ++i) {
    const C p{{static_cast<long long>(rng() % 101) - 50,
               static_cast<long long>(rng() % 101) - 50},
               static_cast<long long>(rng() % 100)};
    const C q{{static_cast<long long>(rng() % 101) - 50,
               static_cast<long long>(rng() % 101) - 50},
               static_cast<long long>(rng() % 100)};
    const auto val = intersection_area(p, q);
    assert(near(val, intersection_area(q, p)));
    const auto d = distance(p.center, q.center);
    const long double r = p.r, s = q.r;
    if (d >= r + s || r == 0 || s == 0) {
      assert(val == 0);
    } else if (d <= std::abs(r - s)) {
      assert(near(val, pi * std::min(r, s) * std::min(r, s)));
    } else {
      // 通常の acos と Heron の公式を用いた小座標での参照解。
      const auto alpha = std::acos((d * d + r * r - s * s) / (2 * d * r));
      const auto beta = std::acos((d * d + s * s - r * r) / (2 * d * s));
      const auto heron = std::sqrt((-d + r + s) * (d + r - s) *
                                   (d - r + s) * (d + r + s));
      assert(near(val, r * r * alpha + s * s * beta - heron / 2));
    }
  }
}

void polygon_tests() {
  const C c{{0, 0}, 2};
  assert(intersection_area(c, V{}) == 0);
  assert(intersection_area(c, V{{0, 0}, {1, 0}}) == 0);
  assert(intersection_area(C{{0, 0}, 0}, V{{-2, -2}, {2, -2}, {2, 2}, {-2, 2}}) == 0);
  assert(intersection_area(c, V{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) == 4);
  assert(intersection_area(c, V{{-3, -3}, {3, -3}, {3, 3}, {-3, 3}}) == 4 * pi);
  assert(intersection_area(c, V{{-2, -2}, {2, -2}, {2, 2}, {-2, 2}}) == 4 * pi);
  assert(intersection_area(c, V{{2, -3}, {4, -3}, {4, 3}, {2, 3}}) == 0);
  assert(intersection_area(c, V{{3, -3}, {4, -3}, {4, 3}, {3, 3}}) == 0);
  assert(near(intersection_area(c, V{{0, -3}, {3, -3}, {3, 3}, {0, 3}}), 2 * pi));
  assert(near(intersection_area(c, V{{0, 0}, {3, 0}, {3, 3}, {0, 3}}), pi));
  // 中心が凹頂点にある L 字、多角形の境界にある場合。
  V l{{-3, -3}, {3, -3}, {3, 0}, {0, 0}, {0, 3}, {-3, 3}};
  assert(near(intersection_area(c, l), 3 * pi));
  std::reverse(l.begin(), l.end());
  assert(near(intersection_area(l, c), 3 * pi));
  l.push_back(l.front());
  assert(near(intersection_area(c, l), 3 * pi));

  // 中心が外、辺の両端が外でも円板を横切る帯。
  const V strip{{-3, 1}, {3, 1}, {3, 3}, {-3, 3}};
  const auto cap = 4 * pi / 3 - std::sqrt(3.0L);
  assert(near(intersection_area(c, strip), cap));
  const std::vector<std::pair<double, double>> p{{0.5, -2}, {3, -2}, {3, 3}, {0.5, 3}};
  const Circle<double> f{{0.5, 0.5}, 1.0};
  assert(near(intersection_area(f, p), pi / 2));

  // 平行移動・CW/CCW・始点変更に不変。
  std::mt19937_64 rng(18579);
  for (long long i = 0; i < 200; ++i) {
    const C a{{static_cast<long long>(rng() % 15) - 7,
               static_cast<long long>(rng() % 15) - 7},
               1 + static_cast<long long>(rng() % 8)};
    V p = l;
    const auto val = intersection_area(a, p);
    assert(val >= 0 && val <= std::min(circle_area(a), polygon_area(p)));
    p.pop_back();
    std::reverse(p.begin(), p.end());
    std::rotate(p.begin(), p.begin() + rng() % p.size(), p.end());
    assert(near(val, intersection_area(a, p)));
    const P shift{1000000000000000000LL, -1000000000000000000LL};
    for (auto& q : p) q += shift;
    assert(near(val, intersection_area(C{a.center + shift, a.r}, p)));
  }
}

void extreme_tests() {
  constexpr long long r = 4000000000000000000LL;
  const C a{{-r, 0}, r}, b{{r - 1, 0}, r};
  // 外接から距離 1 だけ食い込んだ巨大な同半径円の面積。漸近式の
  // 相対誤差は O(1/r)。通常の acos ベースの差では桁落ちしやすい。
  assert(near(intersection_area(a, b), 4 * std::sqrt(static_cast<long double>(r)) / 3));
  assert(near(intersection_area(C{{0, 0}, 1}, C{{r, 0}, r}), pi / 2));
  const C c{{0, 0}, r};
  const V cap{{r - 1, -r}, {r + 1, -r}, {r + 1, r}, {r - 1, r}};
  assert(near(intersection_area(c, cap), 4 * std::sqrt(2.0L * r) / 3));
  const V touch{{r, -r}, {r + 1, -r}, {r + 1, r}, {r, r}};
  assert(intersection_area(c, touch) == 0);

  using U = unsigned long long;
  const auto mx = std::numeric_limits<U>::max();
  const Circle<U> x{{0, 0}, mx}, y{{mx, 0}, mx};
  const auto s = static_cast<long double>(mx);
  assert(near(intersection_area(x, y), s * s * (2 * pi / 3 - std::sqrt(3.0L) / 2)));
}

signed main() {
  disk_tests();
  polygon_tests();
  extreme_tests();
  std::cerr << "circle intersection area tests all passed!\n";
}
