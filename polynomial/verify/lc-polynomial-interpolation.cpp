#include <iostream>
#include <vector>
#include "polynomial/polynomial-tools.hpp"

signed main() {
  using mint=atcoder::modint998244353;
  long long n,x;std::cin>>n;
  std::vector<mint> xs(n),ys(n);
  for(auto& v:xs){std::cin>>x;v=x;}
  for(auto& v:ys){std::cin>>x;v=x;}
  for(auto v:polynomial_interpolation(xs,ys))std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
