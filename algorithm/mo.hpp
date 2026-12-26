#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>

/**
 * @brief Mo's Algorithm による静的な区間クエリのオフライン処理
 *
 * クエリは半開区間 [l, r) で登録する。区間の両端を1要素ずつ
 * 移動させる処理と、回答を記録する処理をコールバックとして指定する。
 * 点更新を含むクエリには対応しない。
 */
class Mo {
  struct Query {
    long long l, r;
  };

  long long N;
  std::vector<Query> queries;

 public:
  /**
   * @brief 長さ n の列に対する Mo を構築する
   *
   * ### 計算量
   * O(1)
   */
  explicit Mo(long long n) : N(n) { assert(n >= 0); }

  /**
   * @brief 半開区間 [l, r) のクエリを追加する
   * @return クエリの登録番号（0-indexed）
   *
   * ### 計算量
   * 償却 O(1)
   */
  long long add_query(long long l, long long r) {
    assert(0 <= l && l <= r && r <= N);
    const long long id = queries.size();
    queries.push_back({l, r});
    return id;
  }

  /**
   * @brief 左右で独立した追加・削除処理を指定してクエリを実行する
   * @param add_left 左端に追加する要素の添字を受け取る
   * @param add_right 右端に追加する要素の添字を受け取る
   * @param erase_left 左端から削除する要素の添字を受け取る
   * @param erase_right 右端から削除する要素の添字を受け取る
   * @param answer 現在の区間が完成したとき、そのクエリの登録番号を受け取る
   * @param block_size ブロック幅。0なら N / sqrt(Q) を基準に自動決定する
   *
   * 呼び出し時のコールバック側の状態は空区間 [0, 0) とする。
   * answer の呼び出し順序は登録順とは限らない。実行後の状態は最後に
   * 処理した区間のまま残るため、再実行する場合は外部の状態を初期化する。
   * 実行中はクエリの追加を行わないこと。
   *
   * ### 計算量
   * Q をクエリ数、B をブロック幅とする（Q > 0）。
   * ソート O(Q log Q)、端点の移動回数 O(QB + N min(Q, N/B + 1))、
   * answer の呼び出し Q 回、追加メモリ O(Q)。
   * 自動設定では端点の移動回数 O(N sqrt(Q) + Q)。
   * 各コールバックが O(1) なら全体 O(Q log Q + N sqrt(Q) + Q)。
   */
  template <class AL, class AR, class EL, class ER, class Answer>
  void run(AL&& add_left, AR&& add_right, EL&& erase_left, ER&& erase_right,
           Answer&& answer, long long block_size = 0) const {
    assert(block_size >= 0);
    const long long Q = queries.size();
    if (Q == 0) return;
    if (block_size == 0) {
      const long long width = Q == 1
                                  ? N
                                  : static_cast<long long>(
                                        N / std::sqrt(static_cast<long double>(Q)));
      block_size = std::max(1LL, width);
    }

    // ブロック番号と蛇行順序のキーを事前計算し、比較時の除算を避ける。
    struct OrderedQuery {
      long long block, key, id;
    };
    std::vector<OrderedQuery> order;
    order.reserve(Q);
    for (long long id = 0; id < Q; ++id) {
      const auto& [l, r] = queries[id];
      const long long block = l / block_size;
      order.push_back({block, block % 2 == 0 ? r : -r, id});
    }
    std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) {
      if (a.block != b.block) return a.block < b.block;
      return a.key < b.key;
    });

    long long l = 0, r = 0;
    for (const auto& q : order) {
      const auto& target = queries[q.id];
      // 先に区間を広げることで、削除する要素は常に区間内に存在する。
      while (l > target.l) add_left(--l);
      while (r < target.r) add_right(r++);
      while (l < target.l) erase_left(l++);
      while (r > target.r) erase_right(--r);
      answer(q.id);
    }
  }

  /**
   * @brief 左右共通の追加・削除処理を指定してクエリを実行する
   * @param add 区間に追加する要素の添字を受け取る
   * @param erase 区間から削除する要素の添字を受け取る
   * @param answer 現在の区間が完成したとき、そのクエリの登録番号を受け取る
   * @param block_size ブロック幅。0なら自動決定する
   *
   * 状態の初期化、実行後の状態、計算量は左右独立版と同じ。
   */
  template <class Add, class Erase, class Answer>
  void run(Add&& add, Erase&& erase, Answer&& answer,
           long long block_size = 0) const {
    run(add, add, erase, erase, answer, block_size);
  }
};
