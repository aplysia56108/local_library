#pragma once

#include <cmath>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>

#include "geometry/polygon.hpp"

/**
 * @brief 点の追加に対応する動的凸包。デフォルト座標型は long long。
 * @note 削除には対応しない（凸包から外れた点は保持しない）。
 * 凸包上の共線中間点は除く。空集合・点・線分にも対応。
 * 整数座標の向き判定・面積の内部計算は全 64 bit 値域で厳密。
 * 実数座標は有限値・安全な途中計算を前提とし、EPS は使用しない。
 * @par ユースケース
 * 点がオンラインで追加されるときの点の包含判定、凸包の面積・頂点数の取得。
 * ### 計算量
 * H を現在の凸包の頂点数として、空間 O(H)。
 * insert は償却 O(log(H+2))、包含・頂点判定 O(log(H+2))、
 * 面積・頂点数の取得 O(1)、凸包の列挙 O(H)。
 */
template <geometry_impl::Coordinate T = long long>
class DynamicConvexHull {
 public:
  using value_type = Point<T>;
  using container_type = std::set<value_type>;

 private:
  using Area = std::conditional_t<std::integral<T>, polygon_impl::AreaSum, long double>;
  container_type lower_, upper_;
  Area sum_{};

  // 面積が増えた三角形だけを加算する。原点基準の外積を引き算しない。
  // Sign * (b-a)×(c-a) は非負。整数の差と積は拡張して計算する。
  template <long long Sign>
  void add_triangle(const value_type& a, const value_type& b, const value_type& c) {
    using W = geometry_impl::Wide<T>;
    const W x = W(b.x) - W(a.x), y = W(b.y) - W(a.y);
    const W u = W(c.x) - W(a.x), v = W(c.y) - W(a.y);
    if constexpr (std::integral<T>) {
      sum_.add_product(x, v, Sign < 0);
      sum_.add_product(y, u, Sign > 0);
    } else {
      sum_ += Sign * (x * v - y * u);
    }
  }

  // 下側の鎖は連続する 3 点の向きが正、上側は負。
  template <long long Sign>
  bool insert_chain(container_type& h, const value_type& p) {
    auto r = h.lower_bound(p);
    if (r != h.end() && *r == p) return false;
    if (r != h.begin() && r != h.end()) {
      const auto l = std::prev(r);
      // 既存の辺より外側にある点のみ挿入する。辺上の中間点は不要。
      if (Sign * orientation(*l, p, *r) <= 0) return false;
      add_triangle<Sign>(*l, p, *r);
    }
    // 辞書順端点が移る場合は上下の鎖に同じ辺が増え、面積差はゼロ。
    const auto it = h.insert(r, p);

    while (it != h.begin()) {
      const auto l = std::prev(it);
      if (l == h.begin()) break;
      const auto ll = std::prev(l);
      const auto s = Sign * orientation(*ll, *l, *it);
      if (s > 0) break;
      if (s < 0) add_triangle<-Sign>(*ll, *l, *it);
      h.erase(l);
    }
    while (true) {
      r = std::next(it);
      if (r == h.end()) break;
      const auto rr = std::next(r);
      if (rr == h.end()) break;
      const auto s = Sign * orientation(*it, *r, *rr);
      if (s > 0) break;
      if (s < 0) add_triangle<-Sign>(*it, *r, *rr);
      h.erase(r);
    }
    return true;
  }

  // 鎖の内側なら +1、境界なら 0、外側なら -1。辞書順の範囲外は外側。
  template <long long Sign>
  static long long side(const container_type& h, const value_type& p) {
    const auto r = h.lower_bound(p);
    if (r == h.end()) return -1;
    if (*r == p) return 0;
    if (r == h.begin()) return -1;
    return Sign * orientation(*std::prev(r), *r, p);
  }

  void swap(DynamicConvexHull& other) noexcept {
    lower_.swap(other.lower_);
    upper_.swap(other.upper_);
    std::swap(sum_, other.sum_);
  }

 public:
  DynamicConvexHull() = default;

  /// @brief 点集合から初期化する。O(N log(N+2)) 時間。
  template <polygon_impl::PointLike P = value_type>
    requires std::same_as<polygon_impl::Coord<P>, T>
  explicit DynamicConvexHull(const std::vector<P>& points) {
    for (const auto& p : points) insert(p);
  }

  DynamicConvexHull(const DynamicConvexHull&) = default;
  DynamicConvexHull& operator=(const DynamicConvexHull&) = default;
  DynamicConvexHull(DynamicConvexHull&& other) noexcept { swap(other); }
  DynamicConvexHull& operator=(DynamicConvexHull&& other) noexcept {
    if (this != &other) {
      clear();
      swap(other);
    }
    return *this;
  }

