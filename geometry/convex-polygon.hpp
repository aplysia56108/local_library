#pragma once

#include <cassert>
#include <cstddef>
#include <vector>

#include "geometry/polygon.hpp"

/**
 * @brief 凸多角形に対する点の内外判定（境界を含む）。
 * @pre 頂点列は厳密な凸多角形の巡回順（時計回り・反時計回りどちらも可）。
 * 重複頂点・辺上の中間点を含まない。convex_hull(p) の結果を直接使える。
 * 0 点・1 点・2 点の場合は point_in_polygon と同じ扱い。
 * 整数座標は全値域で厳密。実数では EPS を使用しない。
 * ### 計算量
 * O(log N) 時間、O(1) 補助空間。凸性・巡回順の検証はしない。
 *
 * @par ユースケース
 * 凸多角形が固定され、数万〜数十万個の点が内部・境界・外部のどこかを繰り返し判定する。
 * 凸包の頂点列（辺上の中間点を含まない）に対して O(log N) で判定する。凹多角形や未検証の頂点列は point_in_polygon を使う。
 *
 * 実装例（Verify）: `geometry/verify/abc296_g.cpp`。
 */
template <polygon_impl::PointLike P>
inline PointLocation point_in_convex_polygon(const std::vector<P>& p,
                                             const P& query) {
  using enum PointLocation;
  const auto n = p.size();
  if (n < 3) return point_in_polygon(p, query);
  const auto& o = polygon_impl::as_point(p[0]);
  const auto& a = polygon_impl::as_point(p[1]);
  const auto& b = polygon_impl::as_point(p[n - 1]);
  const auto& q = polygon_impl::as_point(query);
  const auto sign = orientation(o, a, b);
  assert(sign != 0);
  const auto l = sign * orientation(o, a, q);
  const auto r = sign * orientation(o, b, q);
  if (l < 0 || r > 0) return Outside;
  if (l == 0) return polygon_impl::on_segment(o, a, q) ? Boundary : Outside;
  if (r == 0) return polygon_impl::on_segment(o, b, q) ? Boundary : Outside;

  std::size_t lo = 1, hi = n - 1;
  while (hi - lo > 1) {
    const auto mid = lo + (hi - lo) / 2;
    if (sign * orientation(o, polygon_impl::as_point(p[mid]), q) >= 0)
      lo = mid;
    else
      hi = mid;
  }
  const auto s = sign * orientation(polygon_impl::as_point(p[lo]),
                                    polygon_impl::as_point(p[hi]), q);
  return s < 0 ? Outside : s == 0 ? Boundary : Inside;
}
