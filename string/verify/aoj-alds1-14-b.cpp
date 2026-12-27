#include <iostream>
#include <string>
#include "string/kmp.hpp"

signed main() {
  std::string t,p;
  std::cin>>t>>p;
  for(auto i:kmp_search(t,p))std::cout<<i<<'\n';
}
