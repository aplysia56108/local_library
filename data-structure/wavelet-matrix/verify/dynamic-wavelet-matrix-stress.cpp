// 大規模の64bit列に対する独立vectorとの比較（通常のtest/とは分離）。
// g++ -std=c++23 -O2 -I. data-structure/wavelet-matrix/verify/dynamic-wavelet-matrix-stress.cpp
#include <algorithm>
#include <bit>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "data-structure/wavelet-matrix/compressed-dynamic-wavelet-matrix.hpp"
#include "data-structure/wavelet-matrix/dynamic-wavelet-matrix.hpp"

signed main() {
  std::mt19937_64 rng(20261222);
  std::vector<long long> a(70000);
  for (auto& x : a) x = std::bit_cast<long long>(rng());
  a.front() = std::numeric_limits<long long>::min();
  a.back() = std::numeric_limits<long long>::max();
  std::vector<long long> future(6000);
  for (auto& x : future) x = std::bit_cast<long long>(rng());
  auto universe = a;
  universe.insert(universe.end(),future.begin(),future.end());

  DynamicWaveletMatrix w(a);
  CompressedDynamicWaveletMatrix c(a,universe);
  for (auto x : future) {
    const long long p = rng()%a.size();
    const auto op = rng()%3;
    if (op == 0) {
      w.insert(p,x);
      c.insert(p,x);
      a.insert(a.begin()+p,x);
    } else if (op == 1) {
      assert(w.erase(p) == a[p]);
      assert(c.erase(p) == a[p]);
      a.erase(a.begin()+p);
    } else {
      assert(w.set(p,x) == a[p]);
      assert(c.set(p,x) == a[p]);
      a[p] = x;
    }
    assert(w.size() == static_cast<long long>(a.size()) && c.size() == w.size());
    const long long l = rng()%a.size();
    const long long r = std::min<long long>(a.size(),l+1+rng()%4096);
    const long long k = rng()%(r-l);
    std::vector<long long> tmp(a.begin()+l,a.begin()+r);
    std::nth_element(tmp.begin(),tmp.begin()+k,tmp.end());
    assert(w.kth(l,r,k) == tmp[k] && c.kth(l,r,k) == tmp[k]);
    const long long count = std::count(a.begin()+l,a.begin()+r,x);
    const long long less = std::count_if(a.begin()+l,a.begin()+r,[&](long long v){return v<x;});
    assert(w.count(l,r,x) == count && c.count(l,r,x) == count);
    assert(w.less(l,r,x) == less && c.less(l,r,x) == less);
    assert(w[l] == a[l] && c[l] == a[l]);
  }
  for (long long i = 0; i < static_cast<long long>(a.size()); ++i)
    assert(w[i] == a[i] && c[i] == a[i]);
  std::cerr << "DynamicWaveletMatrix stress tests passed!\n";
}
