// verification-helper: PROBLEM https://judge.yosupo.jp/problem/set_xor_min

#include <iostream>

#include "data-structure/integer-set/integer-set.hpp"

signed main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long q;
  std::cin >> q;
  IntegerSet<> s;
  while (q--) {
    long long t, x;
    std::cin >> t >> x;
    if (t == 0) s.insert(x);
    else if (t == 1) s.erase(x);
    else std::cout << (s.min_xor_key(x) ^ x) << '\n';
  }
}
