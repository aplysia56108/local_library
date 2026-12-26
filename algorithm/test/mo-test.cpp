#include <algorithm>
#include <cassert>
#include <deque>
#include <iostream>
#include <limits>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

#include "algorithm/mo.hpp"

template <MoOrder Order>
void test_empty() {
  const auto unexpected = [](long long) { assert(false); };
  Mo<Order> none(10);
  none.run(unexpected, unexpected, unexpected);

  Mo<Order> empty(0);
  const auto first = empty.add_query(0, 0);
  const auto second = empty.add_query(0, 0);
  assert(first == 0 && second == 1);
  std::vector<bool> seen(2);
  empty.run(unexpected, unexpected, [&](long long id) {
    assert(!seen[id]);
    seen[id] = true;
  });
  assert(seen[0] && seen[1]);

  Mo<Order> one(1);
  one.add_query(0, 1);
  one.add_query(1, 1);
  one.add_query(0, 0);
  long long count = 0;
  const std::vector<long long> expected{1, 0, 0};
  one.run(
      [&](long long i) { assert(i == 0); ++count; },
      [&](long long i) { assert(i == 0); --count; },
      [&](long long id) { assert(count == expected[id]); });
  std::cerr << "Mo empty and boundary tests all passed!\n";
}

template <MoOrder Order>
void test_distinct() {
  const std::vector<long long> a{1, 2, 1, 0, 2, 3, 0};
  const long long n = a.size();
  Mo<Order> mo(n);
  std::vector<std::pair<long long, long long>> ranges;
  for (long long l = 0; l <= n; ++l) {
    for (long long r = n; r >= l; --r) {
      const auto id = mo.add_query(l, r);
      assert(id == static_cast<long long>(ranges.size()));
      ranges.emplace_back(l, r);
    }
  }
  for (long long b : {0LL, 1LL, 2LL, n, n + 1}) {
    if constexpr (Order == MoOrder::Hilbert) {
      if (b != 0) continue;
    }
    // 再実行時には外部の状態を空区間に戻す。
    std::vector<long long> cnt(4), result(ranges.size(), -1);
    std::vector<bool> active(n);
    long long distinct = 0;
    auto add = [&](long long i) {
      assert(!active[i]);
      active[i] = true;
      if (++cnt[a[i]] == 1) ++distinct;
    };
    auto erase = [&](long long i) {
      assert(active[i]);
      active[i] = false;
      if (--cnt[a[i]] == 0) --distinct;
    };
    mo.run(add, erase, [&](long long id) {
      assert(result[id] == -1);
      result[id] = distinct;
      const auto [l, r] = ranges[id];
      for (long long i = 0; i < n; ++i)
        assert(active[i] == (l <= i && i < r));
    }, b);

    for (long long id = 0; id < static_cast<long long>(ranges.size()); ++id) {
      const auto [l, r] = ranges[id];
      std::vector<long long> v(a.begin() + l, a.begin() + r);
      std::sort(v.begin(), v.end());
      assert(result[id] == std::unique(v.begin(), v.end()) - v.begin());
    }
  }
  std::cerr << "Mo distinct tests all passed!\n";
}

