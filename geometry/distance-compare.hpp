#pragma once

#include <compare>
#include <concepts>
#include <type_traits>
#include <utility>

#include "geometry/point.hpp"

namespace geometry_impl {

// 64 bit 座標の差の二乗は unsigned __int128、2 軸の和は最大 129 bit。
// 上位 1 bit と下位 128 bit を辞書順で比較すればよい。
using Distance129 = std::pair<bool, unsigned __int128>;

template <Coordinate T>
using DistanceKey = std::conditional_t<std::integral<T>, Distance129, long double>;

template <Coordinate T>
inline constexpr auto square_difference(T a, T b) {
  if constexpr (std::integral<T>) {
    const __int128 d = static_cast<__int128>(a) - b;
    const auto u = static_cast<unsigned __int128>(d < 0 ? -d : d);
    return u * u;
  } else {
    const long double d = static_cast<long double>(a) - b;
    return d * d;
  }
}

template <Coordinate T>
inline constexpr DistanceKey<T> axis_distance_key(T a, T b) {
  const auto d = square_difference(a, b);
  if constexpr (std::integral<T>) return {false, d};
  else return d;
}

template <Coordinate T>
inline constexpr DistanceKey<T> distance_key(const Point<T>& a, const Point<T>& b) {
  const auto x = square_difference(a.x, b.x);
  const auto y = square_difference(a.y, b.y);
  const auto sum = x + y;
  if constexpr (std::integral<T>) return {sum < x, sum};
  else return sum;
}

template <Coordinate T>
inline constexpr const Point<T>& as_point(const Point<T>& p) {
  return p;
}

template <Coordinate T>
inline constexpr Point<T> as_point(const std::pair<T, T>& p) {
  return {p.first, p.second};
}

inline constexpr std::pair<long long, long long> ordered_pair(long long a,
                                                              long long b) {
  return a < b ? std::pair{a, b} : std::pair{b, a};
}

}  // namespace geometry_impl

/**
 * @brief 2 組の点対 (a,b), (c,d) の距離の二乗を比較する。
 * @return a,b が近いなら -1、等しいなら 0、遠いなら +1。
 * 64 bit 以下の整数座標は、距離の二乗が 128 bit に収まらなくても
 * 全値域で厳密に比較する。浮動小数点座標は有限値と安全な途中計算を
 * 前提とし、丸め誤差があり得る。
 * ### 計算量
 * O(1)
 *
 * @par ユースケース
 * 整数座標の2組の距離を順序比較するだけなら、平方根を取らず compare_distance2 を使う。
 * 64bit 全域の座標では距離二乗が128bitを超え得るので、最近・最遠候補の更新や同距離判定に特に有効。
 */
template <geometry_impl::Coordinate T>
inline constexpr long long compare_distance2(const Point<T>& a, const Point<T>& b,
                                             const Point<T>& c, const Point<T>& d) {
  const auto x = geometry_impl::distance_key(a, b);
  const auto y = geometry_impl::distance_key(c, d);
  return x < y ? -1 : y < x ? 1 : 0;
}

/// @brief std::pair 版。仕様・計算量は Point 版と同じ。
template <geometry_impl::Coordinate T>
inline constexpr long long compare_distance2(const std::pair<T, T>& a,
                                             const std::pair<T, T>& b,
                                             const std::pair<T, T>& c,
                                             const std::pair<T, T>& d) {
  return compare_distance2(geometry_impl::as_point(a), geometry_impl::as_point(b),
                           geometry_impl::as_point(c), geometry_impl::as_point(d));
}
