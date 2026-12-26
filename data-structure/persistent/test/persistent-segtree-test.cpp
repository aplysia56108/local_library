#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "data-structure/persistent/persistent-segtree.hpp"

void test_sum() {
  std::mt19937_64 rng(42);
  for (long long n : {0LL, 1LL, 2LL, 17LL, 65LL}) {
    std::vector<PersistentSumSegtree> versions{PersistentSumSegtree(n, 2)};
    std::vector<std::vector<long long>> oracle{std::vector<long long>(n, 2)};
    for (long long i = 0; i < 500; ++i) {
      const auto k = rng() % versions.size();
      if (n) {
        const long long p = rng() % n, x = rng() % 20;
        versions.push_back(versions[k].set(p, x));
        auto a = oracle[k];
        a[p] = x;
        oracle.push_back(a);
      }
      const auto t = rng() % versions.size();
      const auto& seg = versions[t];
      const auto& a = oracle[t];
      const long long l = rng() % (n + 1), r = l + rng() % (n - l + 1);
      assert(seg.prod(l, r) == std::accumulate(a.begin() + l, a.begin() + r, 0LL));
      assert(seg.all_prod() == std::accumulate(a.begin(), a.end(), 0LL));
      if (n) assert(seg.get(n - 1) == a.back());
      const long long lim = rng() % 100;
      long long rr = l, ll = r, sum = 0;
      while (rr < n && sum + a[rr] <= lim) sum += a[rr++];
      sum = 0;
      while (ll > 0 && sum + a[ll - 1] <= lim) sum += a[--ll];
      const auto f = [&](long long x) { return x <= lim; };
      assert(seg.max_right(l, f) == rr);
      assert(seg.min_left(r, f) == ll);
    }
  }
  std::cerr << "sum tests passed!\n";
}

void test_noncommutative() {
  using S = PersistentSegtreeWithOp<std::string,
      [](const auto& a, const auto& b) { return a + b; },
      [] { return std::string{}; }>;
  const S a(std::vector<std::string>{"a", "b", "c", "d", "e"});
  const auto b = a.set(1, "X");
  assert(a.all_prod() == "abcde" && b.all_prod() == "aXcde");
  assert(b.prod(1, 4) == "Xcd");
  assert(b.max_right(1, [](const auto& x) { return std::string("XcY").starts_with(x); }) == 3);
  assert(b.min_left(4, [](const auto& x) { return std::string("Ycd").ends_with(x); }) == 2);
  std::cerr << "noncommutative tests passed!\n";
}

int main() {
  test_sum();
  test_noncommutative();
  std::cerr << "persistent segtree tests all passed!\n";
}
