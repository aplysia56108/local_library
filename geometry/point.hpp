#pragma once

#include <cmath>
#include <compare>
#include <concepts>
#include <istream>
#include <type_traits>
#include <utility>

namespace geometry_impl {

template <class T>
concept Coordinate =
    (std::integral<T> && sizeof(T) <= 8) || std::floating_point<T>;

template <class T>
using Wide = std::conditional_t<std::integral<T>, __int128, long double>;

// 64 bit 以下の整数座標の差の積は、絶対値なら unsigned __int128 に収まる。
inline constexpr auto signed_product(__int128 a, __int128 b) {
  using U = unsigned __int128;
  const U mag = static_cast<U>(a < 0 ? -a : a) *
                static_cast<U>(b < 0 ? -b : b);
  const bool neg = mag != 0 && ((a < 0) != (b < 0));
  return std::pair{neg, mag};
}

// W は Wide<T>。整数の場合、成分は 64 bit 座標の差の範囲内。
template <class W>
inline constexpr long long det_sign(W ax, W ay, W bx, W by) {
  if constexpr (std::same_as<W, __int128>) {
    const auto [ln, lm] = signed_product(ax, by);
    const auto [rn, rm] = signed_product(ay, bx);
    if (ln != rn) return ln ? -1 : 1;
    if (lm == rm) return 0;
    return ((lm > rm) != ln) ? 1 : -1;
  } else {
    const auto v = ax * by - ay * bx;
    return v > 0 ? 1 : v < 0 ? -1 : 0;
  }
}

}  // namespace geometry_impl

/**
 * @brief 2 次元の点・ベクトル。デフォルトの座標型は long long。
 *
 * 算術演算は座標型 T に収まることが前提。特に整数での加減算・
 * 負号・90 度回転は、座標型の値域を超えないようにすること。
 * 除算は 0 でないスカラーを要求する。整数除算は 0 方向への切り捨て。
 * 比較は (x, y) の辞書順であり、EPS による近似判定はしない。
 *
 * ### 計算量
 * 各操作 O(1)
 *
 * @par ユースケース
 * 座標・ベクトル演算、向き判定、面積や角度、2点間距離など幾何問題の基本型として使う。
 * 3点の曲がる方向は orientation、距離の大小だけなら compare_distance2（distance-compare.hpp）を選ぶ。座標型を超える中間値に注意する。
 */
template <geometry_impl::Coordinate T = long long>
struct Point {
  using value_type = T;
  using io_via_val = void;
  using wide_type = geometry_impl::Wide<T>;

  T x{}, y{};

  constexpr auto val() const { return std::pair{x, y}; }

  /// @brief 座標を明示的に別の型へ変換する。変換先の値域に収まること。
  template <geometry_impl::Coordinate U>
  constexpr Point<U> cast() const {
    return {static_cast<U>(x), static_cast<U>(y)};
  }

  constexpr auto operator<=>(const Point&) const = default;

  constexpr Point operator+() const { return *this; }
  constexpr Point operator-() const {
    return {static_cast<T>(-x), static_cast<T>(-y)};
  }

  constexpr Point& operator+=(const Point& p) {
    x += p.x;
    y += p.y;
    return *this;
  }
  constexpr Point& operator-=(const Point& p) {
    x -= p.x;
    y -= p.y;
    return *this;
  }

  /// @brief 同じ座標型で結果を保持する。k も T に収まること。
  template <geometry_impl::Coordinate U>
    requires (std::floating_point<T> || std::integral<U>)
  constexpr Point& operator*=(U k) {
    const auto v = static_cast<T>(k);
    x *= v;
    y *= v;
    return *this;
  }
  template <geometry_impl::Coordinate U>
    requires (std::floating_point<T> || std::integral<U>)
  constexpr Point& operator/=(U k) {
    const auto v = static_cast<T>(k);
    x /= v;
    y /= v;
    return *this;
  }

  friend constexpr Point operator+(Point a, const Point& b) {
    return a += b;
  }
  friend constexpr Point operator-(Point a, const Point& b) {
    return a -= b;
  }

  // utility/io.hpp の Reader からも ADL で利用できる。
  friend std::istream& operator>>(std::istream& is, Point& p) {
    return is >> p.x >> p.y;
  }
};

