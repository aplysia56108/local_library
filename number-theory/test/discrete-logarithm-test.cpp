#include <cassert>
#include <iostream>
#include <limits>
#include <vector>

#include "number-theory/discrete-logarithm.hpp"

void test_examples() {
  assert(discrete_logarithm(2, 8, 13) == 3);
  assert(discrete_logarithm(2, 3, 7) == -1);
  assert(discrete_logarithm(4, 4, 7) == 1);
  assert(discrete_logarithm(4, 2, 7) == 2);
  assert(discrete_logarithm(4, 8, 14) == 3);
  assert(discrete_logarithm(2, 4, 8) == 2);
  assert(discrete_logarithm(2, 0, 8) == 3);
  assert(discrete_logarithm(2, 6, 8) == -1);
  assert(discrete_logarithm(6, 6, 12) == 1);
  assert(discrete_logarithm(6, 0, 12) == 2);
  assert(discrete_logarithm(0, 1, 2) == 0);
  assert(discrete_logarithm(0, 0, 2) == 1);
  assert(discrete_logarithm(0, 2, 3) == -1);
  assert(discrete_logarithm(1, 0, 3) == -1);
  assert(discrete_logarithm(1, 1, 3) == 0);
  assert(discrete_logarithm(0, 0, 1) == 0);
  assert(discrete_logarithm(-2, -8, 13) == 3);
  assert(discrete_logarithm(15, 21, 13) == 3);
  std::cerr << "discrete logarithm example tests all passed!\n";
}

void test_exhaustive() {
  for (long long m = 1; m <= 64; ++m) {
    for (long long a = 0; a < m; ++a) {
      std::vector<long long> expected(m, -1);
      long long v = 1 % m;
      for (long long x = 0; expected[v] == -1; ++x) {
        expected[v] = x;
        v = v * a % m;
      }
      for (long long b = 0; b < m; ++b)
        assert(discrete_logarithm(a, b, m) == expected[b]);
    }
  }
  std::cerr << "discrete logarithm exhaustive tests all passed!\n";
}

long long pow_mod_ref(long long a, long long x, long long m) {
  if (x == 0) return 1 % m;
  const auto b = pow_mod_ref(a, x / 2, m);
  const auto c = static_cast<long long>(static_cast<__int128>(b) * b % m);
  return x % 2 ? static_cast<__int128>(c) * a % m : c;
}

void test_large_moduli() {
  // 3 は 998244353 の原始根であり、指数は位数未満。
  constexpr long long p = 998244353;
  for (const long long x : {31595LL, 31596LL, 31597LL, 12345678LL, p - 2})
    assert(discrete_logarithm(3, pow_mod_ref(3, x, p), p) == x);

  // 5 の位数は 2^k を法とすると 2^(k-2) (k >= 3)。
  // 64bit / 128bit 乗算の切り替え境界と giant step を確認する。
  for (const long long mod : {1LL << 32, 1LL << 33}) {
    constexpr long long x = 123456;
    assert(discrete_logarithm(5, pow_mod_ref(5, x, mod), mod) == x);
  }

  // 64bit 乗算の範囲を超える法。q の位数は 3。
  constexpr long long q = 3000000000LL;
  constexpr long long m = q * q + q + 1;
  assert(discrete_logarithm(q, q * q, m) == 2);
  assert(discrete_logarithm(q, 2, m) == -1);

  constexpr long long max = std::numeric_limits<long long>::max();
  constexpr long long min = std::numeric_limits<long long>::min();
  assert(discrete_logarithm(min, -1, max) == 1);
  assert(discrete_logarithm(min, 2, max) == -1);
  assert(discrete_logarithm(max - 1, 2, max) == -1);
  assert(discrete_logarithm(2, 0, 1LL << 62) == 62);
  assert(discrete_logarithm(2, 1LL << 61, 1LL << 62) == 61);
  assert(discrete_logarithm((1LL << 32) - 1, 2, 1LL << 32) == -1);
  std::cerr << "discrete logarithm large modulus tests all passed!\n";
}

signed main() {
  test_examples();
  test_exhaustive();
  test_large_moduli();
  std::cerr << "discrete logarithm tests all passed!\n";
}
