# Warshall-Floyd

```cpp
WarshallFloyd<> f(3);
f.add_edge(0, 1, 2);
f.add_edge(1, 2, 3);
f.run();
auto d = f[0][2];       // 5
f.add_edge(0, 2, 1, true); // 無向辺を追加して最短距離を更新
auto d2 = f[0][2];      // 1
```

- `WarshallFloyd<T, Inf>(n)` または `WarshallFloyd<T, Inf>(g)` で初期化する。
- `add_edge(u,v,w,is_bidirected=false)` は run 前なら辺を登録する（多重辺は最小値）。
- `run()` は一度だけ呼ぶ。途中の行列が必要なら `run([&](long long k, const auto& dist){ ... })` とし、頂点0..kを中継点として許可した直後に観測する。
- run 後の `add_edge` は追加前の行・列を退避し、有向・無向辺の追加を O(N²) で反映する。
- 非負の辺に限定。削除や値上げは非対応。有限距離は INF 未満で表せるものとし、それ以上の候補は INF に丸める。
- `dist` は参照専用として使用する。

初期化 O(N²+E)（頂点数指定なら O(N²)）、run O(N³)、オンライン辺追加 O(N²)（追加空間 O(N)）。
検証例: [ABC208 D](verify/abc208-d.cpp)。
