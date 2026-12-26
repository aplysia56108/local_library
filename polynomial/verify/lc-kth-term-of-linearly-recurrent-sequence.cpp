#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "polynomial/linear-recurrence.hpp"

signed main() {
  using mint = atcoder::modint998244353;
  long long d,k,x;
  std::cin >> d >> k;
  std::vector<mint> a(d),c(d);
  for (auto& v : a) { std::cin >> x; v=x; }
  for (auto& v : c) { std::cin >> x; v=x; }
  std::cout << linear_recurrence(a,c,k).val() << '\n';
}
