// センサの1回分の値（段階3でmain.cppから切り出した）
#pragma once
#include <cstdint>

#include "board.hpp"

struct Sample {
    board::Sensor sensor;
    std::int16_t value;
    bool error;
    std::uint32_t time_ms;
};
