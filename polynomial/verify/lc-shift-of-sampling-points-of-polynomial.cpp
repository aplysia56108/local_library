#include <iostream>
#include <vector>

#include <atcoder/modint>

#include "polynomial/equispaced.hpp"

int main() {
  using mint=atcoder::modint998244353;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,m,c,x;
  std::cin>>n>>m>>c;
  std::vector<mint> a(n);
  for(auto& v:a){std::cin>>x;v=x;}
  const auto b=shift_sample_points(a,mint(c),m);
  for(long long i=0;i<m;++i)std::cout<<b[i].val()<<(i+1==m?'\n':' ');
  if(m==0)std::cout<<'\n';
}
