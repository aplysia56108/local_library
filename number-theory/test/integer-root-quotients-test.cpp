#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <set>
#include <vector>

#include "number-theory/enumerate-quotients.hpp"
#include "number-theory/integer-root.hpp"

void test_root() {
  for (long long n = 0; n <= 10000; ++n) {
    for (long long k = 1; k <= 20; ++k) {
      const auto x = kth_root_integer(n, k);
      auto power = [n, k](long long a) {
        __int128 v = 1;
        for (long long i = 0; i < k; ++i) {
          v *= a;
          if (v > n) return false;
        }
        return v <= n;
      };
      assert(power(x) && !power(x + 1));
    }
  }
  using U = unsigned long long;
  const U max = std::numeric_limits<U>::max();
  assert(kth_root_integer(max, 1) == max);
  assert(kth_root_integer(max, 2) == 4294967295ULL);
  assert(kth_root_integer(max, 64) == 1);
  assert(kth_root_integer(1ULL << 63, 63) == 2);
  assert(kth_root_integer(1ULL << 63, 64) == 1);
  const __uint128_t big = ~__uint128_t{0};
  assert(kth_root_integer(big, 2) == max);
  assert(kth_root_integer(__uint128_t{1} << 127, 127) == 2);
  assert(kth_root_integer(big, 128) == 1);
  const __int128 signed_big = (static_cast<__int128>(1) << 126);
  assert(kth_root_integer(signed_big, 2) == (1ULL << 63));
  assert(kth_root_integer(std::numeric_limits<long long>::max(), 2) == 3037000499LL);
  std::cerr << "integer root tests all passed!\n";
}

void test_quotients() {
  for (long long n = 0; n <= 500; ++n) {
    long long l = 1, prev = n + 1;
    std::set<long long> expected;
    for (long long i = 1; i <= n; ++i) expected.insert(n / i);
    const auto ranges = quotient_ranges(n);
    for (const auto& r : ranges) {
      assert(r.l == l && r.q < prev && r.l <= r.r);
      for (long long i = r.l; i <= r.r; ++i) assert(n / i == r.q);
      l = r.r + 1;
      prev = r.q;
    }
    assert(l == n + 1);
    assert(enumerate_quotients(n) ==
           std::vector<long long>(expected.begin(), expected.end()));
  }
  const long long n = 1000000000000LL;
  long long count = 0;
  for_each_quotient_range(n, [&](QuotientRange r) {
    assert(n / r.l == r.q && n / r.r == r.q);
    ++count;
  });
  assert(count == 1999999);
  std::cerr << "quotient ranges tests all passed!\n";
}

signed main() {
  test_root();
  test_quotients();
  std::cerr << "integer root and quotient tests all passed!\n";
}
