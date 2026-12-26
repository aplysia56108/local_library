#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "data-structure/persistent/persistent-lazysegtree.hpp"

using F = std::pair<long long, long long>;
using S = PersistentLazySegtree<SumMonoid, Action<long long, F,
    [](F f, long long x, std::size_t n) {
      return f.first * x + f.second * static_cast<long long>(n);
    },
    [](F f, F g) -> F { return {f.first * g.first, f.first * g.second + f.second}; }>>;

void test_affine() {
  std::mt19937_64 rng(901);
  for (long long n : {0LL, 1LL, 2LL, 13LL, 64LL, 65LL}) {
    std::vector<S> versions{S(n, 1)};
    std::vector<std::vector<long long>> oracle{std::vector<long long>(n, 1)};
    for (long long i = 0; i < 800; ++i) {
      const auto k = rng() % versions.size();
      auto a = oracle[k];
      auto t = versions[k];
      const long long l = rng() % (n + 1), r = l + rng() % (n - l + 1);
      // 加算・代入の合成は非可換。値の増大は抑える。
      const F f{static_cast<long long>(rng() % 2), static_cast<long long>(rng() % 8)};
      switch (rng() % 4) {
        case 0:
          t = t.all_apply(f);
          for (auto& x : a) x = f.first * x + f.second;
          break;
        case 1:
          if (n) {
            const auto p = rng() % n;
            t = t.set(p, 5);
            a[p] = 5;
          }
          break;
        case 2:
          if (n) {
            const auto p = rng() % n;
            t = t.apply(p, f);
            a[p] = f.first * a[p] + f.second;
          }
          break;
        default:
          t = t.apply(l, r, f);
          for (long long p = l; p < r; ++p) a[p] = f.first * a[p] + f.second;
      }
      versions.push_back(t);
      oracle.push_back(a);
      for (long long j = 0; j < 4; ++j) {
        const auto k = j == 0 ? versions.size() - 1 : rng() % versions.size();
        const auto& seg = versions[k];
        const auto& v = oracle[k];
        for (long long p = 0; p < n; ++p) assert(seg.get(p) == v[p]);
        assert(seg.prod(l, r) == std::accumulate(v.begin() + l, v.begin() + r, 0LL));
        assert(seg.all_prod() == std::accumulate(v.begin(), v.end(), 0LL));
        const long long lim = rng() % 50;
        long long rr = l, ll = r, sum = 0;
        while (rr < n && sum + v[rr] <= lim) sum += v[rr++];
        sum = 0;
        while (ll > 0 && sum + v[ll - 1] <= lim) sum += v[--ll];
        const auto pred = [&](long long x) { return x <= lim; };
        assert(seg.max_right(l, pred) == rr);
        assert(seg.min_left(r, pred) == ll);
      }
    }
  }
  std::cerr << "affine branching tests passed!\n";
}

void test_noncommutative() {
  using T = PersistentLazySegtreeWithOp<std::string, char,
      [](const auto& a, const auto& b) { return a + b; },
      [] { return std::string{}; },
      [](char f, const std::string&, std::size_t n) { return std::string(n, f); },
      [](char f, char) { return f; }>;
  const T a(std::vector<std::string>{"a", "b", "c", "d", "e"});
  const auto b = a.all_apply('x').apply(1, 4, 'y').set(2, "z");
  assert(a.all_prod() == "abcde");
  assert(b.all_prod() == "xyzyx");
  assert(b.max_right(1, [](const auto& x) { return std::string("yzq").starts_with(x); }) == 3);
  assert(b.min_left(4, [](const auto& x) { return std::string("qzy").ends_with(x); }) == 2);
  std::cerr << "noncommutative tests passed!\n";
}

int main() {
  test_affine();
  test_noncommutative();
  std::cerr << "persistent lazysegtree tests all passed!\n";
}
