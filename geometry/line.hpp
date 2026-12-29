#pragma once

/**
 * @file
 * @par ユースケース
 * 無限直線同士の交差、平行・直交、点の射影・反射・直線までの距離を計算する。
 * 2点が同一なら有効な直線ではない。端点で範囲が限られる対象は segment.hpp を使い、整数で交差有無だけなら交点座標の浮動小数点比較は不要。
 *
 * 実装例（Verify）: `geometry/verify/aoj_cgl_1_a.cpp`、`geometry/verify/aoj_cgl_1_b.cpp`。
 */

#include <cassert>
#include <cmath>
#include <concepts>
#include <istream>
#include <optional>
#include <utility>

#include "geometry/point.hpp"

/**
 * @brief 異なる 2 点 a, b を通る無限直線。
 * @pre 幾何演算を行う際には a != b であること。デフォルト構築後に代入・入力可能。
 * ### 計算量
 * 各操作 O(1)
 */
template <geometry_impl::Coordinate T = long long>
struct Line {
  using value_type = T;
  using io_via_val = void;

  Point<T> a{}, b{};

  constexpr bool valid() const { return a != b; }
  constexpr auto val() const { return std::pair{a, b}; }

  friend std::istream& operator>>(std::istream& is, Line& l) {
    return is >> l.a >> l.b;
  }
};

/**
 * @brief 交差の分類。Overlap は長さを持つ共通線分または一致する直線。
 */
enum class IntersectionKind { None, Point, Overlap };

namespace geometry_impl {

// 差を座標型のまま計算しない。
template <Coordinate T>
inline constexpr auto delta(const Point<T>& a, const Point<T>& b) {
  using W = Wide<T>;
  return std::pair{W(a.x) - W(b.x), W(a.y) - W(b.y)};
}

template <Coordinate T>
inline constexpr auto direction(const Line<T>& l) {
  assert(l.valid());
  return delta(l.b, l.a);
}

template <class W>
inline constexpr long long det_sign(std::pair<W, W> u, std::pair<W, W> v) {
  return det_sign(u.first, u.second, v.first, v.second);
}

template <class W>
inline constexpr long long dot_sign(std::pair<W, W> u, std::pair<W, W> v) {
  return det_sign(u.first, u.second, -v.second, v.first);
}

// 外積の実数値。整数座標では積が符号付き 128 bit に収まらなくてもよい。
// 同符号の積の差を整数のまま求め、巨大な積同士の桁落ちを避ける。
template <class W>
inline constexpr long double det_real(std::pair<W, W> u, std::pair<W, W> v) {
  if constexpr (std::same_as<W, __int128>) {
    const auto [ln, lm] = signed_product(u.first, v.second);
    const auto [rn, rm] = signed_product(u.second, v.first);
    if (ln != rn) {
      const auto mag = static_cast<long double>(lm) + static_cast<long double>(rm);
      return ln ? -mag : mag;
    }
    if (lm >= rm) {
      const auto mag = static_cast<long double>(lm - rm);
      return ln ? -mag : mag;
    }
    const auto mag = static_cast<long double>(rm - lm);
    return ln ? mag : -mag;
  } else {
    return u.first * v.second - u.second * v.first;
  }
}

template <class W>
inline constexpr long double dot_real(std::pair<W, W> u, std::pair<W, W> v) {
  return det_real(u, std::pair<W, W>{-v.second, v.first});
}

template <class W>
inline long double delta_norm(std::pair<W, W> d) {
  return std::hypot(static_cast<long double>(d.first),
                    static_cast<long double>(d.second));
}

template <Coordinate T>
inline Point<long double> point_at(const Point<T>& a,
                                   std::pair<Wide<T>, Wide<T>> d,
                                   long double t) {
  return {std::fma(t, static_cast<long double>(d.first),
                   static_cast<long double>(a.x)),
          std::fma(t, static_cast<long double>(d.second),
                   static_cast<long double>(a.y))};
}

// 2 直線が平行でないことが分かっている場合の交点。
template <Coordinate T>
inline Point<long double> unique_cross_point(const Line<T>& l, const Line<T>& m) {
  const auto d = direction(l), e = direction(m);
  const auto t = det_real(delta(m.a, l.a), e) / det_real(d, e);
  return point_at(l.a, d, t);
}

}  // namespace geometry_impl

/**
 * @brief 直線上に点 p があるか。
 * @note 判定系の API は整数座標の全 64 bit 値域で厳密。
 * 浮動小数点型では finite な値と安全な途中計算を前提とし、EPS は使用しない。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr bool contains(const Line<T>& l, const Point<T>& p) {
  assert(l.valid());
  return orientation(l.a, l.b, p) == 0;
}

/**
 * @brief 2 直線が平行か、直交するかを判定する。一致する直線も平行とする。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr bool is_parallel(const Line<T>& l, const Line<T>& m) {
  return geometry_impl::det_sign(geometry_impl::direction(l),
                                 geometry_impl::direction(m)) == 0;
}

template <geometry_impl::Coordinate T>
inline constexpr bool is_orthogonal(const Line<T>& l, const Line<T>& m) {
  return geometry_impl::dot_sign(geometry_impl::direction(l),
                                 geometry_impl::direction(m)) == 0;
}

/**
 * @brief 2 直線の交差を分類する。一致する場合は Overlap。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr IntersectionKind intersection_kind(const Line<T>& l,
                                                     const Line<T>& m) {
  if (!is_parallel(l, m)) return IntersectionKind::Point;
  return contains(l, m.a) ? IntersectionKind::Overlap : IntersectionKind::None;
}

template <geometry_impl::Coordinate T>
inline constexpr bool intersects(const Line<T>& l, const Line<T>& m) {
  return intersection_kind(l, m) != IntersectionKind::None;
}

/**
 * @brief 唯一の交点を long double 座標で返す。交点がないか無数にある場合は nullopt。
 * @note 実数値を返す API は丸め誤差を伴う。有限値・途中計算の値域を前提とする。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> intersection_point(const Line<T>& l,
                                                              const Line<T>& m) {
  if (is_parallel(l, m)) return std::nullopt;
  return geometry_impl::unique_cross_point(l, m);
}

/**
 * @brief 点 p を直線 l に垂直射影する。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline Point<long double> projection(const Line<T>& l, const Point<T>& p) {
  const auto d = geometry_impl::direction(l);
  const auto v = geometry_impl::delta(p, l.a);
  const auto t = geometry_impl::dot_real(d, v) / geometry_impl::dot_real(d, d);
  return geometry_impl::point_at(l.a, d, t);
}

/**
 * @brief 点 p を直線 l に関して反射する。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline Point<long double> reflection(const Line<T>& l, const Point<T>& p) {
  return 2.0L * projection(l, p) - p.template cast<long double>();
}

/**
 * @brief 直線と点、2 直線の最短距離。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double distance(const Line<T>& l, const Point<T>& p) {
  const auto d = geometry_impl::direction(l);
  return std::abs(geometry_impl::det_real(d, geometry_impl::delta(p, l.a))) /
         geometry_impl::delta_norm(d);
}

template <geometry_impl::Coordinate T>
inline long double distance(const Point<T>& p, const Line<T>& l) {
  return distance(l, p);
}

template <geometry_impl::Coordinate T>
inline long double distance(const Line<T>& l, const Line<T>& m) {
  return intersects(l, m) ? 0.0L : distance(l, m.a);
}
