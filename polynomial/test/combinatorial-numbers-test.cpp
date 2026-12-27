#include <bits/stdc++.h>
#include <atcoder/convolution>
#include <atcoder/modint>
#define int long long
#include "polynomial/combinatorial-numbers.hpp"
#undef int
using ll=long long;
using mint=atcoder::modint998244353;
using V=std::vector<mint>;
int main(){
  constexpr ll n=160;
  V s{1},t{1},bell(n+1),bernoulli(n+1),binom{1};
  auto b=bell_numbers<mint>(n),bb=bernoulli_numbers<mint>(n);
  bernoulli[0]=1;
  for(ll i=0;i<=n;++i){
    if(i>0){
      V ns(i+1),nt(i+1);
      for(ll j=0;j<i;++j){
        ns[j+1]+=s[j];ns[j]+=mint(i-1)*s[j];
        nt[j+1]+=t[j];nt[j]+=mint(j)*t[j];
      }
      s=std::move(ns);t=std::move(nt);
    }
    if(i<15 || i%13==0 || i==n){
      assert(stirling_first<mint>(i)==s);
      assert(stirling_second<mint>(i)==t);
      auto signed_s=s;
      for(ll j=0;j<=i;++j)if((i-j)&1)signed_s[j]=-signed_s[j];
      assert(stirling_first<mint>(i,true)==signed_s);
    }
    assert(b[i]==std::accumulate(t.begin(),t.end(),mint(0)));
    binom.push_back(0);
    for(ll j=i+1;j>0;--j)binom[j]+=binom[j-1];
    if(i>0){
      for(ll j=0;j<i;++j)bernoulli[i]-=binom[j]*bernoulli[j];
      bernoulli[i]/=mint(i+1);
    }
    assert(bb[i]==bernoulli[i]);
  }
  assert(bb[1]==-mint(2).inv());
  std::cerr<<"Combinatorial numbers tests all passed!\n";
}
