#include <iostream>

#include "polynomial/polynomial-advanced.hpp"

signed main() {
  using mint=atcoder::modint998244353;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  long long n,m,x;
  std::cin>>n>>m;
  FPS<mint> f(n),g(m);
  for(auto& v:f){std::cin>>x;v=x;}
  for(auto& v:g){std::cin>>x;v=x;}
  const auto h=polynomial_inv_mod(f,g);
  if(!h){std::cout<<-1<<'\n';return 0;}
  std::cout<<h->size()<<'\n';
  for(auto v:*h)std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
