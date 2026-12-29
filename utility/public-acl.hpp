#pragma once

/**
 * @file
 * @par ユースケース
 * ACL の内部メンバをデバッグ表示などに使う既存テンプレート向けのヘッダ。
 * private/protected を一時的に置換して ACL を読み込むため、通常の解答では公式の ACL ヘッダを優先し、使用する場合は include 順序に注意する。
 */

#define private public
#define protected public
#include <atcoder/all>
#undef private
#undef protected