#pragma once

/**
 * @file
 * @par ユースケース
 * 面積と重心が分かっている図形を足し合わせたり、穴を差し引いたり、
 * 多角形の辺の累積和から部分多角形の重心を O(1) で求めたいときに使う。
 * 重心を直接加算せず、面積と一次モーメントを加算する。
 *
 * 実装例（Verify）: `geometry/verify/abc472_f.cpp`。
 */

#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <type_traits>
#include <vector>

#include "geometry/polygon.hpp"

namespace area_moments_impl {

template <class T>
concept Accumulator = std::same_as<T, __int128> || std::floating_point<T>;

template <Accumulator T>
inline T add(T a, T b) {
  if constexpr (std::same_as<T, __int128>) {
    T result;
    if (__builtin_add_overflow(a, b, &result)) std::abort();
    return result;
  } else {
    return a + b;
  }
}

template <Accumulator T>
inline T subtract(T a, T b) {
  if constexpr (std::same_as<T, __int128>) {
    T result;
    if (__builtin_sub_overflow(a, b, &result)) std::abort();
    return result;
  } else {
    return a - b;
  }
}

template <Accumulator T>
inline T multiply(T a, T b) {
  if constexpr (std::same_as<T, __int128>) {
    T result;
    if (__builtin_mul_overflow(a, b, &result)) std::abort();
    return result;
  } else {
    return a * b;
  }
}

}  // namespace area_moments_impl

/**
 * @brief 符号付き面積と一次モーメントを加算・減算できる値型。
 * @tparam T デフォルトは long double。整数格子多角形を厳密に扱う場合は __int128。
 *
 * area2 = 2*A, moment_x6 = 6*A*G.x, moment_y6 = 6*A*G.y を保持する。
 * 符号付き面積 A と重心 G は分離しておくことで、面積 0 でも一次モーメントを
 * 失わない。単位元はすべて 0。整数版は各成分・加減算結果・積が
 * 符号付き 128 bit に収まることを要求し、超過時は std::abort()。
 * 浮動小数点版は入力と途中計算が有限であることを要求する。
 *
 * @par ユースケース
 * 一様な密度の図形を合成した重心、穴をくり抜いた残りの重心、
 * 多角形の辺ごとの累積和・セグメント木。重なる図形を加える場合は
 * 重複部分を二重に数える（幾何学的な和集合ではない）。
 *
 * ### 計算量
 * 各操作 O(1) 時間、O(1) 補助空間。
 */
template <area_moments_impl::Accumulator T = long double>
struct AreaMoments {
  using value_type = T;
  T area2{}, moment_x6{}, moment_y6{};

  bool operator==(const AreaMoments&) const = default;

  /**
   * @brief 面積と重心から構築する。負面積も許す（浮動小数点版専用）。
   * 面積と重心が既知の円・長方形などを合成するときに利用する。
   */
  template <geometry_impl::Coordinate U = long double>
    requires std::floating_point<T>
  static AreaMoments from_area_centroid(long double area, const Point<U>& g) {
    return {static_cast<T>(2 * area), static_cast<T>(6 * area * g.x),
            static_cast<T>(6 * area * g.y)};
  }

  /**
   * @brief 3 頂点から符号付き三角形の面積・一次モーメントを構築する。
   * 反時計回りは正、時計回りは負、共線ならゼロ。
   * 整数版では座標の差の外積を拡張してから計算する。
   */
  template <geometry_impl::Coordinate U>
    requires (std::floating_point<T> || std::integral<U>)
  static AreaMoments from_triangle(const Point<U>& a, const Point<U>& b,
                                   const Point<U>& c) {
    if constexpr (std::same_as<T, __int128>) {
      using W = __int128;
      polygon_impl::AreaSum sum;
      sum.add_product(W(b.x) - a.x, W(c.y) - a.y, false);
      sum.add_product(W(b.y) - a.y, W(c.x) - a.x, true);
      const auto s = sum.signed_value();
      return {s, area_moments_impl::multiply(s, W(a.x) + b.x + c.x),
              area_moments_impl::multiply(s, W(a.y) + b.y + c.y)};
    } else {
      const auto x = a.template cast<long double>();
      const auto y = b.template cast<long double>();
      const auto z = c.template cast<long double>();
      const auto s = cross(x, y, z);
      return {static_cast<T>(s), static_cast<T>(s * (x.x + y.x + z.x)),
              static_cast<T>(s * (x.y + y.y + z.y))};
    }
  }

