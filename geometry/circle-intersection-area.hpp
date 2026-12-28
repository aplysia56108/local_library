#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <utility>
#include <vector>

#include "geometry/circle.hpp"
#include "geometry/polygon.hpp"

namespace circle_area_impl {

// x - sin(x) は小さい x で桁落ちするため Taylor 展開を使う。
inline long double angle_minus_sin(long double x) {
  if (x >= 0.125L) return x - std::sin(x);
  const auto z = x * x;
  return x * z * (1.0L / 6 - z * (1.0L / 120 - z * (1.0L / 5040 -
         z * (1.0L / 362880 - z / 39916800))));
}

inline long double circular_segment(long double r, long double t, long double h) {
  return r * r * (angle_minus_sin(2 * std::atan2(h, t)) / 2);
}

struct EdgeArea {
  long double value{};
  bool penetrates{};
};

// 原点を円の中心とし、辺の方向を x 軸に取る。
// k: 辺の y 座標、x0/x1: 辺の両端の x 座標、h: 円と支持直線の半弦長。
// 円の内部では三角形、外部では扇形の符号付き面積を積分する。
// 中心が多角形の外にある場合は全辺の扇形の和が 0 なので、
// 円内の区間の「三角形 - 扇形」だけを加算して桁落ちを減らす。
template <geometry_impl::Coordinate T>
inline EdgeArea edge_area(const Circle<T>& c, const Point<T>& a,
                          const Point<T>& b, bool correction) {
  if (a == b) return {};
  using namespace geometry_impl;
  const auto d = delta(b, a), da = delta(a, c.center), db = delta(b, c.center);
  const auto len = delta_norm(d);
  const long double r = c.r, r2 = r * r;
  const auto k = det_real(d, da) / len;
  const auto full = [&] {
    if (correction) return 0.0L;
    return r2 * (std::atan2(det_real(da, db), dot_real(da, db)) / 2);
  };

  bool secant;
  long double h = 0;
  if constexpr (std::integral<T>) {
    const auto [x, y] = circle_impl::line_products(c, Line<T>{a, b});
    secant = circle_impl::compare(x, y) < 0;
    if (secant) h = std::sqrt(circle_impl::difference_real(y, x)) / len;
  } else {
    secant = circle_line_intersection_count(c, Line<T>{a, b}) == 2;
    if (secant) h = circle_impl::height(r, std::abs(k));
  }
  if (!secant) return {full(), false};

  const auto ra = circle_point_relation(c, a), rb = circle_point_relation(c, b);
  using enum CirclePointRelation;
  // 支持直線が割線でも、線分が閉円板に触れるだけなら面積への寄与は扇形。
  const bool penetrates = ra == Inside || rb == Inside ||
      (dot_sign(d, da) < 0 && dot_sign(d, db) > 0);
  if (!penetrates) return {full(), false};
  if (k == 0) return {0, true};
  if (!correction && ra != Outside && rb != Outside)
    return {det_real(da, db) / 2, true};

  const auto x0 = dot_real(d, da) / len, x1 = dot_real(d, db) / len;
  const auto lo = std::max(x0, -h), hi = std::min(x1, h);
  if (hi <= lo) return {full(), true};  // 実数への丸めで区間が潰れた場合。

  const auto angle = [&](long double x, long double y) {
    return std::atan2(-k * (y - x), x * y + k * k);
  };
  if (!correction) {
    long double value = -k * (hi - lo) / 2;
    if (x0 < lo) value += r2 * (angle(x0, lo) / 2);
    if (hi < x1) value += r2 * (angle(hi, x1) / 2);
    return {value, true};
  }

  // |扇形 - 三角形| = (r^2*(theta-sin(theta)) +
  // (r^2-|u||v|)*sin(theta))/2。theta が小さくても安定に求める。
  const auto theta = std::abs(angle(lo, hi));
  const auto rho0 = std::hypot(lo, k), rho1 = std::hypot(hi, k);
  const auto deficit = [&](long double x, long double rho) {
    return std::max(0.0L, (h - x) * (h + x)) / (r + rho);
  };
  const auto dr0 = deficit(lo, rho0), dr1 = deficit(hi, rho1);
  const auto value = (r2 * angle_minus_sin(theta) +
                      (r * dr0 + rho0 * dr1) * std::sin(theta)) / 2;
  return {std::copysign(value, k), true};
}

}  // namespace circle_area_impl

