// 段階2：割込みとメインループの間のバッファ（初期コード）
//
// 割込みハンドラは短く保ちたいので，センサの値をリングバッファに積むだけにし，
// 判定はメインループで行うように変更した。
//
// 課題：実行すると「割込み禁止のまま1秒以上経過」と警告され，センサの値が届かなくなる。
//       原因を見つけ，どの経路で関数を抜けても必ず割込みが許可されるようにせよ。
//       余力があれば，バッファを要素数を型に持つ固定長配列で書き直せ。
#include <cstdint>

#include "board.hpp"
#include "hw.hpp"

using board::Pin;
using board::Rate;
using board::Sensor;

constexpr std::int16_t kTempLimitX10 = 300;
constexpr std::uint32_t kNoMotionLimitMs = 5000;

struct Sample {
    Sensor sensor;
    std::int16_t value;
    bool error;
    std::uint32_t time_ms;
};

// ---- 割込みと共有するリングバッファ（C言語風） ----
#define BUF_SIZE 16
static Sample g_buf[BUF_SIZE];
static unsigned g_head = 0;
static unsigned g_tail = 0;
static unsigned g_count = 0;

// 割込みハンドラから呼ぶ
static bool buf_push(const Sample* s) {
    if (g_count == BUF_SIZE) return false;
    g_buf[g_head] = *s;
    g_head = (g_head + 1) % BUF_SIZE;
    g_count++;
    return true;
}

// メインループから呼ぶ。割込みハンドラと同時に触らないよう，割込みを禁止して取り出す
static bool buf_pop(Sample* out) {
    hw::irq_disable();
    if (g_count == 0) {
        return false;
    }
    *out = g_buf[g_tail];
    g_tail = (g_tail + 1) % BUF_SIZE;
    g_count--;
    hw::irq_enable();
    return true;
}
// ------------------------------------------------

static std::int16_t g_temp_x10 = 0;
static std::uint32_t g_last_motion_ms = 0;

static void sensor_isr(std::uint8_t id, std::int16_t value, bool error) {
    Sample s{static_cast<Sensor>(id), value, error, hw::now_ms()};
    buf_push(&s);
}

static void process(const Sample& s) {
    switch (s.sensor) {
        case Sensor::Temperature:
            g_temp_x10 = s.value;
            break;
        case Sensor::Motion:
            if (s.value != 0) g_last_motion_ms = s.time_ms;
            break;
    }
}

static void main_loop() {
    Sample s;
    while (buf_pop(&s)) process(s);

    bool too_hot = g_temp_x10 >= kTempLimitX10;
    bool no_motion = hw::now_ms() - g_last_motion_ms >= kNoMotionLimitMs;
    board::write(Pin::Alarm, too_hot || no_motion);
}

int main() {
    hw::attach_sensor_isr(sensor_isr);
    board::configure(Sensor::Temperature, Rate::Every100ms);
    board::configure(Sensor::Motion, Rate::Every1s);
    hw::run(10000, main_loop);
    return 0;
}
