#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include "polynomial/polynomial-tools.hpp"

using mint=atcoder::modint998244353;
using F=FPS<mint>;
using ll=long long;

signed main() {
  assert(taylor_shift(F{},mint(2)).empty());
  assert(taylor_shift(F{1,2,3},mint(2))==F({17,14,3}));
  assert(multipoint_evaluation(F{1,2},std::vector<mint>{}).empty());
  assert(polynomial_interpolation(std::vector<mint>{},std::vector<mint>{}).empty());
  assert(multipoint_evaluation(F{1,2},std::vector<mint>{3,3,4})==
         std::vector<mint>({7,7,9}));
  std::mt19937_64 rng(1234);
  for(ll n:{1LL,2LL,3LL,17LL,63LL,64LL,65LL,129LL,257LL}) {
    for(ll t=0;t<3;++t) {
      F f(n);
      std::vector<mint> xs(n);
      for(ll i=0;i<n;++i){f[i]=rng()%mint::mod();xs[i]=i*2+3;}
      PolynomialProductTree tree(xs);
      auto ys=tree.evaluate(f);
      for(ll i=0;i<n;++i)assert(ys[i]==f.eval(xs[i]));
      assert(tree.interpolate(ys)==f);
      const mint c=rng()%mint::mod();
      auto g=taylor_shift(f,c);
      for(ll i=0;i<10;++i) {
        mint x=rng()%mint::mod();
        assert(g.eval(x)==f.eval(x+c));
      }
      f.resize(n+37);
      for(auto& x:f)x=rng()%mint::mod();
      ys=tree.evaluate(f);
      for(ll i=0;i<n;++i)assert(ys[i]==f.eval(xs[i]));
    }
  }
  assert(polynomial_interpolation(std::vector<mint>{0,1,2},std::vector<mint>{5,5,5})==F({5,0,0}));
  std::cerr<<"Polynomial tools tests all passed!\n";
}
