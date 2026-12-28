#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

/**
 * @brief 動的 Li Chao Tree。直線・線分の追加と点での最小値（最大値）取得。
 * @tparam T 直線の係数および評価値の型。既定値は long long。
 * @tparam Min 最小値を求める場合 true、最大値を求める場合 false。
 * @details
 * 整数座標の半開区間 [xmin, xmax) を管理する。座標圧縮は不要。
 * 直線・線分の追加順、クエリ座標の順序に制約はない。
 * 評価に用いる a*x および a*x+b は T の範囲内に収まる必要がある。
 * 64bit 整数の係数・座標で積が大きくなる場合は T=__int128_t を指定する。
 * 追加した直線・線分の個別削除には対応しない。
 *
 * ### 計算量
 * W = xmax - xmin（数学的な区間幅）、L = 1 + log W。
 * 直線追加・点クエリは O(L)、線分追加は O(L^2)。
 * 直線追加1回あたり高々1ノード、線分追加1回あたり O(L) ノードを追加する。
 * ノード確保は償却計算量。
 *
 * @par ユースケース
 * DP の遷移が min/max(a_j*x+b_j) と変形でき、直線の追加順もクエリ座標の順も単調でない場合に使う。
 * 有効期間が x の区間に限られる候補は add_segment(l,r,a,b)、全域の候補は add_line(a,b)。挿入のみで削除はできず、整数の管理範囲を先に決める。
 *
 * 実装例（Verify）: `data-structure/cht/verify/lc_line_add_get_min.cpp`、`data-structure/cht/verify/lc_segment_add_get_min.cpp`。
 */
template <class T = long long, bool Min = true>
class DynamicLiChaoTree {
  using Id = std::uint32_t;
  static constexpr Id nil = 0;

  struct Line {
    T a, b;
    T eval(long long x) const { return a * static_cast<T>(x) + b; }
  };

  struct Node {
    std::optional<Line> line;
    Id ch[2]{};
  };

  long long xmin, xmax;
  std::vector<Node> pool{Node{}};
  Id root = nil;

  static bool better(const T& a, const T& b) {
    if constexpr (Min) return a < b;
    else return b < a;
  }

  Id allocate(std::optional<Line> line = std::nullopt) {
    assert(pool.size() <= std::numeric_limits<Id>::max());
    const auto id = static_cast<Id>(pool.size());
    pool.push_back(Node{line, {}});
    return id;
  }

  // 区間全体に直線を追加し、部分木の根 ID を返す。
  Id insert_line(Id id, long long l, long long r, Line f) {
    if (id == nil) return allocate(f);
    auto& line = pool[id].line;
    if (!line) {
      line = f;
      return id;
    }

    const bool lo = better(f.eval(l), line->eval(l));
    const bool hi = better(f.eval(r - 1), line->eval(r - 1));
    if (!lo && !hi) return id;
    if (lo && hi) {
      line = f;
      return id;
    }

    const auto m = std::midpoint(l, r);
    const bool mid = better(f.eval(m), line->eval(m));
    if (mid) std::swap(f, *line);
    const bool right = lo == mid;
    // 再帰中の vector 再確保に備え、子 ID の代入は再帰から戻った後に行う。
    const auto child = insert_line(pool[id].ch[right], right ? m : l,
                                   right ? r : m, f);
    pool[id].ch[right] = child;
    return id;
  }

  Id insert_segment(Id id, long long l, long long r,
                    long long ql, long long qr, const Line& f) {
    if (qr <= l || r <= ql) return id;
    if (ql <= l && r <= qr) return insert_line(id, l, r, f);
    if (id == nil) id = allocate();

    const auto m = std::midpoint(l, r);
    if (ql < m) {
      const auto child = insert_segment(pool[id].ch[0], l, m, ql, qr, f);
      pool[id].ch[0] = child;
    }
    if (m < qr) {
      const auto child = insert_segment(pool[id].ch[1], m, r, ql, qr, f);
      pool[id].ch[1] = child;
    }
    return id;
  }

 public:
  /**
   * @brief 整数座標の管理範囲 [xmin, xmax) を指定する。
   * @pre xmin < xmax
   *
   * ### 計算量
   * O(1)
   */
  DynamicLiChaoTree(long long xmin, long long xmax) : xmin(xmin), xmax(xmax) {
    assert(xmin < xmax);
  }

  /**
   * @brief 全域に直線 y = ax+b を追加する。
   *
   * ### 計算量
   * O(1 + log W)（ノード確保は償却）
   */
  void add_line(T a, T b) {
    root = insert_line(root, xmin, xmax, {a, b});
  }

  /**
   * @brief 半開区間 [l, r) にのみ直線 y = ax+b を追加する。
   * @pre xmin <= l <= r <= xmax
   * @details l == r のときは何もしない。
   *
   * ### 計算量
   * O((1 + log W)^2)（ノード確保は償却）
   */
  void add_segment(long long l, long long r, T a, T b) {
    assert(xmin <= l && l <= r && r <= xmax);
    if (l == r) return;
    root = insert_segment(root, xmin, xmax, l, r, {a, b});
  }

  /**
   * @brief x における最小値（または最大値）を返す。
   * @return 有効な直線・線分がない場合 std::nullopt。
   * @pre xmin <= x < xmax
   *
   * ### 計算量
   * O(1 + log W)。ノードを確保しない。
   */
  std::optional<T> query(long long x) const {
    assert(xmin <= x && x < xmax);
    std::optional<T> ans;
    auto l = xmin, r = xmax;
    Id id = root;
    while (id != nil) {
      const auto& n = pool[id];
      if (n.line) {
        const auto y = n.line->eval(x);
        if (!ans || better(y, *ans)) ans = y;
      }
      if (l + 1 == r) break;
      const auto m = std::midpoint(l, r);
      const bool right = m <= x;
      id = n.ch[right];
      if (right) l = m;
      else r = m;
    }
    return ans;
  }

  /**
   * @brief 全直線・線分を削除する。管理範囲と確保済み容量を維持する。
   *
   * ### 計算量
   * O(使用ノード数)
   */
  void clear() {
    root = nil;
    pool.resize(1);
  }

  /**
   * @brief 指定したノード数（番兵を除く）までの容量を事前確保する。
   *
   * ### 計算量
   * 再確保が発生する場合 O(使用ノード数)、それ以外 O(1)。
   */
  void reserve(std::size_t n) {
    assert(n <= std::numeric_limits<Id>::max());
    pool.reserve(n + 1);
  }
};
