#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <string_view>
#include <vector>

/**
 * @brief 固定アルファベットの Suffix Automaton。
 * @tparam Sigma 文字種数
 * @tparam Base 連続した文字コードの先頭
 * @details 部分文字列の存在判定、出現回数、異なる部分文字列数、
 * 最長共通部分文字列を扱う。末尾追加に対応する。
 * ### 計算量
 * 構築 O(N Sigma) 時間・空間、Sigma が定数なら O(N)。
 *
 * @par ユースケース
 * テキストを先に固定（または末尾追加）し、未知の多数の文字列の部分文字列存在判定・出現回数、異なる部分文字列数を求める。
 * パターン集合を先に登録して1つのテキストを走査する場合は AhoCorasick。共通部分文字列長の取得にも使える。
 *
 * 実装例（Verify）: `string/verify/lc-number-of-substrings.cpp`。
 */
template <long long Sigma=26,char Base='a'>
class SuffixAutomaton {
  static_assert(Sigma>0);

 public:
  struct State {
    long long len=0,link=-1;
    std::array<long long,Sigma> next;
    long long initial=0; ///< この状態の終端寄与（cloneは0）
    State(){next.fill(-1);}
  };

 private:
  std::vector<State> states{1};
  long long last=0;
  mutable std::vector<long long> occ;

  static long long index(char c) {
    const long long i=static_cast<long long>(c)-Base;
    assert(0<=i && i<Sigma);
    return i;
  }

  void build_counts()const {
    if(!occ.empty())return;
    const long long n=states[last].len,m=states.size();
    std::vector<long long> hist(n+1),order(m);
    for(const auto& s:states)++hist[s.len];
    for(long long i=1;i<=n;++i)hist[i]+=hist[i-1];
    for(long long i=m;i-- >0;)order[--hist[states[i].len]]=i;
    occ.resize(m);
    for(long long i=0;i<m;++i)occ[i]=states[i].initial;
    for(long long j=m;j-- >1;) {
      long long v=order[j];
      occ[states[v].link]+=occ[v];
    }
    occ[0]=n+1;
  }

 public:
  SuffixAutomaton()=default;
  explicit SuffixAutomaton(std::string_view s) {
    states.reserve(2*s.size()+1);
    for(char c:s)extend(c);
  }

  long long size()const{return states.size();}
  long long length()const{return states[last].len;}
  const State& operator[](long long v)const{return states[v];}

  /**
   * @brief 末尾に1文字追加する。新しい終端状態IDを返す。
   * ### 計算量
   * 償却 O(Sigma)。出現回数キャッシュは無効化される。
   */
  long long extend(char c) {
    const long long k=index(c);
    occ.clear();
    const long long cur=states.size();
    states.emplace_back();
    states[cur].len=states[last].len+1;
    states[cur].initial=1;
    long long p=last;
    while(p!=-1 && states[p].next[k]==-1) {
      states[p].next[k]=cur;
      p=states[p].link;
    }
    if(p==-1)states[cur].link=0;
    else {
      const long long q=states[p].next[k];
      if(states[p].len+1==states[q].len)states[cur].link=q;
      else {
        const long long clone=states.size();
        // vectorの再確保による参照無効化を避ける。
        State copy=states[q];
        copy.len=states[p].len+1;
        copy.initial=0;
        states.push_back(copy);
        while(p!=-1 && states[p].next[k]==q) {
          states[p].next[k]=clone;
          p=states[p].link;
        }
        states[q].link=states[cur].link=clone;
      }
    }
    return last=cur;
  }

  /** @brief 部分文字列 s の到達状態（存在しないなら -1）。O(|s|)。 */
  long long find_state(std::string_view s)const {
    long long v=0;
    for(char c:s) {
      v=states[v].next[index(c)];
      if(v==-1)return -1;
    }
    return v;
  }

  bool contains(std::string_view s)const{return find_state(s)!=-1;}

  /**
   * @brief s の出現回数（重複する出現を含む）。空文字列は N+1。
   * 初回のみ O(N) の集計、以後 O(|s|)。extend 後は再集計。
   */
  long long count(std::string_view s)const {
    const long long v=find_state(s);
    if(v==-1)return 0;
    build_counts();
    return occ[v];
  }

  /** @brief 空文字列を除く異なる部分文字列総数。O(N)。 */
  long long distinct_substrings()const {
    long long ans=0;
    for(long long v=1;v<size();++v)
      ans+=states[v].len-states[states[v].link].len;
    return ans;
  }

  /** @brief text と構築済み文字列の最長共通部分文字列長。O(|text|)。 */
  long long longest_common_substring_length(std::string_view text)const {
    long long v=0,len=0,ans=0;
    for(char c:text) {
      const long long k=index(c);
      while(v && states[v].next[k]==-1) {
        v=states[v].link;
        len=states[v].len;
      }
      if(states[v].next[k]!=-1) {
        v=states[v].next[k];
        ++len;
        ans=std::max(ans,len);
      }else {
        v=0;len=0;
      }
    }
    return ans;
  }
};