  /**
   * @brief 点を追加する。
   * @return 凸包が変化した場合 true。内部・境界上の点や重複点は false。
   * ### 計算量
   * 償却 O(log(H+2)) 時間。1 回に複数の頂点が除去される場合がある。
   * 除去された頂点が再度凸包に現れることはない。
   */
  template <polygon_impl::PointLike P = value_type>
    requires std::same_as<polygon_impl::Coord<P>, T>
  bool insert(const P& point) {
    const auto& p = polygon_impl::as_point(point);
    const bool a = insert_chain<1>(lower_, p);
    const bool b = insert_chain<-1>(upper_, p);
    return a || b;
  }

  /**
   * @brief 点が凸包の内部・境界・外部のいずれにあるか求める。
   * @note 空集合は外部。点・線分の場合はその上のみ境界。
   * ### 計算量
   * O(log(H+2)) 時間。
   */
  template <polygon_impl::PointLike P = value_type>
    requires std::same_as<polygon_impl::Coord<P>, T>
  PointLocation point_location(const P& point) const {
    const auto& p = polygon_impl::as_point(point);
    const auto a = side<1>(lower_, p);
    if (a < 0) return PointLocation::Outside;
    const auto b = side<-1>(upper_, p);
    if (b < 0) return PointLocation::Outside;
    return a == 0 || b == 0 ? PointLocation::Boundary : PointLocation::Inside;
  }

  /// @brief 凸包が点を含むか（境界を含む）。O(log(H+2)) 時間。
  template <polygon_impl::PointLike P = value_type>
    requires std::same_as<polygon_impl::Coord<P>, T>
  bool contains(const P& p) const {
    return point_location(p) != PointLocation::Outside;
  }

  /// @brief 凸包の頂点か。辺上の中間点は false。O(log(H+2)) 時間。
  template <polygon_impl::PointLike P = value_type>
    requires std::same_as<polygon_impl::Coord<P>, T>
  bool is_vertex(const P& point) const {
    const auto& p = polygon_impl::as_point(point);
    return lower_.contains(p) || upper_.contains(p);
  }

  /// @brief 凸包の頂点数。O(1) 時間。
  long long size() const {
    if (lower_.size() <= 1) return static_cast<long long>(lower_.size());
    return static_cast<long long>(lower_.size() + upper_.size() - 2);
  }

  /// @brief 空集合か。O(1) 時間。
  bool empty() const { return lower_.empty(); }

  /// @brief 凸包を空にする。O(H) 時間。
  void clear() noexcept {
    lower_.clear();
    upper_.clear();
    sum_ = {};
  }

  /**
   * @brief 凸包の全頂点を辞書順最小点から反時計回りに返す。
   * ### 計算量
   * O(H) 時間・空間。
   */
  std::vector<value_type> hull() const {
    std::vector<value_type> result;
    result.reserve(size());
    result.insert(result.end(), lower_.begin(), lower_.end());
    if (upper_.size() > 2) {
      // 両端点は下側の鎖と共通なので飛ばす。
      for (auto it = std::next(upper_.rbegin()); it != std::prev(upper_.rend()); ++it)
        result.push_back(*it);
    }
    return result;
  }

  /// @brief 下側の鎖の辞書順の頂点列を参照する。O(1) 時間。
  const container_type& lower_hull() const { return lower_; }

  /// @brief 上側の鎖の辞書順の頂点列を参照する。O(1) 時間。
  const container_type& upper_hull() const { return upper_; }

  /**
   * @brief 非負の面積の 2 倍を返す。整数なら __int128、実数なら long double。
   * @note 整数では戻り値が符号付き 128 bit に収まらない場合 std::abort()。
   * ### 計算量
   * O(1) 時間。
   */
  auto area2() const {
    if constexpr (std::integral<T>) return sum_.absolute_value();
    else return sum_;
  }

  /// @brief 面積を long double で返す。整数の内部計算は厳密。O(1) 時間。
  long double area() const {
    if constexpr (std::integral<T>) {
      const auto [h, l] = sum_.magnitude();
      return std::ldexp(static_cast<long double>(h), 127) +
             std::ldexp(static_cast<long double>(l), -1);
    } else {
      return sum_ / 2;
    }
  }
};

template <polygon_impl::PointLike P>
DynamicConvexHull(const std::vector<P>&) -> DynamicConvexHull<polygon_impl::Coord<P>>;
