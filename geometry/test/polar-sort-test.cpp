#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "geometry/polar-sort.hpp"

using P = Point<>;
using V = std::vector<P>;
using O = PolarOrder;

void order_tests() {
  const V signed_expected{{-2, -1}, {-1, -1}, {0, -1}, {1, -1},
                          {0, 0}, {1, 0}, {2, 0}, {2, 0}, {1, 1},
                          {2, 2}, {0, 1}, {-1, 1}, {-1, 0}, {-2, 0}};
  auto points = signed_expected;
  std::mt19937_64 rng(123);
  std::shuffle(points.begin(), points.end(), rng);
  polar_sort<O::Signed, true>(points);
  assert(points == signed_expected);

  auto unsigned_expected = signed_expected;
  std::rotate(unsigned_expected.begin(), unsigned_expected.begin() + 4,
              unsigned_expected.end());
  polar_sort<O::Unsigned, true>(points);
  assert(points == unsigned_expected);

  // 任意中心。座標を移動しても順序は変わらない。
  const P center{5, -7};
  auto moved = signed_expected;
  for (auto& p : moved) p += center;
  std::shuffle(moved.begin(), moved.end(), rng);
  polar_sort<O::Signed, true>(moved, center);
  for (auto& p : moved) p -= center;
  assert(moved == signed_expected);

  using Pair = std::pair<long long, long long>;
  std::vector<Pair> pairs;
  for (auto p : signed_expected) pairs.push_back(p.val());
  std::shuffle(pairs.begin(), pairs.end(), rng);
  polar_sort<O::Signed, true>(pairs);
  for (std::size_t i = 0; i < pairs.size(); ++i)
    assert(pairs[i] == signed_expected[i].val());

  V empty;
  polar_sort(empty);
  assert(empty.empty());
  V single{{1, 1}};
  polar_sort(single);
  assert(single == (V{{1, 1}}));
  std::cerr << "order tests all passed!\n";
}

void comparator_tests() {
  constexpr PolarLess<> less{};
  static_assert(less(P{-1, -1}, P{0, -1}));
  static_assert(less(P{0, -1}, P{0, 0}));
  static_assert(!less(P{0, 0}, P{1, 0}) && !less(P{1, 0}, P{0, 0}));
  static_assert(!less(P{1, 1}, P{2, 2}) && !less(P{2, 2}, P{1, 1}));
  static_assert(less(P{1, 0}, P{1, 1}));
  static_assert(less(P{-1, 1}, P{-1, 0}));
  static_assert(!less(P{-1, 0}, P{-1, -1}));
  constexpr PolarLess<long long, O::Unsigned, true> near_less{};
  static_assert(near_less(P{0, 0}, P{1, 0}));
  static_assert(near_less(P{1, 1}, P{2, 2}));
  static_assert(near_less(P{-1, -1}, P{-2, -2}));
  static_assert(near_less(P{0, -1}, P{0, -2}));
  static_assert(near_less(P{-1, 0}, P{-2, 0}));
  static_assert(near_less(P{-1, 0}, P{0, -1}));

  // 比較関数の厳密弱順序性を小格子の全組で確認。
  V points;
  for (long long x = -2; x <= 2; ++x)
    for (long long y = -2; y <= 2; ++y) points.emplace_back(x, y);
  const auto test = [&](auto cmp) {
    const auto equivalent = [&](P a, P b) { return !cmp(a, b) && !cmp(b, a); };
    for (auto a : points) {
      assert(!cmp(a, a));
      for (auto b : points) {
        if (cmp(a, b)) assert(!cmp(b, a));
        for (auto c : points) {
          if (cmp(a, b) && cmp(b, c)) assert(cmp(a, c));
          if (equivalent(a, b) && equivalent(b, c)) assert(equivalent(a, c));
        }
      }
    }
  };
  test(PolarLess<>{{1, 1}});
  test(PolarLess<long long, O::Unsigned>{{1, 1}});
  test(PolarLess<long long, O::Signed, true>{{1, 1}});
  test(PolarLess<long long, O::Unsigned, true>{{1, 1}});
  std::cerr << "comparator tests all passed!\n";
}

