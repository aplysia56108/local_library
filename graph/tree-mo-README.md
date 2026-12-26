# 木上 Mo

```cpp
TreeMo mo(g);          // MoOrder::Auto
mo.add_query(u,v);    // 頂点パス
mo.add_query(u,v,true); // 辺パス
mo.run(add,erase,answer);
```

無向木・森に対してHLDと長さ2NのEuler Tourを構築し、既存Moに接続する。
別成分のクエリは -1 を返して登録しない。

- add / erase には元の頂点番号、answer には登録番号が渡る。
- 辺クエリは根から遠い端点で辺を表す。途中では根も反転され得るため、根の値はダミーにする。
- Moの順序は Auto / Snake / Hilbert が使える。Autoが既定。
- 開始時は空の状態。回答時のみLCAを必要に応じて反転し、回答直後に戻す。
- 実行後は最後のEuler区間の状態が残る。左右区別が必要な集約・更新クエリは非対応。

構築 O(N)、登録 O(log N)、実行時の端点移動回数・ソートは既存Mo（列長2N）と同じ。
検証例は SPOJ COT2。
