// 温度センサの値の取り出し（段階3で作成）
#pragma once
#include <cstdint>
#include <optional>

#include "sample.hpp"

// 温度を0.1℃単位で返す。読み取りに失敗したときは値を持たない（std::nullopt）。
// [[nodiscard]] により，呼び出し側が戻り値を無視するとコンパイラが警告する。
// 注意：*t で取り出す前に必ず値の有無を確認する（確認せずに取り出すと未定義動作）。
//       t.value() は値がないと例外を投げるので，例外を無効にした環境では使わない。
[[nodiscard]] inline std::optional<std::int16_t> temperature_x10(const Sample& s) {
    if (s.error) return std::nullopt;
    return s.value;
}
