#pragma once

#include <cassert>
#include <vector>

/**
 * @brief ダブリングによる遷移先の高速計算
 *
 * 各頂点からの遷移先が一意に定まる場合に、
 * 任意の回数だけ遷移した後の頂点を求める。
 */
class Doubling {
  long long N;
  std::vector<std::vector<long long>> table;

 public:
  /**
   * @brief コンストラクタ
   * @param next 各頂点から1手進んだ先の頂点
   * @param d 移動回数を表現するビット数
   *
   * ### 計算量
   * O(Nd)
   */
  explicit Doubling(const std::vector<long long>& next, long long d = 64)
      : N(next.size()) {
    assert(d > 0);
    table.resize(d, std::vector<long long>(N));
    table[0] = next;

    for (long long i = 1; i < d; ++i)
      for (long long j = 0; j < N; ++j)
        table[i][j] = table[i - 1][table[i - 1][j]];
  }

  /**
   * @brief sからmove_cnt手進んだ先の頂点を求める
   * @param s 開始頂点
   * @param move_cnt 移動回数
   *
   * ### 計算量
   * O(log(move_cnt + 1) + 1)
   */
  template <class T = long long>
  long long query(long long s, T move_cnt) const {
    assert(0 <= s && s < N);
    assert(move_cnt >= 0);

    long long d = 0;
    while (move_cnt) {
      assert(d < static_cast<long long>(table.size()));
      if (move_cnt & 1) s = table[d][s];
      ++d;
      move_cnt >>= 1;
    }
    return s;
  }
};