#pragma once

#include <utility>
#include <vector>

#include "data-structure/btree/bplustree-segtree.hpp"

namespace bit_vector_bench {

// 既存の1要素1Leaf B+tree を rank / update の比較対象にする。
// SumMonoid と Cap8 の公開 API のみ利用。select は1の位置を比較する。
class BtreeBits {
  Bplustree_Segtree<SumMonoid, 8> tree;

 public:
  void assign(const std::vector<long long>& a) { tree.assign(a.begin(),a.end()); }
  long long size() const { return static_cast<long long>(tree.size()); }
  bool operator[](long long p) const { return tree[p]; }
  long long rank1(long long p) const { return tree.prod(0,p); }
  std::pair<long long,long long> rank1_pair(long long l, long long r) const {
    return {rank1(l),rank1(r)};
  }
  std::pair<bool,long long> access_rank(long long p) const {
    return {tree[p] != 0,rank1(p)};
  }
  long long select1(long long k) const {
    return tree.max_right(0,[k](long long sum){ return sum <= k; });
  }
  long long insert_rank(long long p,bool value) {
    const auto rank = rank1(p);
    tree.insert(p,value);
    return rank;
  }
  std::pair<bool,long long> erase_rank(long long p) {
    const auto result = access_rank(p);
    tree.erase(p);
    return result;
  }
  std::pair<bool,long long> set_rank(long long p,bool value) {
    const auto result = access_rank(p);
    tree.set(p,value);
    return result;
  }
};

}  // namespace bit_vector_bench
