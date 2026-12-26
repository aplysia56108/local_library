#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "algorithm/lis.hpp"
#include "algorithm/inversion-count.hpp"

using ll = long long;

template <class Compare>
void check_lis(const std::vector<ll>& a, bool strict, Compare comp) {
  const auto ans = lis(a, strict, comp);
  const ll n = a.size();
  auto ordered = [&](ll x, ll y) { return strict ? comp(x, y) : !comp(y, x); };
  std::vector<ll> dp(n, 1);
  ll best = 0;
  for (ll i = 0; i < n; ++i) {
    for (ll j = 0; j < i; ++j)
      if (ordered(a[j], a[i])) dp[i] = std::max(dp[i], dp[j] + 1);
    best = std::max(best, dp[i]);
  }
  assert(ans.ending_length == dp && ans.length() == best);
  for (ll i = 0; i < best; ++i) {
    assert(0 <= ans.indices[i] && ans.indices[i] < n);
    if (i > 0) {
      assert(ans.indices[i - 1] < ans.indices[i]);
      assert(ordered(a[ans.indices[i - 1]], a[ans.indices[i]]));
    }
  }
}

void check(const std::vector<ll>& a) {
  check_lis(a, true, std::less<ll>{});
  check_lis(a, false, std::less<ll>{});
  check_lis(a, true, std::greater<ll>{});
  check_lis(a, false, std::greater<ll>{});
  ll inversions = 0;
  for (ll i = 0; i < static_cast<ll>(a.size()); ++i)
    for (ll j = 0; j < i; ++j)
      inversions += a[j] > a[i];
  assert(inversion_count(a) == inversions);
}

signed main() {
  check({});
  check({0});
  check({3,3,3,3});
  check({1,2,3,4});
  check({4,3,2,1});
  check({std::numeric_limits<ll>::min(), std::numeric_limits<ll>::max(), 0});
  std::mt19937_64 rng(1234);
  for (ll t = 0; t < 300; ++t) {
    std::vector<ll> a(rng() % 80);
    for (ll& x : a) x = static_cast<ll>(rng() % 31) - 15;
    check(a);
  }
  std::cerr << "LIS and inversion count tests all passed!\n";
}
