#include <iostream>
#include <vector>
#include "algorithm/lis.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  const auto res = lis(a);
  std::cout << res.length() << '\n';
  for (auto i : res.indices) std::cout << i << ' ';
  std::cout << '\n';
}
