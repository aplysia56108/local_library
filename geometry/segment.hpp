#pragma once

/**
 * @file
 * @par ユースケース
 * 線分同士が接触・交差するか、障害物を横切るか、線分までの最短距離を求める。
 * 単に交差の有無なら intersects、端点接触・重なり・非交差の区別は intersection_kind、正の長さの共通部分は overlap_segment を使う。
 *
 * 実装例（Verify）: `geometry/verify/aoj_cgl_2_b.cpp`、`geometry/verify/aoj_cgl_2_c.cpp`。
 */

#include <algorithm>
#include <cassert>
#include <istream>
#include <optional>
#include <utility>

#include "geometry/line.hpp"

/**
 * @brief 端点 a, b を含む閉線分。a == b の長さ 0 の線分も扱う。
 * ### 計算量
 * 各操作 O(1)
 */
template <geometry_impl::Coordinate T = long long>
struct Segment {
  using value_type = T;
  using io_via_val = void;

  Point<T> a{}, b{};

  constexpr bool degenerate() const { return a == b; }
  constexpr auto val() const { return std::pair{a, b}; }

  /// @brief 支持直線。長さ 0 の線分では呼び出さないこと。
  constexpr Line<T> line() const {
    assert(!degenerate());
    return {a, b};
  }

  friend std::istream& operator>>(std::istream& is, Segment& s) {
    return is >> s.a >> s.b;
  }
};

