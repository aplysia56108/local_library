#include <iostream>
#include <vector>
#include "polynomial/polynomial-tools.hpp"

signed main() {
  using mint=atcoder::modint998244353;
  long long n,m,x;std::cin>>n>>m;
  FPS<mint> f(n);
  std::vector<mint> xs(m);
  for(auto& v:f){std::cin>>x;v=x;}
  for(auto& v:xs){std::cin>>x;v=x;}
  for(auto v:multipoint_evaluation(f,xs))std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
