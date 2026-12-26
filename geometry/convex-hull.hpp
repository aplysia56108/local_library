#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <utility>
#include <vector>

namespace convex_hull_impl {

// a, b are differences of at most 64-bit integers. Their absolute
// product fits in unsigned __int128, even if it does not fit in __int128.
inline auto signed_product(__int128 a, __int128 b) {
  using U = unsigned __int128;
  const U mag = static_cast<U>(a < 0 ? -a : a) *
                static_cast<U>(b < 0 ? -b : b);
  const bool neg = mag != 0 && ((a < 0) != (b < 0));
  return std::pair{neg, mag};
}

// Sign of (b-a) x (c-a).
template <class T>
inline long long orientation(const std::pair<T, T>& a,
                             const std::pair<T, T>& b,
                             const std::pair<T, T>& c) {
  if constexpr (std::integral<T>) {
    const __int128 bx = static_cast<__int128>(b.first) - a.first;
    const __int128 by = static_cast<__int128>(b.second) - a.second;
    const __int128 cx = static_cast<__int128>(c.first) - a.first;
    const __int128 cy = static_cast<__int128>(c.second) - a.second;
    const auto [ln, lm] = signed_product(bx, cy);
    const auto [rn, rm] = signed_product(by, cx);
    if (ln != rn) return ln ? -1 : 1;
    if (lm == rm) return 0;
    return ((lm > rm) != ln) ? 1 : -1;
  } else {
    const long double bx = static_cast<long double>(b.first) - a.first;
    const long double by = static_cast<long double>(b.second) - a.second;
    const long double cx = static_cast<long double>(c.first) - a.first;
    const long double cy = static_cast<long double>(c.second) - a.second;
    const auto cross = bx * cy - by * cx;
    return (cross > 0) - (cross < 0);
  }
}

}  // namespace convex_hull_impl

/**
 * @brief Andrew の monotone chain により点集合の凸包を求める。
 * @param points 点集合 (x, y)。重複点は除去する。
 * @param include_collinear true なら凸包の辺上の点もすべて含める。
 * @return 辞書順最小の点から反時計回りに並ぶ凸包。始点の重複はない。
 *
 * 空集合、1 点、全点が共線の場合にも対応する。
 * 全点が共線の場合、false なら両端点、true なら全相異点を辞書順に返す。
 *
 * 64 bit 以下の整数座標では全値域で外積の符号を厳密に判定する。
 * 浮動小数点座標は有限値を要求し、外積の途中計算がオーバーフロー
 * しないことを前提とする。EPS による近似判定は行わず、
 * 丸め誤差による退化判定の誤りが起こり得る。
 *
 * ### 計算量
 * 時間 O(N log N)、空間 O(N)
 */
template <class T>
  requires ((std::integral<T> && sizeof(T) <= 8) || std::floating_point<T>)
inline std::vector<std::pair<T, T>> convex_hull(
    std::vector<std::pair<T, T>> points, bool include_collinear = false) {
  std::sort(points.begin(), points.end());
  points.erase(std::unique(points.begin(), points.end()), points.end());
  if (points.size() <= 2) return points;

  using convex_hull_impl::orientation;
  // 共線点も含める場合、全点が共線だと上下の鎖が重複する。
  if (include_collinear &&
      std::all_of(points.begin() + 1, points.end() - 1, [&](const auto& p) {
        return orientation(points.front(), points.back(), p) == 0;
      })) {
    return points;
  }

  std::vector<std::pair<T, T>> hull;
  hull.reserve(points.size() + 1);
  auto append = [&](const auto& p, std::size_t start) {
    while (hull.size() >= start + 2) {
      const auto s = orientation(hull[hull.size() - 2], hull.back(), p);
      if (s > 0 || (include_collinear && s == 0)) break;
      hull.pop_back();
    }
    hull.push_back(p);
  };

  // 下側の鎖と上側の鎖を一つの vector に構築する。
  for (const auto& p : points) append(p, 0);
  const auto start = hull.size() - 1;
  for (auto it = points.rbegin() + 1; it != points.rend(); ++it) {
    append(*it, start);
  }
  hull.pop_back();  // 始点の重複を除く。
  return hull;
}
