#pragma once

#include <cassert>

#include "common/action.hpp"
#include "common/monoid.hpp"
#include "data-structure/persistent/components/segment-tree.hpp"

/** @brief 区間作用・区間積・点更新・境界探索に対応した完全永続遅延セグメント木。 */
template <class Monoid, class Action>
using PersistentLazySegtree = persistent_detail::SegmentTree<Monoid, Action>;

template <class T, class F, auto Op, auto E, auto Mapping, auto Composition>
using PersistentLazySegtreeWithOp =
    PersistentLazySegtree<Monoid<T, Op, E>, Action<T, F, Mapping, Composition>>;
