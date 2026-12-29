#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

/**
 * @brief Mo のクエリ処理順序
 */
enum class MoOrder { Snake, Hilbert, Auto };

namespace mo_detail {

// 下位3ビットは回転・反転状態、上位2ビットは今回の象限の順序。
constexpr std::uint16_t hilbert_step(std::uint16_t state, std::uint64_t x,
                                     std::uint64_t y) {
  const auto quadrant = x ? (y ? 2ULL : 1ULL) : (y ? 3ULL : 0ULL);
  const auto seg = (quadrant + (state & 3)) & 3;
  constexpr std::uint16_t rotate[] = {3, 0, 0, 1};
  const auto digit = (state & 4) ? 3 - seg : seg;
  const auto reverse = (state & 4) ^ ((seg == 0 || seg == 3) ? 4 : 0);
  const auto next = ((state + rotate[seg]) & 3) | reverse;
  return static_cast<std::uint16_t>((digit << 3) | next);
}

// 4段分のヒルベルト曲線をまとめて計算する4 KiBのテーブル。
inline constexpr auto hilbert_table = [] {
  std::array<std::uint16_t, 8 * 16 * 16> table{};
  for (std::uint16_t s = 0; s < 8; ++s) {
    for (std::uint64_t x = 0; x < 16; ++x) {
      for (std::uint64_t y = 0; y < 16; ++y) {
        std::uint16_t state = s, key = 0;
        for (long long b = 3; b >= 0; --b) {
          const auto step = hilbert_step(state, (x >> b) & 1, (y >> b) & 1);
          key = (key << 2) | (step >> 3);
          state = step & 7;
        }
        table[(s << 8) | (x << 4) | y] = (key << 3) | state;
      }
    }
  }
  return table;
}();

// bits は座標のビット数。Key は少なくとも 2 * bits ビットを持つ。
template <class Key>
Key hilbert_key(std::uint64_t x, std::uint64_t y, long long bits) {
  Key key = 0;
  std::uint16_t state = 0;
  while (bits % 4 != 0) {
    --bits;
    const auto step = hilbert_step(state, (x >> bits) & 1, (y >> bits) & 1);
    key = (key << 2) | (step >> 3);
    state = step & 7;
  }
  while (bits != 0) {
    bits -= 4;
    const auto step = hilbert_table[(state << 8) | (((x >> bits) & 15) << 4) |
                                    ((y >> bits) & 15)];
    key = (key << 8) | (step >> 3);
    state = step & 7;
  }
  return key;
}

}  // namespace mo_detail

/**
 * @brief Mo's Algorithm による静的な区間クエリのオフライン処理
 * @tparam Order 蛇行順、ヒルベルト順、または端点移動回数による自動選択
 *
 * クエリは半開区間 [l, r) で登録する。区間の両端を1要素ずつ
 * 移動させる処理と、回答を記録する処理をコールバックとして指定する。
 * 点更新を含むクエリには対応しない。
 *
 * @par ユースケース
 * 更新のない配列で、区間内の異なる値の数・頻度の二乗和・転倒数などを大量に求める。
 * add_query(l,r) で半開区間を登録し、run のコールバックで端点移動と回答を実装する。転倒数のように左右で更新が異なる場合は4種類のコールバックを使う。
 *
 * 実装例（Verify）: `algorithm/verify/abc293-g.cpp`。
 */
template <MoOrder Order = MoOrder::Auto>
class Mo {
  struct Query {
    long long l, r;
  };

  long long N;
  std::vector<Query> queries;

  std::vector<long long> snake_order(long long block_size) const {
    const long long Q = queries.size();
    if (block_size == 0) {
      const long long width =
          Q == 1 ? N : static_cast<long long>(
                           N / std::sqrt(static_cast<long double>(Q)));
      block_size = std::max(1LL, width);
    }

    // ブロック番号と蛇行順序のキーを事前計算し、比較時の除算を避ける。
    struct OrderedQuery {
      long long block, key, id;
    };
    std::vector<OrderedQuery> sorted;
    sorted.reserve(Q);
    for (long long id = 0; id < Q; ++id) {
      const auto& [l, r] = queries[id];
      const long long block = l / block_size;
      sorted.push_back({block, block % 2 == 0 ? r : -r, id});
    }
    std::sort(sorted.begin(), sorted.end(), [&](const auto& a, const auto& b) {
      if (a.block != b.block) return a.block < b.block;
      if (a.key != b.key) return a.key < b.key;
      // 右端が同一の場合に左端がブロック内を無秩序に往復しないようにする。
      return queries[a.id].l < queries[b.id].l;
    });

    std::vector<long long> order;
    order.reserve(Q);
    for (const auto& q : sorted) order.push_back(q.id);
    return order;
  }

  template <class Key>
  std::vector<long long> hilbert_order(long long bits) const {
    const long long Q = queries.size();
    struct OrderedQuery {
      Key key;
      long long id;
    };
    std::vector<OrderedQuery> sorted;
    sorted.reserve(Q);
    for (long long id = 0; id < Q; ++id) {
      const auto& [l, r] = queries[id];
      sorted.push_back({mo_detail::hilbert_key<Key>(l, r, bits), id});
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
      return a.key < b.key;
    });

