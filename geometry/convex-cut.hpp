#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <utility>
#include <vector>

#include "geometry/convex-hull.hpp"
#include "geometry/convex-polygon.hpp"
#include "geometry/line.hpp"

namespace convex_cut_impl {

template <geometry_impl::Coordinate T>
inline std::vector<Point<T>> extremes(const std::vector<Point<T>>& p) {
  if (p.empty()) return {};
  const auto [lo, hi] = std::minmax_element(p.begin(), p.end());
  if (*lo == *hi) return {*lo};
  return {*lo, *hi};
}

// 凸多角形の巡回順を正規化する。隣接重複点・辺上の中間点を除き、
// 辞書順最小頂点から反時計回りに並べる。共線の場合は両端点。
template <polygon_impl::PointLike P>
inline auto normalize(const std::vector<P>& points) {
  using T = polygon_impl::Coord<P>;
  std::vector<Point<T>> p;
  p.reserve(points.size());
  for (const auto& q : points) {
    const auto& v = polygon_impl::as_point(q);
    if (p.empty() || p.back() != v) p.push_back(v);
  }
  if (p.size() >= 2 && p.front() == p.back()) p.pop_back();
  if (p.size() <= 2) return extremes(p);

  std::vector<Point<T>> h;
  h.reserve(p.size());
  const auto n = p.size();
  long long sign = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto s = orientation(p[i == 0 ? n - 1 : i - 1], p[i],
                               p[i + 1 == n ? 0 : i + 1]);
    if (s == 0) continue;
    if (sign == 0) sign = s;
    h.push_back(p[i]);
  }
  if (h.size() <= 2) return extremes(p);
  if (sign < 0) std::reverse(h.begin(), h.end());
  std::rotate(h.begin(), std::min_element(h.begin(), h.end()), h.end());
  return h;
}

// a, b が l の厳密に異なる側にある場合の交点。外積の実数化は
// 整数の積の差を先に取る det_real を使い、近い側の端点から補間する。
template <geometry_impl::Coordinate T>
inline Point<long double> crossing(const Point<T>& a, const Point<T>& b,
                                     const Line<T>& l) {
  const auto d = geometry_impl::direction(l);
  const auto x = std::abs(geometry_impl::det_real(d, geometry_impl::delta(a, l.a)));
  const auto y = std::abs(geometry_impl::det_real(d, geometry_impl::delta(b, l.a)));
  Point<long double> result;
  if (x <= y) {
    const auto t = x / y;
    result = geometry_impl::point_at(a, geometry_impl::delta(b, a), t / (1 + t));
  } else {
    const auto t = y / x;
    result = geometry_impl::point_at(b, geometry_impl::delta(a, b), t / (1 + t));
  }
  // 軸平行な直線・辺では該当座標が既知なので補間誤差を残さない。
  if (l.a.x == l.b.x) result.x = l.a.x;
  if (l.a.y == l.b.y) result.y = l.a.y;
  if (a.x == b.x) result.x = a.x;
  if (a.y == b.y) result.y = a.y;
  return result;
}

// 辞書順最小点から最大点までの下側・上側の鎖。どちらも辞書順で単調。
// 参照だけなので、鎖の構築時に頂点のコピーは不要。
template <geometry_impl::Coordinate T>
struct Chain {
  const std::vector<Point<T>>& p;
  std::size_t last;
  bool upper;

  std::size_t size() const { return upper ? p.size() - last + 1 : last + 1; }

  const Point<T>& operator[](std::size_t i) const {
    return p[upper && i != 0 ? p.size() - i : i];
  }
};

// 辞書順区間が重なる辺だけを 2 ポインタで調べる。
// 端点での接触や共線部分は、別途「他方に含まれる頂点」として追加済み。
template <geometry_impl::Coordinate T>
inline void append_crossings(const Chain<T>& a, const Chain<T>& b,
                              std::vector<Point<long double>>& result) {
  std::size_t i = 0, j = 0;
  while (i + 1 < a.size() && j + 1 < b.size()) {
    const auto& p = a[i];
    const auto& q = a[i + 1];
    const auto& r = b[j];
    const auto& s = b[j + 1];
    if (p < s && r < q &&
        orientation(p, q, r) * orientation(p, q, s) < 0 &&
        orientation(r, s, p) * orientation(r, s, q) < 0) {
      result.push_back(crossing(p, q, Line<T>{r, s}));
    }
    if (q < s)
      ++i;
    else if (s < q)
      ++j;
    else {
      ++i;
      ++j;
    }
  }
}

}  // namespace convex_cut_impl

