#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "graph/doubling.hpp"

inline std::string concat(std::string a, std::string b) { return a + b; }
inline std::string empty_string() { return {}; }

void test_terminal() {
  const Doubling db({1, 2, -1, -1}, 4);
  assert(db.query(0, 0) == 0);
  assert(db.query(0, 2) == 2);
  assert(db.query(0, 3) == -1);
  assert(db.query(0, 15) == -1);
  assert(db.query(-1, 0) == -1);
  assert(db.query(-1, 15) == -1);

  const SumDoubling sum({1, 2, -1, -1}, {3, 5, 99, 99}, 4);
  const auto always = [](long long) { return true; };
  assert(sum.prod(0, 0) == 0);
  assert(sum.prod(0, 1) == 3);
  assert(sum.prod(0, 2) == 8);
  assert(sum.prod(0, 15) == 8);
  assert(sum.prod(2, 15) == 0);
  assert(sum.prod(-1, 15) == 0);
  assert(sum.max_right(0, always) == 2);
  assert(sum.max_right(0, always, 1LL) == 1);
  assert(sum.max_right(2, always) == 0);
  assert(sum.max_right(-1, always) == 0);
  assert(sum.max_right(0, [](long long x) { return x <= 3; }) == 1);
}

void test_noncommutative() {
  const DoublingWithOp<std::string, concat, empty_string> db(
      {1, 2, 0}, {"a", "b", "c"}, 5);
  assert(db.prod(1, 0).empty());
  assert(db.prod(1, 7) == "bcabcab");
  const std::string target = "bcabx";
  assert(db.max_right(1, [&](const std::string& s) {
    return target.starts_with(s);
  }) == 4);
}

void test_limits() {
  const SumDoubling small({0}, {0}, 1);
  const auto always = [](long long) { return true; };
  assert(small.max_right(0, always) == 1);
  assert(small.max_right(0, always, 0LL) == 0);
  const SumDoubling wide({0}, {0}, 128);
  using U128 = __uint128_t;
  using I128 = __int128_t;
  const U128 max = ~U128{0};
  assert(wide.max_right(0, always, max) == max);
  const I128 signed_limit = (I128{1} << 126) + 17;
  assert(wide.max_right(0, always, signed_limit) == signed_limit);
  assert(wide.prod(0, max) == 0);
  assert(wide.query(0, max) == 0);
  const SumDoubling bounded({0}, {1}, 8);
  assert(bounded.max_right(0, always, 1000LL) == 255);
  assert(bounded.max_right(0, [](long long x) { return x <= 120; },
                           100LL) == 100);
  assert(bounded.max_right(0, [](long long x) { return x <= 120; },
                           200LL) == 120);
}

void test_random() {
  std::mt19937_64 rng(20261213);
  for (long long n = 1; n <= 30; ++n) {
    for (long long trial = 0; trial < 8; ++trial) {
      std::vector<long long> next(n), value(n);
      for (long long i = 0; i < n; ++i) {
        next[i] = static_cast<long long>(rng() % (n + 1)) - 1;
        value[i] = rng() % 10;
      }
      const SumDoubling db(next, value, 7);
      for (long long s = 0; s < n; ++s) {
        long long v = s, sum = 0;
        for (long long k = 0; k < 128; ++k) {
          assert(db.query(s, k) == v);
          assert(db.prod(s, k) == sum);
          if (v != -1) {
            if (next[v] != -1) sum += value[v];
            v = next[v];
          }
        }
        for (long long trial2 = 0; trial2 < 10; ++trial2) {
          const long long limit = rng() % 128;
          const long long threshold = rng() % 300;
          long long k = 0;
          v = s;
          sum = 0;
          while (k < limit && next[v] != -1 &&
                 sum + value[v] <= threshold) {
            sum += value[v];
            v = next[v];
            ++k;
          }
          assert(db.max_right(s, [&](long long x) {
            return x <= threshold;
          }, limit) == k);
        }
      }
    }
  }
}

void test_common_monoid() {
  const DoublingMonoid<SumMonoid> sum({1, 0}, {3, 5}, 4);
  assert(sum.prod(0, 3) == 11);
  const MinDoubling min({1, 0}, {3, 5}, 4);
  assert(min.prod(1, 3) == 3);
  const MaxDoubling max({1, 0}, {3, 5}, 4);
  assert(max.prod(0, 3) == 5);
  const GcdDoubling gcd({1, 0}, {6, 9}, 4);
  assert(gcd.prod(0, 3) == 3);

  const DoublingWithOp<long long,
                       [](long long a, long long b) { return a + b; },
                       [] { return 0LL; }> custom({1, -1}, {7, 99}, 4);
  assert(custom.prod(0, 15) == 7);
  assert(custom.max_right(0, [](long long x) { return x <= 7; }) == 1);
}

int main() {
  test_common_monoid();
  test_terminal();
  test_noncommutative();
  test_limits();
  test_random();
  std::cerr << "doubling monoid tests passed!\n";
}
