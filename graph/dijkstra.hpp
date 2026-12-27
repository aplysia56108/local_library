#include <queue>
#include <vector>
#include <algorithm>

#include "graph/graph.hpp"
#include "common/common.hpp"

/**
 * @brief 非負重みグラフの単一始点 / 多始点最短経路（アルゴリズム自動選択）
 *
 * @details 全頂点の隣接リストを調べ、辺の重みに応じて次の方法を選択する。
 * - 辺がない、または全辺が同じ重み（0 を含む）: BFS
 * - 重みが 0 と一定の正の値 c の2種類: 0-1 BFS（距離は元の重みの単位）
 * - その他の非負重み: ヒープを用いたダイクストラ法
 *
 * 有向辺・無向辺、多重辺、自己ループに対応する。
 * 多始点の場合は指定された全始点からの最短距離を求める。
 * 重複始点は無視され、始点が空なら全頂点が到達不能となる。
 *
 * @tparam T 辺の重み・距離の型（デフォルト: long long）
 * @tparam Inf 未到達を表す値（デフォルト: T{library_inf}）
 * @tparam Zero 加算の単位元（デフォルト: T{}）
 * @pre 全辺の重みは非負。Zero は数値の 0 に相当し、Inf より小さいこと。
 * @pre 始点・参照する頂点番号は [0, g.size()) の範囲内。
 * @pre 探索中の距離加算がオーバーフローせず、最短距離は Inf 未満であること。
 *      BFS では発見時の距離も Inf 未満であること。負辺や範囲違反の検査は行わない。
 * @note T は比較・加算・コピーが可能で、非型テンプレート引数として使用可能な型。
 *       デフォルトの Inf が T で表現できない場合は明示的に指定する。
 * @note g は参照として保持するため、Dijkstra の生存中は元の Graph を生存させること。
 *       構築後に Graph を変更しても距離・経路は再計算されない。
 * @note 最短経路が複数ある場合はそのうち1つを復元する。
 *       選択されたアルゴリズムや辺の順序によって経路が異なることがある。
 *
 * ### 計算量
 * V を頂点数、E を隣接リスト内の方向辺数、S を始点リストの長さとする。
 * - 適合性判定: O(V + E) 時間、O(1) 追加空間（条件不成立時に早期終了）
 * - BFS / 0-1 BFS: O(V + E + S) 時間、O(V) 追加空間
 * - ダイクストラ法: O(V + S + (V + E) log(V + E + 1)) 時間、
 *   O(V + E) 追加空間（多重辺も考慮したヒープの上界）
 * - 距離・到達可能性の取得: O(1)、経路復元: 経路の長さに比例
 *
 * @par ユースケース
 * 非負の移動コストがあるグラフで、1地点または複数地点から全頂点までの最短距離・経路を求める。
 * 等重み・0/定数重みは自動で BFS/0-1 BFS に切り替わる。グリッド等で辺を保存したくない場合は implicit-bfs.hpp。
 *
 * 実装例（Verify）: `graph/verify/abc022-c.cpp`、`graph/verify/codequeen2025-final-g.cpp`。
 */
template <typename T = long long, T Inf = T{library_inf}, T Zero = T{}>
struct Dijkstra {
  /// 未到達判定用の値。有限の最短距離とは区別される。
  static constexpr T INF = Inf;
  /// 始点の距離およびゼロコスト辺の判定に使う加算単位元。
  static constexpr T ZERO = Zero;

  const Graph<T>& g;              ///< 対象グラフの非所有参照
  std::vector<T> dist;            ///< 各頂点への最短距離（未到達は INF）
  std::vector<long long> parent;  ///< 直前の頂点（始点・未到達は -1）
  std::vector<edge<T>> parent_edge;  ///< 直前に通った辺（parent が -1 の場合は未使用）

  /**
   * @brief 単一始点からの最短経路を構築する
   * @param g 対象のグラフ
   * @param start 始点の頂点番号 (0-indexed)
   */
  Dijkstra(const Graph<T>& g, long long start)
      : g(g), dist(g.size(), INF), parent(g.size(), -1), parent_edge(g.size()) {
    build(std::vector<long long>{start});
  }

  /**
   * @brief 多始点からの最短経路を構築する
   * @param g 対象のグラフ
   * @param starts 0-indexed の始点リスト（空・重複を許容）
   */
  Dijkstra(const Graph<T>& g, const std::vector<long long>& starts)
      : g(g), dist(g.size(), INF), parent(g.size(), -1), parent_edge(g.size()) {
    build(starts);
  }

  /**
   * @brief 指定頂点までの最短コストを取得する
   * @param to 目的地の頂点番号
   * @return T 最短コスト（到達不能な場合は INF）
   * ### 計算量
   * O(1)
   */
  T get_cost(long long to) const {
    return dist[to];
  }
  /**
   * @brief 指定頂点までの最短コストを取得する
   * @param to 目的地の頂点番号
   * @return T 最短コスト（到達不能な場合は INF）
   * ### 計算量
   * O(1)
   */
  T operator[](long long to) const {
    return dist[to];
  }

