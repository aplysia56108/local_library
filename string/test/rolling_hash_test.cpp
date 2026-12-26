#include <bits/stdc++.h>

#define private public
#define protected public
#include <atcoder/all>
#undef private
#undef protected

using namespace atcoder;
#include "utility/io.hpp"

#ifdef LOCAL
#include <debug>
#else
#define debug(...) ((void)0)
#endif

using namespace std;
using namespace std::string_literals;

#include "utility/all"

#define int long long

// ==========================================
// Mod Select
// ==========================================
#define mod998244353
// #define mod1000000007
// #define mod_dynamic

#ifdef mod998244353
inline long long mod = 998244353;
using mint = modint998244353;
#endif

#ifdef mod1000000007
inline long long mod = 1000000007;
using mint = modint1000000007;
#endif

#ifdef mod_dynamic
using mint = modint;
#endif

using pm = std::pair<mint, mint>;
using vm = std::vector<mint>;
using vvm = std::vector<vector<mint>>;
using vvvm = std::vector<vector<vector<mint>>>;
inline Binomial<mint> C;
inline ModPowTable<mint> mtwo(2), mten(10);

inline void yes() {
  cout << "Yes" << endl;
  // cout << "Alice" << endl;
  // cout << "Takahashi" << endl;
}
inline void no() {
  cout << "No" << endl;
  // cout << "Bob" << endl;
  // cout << "Aoki" << endl;
}
inline void yesno(bool x) {
  if (x)
    yes();
  else
    no();
}
inline void err() {
  cout << -1 << endl;
}

inline const long long dx[] = {1, 0, -1, 0, 1, -1, 1, -1};
inline const long long dy[] = {0, 1, 0, -1, -1, 1, 1, -1};

// 8方向 時計回り (右 -> 右下 -> 下 -> 左下 -> 左 -> 左上 -> 上 -> 右上)
inline const long long dx8r[] = {1, 1, 0, -1, -1, -1, 0, 1};
inline const long long dy8r[] = {0, -1, -1, -1, 0, 1, 1, 1};

// 8方向 反時計回り (右 -> 右上 -> 上 -> 左上 -> 左 -> 左下 -> 下 -> 右下)
inline const long long dx8l[] = {1, 1, 0, -1, -1, -1, 0, 1};
inline const long long dy8l[] = {0, 1, 1, 1, 0, -1, -1, -1};

inline const long long dx4r[] = {1, 0, -1, 0};
inline const long long dy4r[] = {0, -1, 0, 1};

inline const long long dx4l[] = {1, 0, -1, 0};
inline const long long dy4l[] = {0, 1, 0, -1};

inline const long long inf = (1LL << 30) + (1LL << 60) - 2;
inline const double eps = 1e-9;
////////////////////////////////////////////////////////////////////////////////
#include "number-theory/prime.hpp"
Prime prime_manager;
// i番目参照可能なset
// #include "data-structure/btree/bplustree-set.hpp"
// 挿入、削除、区間反転可能なvector
// #include "data-structure/btree/bplustree-vector.hpp"
// 挿入、削除、区間反転可能なseg木
// #include "data-structure/btree/bplustree-segtree.hpp"
////////////////////////////////////////////////////////////////////////////////
void solve();

signed main() {
  int testcase = 1;
  // cin >> testcase;
  for (int i = 0; i < testcase; i++) {
    solve();
  }
}

#include "string/rollong-hash-segtree.hpp"

void solve() {
  RollingHashSegtree<long long> seg1(5);
  rep(i, 5) seg1(i) = make_rolling_hash_value<long long>(i + 10);
  RollingHashSegtree<char> seg2(5);
  rep(i, 5) seg2(i) = make_rolling_hash_value('a' + i);

  seg1(0) = 100;
  seg2(0) = 'z';

  assert(seg1(0).val().val() == 100);
  assert(seg2(0).val().val() == 'z');

  seg1(1) = make_rolling_hash_value<long long>(42);
  seg2(1) = make_rolling_hash_value<char>('q');
  assert(seg1(1).val().val() == 42);
  assert(seg2(1).val().val() == 'q');

  const vector<long long> expected1 = {100, 42, 12, 13, 14};
  rep(i, 5) assert(seg1(i).val().val() == expected1[i]);
  assert(seg2.val() == "zqcde");

  RollingHashSegtree<long long> seg3(all(seg2));
  RollingHashSegtree<char> seg4(all(seg3));

  rep(i, 5) assert(seg3(i).val().val() == "zqcde"[i]);
  assert(seg4.val() == "zqcde");

  RollingHashSegtree<long long> seg5({98, 99, 100});
  RollingHashSegtree seg6("abc");

  const vector<long long> expected5 = {98, 99, 100};
  rep(i, 3) assert(seg5(i).val().val() == expected5[i]);
  assert(seg6.val() == "abc");

  cerr << "rolling hash tests all passed!" << endl;
}
