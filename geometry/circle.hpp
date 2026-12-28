#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <istream>
#include <numbers>
#include <utility>
#include <vector>

#include "geometry/distance-compare.hpp"
#include "geometry/line.hpp"

/**
 * @brief 中心 center、半径 r の円。円周および閉円板の演算を提供する。
 * @pre r >= 0。実数座標では入力と途中計算が有限であること。
 * ### 計算量
 * 各操作 O(1)
 */
template <geometry_impl::Coordinate T = long long>
struct Circle {
  using value_type = T;
  using io_via_val = void;

  Point<T> center{};
  T r{};

  constexpr bool valid() const { return r >= T(0); }
  constexpr auto val() const { return std::pair{center, r}; }

  friend std::istream& operator>>(std::istream& is, Circle& c) {
    return is >> c.center >> c.r;
  }
};

/// @brief 点が円板の内部、円周上、外部のいずれにあるか。
enum class CirclePointRelation : long long { Inside = -1, On = 0, Outside = 1 };

/// @brief 2 円周の位置関係。Coincident 以外の値は AOJ CGL_7_A に対応。
enum class CircleRelation : long long {
  Contained = 0, InternallyTangent = 1, Intersecting = 2,
  ExternallyTangent = 3, Separate = 4, Coincident = 5
};

namespace circle_impl {

using U = unsigned __int128;
using W = __int128;
using Squared = std::pair<unsigned long long, U>;

// 64 bit 半径の和は最大 65 bit。二乗は最大 130 bit。
inline constexpr Squared square_radius(U r) {
  const U h = r >> 64, l = static_cast<unsigned long long>(r);
  const U ll = l * l, hl = 2 * h * l;
  const U lo = ll + (hl << 64);
  return {static_cast<unsigned long long>(h * h + (hl >> 64) + (lo < ll)), lo};
}

template <geometry_impl::Coordinate T>
inline constexpr Squared squared_distance(const Point<T>& a, const Point<T>& b)
  requires std::integral<T>
{
  const auto [h, l] = geometry_impl::distance_key(a, b);
  return {h, l};
}

inline constexpr Squared determinant_magnitude(std::pair<W, W> a,
                                                std::pair<W, W> b) {
  const auto [ln, lm] = geometry_impl::signed_product(a.first, b.second);
  const auto [rn, rm] = geometry_impl::signed_product(a.second, b.first);
  if (ln != rn) {
    const U lo = lm + rm;
    return {lo < lm, lo};
  }
  return {0, lm >= rm ? lm - rm : rm - lm};
}

// 129 bit 外積の二乗と r^2*|d|^2 の比較用。64 bit limb の固定長整数。
using Product = std::array<unsigned long long, 6>;
inline constexpr Product multiply(Squared a, Squared b) {
  const std::array<unsigned long long, 3> x{
      static_cast<unsigned long long>(a.second),
      static_cast<unsigned long long>(a.second >> 64), a.first};
  const std::array<unsigned long long, 3> y{
      static_cast<unsigned long long>(b.second),
      static_cast<unsigned long long>(b.second >> 64), b.first};
  Product p{};
  for (std::size_t i = 0; i < x.size(); ++i) {
    U carry = 0;
    for (std::size_t j = 0; j < y.size(); ++j) {
      const U v = U(x[i]) * y[j] + p[i + j] + carry;
      p[i + j] = static_cast<unsigned long long>(v);
      carry = v >> 64;
    }
    p[i + y.size()] = static_cast<unsigned long long>(carry);
  }
  return p;
}

inline constexpr long long compare(const Product& a, const Product& b) {
  for (std::size_t i = a.size(); i > 0; --i) {
    if (a[i - 1] != b[i - 1]) return a[i - 1] < b[i - 1] ? -1 : 1;
  }
  return 0;
}

// a >= b。差を求めてから実数へ変換することで接線付近の桁落ちを抑える。
inline long double difference_real(Product a, const Product& b) {
  assert(compare(a, b) >= 0);
  bool borrow = false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const auto v = a[i];
    a[i] -= b[i];
    a[i] -= borrow;
    borrow = v < b[i] || (borrow && v == b[i]);
  }
  long double result = 0;
  for (std::size_t i = a.size(); i > 0; --i)
    result = std::ldexp(result, 64) + a[i - 1];
  return result;
}

inline long double difference_real(Squared a, Squared b) {
  assert(a >= b);
  return std::ldexp(static_cast<long double>(a.first - b.first -
                                           (a.second < b.second)), 128) +
         static_cast<long double>(a.second - b.second);
}

