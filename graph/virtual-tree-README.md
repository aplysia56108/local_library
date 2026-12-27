# 補助木（Virtual Tree）

```cpp
HLD hld(g);
VirtualTree t(hld, {3,5,8});
for (long long i=t.size(); i-- > 0;) {
  // 子から親へのDP。t.parent[i] == -1 は根。
}
```

- `vertices[i]` は元の頂点、`index(v)` は逆引き（含まれなければ -1）。
- `parent[i]` は補助頂点の親ID、`distance[i]` は親との元の木上の辺数。
- `selected[i]` は入力集合に含まれた頂点か、`roots` は補助森の根ID。
- 頂点IDは HLD index 順。逆順で葉側からDPできる。
- 重複・空集合・複数成分に対応。辺重みは必要なら元の木の根距離差などで計算する。

入力 K 頂点、元の森 V 頂点に対し O(K log(K+2)+K log(V+2)) 時間・O(K) 空間。
HLD 構築済みなら元の木全体の走査・配列初期化は不要。
検証例は ABC359 G。
