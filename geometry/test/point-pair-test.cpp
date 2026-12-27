#include <algorithm>
#include <cassert>
#include <concepts>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/closest-pair.hpp"
#include "geometry/farthest-pair.hpp"

using P = Point<>;
using V = std::vector<P>;
using I = std::pair<long long, long long>;

void distance_compare_tests() {
  constexpr P a{0, 0}, b{3, 4}, c{0, 5}, d{1, 1};
  static_assert(compare_distance2(a, b, a, c) == 0);
  static_assert(compare_distance2(a, b, a, d) == 1);
  static_assert(compare_distance2(a, d, a, b) == -1);
  static_assert(compare_distance2(a.val(), b.val(), a.val(), c.val()) == 0);
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  constexpr P x{lo, lo}, y{hi, hi}, z{hi, hi - 1}, w{lo, hi};
  // 129 bit の距離同士の比較と、128 bit の距離との比較。
  static_assert(compare_distance2(x, y, x, z) == 1);
  static_assert(compare_distance2(x, z, x, w) == 1);
  static_assert(compare_distance2(x, w, y, w) == 0);
  using U = unsigned long long;
  using UP = Point<U>;
  constexpr auto m = std::numeric_limits<U>::max();
  static_assert(compare_distance2(UP{0, 0}, UP{m, m},
                                  UP{0, 0}, UP{m, m - 1}) == 1);
  static_assert(compare_distance2(UP{0, 0}, UP{m, m - 1},
                                  UP{m, m}, UP{m, 0}) == 1);
  std::cerr << "distance compare tests all passed!\n";
}

void boundary_tests() {
  assert(!closest_pair(V{}) && !farthest_pair(V{}));
  assert(!closest_pair(V{{1, 2}}) && !farthest_pair(V{{1, 2}}));
  assert(!farthest_pair_on_hull(V{}) && !farthest_pair_on_hull(V{{0, 0}}));
  const V two{{3, 4}, {1, 2}};
  assert(closest_pair(two).value() == (I{0, 1}));
  assert(farthest_pair(two).value() == (I{0, 1}));
  assert(farthest_pair_on_hull(two).value() == (I{0, 1}));
  const V same(20, P{1, 1});
  auto near = closest_pair(same).value(), far = farthest_pair(same).value();
  assert(near.first < near.second && near.second < 20);
  assert(far.first < far.second && far.second < 20);
  V dup{{2, 2}, {4, 4}, {0, 0}, {2, 2}, {3, 3}};
  assert(closest_pair(dup).value() == (I{0, 3}));
  assert(farthest_pair(dup).value() == (I{1, 2}));
  const auto original = dup;
  const auto n = closest_pair(dup).value(), f = farthest_pair(dup).value();
  assert(n == (I{0, 3}) && f == (I{1, 2}) && dup == original);
  V line;
  for (long long i = -20; i <= 20; ++i) line.emplace_back(i, -i);
  assert(farthest_pair(line).value() == (I{0, 40}));
  const auto q = closest_pair(line).value();
  assert(distance2(line[q.first], line[q.second]) == 2);
  const V square{{0, 0}, {3, 0}, {3, 3}, {0, 3}};
  const auto p = farthest_pair_on_hull(square).value();
  assert(distance2(square[p.first], square[p.second]) == 18);
  std::vector<std::pair<long long, long long>> pairs{{2, 2}, {-1, -1}, {1, 1}, {2, 2}};
  assert(closest_pair(pairs).value() == (I{0, 3}));
  const auto fp = farthest_pair(pairs).value();
  assert(fp.first == 0 || fp.first == 1);
  assert((pairs[fp.first].first - pairs[fp.second].first) *
         (pairs[fp.first].first - pairs[fp.second].first) == 9);
  const auto hp = convex_hull(pairs);
  assert(farthest_pair_on_hull(hp).value() == (I{0, 1}));
  using F = Point<double>;
  const std::vector<F> fl{{0, 0}, {1.5, 0}, {2, 0}, {0, 1}};
  assert(closest_pair(fl).value() == (I{1, 2}));
  assert(farthest_pair(fl).value() == (I{2, 3}));
  std::cerr << "boundary tests all passed!\n";
}

void extreme_tests() {
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  const V p{{lo, lo}, {hi, hi}, {hi, hi - 1}, {lo, lo + 2}};
  assert(closest_pair(p).value() == (I{1, 2}));
  assert(farthest_pair(p).value() == (I{0, 1}));
  const V square{{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}};
  const auto f = farthest_pair_on_hull(square).value();
  assert(compare_distance2(square[f.first], square[f.second], square[0], square[2]) == 0);
  using U = unsigned long long;
  using UP = Point<U>;
  constexpr auto m = std::numeric_limits<U>::max();
  const std::vector<UP> u{{0, 0}, {m, m}, {m, m - 1}, {0, 2}};
  assert(closest_pair(u).value() == (I{1, 2}));
  assert(farthest_pair(u).value() == (I{0, 1}));
  // 16 点以上の分割統治で、全値域の座標差と帯領域比較を通す。
  V wide;
  for (long long i = 0; i < 10; ++i) {
    wide.push_back({lo + i * 2, hi - i * 2});
    wide.push_back({hi - i * 3, lo + i * 3});
  }
  const auto a = closest_pair(wide).value(), b = farthest_pair(wide).value();
  assert(distance2(wide[a.first], wide[a.second]) == 8);
  assert(b == (I{0, 1}));
  std::cerr << "extreme tests all passed!\n";
}

// 狭い座標で、通常の数値外積/二乗距離と全探索で参照を作る。
void check_small(const V& p) {
  auto mn = distance2(p[0], p[1]), mx = mn;
  for (std::size_t i = 0; i < p.size(); ++i) {
    for (std::size_t j = i + 1; j < p.size(); ++j) {
      const auto d = distance2(p[i], p[j]);
      mn = std::min(mn, d);
      mx = std::max(mx, d);
    }
  }
  const auto a = closest_pair(p).value(), b = farthest_pair(p).value();
  assert(a.first >= 0 && a.first < a.second && a.second < static_cast<long long>(p.size()));
  assert(b.first >= 0 && b.first < b.second && b.second < static_cast<long long>(p.size()));
  assert(distance2(p[a.first], p[a.second]) == mn);
  assert(distance2(p[b.first], p[b.second]) == mx);
  auto h = convex_hull(p);
  if (h.size() >= 2) {
    for (std::size_t i = 0; i < h.size(); ++i) {
      const auto c = farthest_pair_on_hull(h).value();
      assert(distance2(h[c.first], h[c.second]) == mx);
      std::rotate(h.begin(), h.begin() + 1, h.end());
    }
  }
}

void randomized_tests() {
  std::mt19937_64 rng(123456);
  for (long long k = 0; k < 500; ++k) {
    V p;
    const auto n = 2 + rng() % 60;
    for (std::size_t i = 0; i < n; ++i) {
      p.emplace_back(static_cast<long long>(rng() % 101) - 50,
                     static_cast<long long>(rng() % 101) - 50);
    }
    check_small(p);
  }
  // 帯の境界に平行・同じ x/同じ y が多数ある場合。
  V grid;
  for (long long i = -10; i <= 10; ++i)
    for (long long j = -10; j <= 10; ++j) grid.emplace_back(i, j);
  std::shuffle(grid.begin(), grid.end(), rng);
  check_small(grid);
  std::cerr << "randomized tests all passed!\n";
}

signed main() {
  distance_compare_tests();
  boundary_tests();
  extreme_tests();
  randomized_tests();
  std::cerr << "point pair tests all passed!\n";
}
