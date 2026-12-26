#include <iostream>
#include <vector>

#include <atcoder/modint>

#include "polynomial/sparse-fps.hpp"

int main() {
  using mint = atcoder::modint998244353;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,k;
  std::cin>>n>>k;
  std::vector<SparseFPS<mint>::Term> a(k);
  for(auto& [d,c]:a) {
    long long x;
    std::cin>>d>>x;
    c=x;
  }
  auto g=SparseFPS<mint>(a).exp(n);
  for(long long i=0;i<n;++i)std::cout<<g[i].val()<<(i+1==n?'\n':' ');
}
