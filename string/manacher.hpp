#pragma once

#include <algorithm>
#include <cassert>
#include <vector>

/**
 * @brief 全中心の最大回文半径を求める Manacher 法。
 * @details odd[i] は中心 i を含む半径（長さ 2*odd[i]-1）、
 * even[i] は i-1 と i の間を中心とする半径（長さ2*even[i]）。
 * 文字列以外のランダムアクセス可能な列にも使用できる。
 * ### 計算量
 * O(N) 時間・空間
 *
 * @par ユースケース
 * 各位置/文字間を中心とする最長回文や、静的文字列の区間が回文かを大量に判定する。
 * Manacher(s) を構築後、is_palindrome(l,r) に半開区間を渡せば O(1) で判定できる。文字更新がある場合は別手法を検討する。
 *
 * 実装例（Verify）: `string/verify/lc-enumerate-palindromes-manacher.cpp`。
 */
struct Manacher {
  std::vector<long long> odd, even;

  template <class Sequence>
  explicit Manacher(const Sequence& s) : odd(s.size()),even(s.size()) {
    const long long n=s.size();
    for (long long i=0,l=0,r=-1;i<n;++i) {
      long long k=i>r ? 1 : std::min(odd[l+r-i],r-i+1);
      while (k<=i && k<n-i && s[i-k]==s[i+k]) ++k;
      odd[i]=k;
      if (i+k-1>r) {l=i-k+1;r=i+k-1;}
    }
    for (long long i=0,l=0,r=-1;i<n;++i) {
      long long k=i>r ? 0 : std::min(even[l+r-i+1],r-i+1);
      while (k<i && k<n-i && s[i-k-1]==s[i+k]) ++k;
      even[i]=k;
      if(i+k-1>r) {l=i-k;r=i+k-1;}
    }
  }

  /** @brief 半開区間 [l,r) が回文か（空区間も true）。O(1)。 */
  bool is_palindrome(long long l,long long r) const {
    assert(0<=l && l<=r && r<=static_cast<long long>(odd.size()));
    const long long n=r-l;
    if (n==0) return true;
    const long long mid=l+n/2;
    return n%2 ? odd[mid]>=n/2+1 : even[mid]>=n/2;
  }

  /**
   * @brief 文字位置・文字間が交互に並ぶ 2N-1 個の回文最大長。
   * 空列は空。
   */
  std::vector<long long> lengths() const {
    const long long n=odd.size();
    if(n==0)return {};
    std::vector<long long> a(2*n-1);
    for(long long i=0;i<n;++i) {
      a[2*i]=2*odd[i]-1;
      if(i)a[2*i-1]=2*even[i];
    }
    return a;
  }
};
