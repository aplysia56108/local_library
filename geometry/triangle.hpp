#pragma once

/**
 * @file
 * @par ユースケース
 * 3 点から外接円・内接円を構築する、外心・内心・垂心・重心を取得する、
 * 三角形の面積や鋭角・直角・鈍角を判定する。
 * 整数では向き・退化・角の判定が 64 bit 座標の全値域で厳密。
 * 座標、長さ、面積の出力は long double の近似値。
 *
 * 実装例（Verify）: `geometry/verify/aoj_cgl_7_b.cpp`、
 * `geometry/verify/aoj_cgl_7_c.cpp`。
 */

#include <algorithm>
#include <cmath>
#include <concepts>
#include <optional>
#include <utility>

#include "geometry/circle.hpp"

/// @brief 三角形の角による分類。共線・重複頂点は Degenerate。
enum class TriangleAngleType : long long { Degenerate, Acute, Right, Obtuse };

namespace triangle_impl {

// a を原点としたとき、外心 = (b-a)/2 + rotate90(b-a)*factor。
// factor = dot(c-a,c-b)/(2*cross(b-a,c-a))。
// 整数の内積・外積は積の差を正確に計算してから実数化するため、
// 細長い三角形でも分母・分子が桁落ちしない。
template <geometry_impl::Coordinate T>
inline std::optional<long double> circum_factor(const Point<T>& a,
                                                 const Point<T>& b,
                                                 const Point<T>& c) {
  using namespace geometry_impl;
  auto u = delta(b, a), v = delta(c, a), w = delta(c, b);
  const auto det = det_real(u, v);
  const auto num = dot_real(v, w);
  if constexpr (std::integral<T>) {
    if (det == 0) return std::nullopt;
    return (num / det) / 2;
  } else {
    if (det != 0 && std::isfinite(det) && std::isfinite(num) &&
        std::fpclassify(det) != FP_SUBNORMAL && std::fpclassify(num) != FP_SUBNORMAL)
      return (num / det) / 2;
    // 実数の積の overflow/underflow に備え、2 の冪で正規化する。
    // 通常値の 2 の冪による拡縮は丸めを増やさない。
    const auto scale = std::max({std::abs(u.first), std::abs(u.second),
                                 std::abs(v.first), std::abs(v.second),
                                 std::abs(w.first), std::abs(w.second)});
    if (scale == 0 || !std::isfinite(scale)) return std::nullopt;
    const auto exponent = std::ilogb(scale);
    const auto divide = [&](auto& p) {
      p.first = std::scalbn(p.first, -exponent);
      p.second = std::scalbn(p.second, -exponent);
    };
    divide(u);
    divide(v);
    divide(w);
    const auto scaled_det = det_real(u, v);
    if (scaled_det == 0) return std::nullopt;
    return (dot_real(v, w) / scaled_det) / 2;
  }
}

template <geometry_impl::Coordinate T>
inline Point<long double> center_from_factor(const Point<T>& a, const Point<T>& b,
                                              long double factor) {
  const auto u = geometry_impl::delta(b, a);
  const auto mid = geometry_impl::point_at(a, u, 0.5L);
  return {std::fma(-factor, static_cast<long double>(u.second), mid.x),
          std::fma(factor, static_cast<long double>(u.first), mid.y)};
}

}  // namespace triangle_impl

