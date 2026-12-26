#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include <vector>
#include "linear-algebra/gf2-matrix.hpp"

using ll=long long;

std::vector<bool> apply(const GF2Matrix& a,const std::vector<bool>& x) {
  std::vector<bool> b(a.row_count());
  for(ll i=0;i<a.row_count();++i)
    for(ll j=0;j<a.col_count();++j)
      if(a.get(i,j)&&x[j])b[i]=!b[i];
  return b;
}

void check(const GF2Matrix& a,const std::vector<bool>& rhs) {
  const ll n=a.col_count();
  std::set<std::vector<bool>> image,sol;
  for(ll mask=0;mask<(1LL<<n);++mask) {
    std::vector<bool>x(n);
    for(ll i=0;i<n;++i)x[i]=(mask>>i)&1;
    auto b=apply(a,x);
    image.insert(b);
    if(b==rhs)sol.insert(x);
  }
  assert(image.size()==(1ULL<<a.rank()));
  const auto ans=a.solve(rhs);
  assert(ans.has_value()==!sol.empty());
  if(!ans)return;
  assert(ans->rank==a.rank());
  assert(ans->basis.size()==static_cast<std::size_t>(n-ans->rank));
  std::set<std::vector<bool>> actual;
  for(ll mask=0;mask<(1LL<<ans->basis.size());++mask) {
    auto x=ans->particular;
    for(ll i=0;i<static_cast<ll>(ans->basis.size());++i)
      if(mask>>i&1)
        for(ll j=0;j<n;++j)x[j]=x[j]!=ans->basis[i][j];
    actual.insert(x);
  }
  assert(actual==sol);
}

signed main() {
  check(GF2Matrix(0,0),{});
  check(GF2Matrix(0,5),{});
  check(GF2Matrix(2,0),{false,true});
  std::mt19937_64 rng(1234);
  for(ll t=0;t<250;++t) {
    ll r=rng()%8,c=rng()%8;
    GF2Matrix a(r,c);
    std::vector<bool>b(r);
    for(ll i=0;i<r;++i) {
      b[i]=rng()%2;
      for(ll j=0;j<c;++j)a.set(i,j,rng()%2);
    }
    check(a,b);
    auto reduced=a;
    const auto pivots=reduced.rref();
    for(ll i=0;i<static_cast<ll>(pivots.size());++i)
      for(ll j=0;j<r;++j)assert(reduced.get(j,pivots[i])==(i==j));
  }
  GF2Matrix a(130,130);
  std::vector<bool> b(130);
  for(ll i=0;i<130;++i){a.set(i,i);b[i]=i%2;}
  assert(a.rank()==130 && a.solve(b)->particular==b);
  a.set(64,64,false);
  assert(a.rank()==129 && a.solve(b)->basis.size()==1);
  b[64]=true;
  assert(!a.solve(b));
  std::cerr<<"GF2 matrix tests all passed!\n";
}
