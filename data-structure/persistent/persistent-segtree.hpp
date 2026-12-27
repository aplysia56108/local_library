#pragma once

#include <cassert>

#include "common/monoid.hpp"
#include "data-structure/persistent/components/segment-tree.hpp"

/**
 * @brief 点更新・区間積・境界探索に対応した完全永続セグメント木。
 *
 * @par ユースケース
 * 点更新をしながら過去の任意のバージョンの区間和・最小値・境界探索を行う問題に使う。
 * set の戻り値が新バージョンであり、元の版は残る。区間一括作用まで必要なら PersistentLazySegtree。
 */
template <class Monoid>
using PersistentSegtree = persistent_detail::SegmentTree<Monoid>;

template <class T, auto Op, auto E>
using PersistentSegtreeWithOp = PersistentSegtree<Monoid<T, Op, E>>;

using PersistentSumSegtree = PersistentSegtree<SumMonoid>;
using PersistentMinSegtree = PersistentSegtree<MinMonoid>;
using PersistentMaxSegtree = PersistentSegtree<MaxMonoid>;
using PersistentGcdSegtree = PersistentSegtree<GcdMonoid>;