/**
 * @brief スカラー倍・除算。結果の座標型は T と U の共通型。
 * @pre 座標・スカラー・結果が共通型に収まること。除数は非ゼロ。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T, geometry_impl::Coordinate U>
inline constexpr auto operator*(const Point<T>& p, U k) {
  using R = std::common_type_t<T, U>;
  auto q = p.template cast<R>();
  return q *= k;
}
template <geometry_impl::Coordinate T, geometry_impl::Coordinate U>
inline constexpr auto operator*(U k, const Point<T>& p) {
  return p * k;
}
template <geometry_impl::Coordinate T, geometry_impl::Coordinate U>
inline constexpr auto operator/(const Point<T>& p, U k) {
  using R = std::common_type_t<T, U>;
  auto q = p.template cast<R>();
  return q /= k;
}

/**
 * @brief 2 ベクトルの内積。
 * @return 整数座標なら __int128、浮動小数点座標なら long double。
 * @pre 各積と和が戻り値の型に収まること。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr auto dot(const Point<T>& a, const Point<T>& b) {
  using W = geometry_impl::Wide<T>;
  return W(a.x) * W(b.x) + W(a.y) * W(b.y);
}

/**
 * @brief 2 ベクトルの外積、または 3 点の (b-a) x (c-a)。
 * @pre 各積と差が戻り値の型に収まること。符号のみ必要なら orientation を使う。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr auto cross(const Point<T>& a, const Point<T>& b) {
  using W = geometry_impl::Wide<T>;
  return W(a.x) * W(b.y) - W(a.y) * W(b.x);
}
template <geometry_impl::Coordinate T>
inline constexpr auto cross(const Point<T>& a, const Point<T>& b,
                            const Point<T>& c) {
  using W = geometry_impl::Wide<T>;
  const W bx = W(b.x) - W(a.x), by = W(b.y) - W(a.y);
  const W cx = W(c.x) - W(a.x), cy = W(c.y) - W(a.y);
  return bx * cy - by * cx;
}

/**
 * @brief ベクトルの長さの二乗。
 * @pre 各積と和が戻り値の型に収まること。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr auto norm2(const Point<T>& p) {
  return dot(p, p);
}

/**
 * @brief 2 点間の距離の二乗。差を座標型より先に拡張して計算する。
 * @pre 各積と和が戻り値の型に収まること。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr auto distance2(const Point<T>& a, const Point<T>& b) {
  using W = geometry_impl::Wide<T>;
  const W dx = W(a.x) - W(b.x), dy = W(a.y) - W(b.y);
  return dx * dx + dy * dy;
}

/**
 * @brief ベクトルの長さ・2 点間の距離を long double で求める。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double norm(const Point<T>& p) {
  return std::hypot(static_cast<long double>(p.x),
                    static_cast<long double>(p.y));
}
template <geometry_impl::Coordinate T>
inline long double distance(const Point<T>& a, const Point<T>& b) {
  return std::hypot(static_cast<long double>(a.x) - b.x,
                    static_cast<long double>(a.y) - b.y);
}

/**
 * @brief 原点まわりに反時計回りに 90 度回転する。
 * @pre 回転後の座標が T に収まること。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr Point<T> rotate90(const Point<T>& p) {
  return {static_cast<T>(-p.y), p.x};
}

/**
 * @brief 原点まわりに theta (ラジアン) だけ反時計回りに回転する。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline Point<long double> rotate(const Point<T>& p, long double theta) {
  const auto c = std::cos(theta), s = std::sin(theta);
  return {p.x * c - p.y * s, p.x * s + p.y * c};
}

/**
 * @brief (b-a) x (c-a) の符号を返す。
 * @return 反時計回り +1、共線 0、時計回り -1。
 *
 * 64 bit 以下の整数座標は符号付き・符号なしとも全値域で厳密に判定する。
 * 外積そのものは計算せず、各積の符号と絶対値を比較する。
 * 浮動小数点座標は有限値かつ途中計算がオーバーフローしないことを
 * 要求し、EPS は使用しない。丸め誤差は起こり得る。
 *
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr long long orientation(const Point<T>& a, const Point<T>& b,
                                       const Point<T>& c) {
  using W = geometry_impl::Wide<T>;
  const W bx = W(b.x) - W(a.x), by = W(b.y) - W(a.y);
  const W cx = W(c.x) - W(a.x), cy = W(c.y) - W(a.y);
  return geometry_impl::det_sign(bx, by, cx, cy);
}

/// @brief std::pair 座標からも同じ厳密な向き判定を利用する。
template <geometry_impl::Coordinate T>
inline constexpr long long orientation(const std::pair<T, T>& a,
                                       const std::pair<T, T>& b,
                                       const std::pair<T, T>& c) {
  return orientation(Point<T>{a.first, a.second}, Point<T>{b.first, b.second},
                     Point<T>{c.first, c.second});
}

/**
 * @brief 5 種類の CCW 判定（AOJ と同じ分類）。
 * @return 反時計回り +1、時計回り -1、a の後方 +2、b の前方 -2、
 * 線分上 0。a == b の場合は c == a なら 0、それ以外は -2。
 * @note 向き判定の条件は orientation と同じ。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr long long ccw(const Point<T>& a, const Point<T>& b,
                               const Point<T>& c) {
  const auto s = orientation(a, b, c);
  if (s != 0) return s;
  if (a == b) return a == c ? 0 : -2;
  // 共線点は辞書順でも直線上の順序が保たれる。内積・距離の
  // オーバーフローなしに、線分上か両端のどちらの外側かを判定する。
  if (a < b) {
    if (c < a) return 2;
    if (b < c) return -2;
  } else {
    if (a < c) return 2;
    if (c < b) return -2;
  }
  return 0;
}
