#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"
#include "geometry/minkowski-sum.hpp"

using P = Point<>;
using V = std::vector<P>;

template <geometry_impl::Coordinate T>
std::vector<Point<T>> brute(const std::vector<Point<T>>& a,
                            const std::vector<Point<T>>& b) {
  std::vector<Point<T>> c;
  for (const auto& p : a)
    for (const auto& q : b)
      c.push_back(p + q);
  return convex_hull(std::move(c));
}

void basic_tests() {
  const V square{{0, 0}, {2, 0}, {2, 2}, {0, 2}};
  const V triangle{{0, 0}, {1, 0}, {0, 1}};
  const V expected{{0, 0}, {3, 0}, {3, 2}, {2, 3}, {0, 3}};
  assert(minkowski_sum(square, triangle) == expected);
  assert(minkowski_sum(triangle, square) == expected);
  assert(minkowski_sum(square, square) == (V{{0, 0}, {4, 0}, {4, 4}, {0, 4}}));

  const V rev{{2, 2}, {2, 0}, {1, 0}, {0, 0}, {0, 0}, {0, 1}, {0, 2}, {2, 2}};
  assert(minkowski_sum(rev, triangle) == expected);
  assert(minkowski_sum(V{}, square).empty());
  assert(minkowski_sum(square, V{}).empty());
  assert(minkowski_sum(V{}, V{}).empty());
  assert(minkowski_sum(V{{1, 2}}, V{{3, -1}}) == (V{{4, 1}}));
  assert(minkowski_sum(square, V{{-1, 1}}) == (V{{-1, 1}, {1, 1}, {1, 3}, {-1, 3}}));

  const V a{{0, 0}, {2, 0}}, b{{0, 0}, {0, 3}}, c{{0, 0}, {-2, 2}};
  assert(minkowski_sum(a, b) == (V{{0, 0}, {2, 0}, {2, 3}, {0, 3}}));
  assert(minkowski_sum(a, a) == (V{{0, 0}, {4, 0}}));
  assert(minkowski_sum(b, b) == (V{{0, 0}, {0, 6}}));
  assert(minkowski_sum(a, c) == (V{{-2, 2}, {0, 0}, {2, 0}, {0, 2}}));
  assert(minkowski_sum(V{{0, 1}, {0, 3}, {0, 0}, {0, 1}}, b) ==
         (V{{0, 0}, {0, 6}}));
  assert(minkowski_sum(V{{1, 1}, {1, 1}, {1, 1}}, b) ==
         (V{{1, 1}, {1, 4}}));

  using Pair = std::pair<long long, long long>;
  const std::vector<Pair> pair_b{{0, 0}, {0, 3}};
  assert(minkowski_sum(a, pair_b) == minkowski_sum(a, b));
  assert(minkowski_sum(pair_b, a) ==
         (std::vector<Pair>{{0, 0}, {2, 0}, {2, 3}, {0, 3}}));

  const std::vector<Point<double>> f{{0.25, 0.25}, {1.25, 0.25}, {0.25, 1.25}};
  assert(minkowski_sum(f, f) ==
         (std::vector<Point<double>>{{0.5, 0.5}, {2.5, 0.5}, {0.5, 2.5}}));
}

void extreme_tests() {
  const auto lo = std::numeric_limits<long long>::min();
  const auto hi = std::numeric_limits<long long>::max();
  // 辺の差は signed 64 bit、外積は signed 128 bit に収まらない。
  const V a{{lo, 0}, {hi, 0}}, b{{0, lo}, {0, hi}};
  assert(minkowski_sum(a, b) == (V{{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}}));
  const V c{{lo, lo}, {-1, -2}}, d{{0, 0}, {hi - 1, hi - 2}};
  assert(minkowski_sum(c, d) == brute(c, d));
  using U = unsigned long long;
  const auto mx = std::numeric_limits<U>::max();
  const std::vector<Point<U>> u{{0, 0}, {mx, 0}}, v{{0, 0}, {0, mx}};
  assert(minkowski_sum(u, v) ==
         (std::vector<Point<U>>{{0, 0}, {mx, 0}, {mx, mx}, {0, mx}}));
  assert(minkowski_sum(u, std::vector<Point<U>>{{0, mx}}) ==
         (std::vector<Point<U>>{{0, mx}, {mx, mx}}));
}

void random_tests() {
  std::mt19937_64 rng(817478);
  const auto make = [&] {
    V p(rng() % 30);
    for (auto& v : p)
      v = {static_cast<long long>(rng() % 13) - 6,
           static_cast<long long>(rng() % 13) - 6};
    p = convex_hull(std::move(p), rng() % 2);
    if (p.empty()) return p;
    std::rotate(p.begin(), p.begin() + rng() % p.size(), p.end());
    if (rng() % 2) std::reverse(p.begin(), p.end());
    V q;
    for (const auto& v : p) {
      q.push_back(v);
      if (rng() % 3 == 0) q.push_back(v);
    }
    if (rng() % 2) q.push_back(q.front());
    return q;
  };
  for (long long t = 0; t < 2000; ++t) {
    const auto a = make(), b = make(), c = make();
    const auto x = minkowski_sum(a, b);
    assert(x == brute(a, b));
    assert(x == minkowski_sum(b, a));
    assert(minkowski_sum(x, c) == minkowski_sum(a, minkowski_sum(b, c)));
    assert(x.size() <= a.size() + b.size());
  }
}

signed main() {
  basic_tests();
  extreme_tests();
  random_tests();
  std::cerr << "minkowski sum tests all passed!\n";
}
