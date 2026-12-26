// https://atcoder.jp/contests/abc293/tasks/abc293_g
#include <algorithm>
#include <iostream>
#include <vector>

#include "algorithm/mo.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  long long n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  Mo mo(n);
  for (long long i = 0; i < q; ++i) {
    long long l, r;
    std::cin >> l >> r;
    mo.add_query(l - 1, r);
  }

  std::vector<long long> cnt(*std::max_element(a.begin(), a.end()) + 1);
  std::vector<long long> ans(q);
  long long sum = 0;
  auto add = [&](long long i) {
    const long long c = cnt[a[i]]++;
    sum += c * (c - 1) / 2;
  };
  auto erase = [&](long long i) {
    const long long c = --cnt[a[i]];
    sum -= c * (c - 1) / 2;
  };
  mo.run(add, erase, [&](long long id) { ans[id] = sum; });
  for (auto x : ans) std::cout << x << '\n';
}
