# Trie / Aho-Corasick

```cpp
Trie<> t;
t.insert("aba");
t.insert("ba");
t.insert("aba");
t.prefix_count("ab"); // 2
t.count("aba");       // 2

AhoCorasick ac(t);
long long v = 0;
for (char c : std::string_view("aba")) v = ac.step(v, c);
ac.match_count(v); // 3 ("aba" 2件 + "ba" 1件)
```

- `Trie<Sigma=26, Base='a'>`: 連続した文字コードの固定アルファベット。
- `insert(s)` / `find(s)`: 終端ノード ID（find はなければ -1）。
- `prefix_count(s)`, `count(s)`: 接頭辞・完全一致の登録数。重複は別々に数える。
- `t[v].pass`, `t[v].terminal`, `t[v].next`: ノード情報。root は 0。
- `AhoCorasick(t)`: 失敗リンクと全遷移・一致数を構築。元の Trie を後から変更しても影響しない。
- `step(v,c)`、`failure(v)`、`match_count(v)`、`is_terminal(v)` は O(1)。禁止語判定には is_terminal を利用する。
- 空パターンは root を含む各境界で一致する（文字を読む前も判定する）。

Trie の挿入・検索は文字列長に比例（Sigma 固定）。AC 構築はノード数 M について O(M Sigma) 時間・空間。

検証例: [ABC353 E](verify/abc353-e.cpp)。


## テキスト全体のマッチ回数を得る

```cpp
Trie<> t;
auto a = t.insert("aba");
auto b = t.insert("ba");
auto a2 = t.insert("aba"); // a と同じノード ID
AhoCorasick ac(t);

auto [cnt, state] = ac.match("ababa");
cnt[a];  // 2
cnt[b];  // 2
cnt[a2]; // 2
// パターンの挿入順に欲しい場合
auto [counts, end] = ac.match("ababa", std::vector<long long>{a,b,a2});
// counts = {2,2,2}

// 文字列を分割して処理しても終了状態を渡せば境界をまたぐ一致を数える。
auto [cnt2, next_state] = ac.match("ba", state);
// cnt2[a] == 1, cnt2[b] == 1

// 登録された全パターンの一致総数だけ必要な場合。
auto [sum, v] = ac.move("ababa"); // sum == 6 (重複登録を含む)
```

`match(s, v=0, include_initial=false)` は全 Trie ノード ID を添字とする
出現回数列と終了状態を返す。登録したパターンの終端以外の接頭辞も数えられる。
重複登録は同一ノード ID を共有するので、各文字列の出現回数は重複倍されない。
`match(s, ids, v=0, include_initial=false)` は指定 ID の順で返す。
失敗リンクの逆順集計を用いるので、ノード数 M、テキスト長 L に対し
O(M+L) 時間・O(M) 追加空間（ID 指定時はさらに O(ids.size())）。
実際の一致総数には依存しない。

`move(c, v=0)` / `move(s, v=0, include_initial=false)` は重複登録を含めた
一致総数と終了状態を返す。1文字なら O(1)、文字列なら O(L+1) 時間、O(1) 追加空間。

既定では新たに読み込んだ文字の位置で終わる一致だけを数える。
空文字列の全 L+1 境界や開始状態での一致を含めるときは
`include_initial=true` を指定する。分割処理では最初のチャンクだけ true にする。

検証例: [ABC362 G - Count Substring Query](verify/abc362-g.cpp)（[問題](https://atcoder.jp/contests/abc362/tasks/abc362_g)）。
