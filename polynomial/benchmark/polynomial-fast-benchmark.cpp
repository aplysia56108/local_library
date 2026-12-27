#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "polynomial/polynomial-advanced.hpp"

using ll=long long;
using mint=atcoder::modint998244353;
using F=FPS<mint>;
using Clock=std::chrono::steady_clock;

F gcd_reference(F a,F b) {
  a.trim();b.trim();
  while(!b.empty()){
    auto r=a%b;
    a=std::move(b);b=std::move(r);
  }
  if(!a.empty())a/=a.back();
  return a;
}

F revert_reference(const F& f,ll n) {
  F g{0,f[1].inv()};
  const auto df=f.pre(n).diff();
  for(ll k=2;k<n;){
    const ll m=std::min(n,2*k);
    auto err=polynomial_advanced_detail::compose_bsgs(f,g,m);
    err[1]-=1;
    auto d=polynomial_advanced_detail::compose_bsgs(df,g,m);
    g=g.pre(m)-err.mul_trunc(d.inv(m),m);
    k=m;
  }
  return g;
}

template<class Fn>
auto run(Fn fn) {
  auto start=Clock::now();
  auto result=fn();
  auto stop=Clock::now();
  return std::pair{std::chrono::duration<double,std::milli>(stop-start).count(),
                   std::move(result)};
}

template<class A,class B>
void compare(const char* name,ll n,ll reps,A old_fn,B new_fn) {
  auto a=run(old_fn),b=run(new_fn);
  if(a.second!=b.second)throw std::runtime_error("warmup mismatch");
  std::vector<double> av,bv;
  for(ll i=0;i<reps;++i){
    if(i&1){b=run(new_fn);a=run(old_fn);}
    else{a=run(old_fn);b=run(new_fn);}
    if(a.second!=b.second)throw std::runtime_error("result mismatch");
    av.push_back(a.first);bv.push_back(b.first);
  }
  std::sort(av.begin(),av.end());std::sort(bv.begin(),bv.end());
  const auto x=av[reps/2],y=bv[reps/2];
  std::cout<<name<<','<<n<<','<<x<<','<<y<<','<<x/y<<std::endl;
}

signed main(signed argc,char** argv) {
  const ll reps=argc>1?std::stoll(argv[1]):3;
  const ll max_n=argc>2?std::stoll(argv[2]):16384;
  if(reps<=0 || max_n<=0)return 1;
  std::mt19937_64 rng(953205);
  std::cout<<"operation,n,old_ms,new_ms,speedup\n"<<std::fixed<<std::setprecision(3);
  for(ll n:{2048LL,4096LL,8192LL,16384LL,32768LL}){
    if(n>max_n)continue;
    F a(n),b(n);
    for(auto* f:{&a,&b})for(auto& x:*f)x=rng()%mint::mod();
    b[0]=0;b[1]=1+rng()%(mint::mod()-1);
    compare("compose",n,reps,[&]{return polynomial_advanced_detail::compose_bsgs(a,b,n);},
            [&]{return fps_compose(a,b,n);});
    compare("gcd",n,reps,[&]{return gcd_reference(a,b);},
            [&]{return polynomial_gcd(a,b);});
    compare("revert",n,reps,[&]{return revert_reference(b,n);},
            [&]{return fps_revert(b,n);});
  }
}
