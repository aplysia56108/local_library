#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "graph/doubling.hpp"

void test_basic() {
  const Doubling db({1, 2, 3, 4, 4}, 4);
  for (long long s = 0; s < 5; ++s) {
    for (long long k = 0; k < 16; ++k) {
      assert(db.query(s, k) == (s + k < 4 ? s + k : 4));
    }
  }

  const Doubling single({0}, 1);
  assert(single.query(0, 0) == 0);
  assert(single.query(0, 1) == 0);

  const Doubling empty(std::vector<long long>{});
}

void test_large_moves() {
  const Doubling db({1, 2, 3, 4, 0});
  const auto signed_max = std::numeric_limits<long long>::max();
  const auto unsigned_max = std::numeric_limits<unsigned long long>::max();
  for (long long s = 0; s < 5; ++s) {
    assert(db.query(s, signed_max) == (s + signed_max % 5) % 5);
    assert(db.query(s, 1ULL << 63) == (s + (1ULL << 63) % 5) % 5);
    assert(db.query(s, unsigned_max) == (s + unsigned_max % 5) % 5);
  }

  using U128 = __uint128_t;
  using I128 = __int128_t;
  const Doubling wide({1, 2, 3, 4, 0}, 128);
  const U128 moves[] = {U128{1} << 64, U128{1} << 127,
                        (U128{1} << 100) + 12345, ~U128{0}};
  for (long long s = 0; s < 5; ++s) {
    for (U128 k : moves) {
      assert(wide.query(s, k) == (s + k % 5) % 5);
    }
    const I128 k = (I128{1} << 126) + 17;
    assert(wide.query(s, k) == (s + k % 5) % 5);
  }
}

void test_random() {
  std::mt19937_64 rng(123456789);
  for (long long n = 1; n <= 50; ++n) {
    for (long long trial = 0; trial < 5; ++trial) {
      std::vector<long long> next(n);
      for (auto& v : next) v = rng() % n;
      const Doubling db(next, 8);
      for (long long s = 0; s < n; ++s) {
        long long expected = s;
        for (long long k = 0; k < 256; ++k) {
          assert(db.query(s, k) == expected);
          expected = next[expected];
        }
      }
    }
  }
}

int main() {
  test_basic();
  test_large_moves();
  test_random();
  std::cerr << "doubling tests passed!\n";
}
