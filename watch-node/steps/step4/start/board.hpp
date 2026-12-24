// ボードの周辺装置を型で区別するラッパ（段階1で作成）
// C言語風のHAL（hw.hpp）を呼び出す関数を用意し，取り違えをコンパイル時に検出する。
#pragma once
#include <cstdint>

#include "hw.hpp"

namespace board {

// 基底型を指定しておくと，レジスタに書く値の大きさが明確になる
enum class Sensor : std::uint8_t { Temperature = 0, Motion = 1 };
enum class Pin : std::uint8_t { FaultLed = 2, Alarm = 3 };
enum class Rate : std::uint8_t { Every100ms = 1, Every1s = 2 };

inline void configure(Sensor sensor, Rate rate) {
    hw::sensor_set_rate(static_cast<std::uint8_t>(sensor), static_cast<std::uint8_t>(rate));
}

inline void write(Pin pin, bool level) { hw::gpio_write(static_cast<std::uint8_t>(pin), level); }

}  // namespace board
