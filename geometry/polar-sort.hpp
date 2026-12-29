#pragma once

/**
 * @file
 * @par ユースケース
 * ある点を中心に平面上のベクトルを偏角順に並べ、角度区間の走査や同方向の分類を行う。
 * polar_sort の中心を指定でき、Signed / Unsigned で角度範囲を選び、同方向の距離順が必要なら NearFirst=true。
 *
 * 実装例（Verify）: `geometry/verify/lc_sort_points_by_argument.cpp`。
 */

#include <algorithm>
#include <cmath>
#include <concepts>
#include <utility>
#include <vector>

#include "geometry/point.hpp"

/** @brief 偏角の範囲。いずれも反時計回り。 */
enum class PolarOrder {
  Signed,    ///< (-pi, pi]（Library Checker と同じ）
  Unsigned,  ///< [0, 2pi)
};

/**
 * @brief 点の偏角を比較する関数オブジェクト。
 * @tparam T 座標型
 * @tparam Order 偏角の範囲
 * @tparam NearFirst 同じ偏角なら中心に近い点を先にするか。
 *
 * 中心 origin 自身の偏角は 0 とする。整数座標は全 64 bit 値域で厳密に
 * 比較し、偏角や距離の二乗を実際には求めない。
 * NearFirst == false なら同じ偏角の点は同値とする（順序は任意）。
 * 浮動小数点座標では厳密弱順序を保つため atan2 による角度を比較し、
 * NearFirst の場合は hypot による距離で比較する。有限な入力と有限な
 * 座標差を要求し、丸め誤差により近い角度が同値になることはあり得る。
 *
 * ### 計算量
 * 1 比較 O(1)
 */
template <geometry_impl::Coordinate T = long long,
          PolarOrder Order = PolarOrder::Signed, bool NearFirst = false>
struct PolarLess {
  Point<T> origin{};

  constexpr bool operator()(const Point<T>& a, const Point<T>& b) const {
    const auto sa = sector(a), sb = sector(b);
    if (sa != sb) return sa < sb;

    if (sa != zero_sector) {
      if constexpr (std::integral<T>) {
        const auto s = turn(a, b);
        if (s != 0) return s > 0;
      } else {
        const auto aa = angle(a), ab = angle(b);
        if (aa != ab) return aa < ab;
      }
    }

    if constexpr (NearFirst) {
      if constexpr (std::integral<T>) {
        // 同じ半直線上では辞書順（逆向きの場合は降順）が距離順になる。
        // 座標差、絶対値、距離の二乗のオーバーフローを避ける。
        return a < origin ? b < a : a < b;
      } else {
        return radius(a) < radius(b);
      }
    }
    return false;
  }

  /// @brief std::pair 座標にも対応する。
  constexpr bool operator()(const std::pair<T, T>& a,
                            const std::pair<T, T>& b) const {
    return (*this)(Point<T>{a.first, a.second}, Point<T>{b.first, b.second});
  }

 private:
  static constexpr long long zero_sector = Order == PolarOrder::Signed ? 1 : 0;

  // 下半平面、偏角 0 の半直線＋中心、上半平面＋負の x 軸。
  constexpr long long sector(const Point<T>& p) const {
    if (p.y < origin.y) return Order == PolarOrder::Signed ? 0 : 2;
    if (p.y == origin.y && p.x >= origin.x) return zero_sector;
    return Order == PolarOrder::Signed ? 2 : 1;
  }

  constexpr long long turn(const Point<T>& a, const Point<T>& b) const {
    // 32 bit 以下なら中心からの座標差の外積も符号付き 128 bit に収まる。
    // 原点中心の符号付き 64 bit ベクトル同士の外積も同様。
    if constexpr (sizeof(T) <= 4) {
      const auto v = cross(origin, a, b);
      return v > 0 ? 1 : v < 0 ? -1 : 0;
    } else if (origin == Point<T>{}) {
      if constexpr (std::signed_integral<T>) {
        const auto v = cross(a, b);
        return v > 0 ? 1 : v < 0 ? -1 : 0;
      } else {
        using U = unsigned __int128;
        const U l = U(a.x) * U(b.y), r = U(a.y) * U(b.x);
        return l > r ? 1 : l < r ? -1 : 0;
      }
    }
    // 任意中心の 64 bit 座標差は 65 bit 必要なので、符号のみ厳密に求める。
    return orientation(origin, a, b);
  }

  long double angle(const Point<T>& p) const {
    const auto x = static_cast<long double>(p.x) - origin.x;
    const auto y = static_cast<long double>(p.y) - origin.y;
    // atan2(-0, 負数) は -pi となるため、負の x 軸を +pi に統一。
    return std::atan2(y == 0 ? 0.0L : y, x);
  }

  long double radius(const Point<T>& p) const {
    return std::hypot(static_cast<long double>(p.x) - origin.x,
                      static_cast<long double>(p.y) - origin.y);
  }
};

/**
 * @brief 点列を指定した偏角順にその場でソートする。
 * @tparam Order 偏角の範囲（既定は (-pi, pi]）
 * @tparam NearFirst 同じ偏角なら中心に近い点を先にするか。
 * @param points 点列（重複点も保持）
 * @param origin 偏角を測る中心（既定は原点）
 *
 * ### 計算量
 * 時間 O(N log N)、std::sort の補助空間 O(log N)（一般的な実装）
 */
template <PolarOrder Order = PolarOrder::Signed, bool NearFirst = false,
          geometry_impl::Coordinate T>
inline void polar_sort(std::vector<Point<T>>& points, Point<T> origin = {}) {
  std::sort(points.begin(), points.end(), PolarLess<T, Order, NearFirst>{origin});
}

/// @brief std::pair 版。順序・計算量は Point 版と同じ。
template <PolarOrder Order = PolarOrder::Signed, bool NearFirst = false,
          geometry_impl::Coordinate T>
inline void polar_sort(std::vector<std::pair<T, T>>& points, Point<T> origin = {}) {
  std::sort(points.begin(), points.end(), PolarLess<T, Order, NearFirst>{origin});
}