  /**
   * @brief 有向辺 a -> b の寄与（原点・a・b の符号付き三角形）。
   * 巡回順の全辺を足すと多角形の面積・一次モーメントになる。
   * 辺列の累積和に対して、閉じる辺を 1 本足すことで部分多角形を得られる。
   */
  template <geometry_impl::Coordinate U>
    requires (std::floating_point<T> || std::integral<U>)
  static AreaMoments from_edge(const Point<U>& a, const Point<U>& b) {
    return from_triangle(Point<U>{}, a, b);
  }

  /** @brief 符号付き面積。負面積の図形を引くときも符号を維持する。 */
  long double area() const { return static_cast<long double>(area2) / 2; }

  /**
   * @brief 重心の座標を long double で返す。面積 0 の場合は nullopt。
   * 面積が負でも一次モーメントとの比から重心を計算する。
   */
  std::optional<Point<long double>> centroid() const {
    if (area2 == 0) return std::nullopt;
    const auto a = static_cast<long double>(area2);
    return Point<long double>{static_cast<long double>(moment_x6) / a / 3,
                              static_cast<long double>(moment_y6) / a / 3};
  }

  /** @brief 円等の実数面積との合成用に、保持成分を long double へ変換する。 */
  AreaMoments<long double> as_real() const {
    return {static_cast<long double>(area2), static_cast<long double>(moment_x6),
            static_cast<long double>(moment_y6)};
  }

  AreaMoments& operator+=(const AreaMoments& rhs) {
    area2 = area_moments_impl::add(area2, rhs.area2);
    moment_x6 = area_moments_impl::add(moment_x6, rhs.moment_x6);
    moment_y6 = area_moments_impl::add(moment_y6, rhs.moment_y6);
    return *this;
  }

  AreaMoments& operator-=(const AreaMoments& rhs) {
    area2 = area_moments_impl::subtract(area2, rhs.area2);
    moment_x6 = area_moments_impl::subtract(moment_x6, rhs.moment_x6);
    moment_y6 = area_moments_impl::subtract(moment_y6, rhs.moment_y6);
    return *this;
  }

  friend AreaMoments operator+(AreaMoments lhs, const AreaMoments& rhs) {
    return lhs += rhs;
  }

  friend AreaMoments operator-(AreaMoments lhs, const AreaMoments& rhs) {
    return lhs -= rhs;
  }

  AreaMoments operator-() const { return AreaMoments{} - *this; }
};

/// @brief 整数格子多角形向けの厳密なモーメント型。
using ExactAreaMoments = AreaMoments<__int128>;

/**
 * @brief 面積・一次モーメントの加算モノイド（数学的には可換群）。
 * @par ユースケース
 * common/monoid.hpp と同じ value_type / op / e を持つため、
 * 区間集約のデータ構造に渡せる。差分や逆元も取得できる。
 * 浮動小数点の結合則は丸め誤差の範囲でのみ成立する。
 * ### 計算量
 * 各操作 O(1)。
 */
template <area_moments_impl::Accumulator T = long double>
struct AreaMomentsMonoid {
  using value_type = AreaMoments<T>;

  static value_type op(const value_type& a, const value_type& b) { return a + b; }
  static value_type e() { return {}; }
  static value_type inverse(const value_type& a) { return -a; }
  static value_type subtract_prefix(const value_type& l, const value_type& r) {
    return r - l;
  }
};

/**
 * @brief 巡回順の多角形の符号付き面積・一次モーメントを求める。
 * @pre 単純多角形。Point<T> / pair<T,T> の頂点列に対応。
 * 整数座標では ExactAreaMoments、実数座標では AreaMoments<> を返す。
 * 各三角形の寄与・途中和が保持型に収まること。3 点未満はゼロ。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline auto polygon_signed_moments(const std::vector<P>& p) {
  using M = std::conditional_t<std::integral<polygon_impl::Coord<P>>,
                               ExactAreaMoments, AreaMoments<>>;
  M result;
  if (p.size() < 3) return result;
  const auto& a = polygon_impl::as_point(p.front());
  for (std::size_t i = 1; i + 1 < p.size(); ++i)
    result += M::from_triangle(a, polygon_impl::as_point(p[i]),
                              polygon_impl::as_point(p[i + 1]));
  return result;
}

/**
 * @brief 多角形の面積・一次モーメント（時計回りの場合も正面積に正規化）。
 * @par ユースケース
 * 頂点列の向きが異なる図形を加算し、重心を求める。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline auto polygon_moments(const std::vector<P>& p) {
  const auto m = polygon_signed_moments(p);
  return m.area2 < 0 ? -m : m;
}

/**
 * @brief 多角形の一様な重心。面積 0 の場合は nullopt。
 * ### 計算量
 * O(N) 時間、O(1) 補助空間。
 */
template <polygon_impl::PointLike P>
inline std::optional<Point<long double>> polygon_centroid(const std::vector<P>& p) {
  return polygon_signed_moments(p).centroid();
}