template <MoOrder Order>
void test_inversions() {
  std::mt19937_64 rng(123456789);
  for (long long n = 1; n <= 30; ++n) {
    std::vector<long long> a(n);
    for (auto& x : a) x = rng() % 8;
    Mo<Order> mo(n);
    const long long Q = n * 3 + 1;
    std::vector<std::pair<long long, long long>> ranges;
    for (long long i = 0; i < Q; ++i) {
      long long l = rng() % (n + 1), r = rng() % (n + 1);
      if (l > r) std::swap(l, r);
      mo.add_query(l, r);
      ranges.emplace_back(l, r);
    }

    std::deque<long long> active;
    long long inversions = 0;
    std::vector<long long> result(Q, -1);
    auto add_left = [&](long long i) {
      for (auto j : active) inversions += a[i] > a[j];
      active.push_front(i);
    };
    auto add_right = [&](long long i) {
      for (auto j : active) inversions += a[j] > a[i];
      active.push_back(i);
    };
    auto erase_left = [&](long long i) {
      assert(!active.empty() && active.front() == i);
      active.pop_front();
      for (auto j : active) inversions -= a[i] > a[j];
    };
    auto erase_right = [&](long long i) {
      assert(!active.empty() && active.back() == i);
      active.pop_back();
      for (auto j : active) inversions -= a[j] > a[i];
    };

    mo.run(add_left, add_right, erase_left, erase_right, [&](long long id) {
      assert(result[id] == -1);
      result[id] = inversions;
      const auto [l, r] = ranges[id];
      assert(static_cast<long long>(active.size()) == r - l);
      for (long long k = 0; k < r - l; ++k) assert(active[k] == l + k);
    });

    for (long long id = 0; id < Q; ++id) {
      const auto [l, r] = ranges[id];
      long long expected = 0;
      for (long long i = l; i < r; ++i)
        for (long long j = i + 1; j < r; ++j)
          expected += a[i] > a[j];
      assert(result[id] == expected);
    }
  }
  std::cerr << "Mo directional inversion tests all passed!\n";
}


using Range = std::pair<long long, long long>;

__uint128_t moves(const std::vector<Range>& ranges,
                  const std::vector<long long>& order) {
  __uint128_t sum = 0;
  long long l = 0, r = 0;
  std::vector<bool> seen(ranges.size());
  for (auto id : order) {
    assert(0 <= id && id < static_cast<long long>(ranges.size()));
    assert(!seen[id]);
    seen[id] = true;
    const auto [x, y] = ranges[id];
    sum += l < x ? x - l : l - x;
    sum += r < y ? y - r : r - y;
    l = x;
    r = y;
  }
  assert(order.size() == ranges.size());
  return sum;
}

// 再帰版を参照実装とし、LUT版のキーを検証する。
__uint128_t reference_hilbert(std::uint64_t x, std::uint64_t y,
                              long long bits, long long rot = 0) {
  if (bits == 0) return 0;
  const std::uint64_t h = std::uint64_t{1} << (bits - 1);
  long long seg = x < h ? (y < h ? 0 : 3) : (y < h ? 1 : 2);
  seg = (seg + rot) % 4;
  constexpr long long rotate[] = {3, 0, 0, 1};
  const __uint128_t sub = __uint128_t{1} << (2 * (bits - 1));
  const auto key = reference_hilbert(x & (h - 1), y & (h - 1),
                                      bits - 1, (rot + rotate[seg]) % 4);
  return seg * sub + ((seg == 1 || seg == 2) ? key : sub - key - 1);
}

void test_hilbert_key() {
  assert(mo_detail::hilbert_key<std::uint64_t>(0, 0, 0) == 0);
  // 小さな正方形でキーが重複なく全点を覆い、連続点が隣接すること。
  for (long long bits = 1; bits <= 6; ++bits) {
    const long long n = 1LL << bits;
    std::vector<Range> points(n * n, {-1, -1});
    for (long long x = 0; x < n; ++x) {
      for (long long y = 0; y < n; ++y) {
        const auto key = mo_detail::hilbert_key<std::uint64_t>(x, y, bits);
        assert(key < points.size());
        assert(points[key].first == -1);
        points[key] = {x, y};
      }
    }
    for (long long i = 1; i < n * n; ++i) {
      const auto [x, y] = points[i];
      const auto [px, py] = points[i - 1];
      assert(std::abs(x - px) + std::abs(y - py) == 1);
    }
  }
  // 32ビット境界を含む、long long 座標の全ビット幅を参照実装と比較。
  std::mt19937_64 rng(222);
  for (long long bits = 1; bits <= 63; ++bits) {
    const std::uint64_t mask = (std::uint64_t{1} << bits) - 1;
    for (long long i = 0; i < 100; ++i) {
      const auto x = i == 0 ? mask : rng() & mask;
      const auto y = i == 0 ? mask : rng() & mask;
      const auto expected = reference_hilbert(x, y, bits);
      assert(mo_detail::hilbert_key<__uint128_t>(x, y, bits) == expected);
      if (bits <= 32)
        assert(mo_detail::hilbert_key<std::uint64_t>(x, y, bits) == expected);
    }
  }
  std::cerr << "Mo Hilbert key tests all passed!\n";
}

