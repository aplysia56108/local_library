#include <iostream>

#include "polynomial/polynomial-advanced.hpp"

signed main() {
  using mint=atcoder::modint998244353;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,x;
  std::cin>>n;
  FPS<mint> f(n);
  for(auto& v:f){std::cin>>x;v=x;}
  for(auto v:fps_revert(f,n))std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
