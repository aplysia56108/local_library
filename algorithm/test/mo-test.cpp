#include <algorithm>
#include <cassert>
#include <deque>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

#include "algorithm/mo.hpp"

void test_empty() {
  const auto unexpected = [](long long) { assert(false); };
  Mo none(10);
  none.run(unexpected, unexpected, unexpected);

  Mo empty(0);
  const auto first = empty.add_query(0, 0);
  const auto second = empty.add_query(0, 0);
  assert(first == 0 && second == 1);
  std::vector<bool> seen(2);
  empty.run(unexpected, unexpected, [&](long long id) {
    assert(!seen[id]);
    seen[id] = true;
  });
  assert(seen[0] && seen[1]);

  Mo one(1);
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

void test_distinct() {
  const std::vector<long long> a{1, 2, 1, 0, 2, 3, 0};
  const long long n = a.size();
  Mo mo(n);
  std::vector<std::pair<long long, long long>> ranges;
  for (long long l = 0; l <= n; ++l) {
    for (long long r = n; r >= l; --r) {
      const auto id = mo.add_query(l, r);
      assert(id == static_cast<long long>(ranges.size()));
      ranges.emplace_back(l, r);
    }
  }
  for (long long b : {0LL, 1LL, 2LL, n, n + 1}) {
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

void test_inversions() {
  std::mt19937_64 rng(123456789);
  for (long long n = 1; n <= 30; ++n) {
    std::vector<long long> a(n);
    for (auto& x : a) x = rng() % 8;
    Mo mo(n);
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

signed main() {
  test_empty();
  test_distinct();
  test_inversions();
  std::cerr << "Mo tests all passed!\n";
}
