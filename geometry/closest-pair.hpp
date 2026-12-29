#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "geometry/distance-compare.hpp"

namespace closest_pair_impl {

template <geometry_impl::Coordinate T, class P>
inline std::optional<std::pair<long long, long long>> solve(const std::vector<P>& p) {
  if (p.size() < 2) return std::nullopt;
  if (p.size() == 2) return std::pair{0LL, 1LL};

  struct Entry {
    Point<T> p;
    long long i;
  };
  std::vector<Entry> a;
  a.reserve(p.size());
  for (std::size_t i = 0; i < p.size(); ++i) {
    a.push_back({geometry_impl::as_point(p[i]), static_cast<long long>(i)});
  }
  std::sort(a.begin(), a.end(), [](const Entry& a, const Entry& b) {
    return a.p < b.p;
  });
  // 同一座標の相異なる添字があれば距離 0 が最適。
  for (std::size_t i = 1; i < a.size(); ++i) {
    if (a[i - 1].p == a[i].p)
      return geometry_impl::ordered_pair(a[i - 1].i, a[i].i);
  }

  auto ans = geometry_impl::ordered_pair(a[0].i, a[1].i);
  auto best = geometry_impl::distance_key(a[0].p, a[1].p);
  auto update = [&](const Entry& x, const Entry& y) {
    const auto d = geometry_impl::distance_key(x.p, y.p);
    if (d < best) {
      best = d;
      ans = geometry_impl::ordered_pair(x.i, y.i);
    }
  };
  const auto by_y = [](const Entry& a, const Entry& b) { return a.p.y < b.p.y; };

  std::vector<Entry> buf(a.size());
  // 呼び出し時は x 順、終了時は y 順。buf はマージと帯領域で再利用。
  auto rec = [&](auto&& self, std::size_t l, std::size_t r) -> void {
    if (r - l <= 8) {
      for (std::size_t i = l; i < r; ++i)
        for (std::size_t j = i + 1; j < r; ++j) update(a[i], a[j]);
      std::sort(a.begin() + l, a.begin() + r, by_y);
      return;
    }
    const auto m = l + (r - l) / 2;
    const auto mid_x = a[m].p.x;
    self(self, l, m);
    self(self, m, r);
    std::merge(a.begin() + l, a.begin() + m, a.begin() + m, a.begin() + r,
               buf.begin() + l, by_y);
    std::copy(buf.begin() + l, buf.begin() + r, a.begin() + l);

    std::size_t k = l;
    for (std::size_t i = l; i < r; ++i) {
      const auto& x = a[i];
      if (!(geometry_impl::axis_distance_key(x.p.x, mid_x) < best)) continue;
      for (std::size_t j = k; j > l; --j) {
        const auto& y = buf[j - 1];
        if (!(geometry_impl::axis_distance_key(x.p.y, y.p.y) < best)) break;
        update(x, y);
      }
      buf[k++] = x;
    }
  };
  rec(rec, 0, a.size());
  return ans;
}

}  // namespace closest_pair_impl

/**
 * @brief Euclid 距離が最小になる相異なる 2 点を分割統治法で求める。
 * @return 元の入力における 0-indexed の添字 (i,j), i < j。
 * 2 点未満なら nullopt。同距離の最適解が複数あればそのうち 1 組。
 *
 * 重複座標は別の点として扱う。入力は変更しない。整数座標は
 * 64 bit 以下の全値域で距離を厳密に比較する。
 * 浮動小数点座標は有限値かつ距離の二乗の途中計算が
 * オーバーフロー・アンダーフローしないことが前提。丸め誤差があり得る。
 *
 * ### 計算量
 * 時間 O(N log N)、空間 O(N)
 *
 * @par ユースケース
 * 多数の点から距離が最小の異なる2点を探す。全組を比較すると O(N^2) になる場合の選択肢。
 * closest_pair は元の添字を返すため、求めた点対から距離や元の属性を取得できる。重複座標の点も別添字なら候補になる。
 *
 * 実装例（Verify）: `geometry/verify/lc_closest_pair.cpp`。
 */
template <geometry_impl::Coordinate T>
inline std::optional<std::pair<long long, long long>>
closest_pair(const std::vector<Point<T>>& points) {
  return closest_pair_impl::solve<T>(points);
}

/// @brief std::pair 版。仕様・計算量は Point 版と同じ。
template <geometry_impl::Coordinate T>
inline std::optional<std::pair<long long, long long>>
closest_pair(const std::vector<std::pair<T, T>>& points) {
  return closest_pair_impl::solve<T>(points);
}
