#pragma once

#include <cstddef>

/**
 * @brief モノイドの値 T へ作用 F を適用するための関数オブジェクト束。
 * @tparam Mapping mapping(f,x,size) を実装する callable。
 * @tparam Composition composition(f,g) を実装する callable。
 * @details Composition(f,g) は g の後に f を実行する。
 * Mapping は長さ size の区間積を正しく写像する必要がある。
 *
 * @par ユースケース
 * 遅延セグメント木で、区間加算・区間代入・アフィン変換などを自作するときの共通インターフェース。
 * 区間和への加算なら mapping(f,x,size)=x+f*size。composition(f,g) は g の後に f を適用するので非可換な作用では順序に注意する。
 */
template <class T, class F, auto Mapping, auto Composition>
struct Action {
  using action_type = F;

  static T mapping(const F& f, const T& x, std::size_t size) {
    return Mapping(f, x, size);
  }

  static F composition(const F& f, const F& g) {
    return Composition(f, g);
  }
};
