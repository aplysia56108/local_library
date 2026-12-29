#pragma once

/**
 * @file
 * @par ユースケース
 * 単純な多角形の面積、頂点の向き、凸性、点の内外判定、整数格子点の個数を求める。
 * 格子多角形の Pick の定理には格子点数の関数を用いる。凸多角形への多数の内外クエリなら convex-polygon.hpp。
 *
 * 実装例（Verify）: `geometry/verify/aoj_cgl_3_a.cpp`、`geometry/verify/aoj_cgl_3_b.cpp`。
 */

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

#include "geometry/point.hpp"

/// @brief 点と多角形の位置関係。
enum class PointLocation : long long { Outside = 0, Boundary = 1, Inside = 2 };

namespace polygon_impl {

template <geometry_impl::Coordinate T>
inline constexpr const Point<T>& as_point(const Point<T>& p) {
  return p;
}

template <geometry_impl::Coordinate T>
inline constexpr Point<T> as_point(const std::pair<T, T>& p) {
  return {p.first, p.second};
}

template <class P>
concept PointLike = requires(const P& p) { as_point(p); };

template <PointLike P>
using Coord = typename std::remove_cvref_t<
    decltype(as_point(std::declval<const P&>()))>::value_type;

using U = unsigned __int128;
using W = __int128;

// 値 = high * 2^128 + low。座標積を一つずつ正確に加算する。
// 座標が 64 bit 以下、頂点数が size_t (64 bit 以下) に収まるなら
// high の絶対値は 2*N 以下なので符号付き 128 bit に収まる。
struct AreaSum {
  W high{};
  U low{};

  void add_product(W a, W b, bool subtract) {
    const auto [neg, mag] = geometry_impl::signed_product(a, b);
    if (neg != subtract) {
      high -= low < mag;
      low -= mag;
    } else {
      const U old = low;
      low += mag;
      high += low < old;
    }
  }

  long long sign() const {
    return high < 0 ? -1 : high == 0 && low == 0 ? 0 : 1;
  }

  std::pair<U, U> magnitude() const {
    if (high >= 0) return {static_cast<U>(high), low};
    return {static_cast<U>(-high - (low != 0)), U(0) - low};
  }

  W signed_value() const {
    constexpr U limit = U(1) << 127;
    if ((high == 0 && low < limit) || (high == -1 && low >= limit))
      return static_cast<W>(low);
    std::abort();
  }

  W absolute_value() const {
    const auto [h, l] = magnitude();
    if (h != 0 || l >= (U(1) << 127)) std::abort();
    return static_cast<W>(l);
  }
};

template <PointLike P>
inline auto signed_area_sum(const std::vector<P>& p) {
  if constexpr (std::integral<Coord<P>>) {
    AreaSum sum;
    if (p.size() < 3) return sum;
    for (std::size_t i = 0; i < p.size(); ++i) {
      const auto& a = as_point(p[i]);
      const auto& b = as_point(p[(i + 1) % p.size()]);
      sum.add_product(a.x, b.y, false);
      sum.add_product(a.y, b.x, true);
    }
    return sum;
  } else {
    long double sum = 0;
    if (p.size() < 3) return sum;
    const auto o = as_point(p.front()).template cast<long double>();
    for (std::size_t i = 1; i + 1 < p.size(); ++i) {
      const auto a = as_point(p[i]).template cast<long double>() - o;
      const auto b = as_point(p[i + 1]).template cast<long double>() - o;
      sum += cross(a, b);
    }
    return sum;
  }
}

template <geometry_impl::Coordinate T>
inline constexpr bool on_segment(const Point<T>& a, const Point<T>& b,
                                 const Point<T>& q) {
  return ccw(a, b, q) == 0;
}

inline unsigned long long abs_diff(W a, W b) {
  return static_cast<unsigned long long>(a < b ? b - a : a - b);
}

}  // namespace polygon_impl

