#pragma once

#include <array>
#include <queue>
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
 */
template <long long Sigma = 26, char Base = 'a'>
class AhoCorasick {
  using TrieType = Trie<Sigma, Base>;
  std::vector<std::array<long long, Sigma>> next;
  std::vector<long long> fail, matches;

 public:
  explicit AhoCorasick(const TrieType& trie)
      : next(trie.size()), fail(trie.size()), matches(trie.size()) {
    const long long n = trie.size();
    for (long long v = 0; v < n; ++v) {
      next[v] = trie[v].next;
      matches[v] = trie[v].terminal;
    }
    std::queue<long long> q;
    for (long long k = 0; k < Sigma; ++k) {
      const long long u = next[0][k];
      if (u == -1) next[0][k] = 0;
      else q.push(u);
    }
    while (!q.empty()) {
      const long long v = q.front();
      q.pop();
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

  /** @brief 現在の位置に少なくとも1つのパターンが一致している。 */
  bool is_terminal(long long v) const { return matches[v] != 0; }
};
