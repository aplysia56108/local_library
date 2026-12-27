#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "polynomial/convolution-any-mod.hpp"

signed main() {
  using mint=atcoder::modint1000000007;
  long long n,m,x;std::cin>>n>>m;
  std::vector<mint>a(n),b(m);
  for(auto& v:a){std::cin>>x;v=x;}
  for(auto& v:b){std::cin>>x;v=x;}
  for(auto v:convolution_any_mod(a,b))std::cout<<v.val()<<' ';
  std::cout<<'\n';
}