  /**
   * @brief 指定頂点へ到達可能かどうかを判定する
   * @param to 目的地の頂点番号
   * @return true 到達可能 / false 到達不能
   * ### 計算量
   * O(1)
   */
  bool is_reachable(long long to) const {
    return dist[to] != INF;
  }

  /**
   * @brief 始点から指定頂点までの最短経路（頂点列）を復元する
   * @param to 目的地の頂点番号
   * @return std::vector<long long> 始点・終点を含む頂点列（到達不能なら空）
   * @note 終点が始点自身の場合はその頂点のみを返す。
   * ### 計算量
   * O(L)（L は返す頂点数、到達不能なら O(1)）
   */
  std::vector<long long> get_path(long long to) const {
    if (!is_reachable(to)) return {};
    std::vector<long long> path;
    for (long long v = to; v != -1; v = parent[v]) {
      path.push_back(v);
    }
    std::reverse(path.begin(), path.end());
    return path;
  }

  /**
   * @brief 始点から指定頂点までの最短経路（辺構造体列）を復元する
   * @param to 目的地の頂点番号
   * @return std::vector<edge<T>> 始点から終点への辺列（到達不能・始点自身なら空）
   * ### 計算量
   * O(L + 1)（L は返す辺数）
   */
  std::vector<edge<T>> get_edge_path(long long to) const {
    if (!is_reachable(to)) return {};
    std::vector<edge<T>> path;
    for (long long v = to; parent[v] != -1; v = parent[v]) {
      path.push_back(parent_edge[v]);
    }
    std::reverse(path.begin(), path.end());
    return path;
  }

 private:
  enum class Type { BFS, BFS_01, DIJKSTRA };
  /// 全隣接リストを走査し、異なる正の重みが2種類あれば直ちに Dijkstra を選ぶ。
  Type type_check() {
    bool has_zero = false;
    bool has_nonzero = false;
    T nonzero{};

    for (const auto& adj : g.G) {
      for (const auto& e : adj) {
        const T w = e.cost;

        if (w == ZERO) {
          has_zero = true;
        } else if (!has_nonzero) {
          has_nonzero = true;
          nonzero = w;
        } else if (w != nonzero) {
          return Type::DIJKSTRA;
        }
      }
    }

    if (!has_zero || !has_nonzero) return Type::BFS;
    return Type::BFS_01;
  }

  void build(const std::vector<long long>& starts) {
    const Type type = type_check();
    if (type == Type::BFS) return build_bfs(starts);
    if (type == Type::BFS_01) return build_01_bfs(starts);
    if (type == Type::DIJKSTRA) return build_dijkstra(starts);
  }

  void build_dijkstra(const std::vector<long long>& starts) {
    using P = std::pair<T, long long>;  // {cost, v}
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;

    for (long long s : starts) {
      if (dist[s] != INF) continue;
      dist[s] = ZERO;
      pq.emplace(ZERO, s);
    }

    while (!pq.empty()) {
      auto [d, v] = pq.top();
      pq.pop();

      if (d > dist[v]) continue;

      for (const auto& e : g[v]) {
        if (dist[e.to] > dist[v] + e.cost) {
          dist[e.to] = dist[v] + e.cost;
          parent[e.to] = v;
          parent_edge[e.to] = e;
          pq.emplace(dist[e.to], e.to);
        }
      }
    }
  }

  /// 全辺が同じ非負重みの場合。最初の発見時に距離と親を確定する。
  void build_bfs(const std::vector<long long>& starts) {
    std::queue<long long> pq;

    for (long long s : starts) {
      if (dist[s] != INF) continue;
      dist[s] = ZERO;
      pq.emplace(s);
    }

    while (!pq.empty()) {
      auto v = pq.front();
      pq.pop();

      for (const auto& e : g[v]) {
        if (dist[e.to] == INF) {
          dist[e.to] = dist[v] + e.cost;
          parent[e.to] = v;
          parent_edge[e.to] = e;
          pq.emplace(e.to);
        }
      }
    }
  }

  /// 重みが 0 と一定の正値の場合。0 辺は先頭、正の辺は末尾に追加する。
  void build_01_bfs(const std::vector<long long>& starts) {
    using P = std::pair<T, long long>;  // {cost, v}
    std::deque<P> pq;

    for (long long s : starts) {
      if (dist[s] != INF) continue;
      dist[s] = ZERO;
      pq.emplace_back(ZERO, s);
    }

    while (!pq.empty()) {
      auto [d, v] = pq.front();
      pq.pop_front();

      if (d > dist[v]) continue;

      for (const auto& e : g[v]) {
        if (dist[e.to] > dist[v] + e.cost) {
          dist[e.to] = dist[v] + e.cost;
          parent[e.to] = v;
          parent_edge[e.to] = e;
          if (e.cost == ZERO) {
            pq.emplace_front(dist[e.to], e.to);
          } else {
            pq.emplace_back(dist[e.to], e.to);
          }
        }
      }
    }
  }
};