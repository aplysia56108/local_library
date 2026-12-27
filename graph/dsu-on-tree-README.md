# DSU on Tree

```cpp
dsu_on_tree(g, add, erase, answer);
dsu_on_tree(g, hld, add, erase, answer); // HLD 構築済み
```

- `add(v)`・`erase(v)` は集約状態への頂点の追加・削除。
- `answer(v)` のとき状態には頂点 v の部分木だけが存在する。
- 軽い子の状態を破棄、重い子の状態を保持し、軽い部分木の頂点を再度追加する。
- HLDの部分木区間を使用し、再帰は使わない。森にも対応。
- 開始前は空の状態を用意する。終了後も空となる。

O(N log(N+2)) 回の追加・削除、O(N) 回の回答、O(N) 空間。
検証例は Codeforces 600E。
