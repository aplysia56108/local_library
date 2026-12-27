#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

/** @brief GF(2) 線形方程式の解空間。 */
struct GF2Solution {
  std::vector<bool> particular;
  std::vector<std::vector<bool>> basis; ///< 同次方程式の基底
  long long rank = 0;
};

/**
 * @brief GF(2) 上の行列。64bit ワードに行を詰めて掃き出しを行う。
 *
 * R行C列、W=ceil(C/64) とする。
 * 行列保持領域 O(RW)。set/get は O(1)。
 *
 * @par ユースケース
 * スイッチのオンオフ・XOR 制約など、係数が 0/1 で加算が XOR の連立方程式を解く。
 * rank で独立本数を、solve で解の有無・特解・零空間の基底を求める。通常の実数行列ではなく GF(2) 専用。
 *
 * 実装例（Verify）: `linear-algebra/verify/lc-rank-of-matrix-mod-2.cpp`。
 */
class GF2Matrix {
  using U = std::uint64_t;
  long long r_, c_, words_;
  std::vector<std::vector<U>> rows;

  std::vector<long long> eliminate(std::vector<bool>* rhs) {
    std::vector<long long> pivots;
    long long rank=0;
    for(long long col=0;col<c_ && rank<r_;++col) {
      long long p=rank;
      while(p<r_ && !get(p,col))++p;
      if(p==r_)continue;
      std::swap(rows[rank],rows[p]);
      if(rhs) {
        const bool b=(*rhs)[rank];
        (*rhs)[rank]=(*rhs)[p];
        (*rhs)[p]=b;
      }
      for(long long i=0;i<r_;++i) {
        if(i==rank || !get(i,col))continue;
        for(long long j=col/64;j<words_;++j)rows[i][j]^=rows[rank][j];
        if(rhs)(*rhs)[i]=(*rhs)[i]!=(*rhs)[rank];
      }
      pivots.push_back(col);
      ++rank;
    }
    return pivots;
  }

 public:
  GF2Matrix(long long r,long long c)
      : r_(r),c_(c),words_(c/64+(c%64!=0)),
        rows(r,std::vector<U>(words_)) {
    assert(r>=0 && c>=0);
  }

  long long row_count()const{return r_;}
  long long col_count()const{return c_;}

  bool get(long long i,long long j)const {
    assert(0<=i && i<r_ && 0<=j && j<c_);
    return ((rows[i][j/64]>>(j%64))&U{1})!=0;
  }

  void set(long long i,long long j,bool x=true) {
    assert(0<=i && i<r_ && 0<=j && j<c_);
    const U bit=U{1}<<(j%64);
    if(x)rows[i][j/64]|=bit;
    else rows[i][j/64]&=~bit;
  }

  /**
   * @brief 被約行階段形に変換しピボット列番号を昇順に返す。
   * ### 計算量
   * O(R C + min(R,C) R W) 時間、O(min(R,C)) 追加空間
   */
  std::vector<long long> rref() {return eliminate(nullptr);}

  /** @brief 行列の階数。元の行列は変更しない。 */
  long long rank()const {
    auto a=*this;
    return a.rref().size();
  }

  /**
   * @brief A x = rhs を解く。解なしなら nullopt。
   * 特解は自由変数を0とし、同次方程式の基底を返す。
   * ### 計算量
   * O(R C + min(R,C) R W + C^2) 時間。
   * O(RW + C^2) 一時・出力領域（基底は vector<bool>）。
   */
  std::optional<GF2Solution> solve(std::vector<bool> rhs)const {
    assert(static_cast<long long>(rhs.size())==r_);
    auto a=*this;
    const auto pivots=a.eliminate(&rhs);
    const long long rank=pivots.size();
    for(long long i=rank;i<r_;++i)if(rhs[i])return std::nullopt;
    GF2Solution ans;
    ans.rank=rank;
    ans.particular.resize(c_);
    std::vector<bool> pivot(c_);
    for(long long i=0;i<rank;++i) {
      pivot[pivots[i]]=true;
      ans.particular[pivots[i]]=rhs[i];
    }
    for(long long j=0;j<c_;++j) {
      if(pivot[j])continue;
      auto& x=ans.basis.emplace_back(c_);
      x[j]=true;
      for(long long i=0;i<rank;++i)x[pivots[i]]=a.get(i,j);
    }
    return ans;
  }
};