/**
 * @brief 凸多角形を有向直線 l で切断し、左側の閉半平面内の部分を返す。
 * @param points 凸多角形の巡回順の頂点列（CW/CCW）。共線の中間点を許す。
 * 空集合、点、線分、全点共線にも対応。
 * @param l 異なる 2 点を通る直線。直線上の点も残す。
 * @return long double 座標の頂点列。空・点・線分なら 0/1/2 点。
 * 正の面積を持つ場合は辞書順最小点から反時計回り（丸め誤差を除く）。
 * @note 整数座標の切断側の判定は全 64 bit 値域で厳密。
 * 交点・出力座標は丸め誤差を伴う。実数座標は EPS なし、有限値と
 * 安全な途中計算を前提とする。入力の凸性・巡回順は検証しない。
 * ### 計算量
 * O(N) 時間、O(N) 補助空間。
 */
template <polygon_impl::PointLike P>
inline std::vector<Point<long double>> convex_cut(
    const std::vector<P>& points, const Line<polygon_impl::Coord<P>>& l) {
  assert(l.valid());
  const auto p = convex_cut_impl::normalize(points);
  std::vector<Point<long double>> result;
  if (p.empty()) return result;
  result.reserve(p.size() + 2);
  const auto append = [&](Point<long double> q) {
    if (result.empty() || result.back() != q) result.push_back(q);
  };
  bool inside = false;
  auto a = orientation(l.a, l.b, p[0]);
  for (std::size_t i = 0; i < p.size(); ++i) {
    inside |= a > 0;
    if (a >= 0) append(p[i].template cast<long double>());
    // 線分は往復せず 1 辺だけを走査する。
    if (i + 1 == p.size() && p.size() <= 2) break;
    const auto j = i + 1 == p.size() ? 0 : i + 1;
    const auto b = orientation(l.a, l.b, p[j]);
    if (a * b < 0) append(convex_cut_impl::crossing(p[i], p[j], l));
    a = b;
  }
  if (result.size() >= 2 && result.front() == result.back()) result.pop_back();
  if (p.size() <= 2 || !inside || result.size() <= 2)
    return convex_cut_impl::extremes(result);
  std::rotate(result.begin(), std::min_element(result.begin(), result.end()),
              result.end());
  return result;
}

/**
 * @brief 2 つの閉凸多角形の共通部分を返す。
 * @pre 両頂点列は凸多角形の巡回順（CW/CCW、共線中間点可）。
 * 空集合、点、線分、全点共線にも対応。座標型は両者で同じ。
 * @return long double 座標の凸包（辞書順最小点から反時計回り、
 * 中間の共線点は除く）。空・点・線分なら 0/1/2 点。
 * @note 元の整数座標の頂点包含・辺の交差判定は全 64 bit 値域で厳密。
 * 交点と最終凸包は long double で計算するため、丸め誤差によって
 * 近接した頂点や退化した結果を区別できないことがある。
 * 実数座標は EPS なし、有限値と安全な途中計算を前提とする。
 * 入力の凸性・巡回順は検証しない。
 * ### 計算量
 * O((N+M) log(N+M)) 時間、O(N+M) 補助空間。
 * 頂点の包含は二分探索、辺同士の交差候補は単調鎖の 2 ポインタで列挙。
 */
template <polygon_impl::PointLike P, polygon_impl::PointLike Q>
  requires std::same_as<polygon_impl::Coord<P>, polygon_impl::Coord<Q>>
inline std::vector<Point<long double>> convex_polygon_intersection(
    const std::vector<P>& a, const std::vector<Q>& b) {
  const auto p = convex_cut_impl::normalize(a);
  const auto q = convex_cut_impl::normalize(b);
  if (p.empty() || q.empty()) return {};
  std::vector<Point<long double>> result;
  for (const auto& v : p)
    if (point_in_convex_polygon(q, v) != PointLocation::Outside)
      result.push_back(v.template cast<long double>());
  for (const auto& v : q)
    if (point_in_convex_polygon(p, v) != PointLocation::Outside)
      result.push_back(v.template cast<long double>());

  using T = polygon_impl::Coord<P>;
  if (p.size() >= 2 && q.size() >= 2) {
    const auto i = static_cast<std::size_t>(std::max_element(p.begin(), p.end()) - p.begin());
    const auto j = static_cast<std::size_t>(std::max_element(q.begin(), q.end()) - q.begin());
    for (bool upper_p : {false, true}) {
      if (upper_p && p.size() == 2) continue;
      for (bool upper_q : {false, true}) {
        if (upper_q && q.size() == 2) continue;
        convex_cut_impl::append_crossings(
            convex_cut_impl::Chain<T>{p, i, upper_p},
            convex_cut_impl::Chain<T>{q, j, upper_q}, result);
      }
    }
  }
  if (p.size() <= 2 || q.size() <= 2) return convex_cut_impl::extremes(result);
  return convex_hull(std::move(result));
}
