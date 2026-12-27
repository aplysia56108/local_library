#include <iostream>
#include <string>
#include "string/suffix-automaton.hpp"

signed main() {
  std::string s;std::cin>>s;
  const SuffixAutomaton sam(s);
  std::cout<<sam.distinct_substrings()<<'\n';
}