    std::vector<long long> order;
    order.reserve(Q);
    for (const auto& q : sorted) order.push_back(q.id);
    return order;
  }

  std::vector<long long> hilbert_order() const {
    // r == N も含むため、N 自身を表現できるビット数を利用する。
    const long long bits = std::bit_width(static_cast<std::uint64_t>(N));
    if (bits <= 32) return hilbert_order<std::uint64_t>(bits);
    return hilbert_order<__uint128_t>(bits);
  }

  __uint128_t move_count(const std::vector<long long>& order) const {
    // 各座標差は long long に収まるが、総和は収まらない可能性がある。
    __uint128_t count = 0;
    long long l = 0, r = 0;
    for (const auto id : order) {
      const auto& target = queries[id];
      count += l < target.l ? target.l - l : l - target.l;
      count += r < target.r ? target.r - r : r - target.r;
      l = target.l;
      r = target.r;
    }
    return count;
  }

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
   * @brief クエリを処理する順序を登録番号の列として返す
   * @param block_size Snake のブロック幅（Auto では Snake 候補に適用）。
   *        0なら N / sqrt(Q) を基準に自動決定する。
   *        Hilbert 指定時は0でなければならない。
   *
   * Auto は両方式の端点移動回数を初期区間 [0, 0) から比較する。
   * 同数の場合は Snake を採用する。コールバックは一切呼ばない。
   *
   * ### 計算量
   * Q をクエリ数とする。
   * Snake: O(Q log(Q + 1))。
   * Hilbert / Auto: O(Q log(Q + 1) + Q log(N + 1))。
   * いずれも追加メモリ O(Q)。
   */
  std::vector<long long> query_order(long long block_size = 0) const {
    assert(block_size >= 0);
    if constexpr (Order == MoOrder::Hilbert) assert(block_size == 0);
    if (queries.empty()) return {};
    if (queries.size() == 1) return {0};
    if constexpr (Order == MoOrder::Snake) {
      return snake_order(block_size);
    } else if constexpr (Order == MoOrder::Hilbert) {
      return hilbert_order();
    } else {
      auto snake = snake_order(block_size);
      auto hilbert = hilbert_order();
      if (move_count(hilbert) < move_count(snake)) return hilbert;
      return snake;
    }
  }

  /**
   * @brief 左右で独立した追加・削除処理を指定してクエリを実行する
   * @param add_left 左端に追加する要素の添字を受け取る
   * @param add_right 右端に追加する要素の添字を受け取る
   * @param erase_left 左端から削除する要素の添字を受け取る
   * @param erase_right 右端から削除する要素の添字を受け取る
   * @param answer 現在の区間が完成したとき、そのクエリの登録番号を受け取る
   * @param block_size 蛇行順のブロック幅（query_order と同じ）
   *
   * 呼び出し時のコールバック側の状態は空区間 [0, 0) とする。
   * answer の呼び出し順序は登録順とは限らない。実行後の状態は最後に
   * 処理した区間のまま残るため、再実行する場合は外部の状態を初期化する。
   * 実行中はクエリの追加を行わないこと。
   *
   * ### 計算量
   * Q をクエリ数、B を蛇行順のブロック幅とする（Q > 0）。
   * query_order の計算量に加え、端点移動回数と answer の Q 回呼び出し。
   * Snake の端点移動回数は O(QB + N min(Q, N/B + 1))、
   * 自動ブロック幅の場合 O(N sqrt(Q) + Q)。
   * Hilbert の端点移動回数は O(N sqrt(Q) + Q)。
   * Auto は両者の端点移動回数の小さい方。追加メモリ O(Q)。
   */
  template <class AL, class AR, class EL, class ER, class Answer>
  void run(AL&& add_left, AR&& add_right, EL&& erase_left, ER&& erase_right,
           Answer&& answer, long long block_size = 0) const {
    const auto order = query_order(block_size);
    long long l = 0, r = 0;
    for (const auto id : order) {
      const auto& target = queries[id];
      // 先に区間を広げることで、削除する要素は常に区間内に存在する。
      while (l > target.l) add_left(--l);
      while (r < target.r) add_right(r++);
      while (l < target.l) erase_left(l++);
      while (r > target.r) erase_right(--r);
      answer(id);
    }
  }

  /**
   * @brief 左右共通の追加・削除処理を指定してクエリを実行する
   * @param add 区間に追加する要素の添字を受け取る
   * @param erase 区間から削除する要素の添字を受け取る
   * @param answer 現在の区間が完成したとき、そのクエリの登録番号を受け取る
   * @param block_size 蛇行順のブロック幅（query_order と同じ）
   *
   * 状態の初期化、実行後の状態、計算量は左右独立版と同じ。
   */
  template <class Add, class Erase, class Answer>
  void run(Add&& add, Erase&& erase, Answer&& answer,
           long long block_size = 0) const {
    run(add, add, erase, erase, answer, block_size);
  }
};
