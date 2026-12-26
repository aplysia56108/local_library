#include <iostream>
#include <vector>
#include "linear-algebra/matrix.hpp"

using U = unsigned long long;
struct XorAnd {
  static U zero() { return 0; }
  static U one() { return ~U{0}; }
  static U add(U a, U b) { return a ^ b; }
  static U mul(U a, U b) { return a & b; }
};

signed main() {
  long long k, m;
  std::cin >> k >> m;
  std::vector<U> a(k);
  for (long long i = k; i-- > 0;) std::cin >> a[i];
  Matrix<U, XorAnd> mat(k);
  for (long long i = 0; i < k; ++i) std::cin >> mat[0][i];
  for (long long i = 1; i < k; ++i) mat[i][i - 1] = XorAnd::one();
  if (m <= k) std::cout << a[k - m] << '\n';
  else std::cout << mat.pow(m - k).apply(a)[0] << '\n';
}