/**
 * @brief 2 円板の共通部分の面積を long double で求める。
 * @note 内包・内接では小さい円の面積、外接・離れている場合は 0。
 * 半径 0・同一円にも対応する。整数の位置関係判定は全 64 bit 値域で厳密だが、
 * 面積自体は実数近似。有限値と安全な途中計算を前提とする。
 * ### 計算量
 * O(1) 時間、O(1) 補助空間。
 */
template <geometry_impl::Coordinate T>
inline long double intersection_area(const Circle<T>& a, const Circle<T>& b) {
  assert(a.valid() && b.valid());
  if (a.r == 0 || b.r == 0) return 0;
  using enum CircleRelation;
  const auto relation = circle_relation(a, b);
  if (relation == Separate || relation == ExternallyTangent) return 0;
  const auto limit = std::min(circle_area(a), circle_area(b));
  if (relation != Intersecting) return limit;

  const auto d = geometry_impl::delta_norm(geometry_impl::delta(a.center, b.center));
  const auto chord = circle_impl::chord_parameters(a, b, d, true);
  const auto area = circle_area_impl::circular_segment(a.r, chord.first, chord.height) +
                    circle_area_impl::circular_segment(b.r, chord.second, chord.height);
  return std::clamp(area, 0.0L, limit);
}

/**
 * @brief 円板と単純多角形の共通部分の面積を long double で求める。
 * @param p 巡回順の頂点列（CW/CCW、凹多角形も可）。点型は Point<T> または pair<T,T>。
 * @pre 自己交差・穴のない単純多角形。座標型は円と同じ。途中実数計算は有限。
 * 3 点未満・半径 0 の面積は 0。頂点の連続重複は読み飛ばす。
 * @note 元の整数座標で円・点・直線の関係を厳密に判定するが、面積は実数近似。
 * ほぼ退化した入力や桁の大きく異なる形状は丸め誤差に注意すること。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline long double intersection_area(const Circle<polygon_impl::Coord<P>>& c,
                                     const std::vector<P>& p) {
  assert(c.valid());
  if (c.r == 0 || p.size() < 3) return 0;
  const auto pa = polygon_area(p);
  if (pa == 0) return 0;
  const auto ca = circle_area(c);
  const auto limit = std::min(pa, ca);
  if (std::all_of(p.begin(), p.end(), [&](const P& v) {
        return contains(c, polygon_impl::as_point(v));
      })) return limit;

  const P center{c.center.x, c.center.y};
  const auto loc = point_in_polygon(p, center);
  const bool correction = loc == PointLocation::Outside;
  bool penetrates = false;
  long double sum = 0, error = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    const auto e = circle_area_impl::edge_area(
        c, polygon_impl::as_point(p[i]),
        polygon_impl::as_point(p[i + 1 == p.size() ? 0 : i + 1]), correction);
    penetrates |= e.penetrates;
    // Kahan の補償和。CW/CCW の符号は最後に取り除く。
    const auto y = e.value - error;
    const auto t = sum + y;
    error = (t - sum) - y;
    sum = t;
  }
  if (!penetrates) return correction ? 0 : limit;
  return std::clamp(std::abs(sum), 0.0L, limit);
}

/// @brief 多角形・円の順でも同じ API を使用できる。計算量 O(N)。
template <polygon_impl::PointLike P>
inline long double intersection_area(const std::vector<P>& p,
                                     const Circle<polygon_impl::Coord<P>>& c) {
  return intersection_area(c, p);
}
