#pragma once

/**
 * @file
 * @par ユースケース
 * 最短路の未到達値や min/max モノイドの単位元として library_inf を共有したいときに使う。
 * 数学的な無限大ではないため、実際の値・演算途中の値は使用するアルゴリズムの範囲に収める。
 */

inline const long long library_inf = (1LL << 30) + (1LL << 60) - 2;
