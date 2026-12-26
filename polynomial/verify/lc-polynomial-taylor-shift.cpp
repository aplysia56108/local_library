#include <iostream>
#include "polynomial/polynomial-tools.hpp"

signed main() {
  using mint=atcoder::modint998244353;
  long long n,c,x;std::cin>>n>>c;
  FPS<mint> f(n);
  for(auto& v:f){std::cin>>x;v=x;}
  for(auto v:taylor_shift(f,mint(c)))std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
