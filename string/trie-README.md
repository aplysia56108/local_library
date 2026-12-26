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
