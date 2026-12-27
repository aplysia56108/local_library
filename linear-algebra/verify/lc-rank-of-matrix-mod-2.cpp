#include <iostream>
#include <string>
#include "linear-algebra/gf2-matrix.hpp"

signed main() {
  long long n,m;std::cin>>n>>m;
  GF2Matrix a(n,m);
  for(long long i=0;i<n;++i) {
    std::string s;std::cin>>s;
    for(long long j=0;j<m;++j)a.set(i,j,s[j]=='1');
  }
  std::cout<<a.rank()<<'\n';
}