/**
 * @brief 点が閉線分上にあるか（端点を含む）。
 * @note 判定系 API は整数座標の全 64 bit 値域で厳密。
 * 浮動小数点型では orientation と同じ前提を持つ。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr bool contains(const Segment<T>& s, const Point<T>& p) {
  return ccw(s.a, s.b, p) == 0;
}

namespace geometry_impl {

template <Coordinate T>
inline constexpr Segment<T> collinear_overlap(const Segment<T>& s,
                                               const Segment<T>& t) {
  return {std::max(std::min(s.a, s.b), std::min(t.a, t.b)),
          std::min(std::max(s.a, s.b), std::max(t.a, t.b))};
}

}  // namespace geometry_impl

/**
 * @brief 2 閉線分の交差を分類する。共通部分が長さ 0 なら Point、
 * 正の長さなら Overlap。長さ 0 の入力線分にも対応。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr IntersectionKind intersection_kind(const Segment<T>& s,
                                                     const Segment<T>& t) {
  const auto a = orientation(s.a, s.b, t.a);
  const auto b = orientation(s.a, s.b, t.b);
  if (a * b > 0) return IntersectionKind::None;
  const auto c = orientation(t.a, t.b, s.a);
  const auto d = orientation(t.a, t.b, s.b);
  if (c * d > 0) return IntersectionKind::None;
  if (a == 0 && b == 0 && c == 0 && d == 0) {
    const auto o = geometry_impl::collinear_overlap(s, t);
    if (o.b < o.a) return IntersectionKind::None;
    return o.a == o.b ? IntersectionKind::Point : IntersectionKind::Overlap;
  }
  return IntersectionKind::Point;
}

/**
 * @brief 無限直線と閉線分の交差分類。線分が直線上に含まれれば
 * 長さに応じて Overlap または Point。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr IntersectionKind intersection_kind(const Line<T>& l,
                                                     const Segment<T>& s) {
  assert(l.valid());
  const auto a = orientation(l.a, l.b, s.a);
  const auto b = orientation(l.a, l.b, s.b);
  if (a == 0 && b == 0)
    return s.degenerate() ? IntersectionKind::Point : IntersectionKind::Overlap;
  return a * b <= 0 ? IntersectionKind::Point : IntersectionKind::None;
}

template <geometry_impl::Coordinate T>
inline constexpr IntersectionKind intersection_kind(const Segment<T>& s,
                                                     const Line<T>& l) {
  return intersection_kind(l, s);
}

template <geometry_impl::Coordinate T>
inline constexpr bool intersects(const Segment<T>& s, const Segment<T>& t) {
  return intersection_kind(s, t) != IntersectionKind::None;
}

template <geometry_impl::Coordinate T>
inline constexpr bool intersects(const Line<T>& l, const Segment<T>& s) {
  return intersection_kind(l, s) != IntersectionKind::None;
}

template <geometry_impl::Coordinate T>
inline constexpr bool intersects(const Segment<T>& s, const Line<T>& l) {
  return intersects(l, s);
}

/**
 * @brief 唯一の交点を long double 座標で返す。
 * 交点がないか、共通部分が正の長さを持つときは nullopt。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> intersection_point(const Segment<T>& s,
                                                              const Segment<T>& t) {
  if (intersection_kind(s, t) != IntersectionKind::Point) return std::nullopt;
  if (contains(s, t.a)) return t.a.template cast<long double>();
  if (contains(s, t.b)) return t.b.template cast<long double>();
  if (contains(t, s.a)) return s.a.template cast<long double>();
  if (contains(t, s.b)) return s.b.template cast<long double>();
  return geometry_impl::unique_cross_point(s.line(), t.line());
}

template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> intersection_point(const Line<T>& l,
                                                              const Segment<T>& s) {
  if (intersection_kind(l, s) != IntersectionKind::Point) return std::nullopt;
  if (contains(l, s.a)) return s.a.template cast<long double>();
  if (contains(l, s.b)) return s.b.template cast<long double>();
  return geometry_impl::unique_cross_point(l, s.line());
}

template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> intersection_point(const Segment<T>& s,
                                                              const Line<T>& l) {
  return intersection_point(l, s);
}

/**
 * @brief 正の長さを持つ共通線分を元の座標型で返す。端点は辞書順。
 * 重複がない場合と 1 点だけ交差する場合は nullopt。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr std::optional<Segment<T>> overlap_segment(const Segment<T>& s,
                                                           const Segment<T>& t) {
  if (intersection_kind(s, t) != IntersectionKind::Overlap) return std::nullopt;
  return geometry_impl::collinear_overlap(s, t);
}

namespace geometry_impl {

// 垂線の足が始点側にあるなら -1、終点側なら +1、内部なら 0。
template <Coordinate T>
inline constexpr long long projection_region(const Segment<T>& s, const Point<T>& p) {
  const auto d = delta(s.b, s.a);
  if (dot_sign(d, delta(p, s.a)) <= 0) return -1;
  if (dot_sign(d, delta(p, s.b)) >= 0) return 1;
  return 0;
}

}  // namespace geometry_impl

/**
 * @brief 線分上で点 p に最も近い点を long double 座標で返す。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline Point<long double> closest_point(const Segment<T>& s, const Point<T>& p) {
  const auto r = geometry_impl::projection_region(s, p);
  if (r < 0) return s.a.template cast<long double>();
  if (r > 0) return s.b.template cast<long double>();
  return projection(s.line(), p);
}

/**
 * @brief 線分の長さ。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double length(const Segment<T>& s) {
  return geometry_impl::delta_norm(geometry_impl::delta(s.b, s.a));
}

/**
 * @brief 線分と点、線分と線分、直線と線分の最短距離。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double distance(const Segment<T>& s, const Point<T>& p) {
  const auto r = geometry_impl::projection_region(s, p);
  if (r < 0) return geometry_impl::delta_norm(geometry_impl::delta(p, s.a));
  if (r > 0) return geometry_impl::delta_norm(geometry_impl::delta(p, s.b));
  return distance(s.line(), p);
}

template <geometry_impl::Coordinate T>
inline long double distance(const Point<T>& p, const Segment<T>& s) {
  return distance(s, p);
}

template <geometry_impl::Coordinate T>
inline long double distance(const Segment<T>& s, const Segment<T>& t) {
  if (intersects(s, t)) return 0.0L;
  return std::min({distance(s, t.a), distance(s, t.b),
                   distance(t, s.a), distance(t, s.b)});
}

template <geometry_impl::Coordinate T>
inline long double distance(const Line<T>& l, const Segment<T>& s) {
  if (intersects(l, s)) return 0.0L;
  return std::min(distance(l, s.a), distance(l, s.b));
}

template <geometry_impl::Coordinate T>
inline long double distance(const Segment<T>& s, const Line<T>& l) {
  return distance(l, s);
}
