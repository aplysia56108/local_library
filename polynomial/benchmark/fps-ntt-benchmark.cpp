#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <atcoder/convolution>
#include <atcoder/modint>

#include "polynomial/formal-power-series.hpp"

using ll=long long;
using mint=atcoder::modint998244353;
using Clock=std::chrono::steady_clock;

// 同じバイナリ・同じACLで専用経路だけを無効化する。
inline std::vector<mint> generic_convolution(std::vector<mint> a,std::vector<mint> b) {
  return atcoder::convolution(std::move(a),std::move(b));
}
using A=FPS<mint,generic_convolution>;
using B=FPS<mint>;

template<class F>
std::pair<double,F> run(const F& f,ll n,bool exp) {
  auto start=Clock::now();
  auto res=exp?f.exp(n):f.inv(n);
  auto stop=Clock::now();
  return {std::chrono::duration<double,std::milli>(stop-start).count(),std::move(res)};
}

signed main(signed argc,char** argv) {
  const ll reps=argc>=2?std::stoll(argv[1]):5;
  const ll max_n=argc>=3?std::stoll(argv[2]):524288;
  if(reps<=0 || max_n<=0)return 1;
  std::mt19937_64 rng(1285381);
  std::cout<<"operation,n,input_size,generic_ms,ntt_ms,speedup\n"<<std::fixed<<std::setprecision(3);
  for(ll n:{1024LL,16384LL,65536LL,200000LL,262144LL,524288LL}) {
    if(n>max_n)continue;
    for(ll input_size:{n,std::min(n,8LL)}) {
      if(input_size!=n && n!=65536)continue;
      B b(input_size);
      for(auto& x:b)x=rng()%mint::mod();
      for(bool exp:{false,true}) {
        b[0]=exp?0:1;
        A a(b.val());
        // warm-up: 同じ入力の答えを照合してから計測。
        auto x=run(a,n,exp);
        auto y=run(b,n,exp);
        if(x.second.val()!=y.second.val())throw std::runtime_error("warmup mismatch");
        std::vector<double> as,bs;
        for(ll t=0;t<reps;++t) {
          if(t&1) {y=run(b,n,exp);x=run(a,n,exp);}
          else {x=run(a,n,exp);y=run(b,n,exp);}
          if(x.second.val()!=y.second.val())throw std::runtime_error("result mismatch");
          as.push_back(x.first);bs.push_back(y.first);
        }
        std::sort(as.begin(),as.end());std::sort(bs.begin(),bs.end());
        double ta=as[reps/2],tb=bs[reps/2];
        std::cout<<(exp?"exp":"inv")<<','<<n<<','<<input_size<<','<<ta<<','<<tb<<','<<ta/tb<<std::endl;
      }
    }
  }
}
