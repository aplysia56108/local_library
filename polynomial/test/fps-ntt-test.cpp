#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <type_traits>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

#define int long long
#include "polynomial/formal-power-series.hpp"
#undef int

using ll = long long;

// 同じ ACL convolution だが、意図的に汎用経路を通る。
template <class Mint>
inline std::vector<Mint> generic_convolution(std::vector<Mint> a, std::vector<Mint> b) {
  return atcoder::convolution(std::move(a),std::move(b));
}

template<class Mint>
void compare(ll n, ll size, std::mt19937_64& rng) {
  using F=FPS<Mint>;
  using G=FPS<Mint,generic_convolution<Mint>>;
  F f(size);
  for (auto& x:f) x=rng()%Mint::mod();
  if (!f.empty()) f[0]=0;
  const G g(f.val());
  assert(f.exp(n).val()==g.exp(n).val());
  if (f.empty()) f.push_back(1);
  f[0]=1+rng()%(Mint::mod()-1);
  const G h(f.val());
  assert(f.inv(n).val()==h.inv(n).val());
  if (n) {
    assert(f.mul_trunc(f.inv(n),n)==F{1}.pre(n));
    f[0]=1;
    assert(f.log(n).exp(n)==f.pre(n));
  }
}

// mod=257 では最大変換長は256。線形畳み込みの長さを超える
// 場合でも、長さ256の巡回畳み込みで精度256まで計算できる。
void maximum_rank() {
  using M=atcoder::static_modint<257>;
  using F=FPS<M>;
  std::mt19937_64 rng(19624);
  for (ll n:{128LL,129LL,145LL,255LL,256LL,257LL}) {
    // 最後の1係数を直接漸化式で計算する inverse も確認。
    F f(n),inv(n),exp(n);
    for(auto& x:f)x=rng()%M::mod();
    const M c=f[0]=M(3);
    inv[0]=c.inv();
    exp[0]=1;
    for(ll i=1;i<n;++i) {
      for(ll j=1;j<=i;++j) inv[i]-=f[j]*inv[i-j];
      inv[i]*=c.inv();
    }
    assert(f.inv(n)==inv);
    f[0]=0;
    for(ll i=1;i<n;++i) {
      for(ll j=1;j<=i;++j) exp[i]+=M(j)*f[j]*exp[i-j];
      exp[i]/=M(i);
    }
    assert(f.exp(n)==exp);
  }
}

signed main() {
  std::mt19937_64 rng(851634);
  for(ll n:{0LL,1LL,60LL,63LL,64LL,65LL,72LL,73LL,127LL,128LL,129LL,136LL,137LL,
            255LL,256LL,257LL,265LL,511LL,512LL,513LL,1023LL,1024LL,1025LL,2047LL,4096LL}) {
    for (ll size:{0LL,1LL,5LL,60LL,61LL,n/2,n,n+37})
      compare<atcoder::modint998244353>(n,size,rng);
  }
  for(ll i=0;i<48;++i) {
    const ll n=128+rng()%2000;
    compare<atcoder::modint998244353>(n,rng()%(n+50),rng);
  }
  for(ll n:{128LL,129LL,511LL,1024LL})compare<atcoder::static_modint<167772161>>(n,n,rng);
  maximum_rank();
  std::cerr<<"FPS NTT tests all passed!\n";
}
