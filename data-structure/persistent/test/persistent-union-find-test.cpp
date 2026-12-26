#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

#include "data-structure/persistent/persistent-union-find.hpp"

void test_union_find() {
  constexpr long long n = 37;
  std::mt19937_64 rng(175);
  std::vector<PersistentUnionFind<>> versions{PersistentUnionFind<>(n)};
  std::vector<long long> initial(n);
  std::iota(initial.begin(), initial.end(), 0LL);
  std::vector<std::vector<long long>> oracle{initial};
  for (long long i = 0; i < 800; ++i) {
    const auto k = rng() % versions.size();
    const auto p = rng() % n, q = rng() % n;
    versions.push_back(versions[k].merge(p, q));
    auto a = oracle[k];
    const auto from = a[q], to = a[p];
    for (auto& x : a) if (x == from) x = to;
    oracle.push_back(a);
    for (long long j = 0; j < 5; ++j) {
      const auto t = rng() % versions.size();
      const auto& u = versions[t];
      const auto& b = oracle[t];
      std::vector<long long> sizes(n);
      for (const auto x : b) ++sizes[x];
      long long c = 0;
      for (const auto x : sizes) c += x > 0;
      assert(u.component_count() == c);
      for (long long x = 0; x < n; ++x) {
        assert(u.size(x) == sizes[b[x]]);
        assert(u.same(x, u.leader(x)));
        for (long long y = 0; y < n; ++y)
          assert(u.same(x, y) == (b[x] == b[y]));
      }
    }
  }
  const PersistentUnionFind<> empty;
  assert(empty.size() == 0 && empty.component_count() == 0);
  const PersistentUnionFind<> one(1);
  assert(one.merge(0, 0).size(0) == 1);
  std::cerr << "persistent union find tests passed!\n";
}

int main() {
  test_union_find();
  std::cerr << "all tests passed!\n";
}
