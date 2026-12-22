// 段階2の実演：割込みが処理の途中に入ると何が起きるか
//
// 段階2では「割込みハンドラと同時に触らないよう，割込みを禁止して取り出す」としている。
// この実演では，割込みを禁止しなかった場合に何が起きるかを確かめる。
//
//   step2_race_unguarded : 割込みを禁止せずに取り出す
//   step2_race_guarded   : IrqGuardで割込みを禁止して取り出す（違いは1行だけ）
//
// g_count-- は1命令ではなく，「読む，1を引く，書き戻す」の3つの処理に分かれる。
// 途中で割込みハンドラがg_countを増やすと，その増加分は書き戻しで消える。
// hw::preempt_point() は「ここで割込みが入った」ことを再現するための印である。
#include <cstdint>
#include <cstdio>

#include "board.hpp"
#include "hw.hpp"
#if RACE_GUARDED
#include "irq_guard.hpp"
#endif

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

// メインループから呼ぶ
static bool buf_pop(Sample* out) {
#if RACE_GUARDED
    IrqGuard guard;
#endif
    if (g_count == 0) return false;
    *out = g_buf[g_tail];
    g_tail = (g_tail + 1) % BUF_SIZE;

    // g_count--; を，CPUが実行する単位に分けて書いたもの
    unsigned tmp = g_count;  // 読む
    hw::preempt_point();     // ここで割込みが入ると，ハンドラがg_countを増やす
    tmp = tmp - 1;           // 1を引く
    g_count = tmp;           // 書き戻す（ハンドラが増やした分は消える）
    return true;
}
// ------------------------------------------------

static std::int16_t g_temp_x10 = 0;
static std::uint32_t g_last_motion_ms = 0;

static unsigned g_pushed = 0;
static unsigned g_popped = 0;

static void sensor_isr(std::uint8_t id, std::int16_t value, bool error) {
    Sample s{static_cast<Sensor>(id), value, error, hw::now_ms()};
    if (buf_push(&s)) ++g_pushed;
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
    while (buf_pop(&s)) {
        ++g_popped;
        process(s);
    }

    bool too_hot = g_temp_x10 >= kTempLimitX10;
    bool no_motion = hw::now_ms() - g_last_motion_ms >= kNoMotionLimitMs;
    board::write(Pin::Alarm, too_hot || no_motion);
}

int main() {
    hw::set_preemption(true);
    hw::attach_sensor_isr(sensor_isr);
    board::configure(Sensor::Temperature, Rate::Every100ms);
    board::configure(Sensor::Motion, Rate::Every1s);
    hw::run(10000, main_loop);
    std::printf("バッファに積んだ値   : %u 件\n", g_pushed);
    std::printf("取り出した値         : %u 件（取り残し %u 件）\n", g_popped, g_pushed - g_popped);
    return 0;
}
