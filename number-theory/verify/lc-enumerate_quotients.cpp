// https://judge.yosupo.jp/problem/enumerate_quotients
#include <iostream>

#include "number-theory/enumerate-quotients.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin >> n;
  const auto a = enumerate_quotients(n);
  std::cout << a.size() << '\n';
  for (std::size_t i = 0; i < a.size(); ++i)
    std::cout << a[i] << (i + 1 == a.size() ? '\n' : ' ');
}
