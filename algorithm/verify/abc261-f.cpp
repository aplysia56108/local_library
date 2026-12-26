#include <iostream>
#include <vector>
#include "algorithm/inversion-count.hpp"

signed main() {
  long long n;
  std::cin >> n;
  std::vector<long long> c(n), x(n);
  std::vector<std::vector<long long>> groups(n);
  for (auto& v : c) { std::cin >> v; --v; }
  for (auto& v : x) std::cin >> v;
  for (long long i = 0; i < n; ++i) groups[c[i]].push_back(x[i]);
  long long ans = inversion_count(x);
  for (const auto& group : groups) ans -= inversion_count(group);
  std::cout << ans << '\n';
}
