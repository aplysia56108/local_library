# GF(2) 掃き出し

```cpp
GF2Matrix a(2,3);
a.set(0,0);
a.set(0,1);
a.set(1,1);
a.set(1,2);
auto rank=a.rank();
auto sol=a.solve({true,false});
```

- 64bitワードで行を圧縮。set/get は O(1)。
- rref() は被約行階段形に置換しピボット列を返す。
- rank() は元の行列を変更しない。
- solve(rhs) は特解、同次解空間の基底、階数を返す。解なしは nullopt。
- 0行・0列、長方形、多数の自由変数に対応。

R行C列、W=ceil(C/64) に対して掃き出し O(RC+min(R,C)*R*W)。
solve の基底構築にはさらに O(C²) 時間・ビット領域が必要。
検証例：LC Rank of Matrix (Mod 2)。