/**
 * @brief 符号付き面積の 2 倍。反時計回りは正、時計回りは負。
 * @return 整数座標なら __int128、実数座標なら long double。
 * @pre 整数では最終結果が符号付き 128 bit に収まること（超過時 abort）。
 * 実数では入力と途中計算が有限であること。頂点列は巡回順。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline auto polygon_signed_area2(const std::vector<P>& p) {
  const auto sum = polygon_impl::signed_area_sum(p);
  if constexpr (std::integral<polygon_impl::Coord<P>>)
    return sum.signed_value();
  else
    return sum;
}

/**
 * @brief 面積の 2 倍（非負）。
 * @pre 整数では最終結果が符号付き 128 bit に収まること（超過時 abort）。
 * 実数では入力と途中計算が有限であること。頂点列は巡回順。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline auto polygon_area2(const std::vector<P>& p) {
  const auto sum = polygon_impl::signed_area_sum(p);
  if constexpr (std::integral<polygon_impl::Coord<P>>)
    return sum.absolute_value();
  else
    return std::abs(sum);
}

/**
 * @brief 面積を long double で返す。整数では面積の内部計算は厳密。
 * @pre 頂点列は巡回順。実数では入力と途中計算が有限であること。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline long double polygon_area(const std::vector<P>& p) {
  const auto sum = polygon_impl::signed_area_sum(p);
  if constexpr (std::integral<polygon_impl::Coord<P>>) {
    const auto [h, l] = sum.magnitude();
    return std::ldexp(static_cast<long double>(h), 127) +
           std::ldexp(static_cast<long double>(l), -1);
  } else {
    return std::abs(sum) / 2;
  }
}

/**
 * @brief 符号付き面積の符号（反時計回り +1、時計回り -1、ゼロ 0）。
 * 整数座標は全値域で厳密。実数では丸め誤差があり得る。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline long long polygon_orientation(const std::vector<P>& p) {
  const auto sum = polygon_impl::signed_area_sum(p);
  if constexpr (std::integral<polygon_impl::Coord<P>>)
    return sum.sign();
  else
    return sum > 0 ? 1 : sum < 0 ? -1 : 0;
}

/**
 * @brief 単純多角形が凸か判定する。strict=true なら共線の隣接 3 点も不可。
 * @pre 頂点列は巡回順、重複頂点なし、自己交差なし。
 * 3 点未満または全点共線なら false。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline bool is_convex_polygon(const std::vector<P>& p, bool strict = false) {
  const auto n = p.size();
  if (n < 3) return false;
  long long sign = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto j = (i + 1) % n;
    const auto k = (j + 1) % n;
    const auto s = orientation(polygon_impl::as_point(p[i]),
                               polygon_impl::as_point(p[j]),
                               polygon_impl::as_point(p[k]));
    if (s == 0) {
      if (strict) return false;
    } else {
      if (sign != 0 && sign != s) return false;
      sign = s;
    }
  }
  return sign != 0;
}

/**
 * @brief 単純多角形に対する点の内外判定（境界を含む）。
 * @pre 頂点列は巡回順、自己交差なし。向きは任意。実数では EPS なし。
 * 0 点なら外、1 点・2 点なら点・線分上のみ境界。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline PointLocation point_in_polygon(const std::vector<P>& p, const P& query) {
  using enum PointLocation;
  const auto& q = polygon_impl::as_point(query);
  if (p.empty()) return Outside;
  if (p.size() == 1) return polygon_impl::as_point(p[0]) == q ? Boundary : Outside;
  if (p.size() == 2)
    return polygon_impl::on_segment(polygon_impl::as_point(p[0]),
                                    polygon_impl::as_point(p[1]), q)
               ? Boundary : Outside;
  bool inside = false;
  for (std::size_t i = 0; i < p.size(); ++i) {
    const auto& a = polygon_impl::as_point(p[i]);
    const auto& b = polygon_impl::as_point(p[(i + 1) % p.size()]);
    if (q.y < std::min(a.y, b.y) || q.y > std::max(a.y, b.y)) continue;
    const auto s = orientation(a, b, q);
    if (s == 0 && std::min(a.x, b.x) <= q.x && q.x <= std::max(a.x, b.x))
      return Boundary;
    if ((a.y <= q.y && q.y < b.y && s > 0) ||
        (b.y <= q.y && q.y < a.y && s < 0))
      inside = !inside;
  }
  return inside ? Inside : Outside;
}

/**
 * @brief 単純格子多角形の境界上の格子点数を返す。
 * @pre 3 頂点以上の非退化単純多角形。始点を末尾に重複させない。
 * ### 計算量
 * O(N log C) 時間（C は座標差の最大値）、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
  requires std::integral<polygon_impl::Coord<P>>
inline unsigned __int128 lattice_boundary_points(const std::vector<P>& p) {
  if (p.size() < 3) std::abort();
  unsigned __int128 b = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    const auto& a = polygon_impl::as_point(p[i]);
    const auto& c = polygon_impl::as_point(p[(i + 1) % p.size()]);
    b += std::gcd(polygon_impl::abs_diff(a.x, c.x),
                  polygon_impl::abs_diff(a.y, c.y));
  }
  return b;
}

/// @brief 多角形の内部・境界上の格子点数。
struct LatticePointCounts {
  unsigned __int128 interior{}, boundary{};
};

/**
 * @brief Pick の定理により内部・境界上の格子点数を返す。
 * @pre 3 頂点以上の非退化単純格子多角形。自己交差や穴は不可。
 * 64 bit 以下の整数座標の全値域で厳密。単純性は検証しない。
 * ### 計算量
 * O(N log C) 時間（C は座標差の最大値）、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
  requires std::integral<polygon_impl::Coord<P>>
inline LatticePointCounts lattice_point_counts(const std::vector<P>& p) {
  const auto b = lattice_boundary_points(p);
  auto [h, l] = polygon_impl::signed_area_sum(p).magnitude();
  if (h == 0 && l == 0) std::abort();
  // 2*I = |area2| + 2 - B。129 bit の面積にも対応する。
  const auto old = l;
  l += 2;
  h += l < old;
  if (h == 0 && l < b) std::abort();
  h -= l < b;
  l -= b;
  if (h > 1 || (l & 1)) std::abort();
  return {(l >> 1) | (h << 127), b};
}

/**
 * @brief 単純格子多角形の内部の格子点数（境界を除く）。
 * @pre lattice_point_counts と同じ。
 * ### 計算量
 * O(N log C) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
  requires std::integral<polygon_impl::Coord<P>>
inline unsigned __int128 lattice_interior_points(const std::vector<P>& p) {
  return lattice_point_counts(p).interior;
}
