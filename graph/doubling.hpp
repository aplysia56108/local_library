#pragma once

/**
 * @file
 * @par ユースケース
 * 要素ごとに「次の状態」が定まる系で、K回後の状態や途中で得る値を大量に問い合わせる。
 * 遷移先のみなら Doubling::query(s,k)、経路の集約も必要なら DoublingMonoid::prod(s,k)。単調条件が限界になる歩数には max_right を利用する。
 */

#include <cassert>
#include <limits>
#include <vector>

#include "common/monoid.hpp"

/**
 * @brief ダブリングによる遷移先の高速計算
 *
 * next[v] は [0, N) または -1。-1 は遷移終了を表す。
 */
class Doubling {
 protected:
  long long N;  // 内部では頂点Nを終端番兵として扱う。
  std::vector<std::vector<long long>> table;

 public:
  /**
   * @brief コンストラクタ
   * @param next 各頂点から1手進んだ先の頂点
   * @param d 移動回数を表現するビット数
   *
   * ### 計算量
   * O((N + 1)d)
   */
  explicit Doubling(const std::vector<long long>& next, long long d = 64)
      : N(next.size()) {
    assert(d > 0);
    table.resize(d, std::vector<long long>(N + 1, N));
    for (long long j = 0; j < N; ++j) {
      assert(-1 <= next[j] && next[j] < N);
      table[0][j] = next[j] == -1 ? N : next[j];
    }

    for (long long i = 1; i < d; ++i)
      for (long long j = 0; j < N; ++j)
        table[i][j] = table[i - 1][table[i - 1][j]];
  }

  /**
   * @brief sからmove_cnt手進んだ先の頂点を求める
   * @param s 開始頂点（-1も可）
   * @param move_cnt 移動回数（非負、dビット以内）
   * @return 遷移が終了した場合は-1
   *
   * ### 計算量
   * O(log(move_cnt + 1) + 1)
   */
  template <class T = long long>
  long long query(long long s, T move_cnt) const {
    assert(-1 <= s && s < N);
    assert(move_cnt >= 0);

    if (s == -1) s = N;
    long long d = 0;
    while (move_cnt) {
      assert(d < static_cast<long long>(table.size()));
      if (move_cnt & 1) s = table[d][s];
      ++d;
      move_cnt >>= 1;
    }
    return s == N ? -1 : s;
  }
};

/**
 * @brief モノイド付きダブリング
 * @tparam Monoid value_type、op(a,b)、e() を持つモノイド。
 * 結合演算は遷移順に適用する。
 *
 * 各有効な辺 v -> next[v] に値 value[v] を対応させる。
 * next[v] == -1 の場合は辺が存在せず、value[v] は無視する。
 */
template <class Monoid>
class DoublingMonoid : public Doubling {
 public:
  using value_type = typename Monoid::value_type;

 private:
  std::vector<std::vector<value_type>> products;

 public:
  /**
   * @brief 遷移先と各辺の値から構築する
   * @param next 各頂点の遷移先
   * @param value 各頂点から出る辺の値
   * @param d 移動回数を表現するビット数
   *
   * ### 計算量
   * O((N + 1)d)
   */
  DoublingMonoid(const std::vector<long long>& next,
                 const std::vector<value_type>& value, long long d = 64)
      : Doubling(next, d) {
    assert(value.size() == next.size());
    products.resize(d, std::vector<value_type>(N + 1, Monoid::e()));
    for (long long j = 0; j < N; ++j)
      if (next[j] != -1) products[0][j] = value[j];

    for (long long i = 1; i < d; ++i)
      for (long long j = 0; j < N; ++j) {
        const auto mid = table[i - 1][j];
        products[i][j] = Monoid::op(products[i - 1][j], products[i - 1][mid]);
      }
  }

  /**
   * @brief sからmove_cnt手分の辺のモノイド積を求める
   *
   * 遷移が途中で終了する場合は、実際に通過した辺のみを集約する。
   * move_cntは非負かつ構築時のdビット以内であること。
   *
   * ### 計算量
   * O(log(move_cnt + 1) + 1)
   */
  template <class T = long long>
  value_type prod(long long s, T move_cnt) const {
    assert(-1 <= s && s < N);
    assert(move_cnt >= 0);
    value_type res = Monoid::e();
    if (s == -1) s = N;
    long long d = 0;
    while (move_cnt) {
      assert(d < static_cast<long long>(table.size()));
      if (move_cnt & 1) {
        res = Monoid::op(res, products[d][s]);
        s = table[d][s];
      }
      ++d;
      move_cnt >>= 1;
    }
    return res;
  }

  /**
   * @brief 条件を満たす最大の有効な移動回数を求める
   * @param s 開始頂点（-1も可）
   * @param f 累積値に対する単調な述語。f(Monoid::e()) == true が必要
   * @param limit 移動回数の上限（非負）
   * @return limitとテーブルの表現範囲内で、遷移が終了せず
   *         f(prod(s, k)) が真となる最大のk。s == -1なら0。
   *
   * ### 計算量
   * O(min(d, log(limit + 1)) + 1)
   */
  template <class F, class T = long long>
  T max_right(long long s, F f,
              T limit = std::numeric_limits<long long>::max()) const {
    assert(-1 <= s && s < N);
    assert(limit >= 0);
    value_type res = Monoid::e();
    assert(f(res));
    if (s == -1 || limit == 0) return 0;

    long long bits = 0;
    for (T x = limit; x && bits < static_cast<long long>(table.size());
         x >>= 1)
      ++bits;

    T count = 0;
    for (long long i = bits; i-- > 0;) {
      const T step = T{1} << i;
      if (step > limit - count || table[i][s] == N) continue;
      value_type candidate = Monoid::op(res, products[i][s]);
      if (f(candidate)) {
        res = candidate;
        s = table[i][s];
        count += step;
      }
    }
    return count;
  }
};

using SumDoubling = DoublingMonoid<SumMonoid>;
using MinDoubling = DoublingMonoid<MinMonoid>;
using MaxDoubling = DoublingMonoid<MaxMonoid>;
using GcdDoubling = DoublingMonoid<GcdMonoid>;

template <class mint>
using AffineDoubling = DoublingMonoid<AffineMonoid<mint>>;

/** @brief 結合演算 Op と単位元生成 E を直接指定する別名。 */
template <class T, auto Op, auto E>
using DoublingWithOp = DoublingMonoid<Monoid<T, Op, E>>;