// 2 ワードの非負数の加算。半径・中心間距離の二乗の範囲で用いる。
inline constexpr Squared add_squared(Squared a, Squared b) {
  const U lo = a.second + b.second;
  return {a.first + b.first + (lo < a.second), lo};
}

inline long double signed_difference_real(Squared a, Squared b) {
  return a >= b ? difference_real(a, b) : -difference_real(b, a);
}

// 2 円の共通弦までの各中心からの符号付き距離と、弦の半分の長さ。
// 整数版では d^2 + r^2 - s^2 を整数のまま求め、巨大な円同士でも
// 共通弦の位置を求める際の桁落ちを抑える。
struct ChordParameters {
  long double first, second, height;
};

template <geometry_impl::Coordinate T>
inline ChordParameters chord_parameters(const Circle<T>& a, const Circle<T>& b,
                                        long double d, bool secant) {
  const long double r = a.r, s = b.r;
  if constexpr (std::integral<T>) {
    const U rr = a.r, ss = b.r;
    const auto dd = squared_distance(a.center, b.center);
    const auto r2 = square_radius(rr), s2 = square_radius(ss);
    const auto t = signed_difference_real(add_squared(dd, r2), s2) / (2 * d);
    const auto u = signed_difference_real(add_squared(dd, s2), r2) / (2 * d);
    if (!secant) return {t, u, 0};
    const auto sum = square_radius(rr + ss);
    const auto diff = square_radius(rr >= ss ? rr - ss : ss - rr);
    const auto h = std::sqrt(difference_real(sum, dd)) *
                   (std::sqrt(difference_real(dd, diff)) / (2 * d));
    return {t, u, h};
  } else {
    const auto k = ((r - s) / d) * (r + s);
    const auto t = (d + k) / 2, u = (d - k) / 2;
    if (!secant) return {t, u, 0};
    const auto diff = std::abs(r - s);
    const auto h = std::sqrt(std::max(0.0L, (r + s - d) * (r + s + d))) *
                   (std::sqrt(std::max(0.0L, (d - diff) * (d + diff))) / (2 * d));
    return {t, u, h};
  }
}

template <geometry_impl::Coordinate T>
inline constexpr auto line_products(const Circle<T>& c, const Line<T>& l)
  requires std::integral<T>
{
  const auto det = determinant_magnitude(geometry_impl::direction(l),
                                         geometry_impl::delta(c.center, l.a));
  const auto rr = square_radius(static_cast<U>(c.r));
  return std::pair{multiply(det, det),
                   multiply(rr, squared_distance(l.a, l.b))};
}

template <class Wd>
inline Point<long double> real_vector(std::pair<Wd, Wd> p) {
  return {static_cast<long double>(p.first), static_cast<long double>(p.second)};
}

inline long double height(long double r, long double d) {
  return std::sqrt(std::max(0.0L, (r - d) * (r + d)));
}

}  // namespace circle_impl

