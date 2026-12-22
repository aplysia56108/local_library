// verification-helper: PROBLEM https://judge.yosupo.jp/problem/predecessor_problem

#include <iostream>
#include <string>

#include "data-structure/integer-set/integer-set.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n, q;
  std::string t;
  std::cin >> n >> q >> t;
  IntegerSet<> s;
  for (long long i = 0; i < n; ++i) if (t[i] == '1') s.insert(i);
  while (q--) {
    long long op, k;
    std::cin >> op >> k;
    if (op == 0) s.insert(k);
    else if (op == 1) s.erase(k);
    else if (op == 2) std::cout << s.contains(k) << '\n';
    else if (op == 3) {
      const auto it = s.min_ge(k);
      std::cout << (it == s.end() ? -1 : *it) << '\n';
    } else {
      const auto it = s.max_le(k);
      std::cout << (it == s.bbegin() ? -1 : *it) << '\n';
    }
  }
}
