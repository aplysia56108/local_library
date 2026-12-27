#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include <vector>
#include "string/suffix-automaton.hpp"

using ll=long long;

void check(const SuffixAutomaton<3>& sam,const std::string& s,const std::string& t) {
  const ll n=s.size(),m=t.size();
  assert(sam.length()==n);
  std::set<std::string> sub;
  for(ll i=0;i<n;++i)
    for(ll j=i+1;j<=n;++j)sub.insert(s.substr(i,j-i));
  assert(sam.distinct_substrings()==static_cast<ll>(sub.size()));
  ll best=0;
  for(ll l=0;l<=m;++l)
    for(ll r=l;r<=m;++r) {
      auto p=t.substr(l,r-l);
      ll count=0;
      for(ll i=0;i+r-l<=n;++i)
        if(s.substr(i,r-l)==p)++count;
      assert(sam.count(p)==count && sam.contains(p)==(count>0));
      if(count)best=std::max(best,r-l);
    }
  assert(sam.longest_common_substring_length(t)==best);
  for(auto& p:sub)assert(sam.contains(p));
}

signed main() {
  check(SuffixAutomaton<3>(""),"","abc");
  check(SuffixAutomaton<3>("aaaaa"),"aaaaa","aaaaaa");
  std::mt19937_64 rng(1234);
  for(ll t=0;t<200;++t) {
    std::string s(rng()%16,'a'),p(rng()%16,'a');
    for(char& c:s)c+=rng()%3;
    for(char& c:p)c+=rng()%3;
    check(SuffixAutomaton<3>(s),s,p);
    SuffixAutomaton<3> sam;
    std::string prefix;
    for(char c:s) {
      prefix+=c;sam.extend(c);
      check(sam,prefix,p);
    }
  }
  std::cerr<<"Suffix automaton tests all passed!\n";
}