/**
 * @brief 三角形の面積（非負）。整数の外積は厳密に差を取ってから実数化する。
 * 共線・重複頂点では 0。実数では入力・途中計算が有限であること。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double triangle_area(const Point<T>& a, const Point<T>& b,
                                 const Point<T>& c) {
  return std::abs(geometry_impl::det_real(geometry_impl::delta(b, a),
                                          geometry_impl::delta(c, a))) / 2;
}

/**
 * @brief 三角形の周長（long double）。退化三角形にも対応する。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double triangle_perimeter(const Point<T>& a, const Point<T>& b,
                                      const Point<T>& c) {
  using namespace geometry_impl;
  return delta_norm(delta(a, b)) + delta_norm(delta(b, c)) + delta_norm(delta(c, a));
}

/**
 * @brief 三角形の鋭角・直角・鈍角・退化を判定する。
 * 整数座標は全 64 bit 値域で厳密。実数は EPS なし。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr TriangleAngleType triangle_angle_type(const Point<T>& a,
                                                        const Point<T>& b,
                                                        const Point<T>& c) {
  using namespace geometry_impl;
  using enum TriangleAngleType;
  if (orientation(a, b, c) == 0) return Degenerate;
  const auto x = dot_sign(delta(b, a), delta(c, a));
  const auto y = dot_sign(delta(a, b), delta(c, b));
  const auto z = dot_sign(delta(a, c), delta(b, c));
  const auto s = std::min({x, y, z});
  return s < 0 ? Obtuse : s == 0 ? Right : Acute;
}

/**
 * @brief 3 点の重心（座標の算術平均）。共線・重複頂点でも定義される。
 * 非退化三角形では一様な三角形の面積重心と一致する。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline Point<long double> triangle_centroid(const Point<T>& a, const Point<T>& b,
                                            const Point<T>& c) {
  if constexpr (std::integral<T>) {
    using W = __int128;
    return {static_cast<long double>(W(a.x) + b.x + c.x) / 3,
            static_cast<long double>(W(a.y) + b.y + c.y) / 3};
  } else {
    return {static_cast<long double>(a.x) / 3 +
            static_cast<long double>(b.x) / 3 + static_cast<long double>(c.x) / 3,
            static_cast<long double>(a.y) / 3 +
            static_cast<long double>(b.y) / 3 + static_cast<long double>(c.y) / 3};
  }
}

/**
 * @brief 三角形の外心。共線・重複頂点の場合は nullopt。
 * @note 整数の退化判定は厳密。出力は long double で、極端に細長い三角形では
 * 丸め誤差があり得る。実数の判定は EPS なし、有限値と安全な途中計算を前提とする。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> circumcenter(const Point<T>& a,
                                                       const Point<T>& b,
                                                       const Point<T>& c) {
  const auto factor = triangle_impl::circum_factor(a, b, c);
  if (!factor) return std::nullopt;
  return triangle_impl::center_from_factor(a, b, *factor);
}

/**
 * @brief 3 点を通る外接円。共線・重複頂点の場合は nullopt。
 * @note 外心・半径は long double。最小包含円とは異なり、鈍角三角形でも
 * 3 頂点を通る円を返す。浮動小数点の丸め誤差で厳密な接触は保証しない。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Circle<long double>> circumcircle(const Point<T>& a,
                                                        const Point<T>& b,
                                                        const Point<T>& c) {
  const auto factor = triangle_impl::circum_factor(a, b, c);
  if (!factor) return std::nullopt;
  const auto center = triangle_impl::center_from_factor(a, b, *factor);
  const auto len = geometry_impl::delta_norm(geometry_impl::delta(b, a));
  // 中心を元の座標系に戻した際の丸めに半径が影響されないようにする。
  return Circle<long double>{center, len * std::hypot(0.5L, *factor)};
}

/**
 * @brief 三角形の垂心。共線・重複頂点の場合は nullopt。
 * H = a+b+c-2*O をそのまま計算せず、局所座標で外心の式を整理する。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> orthocenter(const Point<T>& a,
                                                      const Point<T>& b,
                                                      const Point<T>& c) {
  const auto factor = triangle_impl::circum_factor(a, b, c);
  if (!factor) return std::nullopt;
  const auto u = geometry_impl::delta(b, a);
  const auto t = 2 * *factor;
  return Point<long double>{std::fma(t, static_cast<long double>(u.second),
                                    static_cast<long double>(c.x)),
                            std::fma(-t, static_cast<long double>(u.first),
                                     static_cast<long double>(c.y))};
}

/**
 * @brief 三角形の内接円。共線・重複頂点の場合は nullopt。
 * 対辺の長さを重みとした加重平均と、面積の 2 倍 / 周長から求める。
 * @note 整数の退化判定は厳密。出力は long double。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Circle<long double>> incircle(const Point<T>& a,
                                                    const Point<T>& b,
                                                    const Point<T>& c) {
  using namespace geometry_impl;
  const auto u = delta(b, a), v = delta(c, a), w = delta(c, b);
  const auto det = det_real(u, v);
  if constexpr (std::integral<T>) {
    if (det == 0) return std::nullopt;
  }
  const auto la = delta_norm(w), lb = delta_norm(v), lc = delta_norm(u);
  const auto scale = std::max({la, lb, lc});
  if (scale == 0 || !std::isfinite(scale)) return std::nullopt;
  const auto aa = la / scale, bb = lb / scale, cc = lc / scale;
  const auto den = aa + bb + cc;
  const auto wb = bb / den, wc = cc / den;
  const auto m = point_at(a, u, wb);
  const Point<long double> center{
      std::fma(wc, static_cast<long double>(v.first), m.x),
      std::fma(wc, static_cast<long double>(v.second), m.y)};
  long double radius;
  if constexpr (std::integral<T>) {
    radius = (std::abs(det) / scale) / den;
  } else {
    if (det != 0 && std::isfinite(det) && std::fpclassify(det) != FP_SUBNORMAL) {
      radius = (std::abs(det) / scale) / den;
    } else {
      const auto exponent = std::ilogb(scale);
      const auto scaled = [&](const auto& d) {
        return std::pair{std::scalbn(d.first, -exponent),
                         std::scalbn(d.second, -exponent)};
      };
      const auto abs_det = std::abs(det_real(scaled(u), scaled(v)));
      if (abs_det == 0) return std::nullopt;
      radius = std::scalbn(abs_det / den / std::scalbn(scale, -exponent), exponent);
    }
  }
  return Circle<long double>{center, radius};
}

/**
 * @brief 三角形の内心。共線・重複頂点の場合は nullopt。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::optional<Point<long double>> incenter(const Point<T>& a,
                                                   const Point<T>& b,
                                                   const Point<T>& c) {
  const auto circle = incircle(a, b, c);
  if (!circle) return std::nullopt;
  return circle->center;
}
