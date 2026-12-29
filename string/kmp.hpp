#pragma once

/**
 * @file
 * @par ユースケース
 * 1つのパターンがテキストに出現する全開始位置（重なり込み）や、接頭辞の周期性を求める。
 * kmp_search で一致位置、prefix_function で最長の真の共通接頭辞・接尾辞長を取得する。多数のパターンは AhoCorasick が向く。
 *
 * 実装例（Verify）: `string/verify/aoj-alds1-14-b.cpp`。
 */

#include <vector>

/**
 * @brief prefix function（各接頭辞の最長の真の接頭辞かつ接尾辞の長さ）。
 * @details 文字列以外のランダムアクセス可能な列にも使用できる。
 * ### 計算量
 * O(N) 時間・空間
 */
template <class Sequence>
inline std::vector<long long> prefix_function(const Sequence& s) {
  const long long n=s.size();
  std::vector<long long> pi(n);
  for(long long i=1;i<n;++i) {
    long long j=pi[i-1];
    while(j>0 && !(s[i]==s[j]))j=pi[j-1];
    if(s[i]==s[j])++j;
    pi[i]=j;
  }
  return pi;
}

/**
 * @brief KMP 法で text 内の pattern の出現開始位置をすべて返す。
 * 重複する出現も含む。空パターンは全 N+1 境界に一致。
 * ### 計算量
 * O(N+M) 時間、O(M+出力数) 空間
 */
template <class Text,class Pattern>
inline std::vector<long long> kmp_search(const Text& text,const Pattern& pattern) {
  const long long n=text.size(),m=pattern.size();
  std::vector<long long> res;
  if(m==0) {
    for(long long i=0;i<=n;++i)res.push_back(i);
    return res;
  }
  const auto pi=prefix_function(pattern);
  long long j=0;
  for(long long i=0;i<n;++i) {
    while(j>0 && !(text[i]==pattern[j]))j=pi[j-1];
    if(text[i]==pattern[j])++j;
    if(j==m) {
      res.push_back(i-m+1);
      j=pi[j-1];
    }
  }
  return res;
}
