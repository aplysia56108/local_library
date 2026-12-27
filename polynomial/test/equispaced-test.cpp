#include <bits/stdc++.h>
#include <atcoder/convolution>
#include <atcoder/modint>
#define int long long
#include "polynomial/equispaced.hpp"
#undef int
using ll=long long;
template<class M> void test(ll max_n){
  std::mt19937_64 rng(882191);
  for(ll rep=0;rep<100;++rep){
    ll n=rng()%(max_n+1),m=rng()%140;
    FPS<M> f(n);
    for(auto& x:f)x=rng()%1000;
    std::vector<M> ys(n);
    for(ll i=0;i<n;++i)ys[i]=f.eval(M(i));
    M c=rep%2?M(rng()):M(-5);
    assert(lagrange_evaluate(ys,c)==f.eval(c));
    auto z=shift_sample_points(ys,c,m);
    for(ll i=0;i<m;++i)assert(z[i]==f.eval(c+M(i)));
  }
}
int main(){
  test<atcoder::modint998244353>(180);
  test<atcoder::static_modint<17>>(17);
  std::cerr<<"Equispaced evaluation tests all passed!\n";
}
