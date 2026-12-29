#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"
#include "geometry/distance-compare.hpp"

namespace farthest_pair_impl {

// (b-a) x (d-c) の符号。任意の 2 辺の方向を比較するため、
// 64 bit 整数座標の差を元の座標型で計算しない。
template <geometry_impl::Coordinate T>
inline constexpr long long edge_turn(const Point<T>& a, const Point<T>& b,
                                     const Point<T>& c, const Point<T>& d) {
  using W = geometry_impl::Wide<T>;
  const W x = W(b.x) - W(a.x), y = W(b.y) - W(a.y);
  const W u = W(d.x) - W(c.x), v = W(d.y) - W(c.y);
  if constexpr (std::integral<T> && sizeof(T) > 4) {
    const auto [ln, lm] = geometry_impl::signed_product(x, v);
    const auto [rn, rm] = geometry_impl::signed_product(y, u);
    if (ln != rn) return ln ? -1 : 1;
    if (lm == rm) return 0;
    return ((lm > rm) != ln) ? 1 : -1;
  } else {
    const auto z = x * v - y * u;
    return z > 0 ? 1 : z < 0 ? -1 : 0;
  }
}

template <geometry_impl::Coordinate T, class P>
inline std::optional<std::pair<long long, long long>> on_hull(const std::vector<P>& p) {
  const auto n = p.size();
  if (n < 2) return std::nullopt;
  if (n == 2) return std::pair{0LL, 1LL};
  using geometry_impl::as_point;
  auto next = [&](std::size_t i) { return i + 1 == n ? 0 : i + 1; };

  auto ans = std::pair{0LL, 1LL};
  auto best = geometry_impl::distance_key(as_point(p[0]), as_point(p[1]));
  auto update = [&](std::size_t i, std::size_t j) {
    const auto d = geometry_impl::distance_key(as_point(p[i]), as_point(p[j]));
    if (d > best) {
      best = d;
      ans = geometry_impl::ordered_pair(static_cast<long long>(i),
                                        static_cast<long long>(j));
    }
  };

  // Rotating Calipers。辺 i の反対側の支持点 j を単調に進める。
  std::size_t j = 1;
  for (std::size_t i = 0; i < n; ++i) {
    const auto ni = next(i);
    auto turn = edge_turn(as_point(p[i]), as_point(p[ni]),
                          as_point(p[j]), as_point(p[next(j)]));
    while (turn > 0) {
      j = next(j);
      turn = edge_turn(as_point(p[i]), as_point(p[ni]),
                       as_point(p[j]), as_point(p[next(j)]));
    }
    update(i, j);
    update(ni, j);
    // 相対する辺が平行なら、支持辺のもう一方の端点も候補。
    if (turn == 0) {
      update(i, next(j));
      update(ni, next(j));
    }
  }
  return ans;
}

template <geometry_impl::Coordinate T, class P>
inline std::optional<std::pair<long long, long long>> solve(const std::vector<P>& p) {
  if (p.size() < 2) return std::nullopt;
  if (p.size() == 2) return std::pair{0LL, 1LL};
  const auto hull = convex_hull(p);
  if (hull.size() == 1) return std::pair{0LL, 1LL};
  const auto [i, j] = on_hull<T>(hull).value();
  // 凸包の点を元の入力の添字に戻す。選んだ座標は相異なる。
  const auto a = std::find(p.begin(), p.end(), hull[i]) - p.begin();
  const auto b = std::find(p.begin(), p.end(), hull[j]) - p.begin();
  return geometry_impl::ordered_pair(static_cast<long long>(a),
                                    static_cast<long long>(b));
}

}  // namespace farthest_pair_impl

/**
 * @brief 凸包の直径を与える相異なる 2 頂点を Rotating Calipers で求める。
 * @pre 3 点以上なら、厳密に凸な多角形の頂点を反時計回りに並べた点列
 * （辺上の非頂点や始点の再掲を含まない）。通常の convex_hull(points)
 * の結果をそのまま利用できる。0,1,2 点にも対応する。
 * @return 凸包内の 0-indexed 添字 (i,j), i < j。2 点未満なら nullopt。
 * 同距離の最適解が複数あればそのうち 1 組。
 *
 * 整数座標は 64 bit 以下の全値域で厳密。浮動小数点座標では有限値・
 * 安全な途中計算を要求し、丸め誤差による判定の誤りがあり得る。
 * ### 計算量
 * 時間 O(N)、補助空間 O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<std::pair<long long, long long>>
farthest_pair_on_hull(const std::vector<Point<T>>& hull) {
  return farthest_pair_impl::on_hull<T>(hull);
}

/// @brief std::pair 版。仕様・計算量は Point 版と同じ。
template <geometry_impl::Coordinate T>
inline std::optional<std::pair<long long, long long>>
farthest_pair_on_hull(const std::vector<std::pair<T, T>>& hull) {
  return farthest_pair_impl::on_hull<T>(hull);
}

/**
 * @brief 点集合において Euclid 距離が最大になる相異なる 2 点を求める。
 * @return 元の入力における 0-indexed の添字 (i,j), i < j。
 * 2 点未満なら nullopt。同距離の最適解が複数あればそのうち 1 組。
 *
 * 凸包を構築してから Rotating Calipers を適用する。
 * 重複座標は別の点として扱い、全点が同一座標なら任意の 2 添字を返す。
 * 入力は変更しない。座標型・精度条件は farthest_pair_on_hull と同じ。
 * ### 計算量
 * 時間 O(N log N)、空間 O(N)
 *
 * @par ユースケース
 * 点集合内で距離が最大の2点を探す問題に使う。全組の比較を凸包＋Rotating Calipers に置き換える。
 * 既に厳密な凸包を持つ場合は farthest_pair_on_hull で重複する前処理を省く。
 *
 * 実装例（Verify）: `geometry/verify/lc_furthest_pair.cpp`。
 */
template <geometry_impl::Coordinate T>
inline std::optional<std::pair<long long, long long>>
farthest_pair(const std::vector<Point<T>>& points) {
  return farthest_pair_impl::solve<T>(points);
}

/// @brief std::pair 版。仕様・計算量は Point 版と同じ。
template <geometry_impl::Coordinate T>
inline std::optional<std::pair<long long, long long>>
farthest_pair(const std::vector<std::pair<T, T>>& points) {
  return farthest_pair_impl::solve<T>(points);
}
