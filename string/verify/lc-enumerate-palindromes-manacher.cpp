#include <iostream>
#include <string>
#include "string/manacher.hpp"

signed main() {
  std::string s; std::cin >> s;
  const Manacher man(s);
  for(auto x:man.lengths())std::cout<<x<<' ';
  std::cout<<'\n';
}