void extreme_tests() {
  constexpr auto lo = std::numeric_limits<long long>::min();
  constexpr auto hi = std::numeric_limits<long long>::max();
  constexpr PolarLess<long long, O::Signed> less{{lo, lo}};
  // 外積の符号が 1 の巨大な積の差となる、ほぼ同方向の 2 点。
  static_assert(less(P{hi - 1, hi - 2}, P{hi, hi - 1}));
  static_assert(!less(P{hi, hi - 1}, P{hi - 1, hi - 2}));
  constexpr PolarLess<long long, O::Signed, true> near_less{{lo, lo}};
  static_assert(near_less(P{hi - 1, hi - 1}, P{hi, hi}));
  static_assert(near_less(P{lo, lo}, P{hi, lo}));
  constexpr PolarLess<long long, O::Unsigned, true> reverse_near{{hi, hi}};
  static_assert(reverse_near(P{0, 0}, P{lo, lo}));
  static_assert(reverse_near(P{hi, hi - 1}, P{hi, lo}));

  constexpr PolarLess<> zero{};
  static_assert(zero(P{lo, lo}, P{hi, lo}));
  static_assert(zero(P{hi, hi}, P{lo, hi}));
  static_assert(zero(P{hi, hi - 1}, P{hi - 1, hi}));
  using Small = Point<short>;
  constexpr PolarLess<short> sm{{-32768, -32768}};
  static_assert(sm(Small{32766, 32765}, Small{32767, 32766}));

  using U = unsigned long long;
  using UP = Point<U>;
  constexpr auto m = std::numeric_limits<U>::max();
  constexpr PolarLess<U> uless{};
  static_assert(uless(UP{m - 1, m - 2}, UP{m, m - 1}));
  constexpr PolarLess<U, O::Signed, true> ucenter{{m, m}};
  static_assert(ucenter(UP{1, 1}, UP{0, 0}));
  static_assert(ucenter(UP{0, 0}, UP{m, 0}));
  std::vector<UP> u{{m, m}, {m, 0}, {0, m}, {1, 1}, {0, 0}};
  polar_sort<O::Signed, true>(u);
  assert((u == std::vector<UP>{{0, 0}, {m, 0}, {1, 1}, {m, m}, {0, m}}));
  std::cerr << "extreme tests all passed!\n";
}

void randomized_tests() {
  std::mt19937_64 rng(9876);
  const auto coord = [&]() { return static_cast<long long>(rng() % 81) - 40; };
  for (long long i = 0; i < 50; ++i) {
    const P center{coord(), coord()};
    V p;
    for (long long j = 0; j < 300; ++j) p.emplace_back(coord(), coord());
    p.push_back(center);
    const auto angle = [&](P a, bool unsigned_order) {
      const auto x = a.x - center.x, y = a.y - center.y;
      const auto a0 = std::atan2(static_cast<long double>(y),
                                 static_cast<long double>(x));
      return unsigned_order && a0 < 0 ? a0 + 2 * std::acos(-1.0L) : a0;
    };
    for (bool unsigned_order : {false, true}) {
      auto sorted = p;
      if (unsigned_order) polar_sort<O::Unsigned, true>(sorted, center);
      else polar_sort<O::Signed, true>(sorted, center);
      for (std::size_t j = 1; j < sorted.size(); ++j) {
        const auto a = angle(sorted[j - 1], unsigned_order);
        const auto b = angle(sorted[j], unsigned_order);
        assert(a <= b + 1e-15L);
        if (std::abs(a - b) < 1e-15L) {
          assert(distance2(sorted[j - 1], center) <= distance2(sorted[j], center));
        }
      }
      std::sort(sorted.begin(), sorted.end());
      auto expected = p;
      std::sort(expected.begin(), expected.end());
      assert(sorted == expected);
    }
  }
  std::cerr << "randomized tests all passed!\n";
}

void floating_tests() {
  using F = Point<long double>;
  using FV = std::vector<F>;
  const FV expected{{-1, -1}, {0, 0}, {1, 0}, {2, 0}, {1, 1},
                    {2, 2}, {0, 1}, {-1, -0.0L}};
  auto p = expected;
  std::reverse(p.begin(), p.end());
  polar_sort<O::Signed, true>(p);
  assert(p == expected);
  polar_sort<O::Unsigned, true>(p);
  auto unsigned_expected = expected;
  std::rotate(unsigned_expected.begin(), unsigned_expected.begin() + 1,
              unsigned_expected.end());
  assert(p == unsigned_expected);
  const PolarLess<long double> less{};
  assert(!less(F{0, 0}, F{2, 0}) && !less(F{2, 0}, F{0, 0}));
  assert(less(F{-1, 1}, F{-1, -0.0L}));
  std::cerr << "floating tests all passed!\n";
}

signed main() {
  order_tests();
  comparator_tests();
  extreme_tests();
  randomized_tests();
  floating_tests();
  std::cerr << "polar sort tests all passed!\n";
}
