#pragma once

#include <array>
#include <cassert>
#include <string_view>
#include <vector>

/**
 * @brief 固定アルファベットの Trie。重複・空文字列を許容する。
 * @tparam Sigma 文字種数
 * @tparam Base 最初の文字（文字コードが連続するアルファベット）
 *
 * ルートは ID 0。ノードの ID は挿入後も有効。
 * ### 計算量
 * 長さ L の挿入・検索 O(L+1)（Sigma を定数とする）。
 * ノード数 M に対して O(M Sigma) 空間。
 *
 * @par ユースケース
 * 入力文字列を追加しながら、同じ接頭辞を持つ文字列の個数や完全一致の登録数を求める。
 * ABC353 E の共通接頭辞集計では各ノードの pass を使う。また insert の戻り値は AhoCorasick の状態IDとしても利用できる。
 *
 * 実装例（Verify）: `string/verify/abc353-e.cpp`。
 */
template <long long Sigma = 26, char Base = 'a'>
class Trie {
  static_assert(Sigma > 0);

 public:
  struct Node {
    std::array<long long, Sigma> next;
    long long pass = 0; ///< この接頭辞を持つ挿入済み文字列の個数
    long long terminal = 0; ///< この頂点で終わる挿入済み文字列の個数
    Node() { next.fill(-1); }
  };

  static long long index(char c) {
    const long long i = static_cast<long long>(c) - Base;
    assert(0 <= i && i < Sigma);
    return i;
  }

 private:
  std::vector<Node> nodes{1};

 public:
  long long size() const { return nodes.size(); }
  const Node& operator[](long long v) const { return nodes[v]; }

  /** @brief s を挿入し、終端ノードの ID を返す。 */
  long long insert(std::string_view s) {
    long long v = 0;
    ++nodes[v].pass;
    for (char c : s) {
      const long long k = index(c);
      if (nodes[v].next[k] == -1) {
        nodes[v].next[k] = nodes.size();
        nodes.emplace_back();
      }
      v = nodes[v].next[k];
      ++nodes[v].pass;
    }
    ++nodes[v].terminal;
    return v;
  }

  /** @brief s に対応するノード（存在しないなら -1）。 */
  long long find(std::string_view s) const {
    long long v = 0;
    for (char c : s) {
      v = nodes[v].next[index(c)];
      if (v == -1) break;
    }
    return v;
  }

  /** @brief s を接頭辞として持つ挿入済み文字列の個数。 */
  long long prefix_count(std::string_view s) const {
    const long long v = find(s);
    return v == -1 ? 0 : nodes[v].pass;
  }

  /** @brief s と等しい挿入済み文字列の個数。 */
  long long count(std::string_view s) const {
    const long long v = find(s);
    return v == -1 ? 0 : nodes[v].terminal;
  }
};
