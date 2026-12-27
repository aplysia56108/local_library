# Suffix Automaton

```cpp
SuffixAutomaton<> s("ababa");
s.contains("aba"); // true
s.count("aba");    // 2 (重複する出現も含む)
s.distinct_substrings(); // 9
s.longest_common_substring_length("baba"); // 4
s.extend('c');
```

- 固定アルファベット（既定 a-z、Trieと同じ Sigma/Base 指定）。
- find_state(s) は到達状態（なければ -1）。状態への参照には operator[]、末尾追加は extend(c)。
- count(s) は出現回数。空文字列は N+1。初回のみ O(N) の終端寄与集計、以後 O(|s|)。追加後は再集計。
- distinct_substrings は空文字列以外の異なる部分文字列数。
- longest_common_substring_length(t) は最長共通部分文字列長。
- 長さ N、固定アルファベットサイズ Sigma に対し構築 O(N Sigma) 時間・空間。
  文字列検索は O(|s|)、最長共通部分文字列は O(|t|)。

検証例：LC Number of Substrings。
