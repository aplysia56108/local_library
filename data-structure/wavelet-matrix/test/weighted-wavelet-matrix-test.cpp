#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

#include "data-structure/wavelet-matrix/weighted-wavelet-matrix.hpp"

using ll = long long;

template <class W>
void check(const std::vector<ll>& a, const std::vector<W>& w,
           const WeightedWaveletMatrix<W>& wm) {
  const ll n = a.size();
  assert(wm.size() == n && wm.empty() == a.empty());
  for (ll i = 0; i < n; ++i) assert(wm[i] == a[i]);
  const ll lo = std::numeric_limits<ll>::min(), hi = std::numeric_limits<ll>::max();
  for (ll l = 0; l <= n; ++l)
    for (ll r = l; r <= n; ++r) {
      std::vector<ll> idx(r - l);
      std::iota(idx.begin(), idx.end(), l);
      std::stable_sort(idx.begin(), idx.end(), [&](ll i, ll j) {return a[i] < a[j];});
      W total{};
      for (ll i : idx) total = total + w[i];
      assert(wm.sum(l, r) == total);
      W prefix{}, suffix{};
      for (ll k = 0; k <= r - l; ++k) {
        assert(wm.sum_smallest(l, r, k) == prefix);
        assert(wm.sum_largest(l, r, k) == suffix);
        if (k == r - l) break;
        assert(wm.kth(l, r, k) == a[idx[k]]);
        assert(wm.kth_largest(l, r, k) == a[idx[r - l - 1 - k]]);
        prefix = prefix + w[idx[k]];
        suffix = suffix + w[idx[r - l - 1 - k]];
      }
      for (ll x : {lo, -5LL, -1LL, 0LL, 1LL, 5LL, hi}) {
        W less{}, le{};
        ll cnt = 0;
        for (ll i : idx) {
          if (a[i] < x) less = less + w[i];
          if (a[i] <= x) le = le + w[i];
          if (a[i] == x) ++cnt;
        }
        assert(wm.sum_less(l, r, x) == less);
        assert(wm.sum_less_equal(l, r, x) == le);
        assert(wm.count(l, r, x) == cnt);
        for (ll y : {lo, -1LL, 1LL, hi}) {
          W range{};
          for (ll i : idx)
            if (x <= a[i] && a[i] < y) range = range + w[i];
          assert(wm.sum_range(l, r, x, y) == range);
        }
      }
    }
}

signed main() {
  check<ll>({}, {}, WeightedWaveletMatrix<>());
  for (const std::vector<ll>& a : std::vector<std::vector<ll>>{
      {}, {2}, {1,1,1,1}, {-5,0,3,-2,3}, {std::numeric_limits<ll>::min(), std::numeric_limits<ll>::max(), std::numeric_limits<ll>::min()}}) {
    std::vector<ll> w(a.size());
    for (ll i = 0; i < static_cast<ll>(a.size()); ++i) w[i] = i - 2;
    check(a, w, WeightedWaveletMatrix<>(a, w));
  }
  std::vector<ll> extreme{std::numeric_limits<ll>::min(), std::numeric_limits<ll>::max(), std::numeric_limits<ll>::max()};
  std::vector<__int128> wide(extreme.begin(), extreme.end());
  check(extreme, wide, WeightedWaveletMatrix<__int128>(extreme));
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 50; ++t) {
    std::vector<ll> a(rng() % 25), w(a.size());
    for (auto& x : a) x = static_cast<ll>(rng() % 11) - 5;
    for (auto& x : w) x = static_cast<ll>(rng() % 31) - 15;
    check(a, w, WeightedWaveletMatrix<>(a, w));
    check(a, a, WeightedWaveletMatrix<>(a));
  }
  std::vector<ll> a(129), w(129);
  for (ll i = 0; i < 129; ++i) { a[i] = i % 13 - 6; w[i] = i - 64; }
  check(a, w, WeightedWaveletMatrix<>(a, w));
  std::cerr << "Weighted Wavelet Matrix tests all passed!\n";
}
