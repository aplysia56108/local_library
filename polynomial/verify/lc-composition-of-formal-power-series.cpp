#include <iostream>

#include "polynomial/polynomial-advanced.hpp"

signed main() {
  using mint=atcoder::modint998244353;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,x;
  std::cin>>n;
  FPS<mint> f(n),g(n);
  for(auto& v:f){std::cin>>x;v=x;}
  for(auto& v:g){std::cin>>x;v=x;}
  for(auto v:fps_compose(f,g,n))std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
