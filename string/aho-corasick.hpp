#pragma once

#include <array>
#include <cassert>
#include <queue>
#include <string_view>
#include <utility>
#include <vector>

#include "string/trie.hpp"

/**
 * @brief Trie を決定性オートマトンに変換し、失敗リンクを構築する。
 *
 * ノード ID は元の Trie と同じ。構築後に元の Trie を変更しても
 * オートマトンは変わらない。空パターンは各境界で一致する。
 *
 * ### 計算量
 * ノード数 M に対して構築 O(M Sigma) 時間・空間。
 * 1 文字遷移・終端判定 O(1)。
 *
 * @par ユースケース
 * 多数の既知パターンがテキストに何回現れるか、ある文字列に禁止語が含まれるかを判定する。
 * ABC362 G 型の出現回数クエリは Trie::insert の ID を保存し、auto [cnt,state] = ac.match(s,ids) で集計する。禁止語を避けるDPなら step/is_terminal、出現総数だけなら move。
 *
 * 実装例（Verify）: `string/verify/abc362-g.cpp`。
 */
template <long long Sigma = 26, char Base = 'a'>
class AhoCorasick {
  using TrieType = Trie<Sigma, Base>;
  std::vector<std::array<long long, Sigma>> next;
  std::vector<long long> fail, matches;
  std::vector<long long> order; // BFS順（root以外）

 public:
  explicit AhoCorasick(const TrieType& trie)
      : next(trie.size()), fail(trie.size()), matches(trie.size()) {
    const long long n = trie.size();
    for (long long v = 0; v < n; ++v) {
      next[v] = trie[v].next;
      matches[v] = trie[v].terminal;
    }
    order.reserve(n - 1);
    std::queue<long long> q;
    for (long long k = 0; k < Sigma; ++k) {
      const long long u = next[0][k];
      if (u == -1) next[0][k] = 0;
      else q.push(u);
    }
    while (!q.empty()) {
      const long long v = q.front();
      q.pop();
      order.push_back(v);
      matches[v] += matches[fail[v]];
      for (long long k = 0; k < Sigma; ++k) {
        const long long u = next[v][k];
        if (u == -1) next[v][k] = next[fail[v]][k];
        else {
          fail[u] = next[fail[v]][k];
          q.push(u);
        }
      }
    }
  }

  long long size() const { return next.size(); }

  /** @brief 状態 v に文字 c を入力したときの次の状態。 */
  long long step(long long v, char c) const { return next[v][TrieType::index(c)]; }

  /** @brief 状態 v の失敗リンク（root は 0）。 */
  long long failure(long long v) const { return fail[v]; }

  /** @brief 現在の位置で終わるパターンの数（重複を含む）。 */
  long long match_count(long long v) const { return matches[v]; }

  /**
   * @brief s を読み、各 Trie ノードの対応文字列の出現回数と終了状態を返す。
   * @param s 読み込む文字列。
   * @param v 開始状態（既定は root）。
   * @param include_initial 読む前の状態での一致も数えるか（既定 false）。
   * @return (回数列, 終了状態)。回数列は Trie のノード ID でアクセスする。
   *
   * 重複登録した同一文字列も1出現につき1回と数える。
   * 非終端ノードについても、その接頭辞の出現回数を返す。
   * 既定では新たに文字を読んだ位置で終わる一致だけを数える。
   * 空文字列の全境界を数えたい場合は include_initial=true とする。
   * ### 計算量
   * O(M+|s|) 時間、O(M) 追加空間（M は Trie のノード数）。
   * 一致位置の列挙・出力リンクの展開は行わない。
   */
  std::pair<std::vector<long long>,long long> match(
      std::string_view s, long long v = 0, bool include_initial = false) const {
    assert(0 <= v && v < size());
    std::vector<long long> cnt(size());
    if (include_initial) ++cnt[v];
    for (char c : s) {
      v = step(v,c);
      ++cnt[v];
    }
    // 失敗リンク先は常に浅いので、BFS の逆順で子の訪問数を伝播する。
    for (auto it = order.rbegin(); it != order.rend(); ++it)
      cnt[fail[*it]] += cnt[*it];
    return {std::move(cnt),v};
  }

  /**
   * @brief 指定した Trie ノード ID の順に出現回数を返す。
   * @return (回数列, 終了状態)。ids に重複があってもよい。
   * ### 計算量
   * O(M+|s|+K) 時間、O(M+K) 追加空間（K=ids.size()）。
   */
  std::pair<std::vector<long long>,long long> match(
      std::string_view s, const std::vector<long long>& ids,
      long long v = 0, bool include_initial = false) const {
    auto [cnt,end] = match(s,v,include_initial);
    std::vector<long long> res;
    res.reserve(ids.size());
    for (long long id : ids) {
      assert(0 <= id && id < size());
      res.push_back(cnt[id]);
    }
    return {std::move(res),end};
  }

  /**
   * @brief 1文字を読み、新たな一致総数（重複登録を含む）と終了状態を返す。
   * ### 計算量
   * O(1) 時間・空間。
   */
  std::pair<long long,long long> move(char c, long long v = 0) const {
    v = step(v,c);
    return {match_count(v),v};
  }

  /**
   * @brief s を読み、新たな一致総数（重複登録を含む）と終了状態を返す。
   * include_initial=true なら読む前の一致も含める。
   * ### 計算量
   * O(|s|+1) 時間、O(1) 追加空間。
   */
  std::pair<long long,long long> move(
      std::string_view s, long long v = 0, bool include_initial = false) const {
    assert(0 <= v && v < size());
    long long total = include_initial ? match_count(v) : 0;
    for (char c : s) {
      v = step(v,c);
      total += match_count(v);
    }
    return {total,v};
  }

  /** @brief 現在の位置に少なくとも1つのパターンが一致している。 */
  bool is_terminal(long long v) const { return matches[v] != 0; }
};
