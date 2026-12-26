#pragma once

#include <cstddef>

/**
 * @brief モノイドの値 T へ作用 F を適用するための関数オブジェクト束。
 * @tparam Mapping mapping(f,x,size) を実装する callable。
 * @tparam Composition composition(f,g) を実装する callable。
 * @details Composition(f,g) は g の後に f を実行する。
 * Mapping は長さ size の区間積を正しく写像する必要がある。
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
