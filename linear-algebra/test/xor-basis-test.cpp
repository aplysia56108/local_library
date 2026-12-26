#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>
#include "linear-algebra/xor-basis.hpp"

using U = unsigned long long;
using ll = long long;

void check(const std::vector<U>& a) {
  XorBasis<U, 8> basis;
  std::vector<bool> span(256);
  span[0] = true;
  for (U x : a) {
    assert(basis.insert(x) == !span[x]);
    auto old = span;
    for (U y = 0; y < 256; ++y) if (old[y]) span[x ^ y] = true;
  }
  std::vector<U> values;
  for (U x = 0; x < 256; ++x) {
    assert(basis.contains(x) == span[x]);
    if (span[x]) values.push_back(x);
  }
  assert(values.size() == (1ULL << basis.rank()));
  const auto reduced = basis.reduced_basis();
  assert(reduced.size() == static_cast<std::size_t>(basis.rank()));
  for (U k = 0; k < values.size(); ++k) {
    U x = 0;
    for (ll i = 0; i < basis.rank(); ++i)
      if ((k >> i) & 1ULL) x ^= reduced[i];
    assert(x == values[k]);
  }
  for (U x = 0; x < 300; ++x) {
    U lo = x, hi = x;
    for (U y : values) {
      lo = std::min(lo, x ^ y);
      hi = std::max(hi, x ^ y);
    }
    assert(basis.min_xor(x) == lo && basis.max_xor(x) == hi);
  }
}

signed main() {
  check({});
  check({0,0,0});
  check({1,2,3,4,7,255});
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 100; ++t) {
    std::vector<U> v(rng() % 12);
    for (U& x : v) x = rng() % 256;
    check(v);
  }
  XorBasis<> full;
  for (ll i = 0; i < 64; ++i) assert(full.insert(1ULL << i));
  assert(full.rank() == 64);
  assert(full.max_xor() == std::numeric_limits<U>::max());
  assert(full.min_xor(std::numeric_limits<U>::max()) == 0);
  XorBasis<__uint128_t> wide;
  assert(wide.insert(__uint128_t{1} << 127));
  assert(wide.contains(__uint128_t{1} << 127));
  std::cerr << "Xor basis tests all passed!\n";
}
