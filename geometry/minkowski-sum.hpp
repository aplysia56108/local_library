#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <utility>
#include <vector>

#include "geometry/convex-polygon.hpp"
#include "geometry/line.hpp"

namespace minkowski_sum_impl {

// 非ゼロの辺ベクトルを [0, 2π) の偏角順で比較する。
// 逆方向の平行な辺は別の半平面に属する。
template <class W>
inline long long compare_angle(std::pair<W, W> a, std::pair<W, W> b) {
  const auto half = [](std::pair<W, W> v) {
    return v.second < 0 || (v.second == 0 && v.first < 0);
  };
  const bool ha = half(a), hb = half(b);
  if (ha != hb) return ha ? 1 : -1;
  return -geometry_impl::det_sign(a, b);
}

template <geometry_impl::Coordinate T>
inline T add_coordinate(T a, T b) {
  if constexpr (std::integral<T>) {
    const __int128 v = __int128(a) + __int128(b);
    if (v < __int128(std::numeric_limits<T>::lowest()) ||
        v > __int128(std::numeric_limits<T>::max()))
      std::abort();
    return static_cast<T>(v);
  } else {
    return a + b;
  }
}

template <geometry_impl::Coordinate T>
inline void rotate_bottom(std::vector<Point<T>>& p) {
  const auto less = [](const auto& a, const auto& b) {
    return a.y < b.y || (a.y == b.y && a.x < b.x);
  };
  std::rotate(p.begin(), std::min_element(p.begin(), p.end(), less), p.end());
}

}  // namespace minkowski_sum_impl

/**
 * @brief 2 つの閉凸多角形の Minkowski 和 {a+b | a∈A, b∈B} を返す。
 * @param a,b 凸多角形の巡回順の頂点列（CW/CCW、任意の始点）。
 * 隣接重複点、閉じた頂点列、辺上の中間点、空集合・点・線分も可。
 * Point<T> / pair<T,T> に対応し、座標型 T は両者で同じ。
 * @return a と同じ頂点型の凸包（辞書順最小点から反時計回り、
 * 共線の中間点を除く）。空集合・点・線分なら 0/1/2 頂点。
 * @note 入力の凸性・巡回順は検証しない。整数座標の辺の比較は全
 * 64 bit 値域で厳密。結果座標が T に収まらなければ std::abort()。
 * 実数座標は EPS なし、有限値・安全な途中計算を前提とし、
 * ほぼ共線の場合や座標加算に丸め誤差がある。
 * @par ユースケース
 * 2 つの点集合から 1 点ずつ選んだ和の凸包、平行移動での衝突判定
 * （A + (-B) に移動量が含まれるか）、2 凸多角形間の最短距離。
 * 任意の点集合は先に convex_hull で凸包化する。
 * ### 計算量
 * O(N+M) 時間、O(N+M) 補助空間。辺の偏角順を 2 ポインタでマージする。
 */
template <polygon_impl::PointLike P, polygon_impl::PointLike Q>
  requires std::same_as<polygon_impl::Coord<P>, polygon_impl::Coord<Q>>
inline std::vector<P> minkowski_sum(const std::vector<P>& a,
                                    const std::vector<Q>& b) {
  using T = polygon_impl::Coord<P>;
  if (a.empty() || b.empty()) return {};
  auto p = convex_polygon_impl::normalize(a);
  auto q = convex_polygon_impl::normalize(b);
  minkowski_sum_impl::rotate_bottom(p);
  minkowski_sum_impl::rotate_bottom(q);

  // 点は辺を持たず、線分は両方向の 2 辺を持つと考える。
  const auto n = p.size() == 1 ? std::size_t{0} : p.size();
  const auto m = q.size() == 1 ? std::size_t{0} : q.size();
  std::vector<Point<T>> h;
  h.reserve(std::max(std::size_t{1}, n + m));
  std::size_t i = 0, j = 0;
  do {
    const auto& u = p[i == n ? 0 : i];
    const auto& v = q[j == m ? 0 : j];
    // 辺ベクトルの累積ではなく元の頂点の和を直接求める。
    // 巨大な辺による整数オーバーフローや累積丸め誤差を避ける。
    h.push_back({minkowski_sum_impl::add_coordinate(u.x, v.x),
                 minkowski_sum_impl::add_coordinate(u.y, v.y)});
    if (i == n && j == m) break;
    if (i == n) {
      ++j;
    } else if (j == m) {
      ++i;
    } else {
      const auto e = geometry_impl::delta(p[i + 1 == n ? 0 : i + 1], u);
      const auto f = geometry_impl::delta(q[j + 1 == m ? 0 : j + 1], v);
      const auto cmp = minkowski_sum_impl::compare_angle(e, f);
      // 同じ向きの辺を同時に進めて共線中間点を作らない。
      if (cmp <= 0) ++i;
      if (cmp >= 0) ++j;
    }
  } while (i < n || j < m);

  if constexpr (std::floating_point<T>) {
    // 座標加算の丸めによって生じた隣接重複点・共線点を除く。
    h = convex_polygon_impl::normalize(h);
  } else {
    std::rotate(h.begin(), std::min_element(h.begin(), h.end()), h.end());
  }
  if constexpr (std::same_as<P, Point<T>>) {
    return h;
  } else {
    std::vector<P> result;
    result.reserve(h.size());
    for (const auto& v : h) result.push_back(P{v.x, v.y});
    return result;
  }
}
