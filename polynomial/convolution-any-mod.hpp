#pragma once

/**
 * @file
 * @par ユースケース
 * 998244353 以外の modint（例 1000000007）や合成数法で多項式積・DPの畳み込みを高速化する。
 * NTT が直接使える法なら標準 FPS 畳み込みの方が簡単。任意法版では対応する結果長・係数上界の制約を確認する。
 *
 * 実装例（Verify）: `polynomial/verify/lc-convolution-mod-1000000007.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

namespace convolution_any_mod_detail {
template <long long P,class Mint>
inline std::vector<atcoder::static_modint<P>> conv(const std::vector<Mint>& a,
                                                   const std::vector<Mint>& b) {
  using M=atcoder::static_modint<P>;
  std::vector<M> x(a.size()),y(b.size());
  for(std::size_t i=0;i<a.size();++i)x[i]=a[i].val();
  for(std::size_t i=0;i<b.size();++i)y[i]=b[i].val();
  return atcoder::convolution(std::move(x),std::move(y));
}
} // namespace convolution_any_mod_detail

/**
 * @brief ACL modint の任意の mod（合成数を含む）に対する畳み込み。
 *
 * 167772161, 469762049, 754974721 の3つのNTTとCRTを利用する。
 * Mint は ACL static_modint または dynamic_modint。
 * NTT使用時 n+m-1<=2^24 が必要。3素数の積は
 * min(n,m)*(mod-1)^2 を超えるため、CRTで整数の係数を復元できる。
 * ### 計算量
 * O((N+M)log(N+M+2)) 時間・O(N+M) 空間
 */
template <class Mint>
inline std::vector<Mint> convolution_any_mod(const std::vector<Mint>& a,
                                             const std::vector<Mint>& b) {
  if(a.empty() || b.empty())return {};
  const std::size_t len=a.size()+b.size()-1;
  if(std::min(a.size(),b.size())<=60) {
    std::vector<Mint> res(len);
    for(std::size_t i=0;i<a.size();++i)
      for(std::size_t j=0;j<b.size();++j)res[i+j]+=a[i]*b[j];
    return res;
  }
  constexpr long long p1=167772161,p2=469762049,p3=754974721;
  constexpr long long p12=p1*p2;
  const long long mod=Mint::mod();
  assert(len<=(1ULL<<24));
  assert(static_cast<__uint128_t>(std::min(a.size(),b.size()))*(mod-1)*(mod-1)
         < static_cast<__uint128_t>(p12)*p3);
  auto c1=convolution_any_mod_detail::conv<p1>(a,b);
  auto c2=convolution_any_mod_detail::conv<p2>(a,b);
  auto c3=convolution_any_mod_detail::conv<p3>(a,b);
  using M2=atcoder::static_modint<p2>;
  using M3=atcoder::static_modint<p3>;
  const M2 inv1=M2(p1).inv();
  const M3 inv12=M3(p12).inv();
  std::vector<Mint> res(len);
  for(std::size_t i=0;i<len;++i) {
    const long long x1=c1[i].val();
    const long long t2=((c2[i]-M2(x1))*inv1).val();
    const long long x12=x1+p1*t2;
    const long long t3=((c3[i]-M3(x12))*inv12).val();
    const auto x=static_cast<__uint128_t>(x12)+static_cast<__uint128_t>(p12)*t3;
    res[i]=Mint::raw(static_cast<signed>(x%mod));
  }
  return res;
}
