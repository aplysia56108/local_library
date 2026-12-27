#include <cassert>
#include <iostream>
#include <random>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

#include "polynomial/formal-power-series.hpp"
#include "polynomial/polynomial-tools.hpp"

using M = atcoder::dynamic_modint<321>;
using ll = long long;

// NTT 不可能な素数 mod で、差し替え関数が実際に使用されたことを確認。
inline long long calls = 0;
inline std::vector<M> naive(const std::vector<M>& a,const std::vector<M>& b) {
  ++calls;
  if(a.empty() || b.empty())return {};
  std::vector<M> c(a.size()+b.size()-1);
  for(ll i=0;i<static_cast<ll>(a.size());++i)
    for(ll j=0;j<static_cast<ll>(b.size());++j)c[i+j]+=a[i]*b[j];
  return c;
}

signed main() {
  using F=FPS<M,naive>;
  M::set_mod(1000000007);
  F a(129);
  std::mt19937_64 rng(1234);
  for(auto& x:a)x=rng()%M::mod();
  a[0]=1;
  assert((a.mul_trunc(a.inv(),129)==F{1}.pre(129)));
  assert(a.log().exp()==a);
  assert(a.pow(3)==a.mul_trunc(a,129).mul_trunc(a,129));
  assert(calls>0);
  auto square=a.mul_trunc(a,129);
  auto sqrt=square.sqrt();
  assert(sqrt && sqrt->mul_trunc(*sqrt,129)==square);
  auto shifted=taylor_shift(a,M(123));
  assert(shifted.eval(M(57))==a.eval(M(180)));
  std::vector<M> xs(129);
  for(ll i=0;i<129;++i)xs[i]=i;
  PolynomialProductTree<M,naive> tree(xs);
  assert(tree.interpolate(tree.evaluate(a))==a);
  assert((polynomial_interpolation<M,naive>(xs,multipoint_evaluation(a,xs))==a));
  std::cerr<<"FPS convolution policy tests all passed!\n";
}
