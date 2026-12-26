# Manacher / KMP

```cpp
Manacher m(std::string("abacaba"));
m.is_palindrome(0,7); // true
auto len=m.lengths(); // 各文字・文字間中心の最大回文長

auto pi=prefix_function(std::string("ababa"));
auto pos=kmp_search(std::string("ababa"),std::string("aba")); // {0,2}
```

- Manacher は奇数・偶数半径を O(N) で構築。odd[i] の回文長は2*odd[i]-1、
  even[i] は i の直前を中心とする半径。is_palindrome(l,r) は O(1)。
- prefix_function は接頭辞関数を O(N) で求める。
- kmp_search はテキスト中の全出現開始位置を O(N+M) で求める。重複出現・空パターン対応。
- 文字列に限らず、size() と添字参照で比較可能な列を使用できる。

検証例：LC Enumerate Palindromes（既存Rolling Hash版とは別ファイル）・AOJ ALDS1_14_B。
