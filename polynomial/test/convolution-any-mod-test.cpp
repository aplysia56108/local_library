#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include <atcoder/modint>
#include "polynomial/convolution-any-mod.hpp"

using ll=long long;

template<class M>
void check(std::mt19937_64& rng,ll n,ll m) {
  std::vector<M>a(n),b(m);
  for(auto& x:a)x=rng()%M::mod();
  for(auto& x:b)x=rng()%M::mod();
  if(n)a[0]=M::mod()-1;
  if(m)b[0]=M::mod()-1;
  std::vector<M> exp(n&&m?n+m-1:0);
  for(ll i=0;i<n;++i)
    for(ll j=0;j<m;++j)exp[i+j]+=a[i]*b[j];
  assert(convolution_any_mod(a,b)==exp);
}

signed main() {
  std::mt19937_64 rng(1234);
  using M=atcoder::dynamic_modint<123>;
  for(ll mod:{1LL,2LL,6LL,998244353LL,1000000007LL,1000000009LL,2147483647LL}) {
    M::set_mod(mod);
    check<M>(rng,0,100);
    check<M>(rng,100,1);
    for(ll t=0;t<10;++t)check<M>(rng,61+rng()%140,61+rng()%140);
  }
  using S=atcoder::modint1000000007;
  check<S>(rng,1024,513);
  std::vector<S>a(100,S::mod()-1),b(100,S::mod()-1);
  const auto c=convolution_any_mod(a,b);
  for(ll i=0;i<199;++i)assert(c[i]==S(std::min(i+1,199-i)));
  std::cerr<<"Arbitrary modulus convolution tests all passed!\n";
}
