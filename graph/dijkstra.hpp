#include <queue>
#include <vector>
#include <algorithm>

#include "graph/graph.hpp"
#include "common/common.hpp"

/**
 * @brief ダイクストラ法（単一始点 / 多始点 最短経路アルゴリズム）
 * @tparam T 辺の重み（コスト）の型 (デフォルト: long long)
 */
template <typename T = long long, T Inf = T{library_inf}, T Zero = T{}>
struct Dijkstra {
  /// 未到達判定用の無限大（int へキャストされてもオーバーフローしない定数）
  static constexpr T INF = Inf;
  static constexpr T ZERO = Zero;

  const Graph<T>& g;              ///< 対象グラフの参照
  std::vector<T> dist;            ///< 各頂点への最短距離
  std::vector<long long> parent;  // 経路復元用 (直前の頂点、存在しない場合は-1)
  std::vector<edge<T>> parent_edge;  // 経路復元用 (直前に通ったedge)

  /**
   * @brief 1始点ダイクストラの構築
   * @param g 対象のグラフ
   * @param start 始点の頂点番号 (0-indexed)
   */
  Dijkstra(const Graph<T>& g, long long start)
      : g(g), dist(g.size(), INF), parent(g.size(), -1), parent_edge(g.size()) {
    build(std::vector<long long>{start});
  }

  /**
   * @brief 多始点ダイクストラの構築
   * @param g 対象のグラフ
   * @param starts 始点となる頂点番号のリスト
   */
  Dijkstra(const Graph<T>& g, const std::vector<long long>& starts)
      : g(g), dist(g.size(), INF), parent(g.size(), -1), parent_edge(g.size()) {
    build(starts);
  }

  /**
   * @brief 指定頂点までの最短コストを取得する
   * @param to 目的地の頂点番号
   * @return T 最短コスト（到達不能な場合は INF）
   */
  T get_cost(long long to) const {
    return dist[to];
  }
  /**
   * @brief 指定頂点までの最短コストを取得する
   * @param to 目的地の頂点番号
   * @return T 最短コスト（到達不能な場合は INF）
   */
  T operator[](long long to) const {
    return dist[to];
  }

  /**
   * @brief 指定頂点へ到達可能かどうかを判定する
   * @param to 目的地の頂点番号
   * @return true 到達可能 / false 到達不能
   */
  bool is_reachable(long long to) const {
    return dist[to] != INF;
  }

  /**
   * @brief 始点から指定頂点までの最短経路（頂点列）を復元する
   * @param to 目的地の頂点番号
   * @return std::vector<long long> 頂点番号のリスト (到達不能な場合は空配列)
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
   * @return std::vector<edge<T>> 通過した辺のリスト (到達不能な場合は空配列)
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