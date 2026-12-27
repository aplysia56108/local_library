#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "string/manacher.hpp"
#include "string/kmp.hpp"

using ll=long long;

template<class Seq>
void check(const Seq& s,const Seq& p) {
  const ll n=s.size(),m=p.size();
  const Manacher man(s);
  std::vector<ll> lengths(n ? 2*n-1:0);
  for(ll l=0;l<=n;++l)
    for(ll r=l;r<=n;++r) {
      bool ok=true;
      for(ll i=l;i<r;++i)if(!(s[i]==s[l+r-1-i]))ok=false;
      assert(man.is_palindrome(l,r)==ok);
      if(ok && l<r)lengths[l+r-1]=std::max(lengths[l+r-1],r-l);
    }
  assert(man.lengths()==lengths);
  for(ll i=0;i<n;++i) {
    assert(man.odd[i]*2-1==lengths[2*i]);
    assert(man.even[i]*2==(i?lengths[2*i-1]:0));
  }
  const auto pi=prefix_function(s);
  for(ll i=0;i<n;++i) {
    ll expected=0;
    for(ll k=1;k<=i;++k)
      if(std::equal(s.begin(),s.begin()+k,s.begin()+i-k+1))expected=k;
    assert(pi[i]==expected);
  }
  std::vector<ll> matches;
  for(ll i=0;i+m<=n;++i)
    if(std::equal(p.begin(),p.end(),s.begin()+i))matches.push_back(i);
  assert(kmp_search(s,p)==matches);
}

signed main() {
  check(std::string(""),std::string(""));
  check(std::string("aaaaa"),std::string("aa"));
  check(std::string("abacaba"),std::string("aba"));
  check(std::vector<ll>{1,2,1,1,2,1},std::vector<ll>{1,2,1});
  std::mt19937_64 rng(1234);
  for(ll t=0;t<300;++t) {
    std::string s(rng()%40,'a'),p(rng()%12,'a');
    for(char& c:s)c+=rng()%3;
    for(char& c:p)c+=rng()%3;
    check(s,p);
  }
  std::cerr<<"Manacher and KMP tests all passed!\n";
}
