#include <iostream>
#include <atcoder/modint>

#include "polynomial/combinatorial-numbers.hpp"

int main() {
  using mint=atcoder::modint998244353;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n;
  std::cin>>n;
  auto a=stirling_first<mint>(n,true);
  for(long long i=0;i<=n;++i)std::cout<<a[i].val()<<(i==n?'\n':' ');
}
