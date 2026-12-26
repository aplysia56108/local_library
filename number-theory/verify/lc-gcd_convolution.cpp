// https://judge.yosupo.jp/problem/gcd_convolution
#include <atcoder/modint>
#include <iostream>
#include <utility>
#include <vector>

#include "number-theory/divisor-transform.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n;
  using mint = atcoder::modint998244353;
  std::vector<mint> a(n + 1), b(n + 1);
  for (long long i = 1; i <= n; ++i) {
    long long x;
    std::cin >> x;
    a[i] = x;
  }
  for (long long i = 1; i <= n; ++i) {
    long long x;
    std::cin >> x;
    b[i] = x;
  }
  const auto c = gcd_convolution(std::move(a), std::move(b));
  for (long long i = 1; i <= n; ++i)
    std::cout << c[i].val() << (i == n ? '\n' : ' ');
}