void test_auto_selection() {
  static_assert(std::is_same_v<decltype(Mo(0)), Mo<MoOrder::Auto>>);
  std::mt19937_64 rng(56789);
  bool snake_won = false, hilbert_won = false, tied = false;
  for (long long n = 0; n <= 60; ++n) {
    Mo<MoOrder::Snake> snake(n);
    Mo<MoOrder::Hilbert> hilbert(n);
    Mo automatic(n);
    std::vector<Range> ranges;
    for (long long i = 0; i < 3 * n + 1; ++i) {
      long long l = rng() % (n + 1), r = rng() % (n + 1);
      if (l > r) std::swap(l, r);
      ranges.emplace_back(l, r);
      snake.add_query(l, r);
      hilbert.add_query(l, r);
      automatic.add_query(l, r);
    }
    const auto h = hilbert.query_order();
    const auto hm = moves(ranges, h);
    for (long long b : {0LL, 1LL, 3LL, n + 1}) {
      const auto s = snake.query_order(b);
      const auto a = automatic.query_order(b);
      const auto sm = moves(ranges, s);
      assert(moves(ranges, a) == std::min(sm, hm));
      assert(a == (sm <= hm ? s : h));
      snake_won |= sm < hm;
      hilbert_won |= hm < sm;
      tied |= sm == hm;

      // 実行時の追加・削除回数が事前計算と一致すること。
      __uint128_t actual = 0;
      auto update = [&](long long) { ++actual; };
      std::vector<long long> answered;
      automatic.run(update, update,
                    [&](long long id) { answered.push_back(id); }, b);
      assert(actual == std::min(sm, hm));
      assert(answered == a);
    }
  }
  assert(snake_won && hilbert_won && tied);

  // 実際の端点移動をせず、64ビット・128ビットキーの境界と
  // long long を超える移動回数の比較を確認する。
  const long long max = std::numeric_limits<long long>::max();
  for (long long n : { (1LL << 32) - 1, 1LL << 32, max }) {
    Mo<MoOrder::Snake> snake(n);
    Mo<MoOrder::Hilbert> hilbert(n);
    Mo automatic(n);
    const std::vector<Range> ranges{
        {0, 0}, {0, n}, {n, n}, {n - 1, n}, {1, 1},
        {n / 2, n / 2}, {n / 4, 3 * (n / 4)}, {0, n}};
    for (auto [l, r] : ranges) {
      snake.add_query(l, r);
      hilbert.add_query(l, r);
      automatic.add_query(l, r);
    }
    const auto s = snake.query_order(), h = hilbert.query_order();
    const auto sm = moves(ranges, s), hm = moves(ranges, h);
    if (n == max) assert(sm > static_cast<__uint128_t>(max) &&
                         hm > static_cast<__uint128_t>(max));
    assert(automatic.query_order() == (sm <= hm ? s : h));
  }

  std::cerr << "Mo automatic selection tests all passed!\n";
}

template <MoOrder Order>
void test_mode() {
  test_empty<Order>();
  test_distinct<Order>();
  test_inversions<Order>();
}

signed main() {
  test_mode<MoOrder::Snake>();
  test_mode<MoOrder::Hilbert>();
  test_mode<MoOrder::Auto>();
  test_hilbert_key();
  test_auto_selection();
  std::cerr << "Mo tests all passed!\n";
}
