#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#define int long long
#include "data-structure/wavelet-matrix/wavelet-matrix.hpp"
#include "data-structure/wavelet-matrix/compressed-wavelet-matrix.hpp"
#undef int

namespace {

constexpr auto lo = std::numeric_limits<long long>::min();
constexpr auto hi = std::numeric_limits<long long>::max();

template <class WM>
void check_range(const WM& wm, const std::vector<long long>& a,
                 long long l, long long r, const std::vector<long long>& xs,
                 bool all_k) {
  std::vector<long long> sorted(a.begin() + l, a.begin() + r);
  std::sort(sorted.begin(), sorted.end());
  if (l < r) {
    assert(wm.min(l, r) == sorted.front());
    assert(wm.max(l, r) == sorted.back());
    for (long long k = 0; k < r - l; k += all_k ? 1 : std::max(1LL, (r-l)/3)) {
      assert(wm.kth(l, r, k) == sorted[k]);
      assert(wm.kth_largest(l, r, k) == sorted[r-l-1-k]);
    }
    assert(wm.kth(l, r, r-l-1) == sorted.back());
  }
  for (auto x : xs) {
    const auto lower = std::lower_bound(sorted.begin(), sorted.end(), x);
    const auto upper = std::upper_bound(sorted.begin(), sorted.end(), x);
    assert(wm.count(l, r, x) == upper - lower);
    assert(wm.less(l, r, x) == lower - sorted.begin());
    assert(wm.less_equal(l, r, x) == upper - sorted.begin());
    assert(wm.greater(l, r, x) == sorted.end() - upper);
    assert(wm.greater_equal(l, r, x) == sorted.end() - lower);
    for (auto y : xs) {
      const auto right = std::lower_bound(sorted.begin(), sorted.end(), y);
      assert(wm.freq(l, r, x, y) == (x < y ? right - lower : 0));
    }
  }
}

template <class WM>
void check_access(const WM& wm, const std::vector<long long>& a) {
  assert(wm.size() == static_cast<long long>(a.size()));
  assert(wm.empty() == a.empty());
  for (long long i = 0; i < wm.size(); ++i) assert(wm[i] == a[i]);
}

template <class WM>
void test_small() {
  const std::vector<std::vector<long long>> cases = {
      {}, {0}, {lo}, {hi}, {-8,-8,-8}, {8,8,8},
      {0,1,2,3}, {3,2,1,0}, {-3,5,-3,0,-1,5},
      {lo, hi}, {lo, hi, lo, hi}, {lo, -1, 0, hi},
      {lo, hi, lo+1, hi-1, 0, -1, 1},
      {lo, lo+2, lo+1, lo+2}, {hi, hi-2, hi-1, hi-2}};
  const std::vector<long long> xs = {lo,lo+1,lo+2,-9,-8,-3,-1,0,1,3,5,8,9,hi-2,hi-1,hi};
  check_access(WM(), {});
  check_range(WM(), {}, 0, 0, xs, true);
  for (const auto& a : cases) {
    const WM wm(a);
    check_access(wm, a);
    for (long long l = 0; l <= wm.size(); ++l)
      for (long long r = l; r <= wm.size(); ++r)
        check_range(wm, a, l, r, xs, true);
  }
  std::cerr << "small and full signed-range tests passed!\n";
}

template <class WM>
void test_word_boundaries() {
  for (long long n : {63LL,64LL,65LL,127LL,128LL,129LL,192LL}) {
    std::vector<long long> a(n);
    for (long long i = 0; i < n; ++i) a[i] = (i * 31) % 79 - 40;
    const WM wm(a);
    check_access(wm, a);
    const std::vector<long long> xs = {lo,-41,-40,-1,0,1,39,40,hi};
    for (long long l : {0LL,1LL,63LL,64LL,65LL,127LL,128LL,n}) {
      if (l > n) continue;
      for (long long r : {l,63LL,64LL,65LL,127LL,128LL,n}) {
        if (r < l || r > n) continue;
        check_range(wm, a, l, r, xs, true);
      }
    }
  }
  std::cerr << "word-boundary tests passed!\n";
}

template <class WM>
void test_random() {
  std::mt19937_64 rng(489);
  for (long long t = 0; t < 120; ++t) {
    const long long n = rng() % 160;
    std::vector<long long> a(n);
    for (auto& x : a) {
      switch (t % 5) {
        case 0: x = static_cast<long long>(rng() % 9) - 4; break;
        case 1: x = std::bit_cast<long long>(rng()); break;
        case 2: x = lo + static_cast<long long>(rng() % 100); break;
        case 3: x = hi - static_cast<long long>(rng() % 100); break;
        default: x = -1; break;
      }
    }
    const WM wm(a);
    check_access(wm, a);
    // Queries against the entire range, including both extremes and actual values.
    for (long long q = 0; q < 25; ++q) {
      long long l = rng() % (n+1), r = rng() % (n+1);
      if (l > r) std::swap(l, r);
      std::vector<long long> xs = {lo, hi, -1, 0, std::bit_cast<long long>(rng())};
      if (n) xs.push_back(a[rng() % n]);
      check_range(wm, a, l, r, xs, false);
    }
  }
  std::cerr << "random reference tests passed!\n";
}

}  // namespace

int main() {
  test_small<WaveletMatrix>();
  test_word_boundaries<WaveletMatrix>();
  test_random<WaveletMatrix>();
  test_small<CompressedWaveletMatrix>();
  test_word_boundaries<CompressedWaveletMatrix>();
  test_random<CompressedWaveletMatrix>();
  std::cerr << "WaveletMatrix / CompressedWaveletMatrix all tests passed!\n";
}
