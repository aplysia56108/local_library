#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "data-structure/persistent/persistent-array.hpp"

template <std::size_t B>
void test_array() {
  std::mt19937_64 rng(47 + B);
  assert((PersistentArray<long long, B>().empty()));
  for (long long n : {1LL, 2LL, 7LL, 8LL, 9LL, 31LL, 32LL, 33LL, 65LL, 129LL}) {
    std::vector<long long> v(n, -3);
    std::vector<PersistentArray<long long, B>> versions{PersistentArray<long long, B>(v)};
    std::vector<std::vector<long long>> oracle{v};
    for (long long i = 0; i < 180; ++i) {
      const auto k = rng() % versions.size();
      const long long p = rng() % n;
      const auto x = static_cast<long long>(rng() % 200) - 100;
      versions.push_back(versions[k].set(p, x));
      auto a = oracle[k];
      a[p] = x;
      oracle.push_back(a);
      for (long long j = 0; j < 6; ++j) {
        const auto t = rng() % versions.size();
        assert(versions[t].size() == n);
        for (long long p = 0; p < n; ++p)
          assert(versions[t][p] == oracle[t][p]);
      }
    }
  }
  std::cerr << "array branching tests passed!\n";
}

void test_types() {
  const PersistentArray<bool> a(17, true);
  const auto b = a.set(16, false);
  assert(a.get(16) && !b.get(16));
  const auto x = [] {
    const PersistentArray<std::string> a(100, "old");
    return a.set(99, "new");
  }();
  assert(x[0] == "old" && x[99] == "new");
  std::cerr << "array type/lifetime tests passed!\n";
}

int main() {
  test_array<2>();
  test_array<8>();
  test_array<32>();
  test_types();
  std::cerr << "persistent array tests all passed!\n";
}
