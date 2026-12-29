#pragma once

#include <cassert>

#include "common/action.hpp"
#include "common/monoid.hpp"
#include "data-structure/persistent/components/segment-tree.hpp"

/**
 * @brief 区間作用・区間積・点更新・境界探索に対応した完全永続遅延セグメント木。
 *
 * @par ユースケース
 * 過去の配列への区間加算・代入などから新しい版を作り、任意の版の区間集約を求める。
 * apply の戻り値を新バージョンとして保持する。区間作用が不要なら PersistentSegtree、列長も変えたいなら PersistentSequence を検討する。
 */
template <class Monoid, class Action>
using PersistentLazySegtree = persistent_detail::SegmentTree<Monoid, Action>;

template <class T, class F, auto Op, auto E, auto Mapping, auto Composition>
using PersistentLazySegtreeWithOp =
    PersistentLazySegtree<Monoid<T, Op, E>, Action<T, F, Mapping, Composition>>;
