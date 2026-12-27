#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <utility>
#include <vector>

#include "geometry/point.hpp"

namespace convex_hull_impl {

template <class P>
inline std::vector<P> build(std::vector<P> points, bool include_collinear) {
  std::sort(points.begin(), points.end());
  points.erase(std::unique(points.begin(), points.end()), points.end());
  if (points.size() <= 2) return points;

  // 共線点も含める場合、全点が共線だと上下の鎖が重複する。
  if (include_collinear &&
      std::all_of(points.begin() + 1, points.end() - 1, [&](const auto& p) {
        return orientation(points.front(), points.back(), p) == 0;
      })) {
    return points;
  }

  std::vector<P> hull;
  hull.reserve(points.size() + 1);
  auto append = [&](const auto& p, std::size_t start) {
    while (hull.size() >= start + 2) {
      const auto s = orientation(hull[hull.size() - 2], hull.back(), p);
      if (s > 0 || (include_collinear && s == 0)) break;
      hull.pop_back();
    }
    hull.push_back(p);
  };

  // 下側の鎖と上側の鎖を一つの vector に構築する。
  for (const auto& p : points) append(p, 0);
  const auto start = hull.size() - 1;
  for (auto it = points.rbegin() + 1; it != points.rend(); ++it) {
    append(*it, start);
  }
  hull.pop_back();  // 始点の重複を除く。
  return hull;
}

}  // namespace convex_hull_impl

/**
 * @brief Andrew の monotone chain により点集合の凸包を求める。
 * @param points 点集合 (x, y)。重複点は除去する。
 * @param include_collinear true なら凸包の辺上の点もすべて含める。
 * @return 辞書順最小の点から反時計回りに並ぶ凸包。始点の重複はない。
 *
 * 空集合、1 点、全点が共線の場合にも対応する。
 * 全点が共線の場合、false なら両端点、true なら全相異点を辞書順に返す。
 *
 * 64 bit 以下の整数座標では全値域で外積の符号を厳密に判定する。
 * 浮動小数点座標は有限値を要求し、外積の途中計算がオーバーフロー
 * しないことを前提とする。EPS による近似判定は行わず、
 * 丸め誤差による退化判定の誤りが起こり得る。
 *
 * ### 計算量
 * 時間 O(N log N)、空間 O(N)
 *
 * @par ユースケース
 * 平面上の点集合の外周だけを残したいとき、例えば包囲多角形の面積や最遠点対の前処理に使う。
 * 凸包順の頂点列を凸多角形の内外判定や rotating calipers に渡すときは、辺上の中間点を除く既定の設定を使う。
 *
 * 実装例（Verify）: `geometry/verify/aoj_cgl_4_a.cpp`、`geometry/verify/lc_static_convex_hull.cpp`。
 */
template <geometry_impl::Coordinate T>
inline std::vector<std::pair<T, T>> convex_hull(
    std::vector<std::pair<T, T>> points, bool include_collinear = false) {
  return convex_hull_impl::build(std::move(points), include_collinear);
}

/// @brief Point 型の点集合の凸包。仕様・計算量は std::pair 版と同じ。
// T を明示して初期化リストを渡す既存の std::pair 版と曖昧に
// ならないよう、こちらは点型 P そのものから推論する。
template <class P>
  requires std::same_as<P, Point<typename P::value_type>>
inline std::vector<P> convex_hull(
    std::vector<P> points, bool include_collinear = false) {
  return convex_hull_impl::build(std::move(points), include_collinear);
}
