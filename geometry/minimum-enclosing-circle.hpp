#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "geometry/circle.hpp"

namespace circle_impl {

using RealPoint = Point<long double>;
using RealCircle = Circle<long double>;

// 内部の丸め誤差で同じ境界点を何度も処理しないための相対許容誤差。
// 半径 0 の円については異なる点を内部扱いしない。
inline bool mec_contains(const RealCircle& c, const RealPoint& p) {
  const auto d = distance(c.center, p);
  constexpr auto eps = 16 * std::numeric_limits<long double>::epsilon();
  return d <= c.r || d - c.r <= d * eps;
}

inline RealCircle diameter_circle(const RealPoint& a, const RealPoint& b) {
  const auto center = a + (b - a) / 2.0L;
  return {center, std::max(distance(center, a), distance(center, b))};
}

// 3 点を通る円。共線なら nullopt。原点を a に取り、さらにスケールを
// 正規化してから外積と二乗を評価する。
inline std::optional<RealCircle> circumcircle(const RealPoint& a,
                                                const RealPoint& b,
                                                const RealPoint& c) {
  auto u = b - a, v = c - a;
  const auto scale = std::max({std::abs(u.x), std::abs(u.y),
                               std::abs(v.x), std::abs(v.y)});
  if (scale == 0) return std::nullopt;
  u /= scale;
  v /= scale;
  const auto det = cross(u, v);
  if (det == 0) return std::nullopt;
  const auto uu = norm2(u), vv = norm2(v);
  const RealPoint offset{(v.y * uu - u.y * vv) / (2 * det),
                         (u.x * vv - v.x * uu) / (2 * det)};
  const auto center = a + offset * scale;
  return RealCircle{center, std::max({distance(center, a), distance(center, b),
                                     distance(center, c)})};
}

// p, q を境界に固定し、先頭 count 点を覆う最小円。
// pq の左右それぞれで、中心が最も離れる候補を選ぶ。
inline RealCircle two_boundary_circle(const std::vector<RealPoint>& points,
                                       std::size_t count, const RealPoint& p,
                                       const RealPoint& q) {
  const auto base = diameter_circle(p, q);
  std::optional<RealCircle> left, right;
  long double left_side = 0, right_side = 0;
  const auto d = q - p;
  for (std::size_t i = 0; i < count; ++i) {
    const auto& r = points[i];
    if (mec_contains(base, r)) continue;
    const auto side = cross(d, r - p);
    if (side == 0) continue;
    const auto candidate = circumcircle(p, q, r);
    if (!candidate) continue;
    const auto center_side = cross(d, candidate->center - p);
    if (side > 0 && (!left || center_side > left_side)) {
      left = candidate;
      left_side = center_side;
    } else if (side < 0 && (!right || center_side < right_side)) {
      right = candidate;
      right_side = center_side;
    }
  }
  if (!left && !right) return base;
  if (!right || (left && left->r <= right->r)) return *left;
  return *right;
}

}  // namespace circle_impl

/**
 * @brief 全点を含む最小円（中心・半径は long double）。
 * 空集合は nullopt。重複点・共線点にも対応。
 * @param seed シャッフル用乱数シード（再現性のためデフォルトは固定）。
 * @note 実数演算と丸め誤差を伴う。内部で相対許容誤差を用い、
 * 最後に返す中心から全点への最大距離で半径を補正する。
 * 入力と途中計算が有限であること。期待計算量はランダム順序に対するもの。
 * ### 計算量
 * 期待 O(N) 時間（最悪 O(N^3)）、O(N) 補助空間。
 */
template <geometry_impl::Coordinate T>
inline std::optional<Circle<long double>> minimum_enclosing_circle(
    const std::vector<Point<T>>& points, unsigned long long seed = 0x5a17c1ecULL) {
  if (points.empty()) return std::nullopt;
  using namespace circle_impl;
  const auto origin = points.front().template cast<long double>();
  std::vector<RealPoint> p;
  p.reserve(points.size());
  for (const auto& q : points)
    p.push_back(real_vector(geometry_impl::delta(q, points.front())));
  std::mt19937_64 rng(seed);
  std::shuffle(p.begin(), p.end(), rng);

  RealCircle c{p[0], 0};
  for (std::size_t i = 1; i < p.size(); ++i) {
    if (mec_contains(c, p[i])) continue;
    c = {p[i], 0};
    for (std::size_t j = 0; j < i; ++j) {
      if (mec_contains(c, p[j])) continue;
      if (c.r == 0)
        c = diameter_circle(p[i], p[j]);
      else
        c = two_boundary_circle(p, j, p[i], p[j]);
    }
  }
  c.center += origin;
  c.r = 0;
  for (const auto& q : points)
    c.r = std::max(c.r, distance(c.center, q.template cast<long double>()));
  return c;
}

/// @brief std::pair 座標版。計算量・仕様は Point 版と同じ。
template <geometry_impl::Coordinate T>
inline std::optional<Circle<long double>> minimum_enclosing_circle(
    const std::vector<std::pair<T, T>>& points,
    unsigned long long seed = 0x5a17c1ecULL) {
  std::vector<Point<T>> p;
  p.reserve(points.size());
  for (const auto& [x, y] : points) p.push_back({x, y});
  return minimum_enclosing_circle(p, seed);
}
