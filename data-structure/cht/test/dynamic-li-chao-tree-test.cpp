#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <optional>
#include <random>
#include <vector>

#include "data-structure/cht/dynamic-li-chao-tree.hpp"

template <bool Min>
inline void basic_test() {
  DynamicLiChaoTree<long long, Min> cht(-5, 6);
  const auto& c = cht;
  assert(!c.query(-5) && !c.query(5));
  cht.add_segment(-5, -5, 0, 0);
  assert(!c.query(-5));
  cht.add_segment(-2, 3, 1, 2);
  assert(!c.query(-3) && !c.query(3));
  assert(c.query(-2) == 0 && c.query(2) == 4);
  cht.add_line(0, 3);
  assert(c.query(-5) == 3 && c.query(5) == 3);
  assert(c.query(-2) == (Min ? 0 : 3));
  assert(c.query(2) == (Min ? 3 : 4));

  cht.add_line(0, 3);  // 重複
  cht.add_line(0, 4);  // 平行
  cht.add_line(0, 2);
  assert(c.query(5) == (Min ? 2 : 4));
  cht.add_segment(5, 6, 0, Min ? -100 : 100);
  assert(c.query(5) == (Min ? -100 : 100));
  assert(c.query(4) == (Min ? 2 : 4));
  cht.clear();
  assert(!c.query(0));
  cht.add_line(0, std::numeric_limits<long long>::min());
  assert(c.query(0) == std::numeric_limits<long long>::min());
  cht.clear();
  cht.add_line(0, std::numeric_limits<long long>::max());
  assert(c.query(0) == std::numeric_limits<long long>::max());

  DynamicLiChaoTree<long long, Min> one(-7, -6);
  one.add_segment(-7, -6, 0, 3);
  one.add_line(0, 4);
  assert(one.query(-7) == (Min ? 3 : 4));
  std::cerr << "basic tests passed!\n";
}

template <bool Min>
inline void random_test() {
  struct Segment { long long l, r, a, b; };
  std::mt19937_64 rng(20261226);
  for (long long t = 0; t < 30; ++t) {
    const long long xmin = -30, xmax = xmin + 1 + static_cast<long long>(rng() % 70);
    DynamicLiChaoTree<long long, Min> cht(xmin, xmax);
    if (t % 2 == 0) cht.reserve(100);
    std::vector<Segment> segs;
    auto check = [&](long long x) {
      std::optional<long long> ans;
      for (const auto& s : segs) {
        if (s.l <= x && x < s.r) {
          const auto y = s.a * x + s.b;
          if (!ans || (Min ? y < *ans : y > *ans)) ans = y;
        }
      }
      assert(cht.query(x) == ans);
    };
    for (long long i = 0; i < 300; ++i) {
      const long long a = static_cast<long long>(rng() % 41) - 20;
      const long long b = static_cast<long long>(rng() % 101) - 50;
      long long l = xmin + static_cast<long long>(rng() % (xmax - xmin + 1));
      long long r = xmin + static_cast<long long>(rng() % (xmax - xmin + 1));
      if (l > r) std::swap(l, r);
      switch (rng() % 5) {
        case 0:
          cht.add_line(a, b);
          segs.push_back({xmin, xmax, a, b});
          break;
        case 1:
        case 2:
          cht.add_segment(l, r, a, b);
          segs.push_back({l, r, a, b});
          break;
        case 3:
          check(xmin + static_cast<long long>(rng() % (xmax - xmin)));
          break;
        default:
          for (auto x = xmin; x < xmax; ++x) check(x);
          break;
      }
      check(xmin);
      check(xmax - 1);
    }
    for (auto x = xmin; x < xmax; ++x) check(x);
  }
  std::cerr << "random tests passed!\n";
}

template <bool Min>
inline void wide_test() {
  using T = __int128_t;
  const auto lo = std::numeric_limits<long long>::min();
  const auto hi = std::numeric_limits<long long>::max();
  DynamicLiChaoTree<T, Min> cht(lo, hi);
  cht.add_segment(lo, lo + 1, 1, 0);
  cht.add_segment(hi - 1, hi, -1, 0);
  assert(cht.query(lo) == T(lo));
  assert(cht.query(hi - 1) == -T(hi - 1));
  assert(!cht.query(0));
  cht.clear();
  cht.add_line(hi, lo);
  cht.add_line(lo, hi);
  for (auto x : {lo, lo + 1, -1LL, 0LL, 1LL, hi - 1}) {
    const auto a = T(hi) * x + lo, b = T(lo) * x + hi;
    assert(cht.query(x) == (Min ? std::min(a, b) : std::max(a, b)));
  }
  std::cerr << "wide tests passed!\n";
}

signed main() {
  basic_test<true>();
  basic_test<false>();
  random_test<true>();
  random_test<false>();
  wide_test<true>();
  wide_test<false>();
  std::cerr << "Dynamic Li Chao Tree tests all passed!\n";
}