/**
 * @brief 点と円の位置関係。整数座標・半径の全 64 bit 値域で厳密。
 * 浮動小数点では EPS なし。有限値と安全な途中計算を前提とする。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr CirclePointRelation circle_point_relation(const Circle<T>& c,
                                                            const Point<T>& p) {
  assert(c.valid());
  using enum CirclePointRelation;
  if constexpr (std::integral<T>) {
    const auto d = circle_impl::squared_distance(c.center, p);
    const auto r = circle_impl::square_radius(static_cast<circle_impl::U>(c.r));
    return d < r ? Inside : d > r ? Outside : On;
  } else {
    const auto d = distance2(c.center, p);
    const long double r2 = static_cast<long double>(c.r) * c.r;
    return d < r2 ? Inside : d > r2 ? Outside : On;
  }
}

/**
 * @brief 閉円板が点を含むか（円周上も true）。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr bool contains(const Circle<T>& c, const Point<T>& p) {
  return circle_point_relation(c, p) != CirclePointRelation::Outside;
}

/**
 * @brief 円同士の位置関係。整数座標・半径は全 64 bit 値域で厳密。
 * 半径 0 で外接と内接が同時に成立する場合は ExternallyTangent。
 * 同じ中心・半径は Coincident（半径 0 も含む）。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline constexpr CircleRelation circle_relation(const Circle<T>& a,
                                                  const Circle<T>& b) {
  assert(a.valid() && b.valid());
  using enum CircleRelation;
  if (a.center == b.center && a.r == b.r) return Coincident;
  const auto classify = [](const auto& d, const auto& sum, const auto& diff) {
    if (d > sum) return Separate;
    if (d == sum) return ExternallyTangent;
    if (d < diff) return Contained;
    if (d == diff) return InternallyTangent;
    return Intersecting;
  };
  if constexpr (std::integral<T>) {
    using U = circle_impl::U;
    const U r = a.r, s = b.r;
    return classify(circle_impl::squared_distance(a.center, b.center),
                    circle_impl::square_radius(r + s),
                    circle_impl::square_radius(r >= s ? r - s : s - r));
  } else {
    const long double r = a.r, s = b.r;
    return classify(distance2(a.center, b.center), (r + s) * (r + s),
                    (r - s) * (r - s));
  }
}

/**
 * @brief 円周と無限直線の交点数（0, 1, 2）。
 * 整数座標・半径は全 64 bit 値域で厳密。実数では EPS なし。
 * @pre c.valid() && l.valid()
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long long circle_line_intersection_count(const Circle<T>& c,
                                                 const Line<T>& l) {
  assert(c.valid() && l.valid());
  if constexpr (std::integral<T>) {
    const auto [x, y] = circle_impl::line_products(c, l);
    return 1 - circle_impl::compare(x, y);
  } else {
    const auto d = geometry_impl::direction(l);
    const auto det = geometry_impl::det_real(d, geometry_impl::delta(c.center, l.a));
    const auto x = det * det;
    const long double rr = static_cast<long double>(c.r) * c.r;
    const auto y = rr * geometry_impl::dot_real(d, d);
    return x < y ? 2 : x > y ? 0 : 1;
  }
}

/**
 * @brief 円周と直線、または 2 円周が交わるか。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline bool intersects(const Circle<T>& c, const Line<T>& l) {
  return circle_line_intersection_count(c, l) != 0;
}
template <geometry_impl::Coordinate T>
inline bool intersects(const Line<T>& l, const Circle<T>& c) {
  return intersects(c, l);
}
template <geometry_impl::Coordinate T>
inline constexpr bool intersects(const Circle<T>& a, const Circle<T>& b) {
  const auto rel = circle_relation(a, b);
  return rel != CircleRelation::Separate && rel != CircleRelation::Contained;
}

/**
 * @brief 円周と無限直線の交点（0〜2 点）。座標は long double。
 * 2 点の場合は直線の a -> b 方向の順。計算結果には丸め誤差があり得る。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::vector<Point<long double>> intersection_points(const Circle<T>& c,
                                                             const Line<T>& l) {
  assert(c.valid() && l.valid());
  const auto d = geometry_impl::direction(l);
  const auto v = geometry_impl::delta(c.center, l.a);
  const auto len = geometry_impl::delta_norm(d);
  const auto u = circle_impl::real_vector(d) / len;
  const auto dist = geometry_impl::det_real(d, v) / len;
  const auto foot = c.center.template cast<long double>() - rotate90(u) * dist;
  if constexpr (std::integral<T>) {
    const auto [x, y] = circle_impl::line_products(c, l);
    const auto s = circle_impl::compare(x, y);
    if (s > 0) return {};
    if (s == 0) return {foot};
    const auto h = std::sqrt(circle_impl::difference_real(y, x)) / len;
    return {foot - u * h, foot + u * h};
  } else {
    const auto n = circle_line_intersection_count(c, l);
    if (n == 0) return {};
    if (n == 1) return {foot};
    const auto h = circle_impl::height(c.r, std::abs(dist));
    return {foot - u * h, foot + u * h};
  }
}

template <geometry_impl::Coordinate T>
inline std::vector<Point<long double>> intersection_points(const Line<T>& l,
                                                             const Circle<T>& c) {
  return intersection_points(c, l);
}

/**
 * @brief 2 円周の交点（0〜2 点）。座標は long double。
 * 同一の正半径円では交点が無数にあるため空 vector を返す。
 * 同一の半径 0 の円は中心 1 点。円の一致は circle_relation で判定可能。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::vector<Point<long double>> intersection_points(const Circle<T>& a,
                                                             const Circle<T>& b) {
  using enum CircleRelation;
  const auto rel = circle_relation(a, b);
  if (rel == Separate || rel == Contained) return {};
  const auto o = a.center.template cast<long double>();
  if (rel == Coincident) return a.r == 0 ? std::vector{o} :
                                           std::vector<Point<long double>>{};
  if (a.r == 0) return {o};
  if (b.r == 0) return {b.center.template cast<long double>()};
  const auto delta = circle_impl::real_vector(geometry_impl::delta(b.center, a.center));
  const auto d = norm(delta);
  const auto u = delta / d;
  const auto chord = circle_impl::chord_parameters(a, b, d, rel == Intersecting);
  const auto mid = o + u * chord.first;
  if (rel != Intersecting) return {mid};
  const auto offset = rotate90(u) * chord.height;
  return {mid - offset, mid + offset};
}

/**
 * @brief 点 p を通る円の接線の接点（0〜2 点）。p が円周上なら p だけ。
 * @pre 半径は正。整数の接点数は厳密、座標は long double。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::vector<Point<long double>> tangent_points(const Circle<T>& c,
                                                        const Point<T>& p) {
  assert(c.valid() && c.r > 0);
  const auto rel = circle_point_relation(c, p);
  if (rel == CirclePointRelation::Inside) return {};
  if (rel == CirclePointRelation::On) return {p.template cast<long double>()};
  const auto v = circle_impl::real_vector(geometry_impl::delta(p, c.center));
  const auto d = norm(v);
  const auto u = v / d;
  const long double r = c.r;
  long double h;
  if constexpr (std::integral<T>) {
    const auto dd = circle_impl::squared_distance(c.center, p);
    const auto rr = circle_impl::square_radius(static_cast<circle_impl::U>(c.r));
    h = std::sqrt(circle_impl::difference_real(dd, rr)) / d;
  } else {
    h = std::sqrt(std::max(0.0L, (1 - r / d) * (1 + r / d)));
  }
  const auto o = c.center.template cast<long double>();
  const auto mid = o + u * (r * (r / d));
  const auto offset = rotate90(u) * (r * h);
  return {mid - offset, mid + offset};
}

/// @brief 2 円の共通接線。a/b は各円の接点、normal は第1円から接点への単位法線。
struct CommonTangent {
  Point<long double> a{}, b{}, normal{};
  bool inner{};
};

/**
 * @brief 2 円の共通接線（0〜4 本）。同一円は無数なので空 vector を返す。
 * 接点が一致する場合も normal から接線の方向 rotate90(normal) を求められる。
 * @pre 両円の半径は正。整数では本数は厳密、座標には丸め誤差があり得る。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline std::vector<CommonTangent> common_tangents(const Circle<T>& a,
                                                   const Circle<T>& b) {
  assert(a.valid() && b.valid() && a.r > 0 && b.r > 0);
  using enum CircleRelation;
  const auto rel = circle_relation(a, b);
  if (rel == Contained || rel == Coincident) return {};
  const auto delta = circle_impl::real_vector(geometry_impl::delta(b.center, a.center));
  const auto d = norm(delta);
  const auto u = delta / d;
  const auto o = a.center.template cast<long double>();
  const auto p = b.center.template cast<long double>();
  const long double r = a.r, s = b.r;
  std::vector<CommonTangent> result;
  result.reserve(4);
  for (bool inner : {false, true}) {
    if (inner && rel != Separate && rel != ExternallyTangent) continue;
    const bool one = inner ? rel == ExternallyTangent : rel == InternallyTangent;
    const auto sr = inner ? -s : s;
    const auto k = std::clamp((r - sr) / d, -1.0L, 1.0L);
    long double h = 0;
    if (!one) {
      if constexpr (std::integral<T>) {
        using U = circle_impl::U;
        const U rr = a.r, ss = b.r;
        const U rad = inner ? rr + ss : rr >= ss ? rr - ss : ss - rr;
        h = std::sqrt(circle_impl::difference_real(
                circle_impl::squared_distance(a.center, b.center),
                circle_impl::square_radius(rad))) / d;
      } else {
        h = std::sqrt(std::max(0.0L, (1 - k) * (1 + k)));
      }
    }
    const auto add = [&](Point<long double> n) {
      result.push_back({o + n * r, p + n * sr, n, inner});
    };
    add(u * k + rotate90(u) * h);
    if (!one) add(u * k - rotate90(u) * h);
  }
  return result;
}

/**
 * @brief 円の面積・円周長（long double）。
 * ### 計算量
 * O(1)
 */
template <geometry_impl::Coordinate T>
inline long double circle_area(const Circle<T>& c) {
  assert(c.valid());
  return std::numbers::pi_v<long double> * c.r * c.r;
}
template <geometry_impl::Coordinate T>
inline long double circumference(const Circle<T>& c) {
  assert(c.valid());
  return 2 * std::numbers::pi_v<long double> * c.r;
}
