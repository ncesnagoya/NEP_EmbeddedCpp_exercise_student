// 段階3：センサ値の取得と異常判定（初期コード）
//
// 温度センサは読み取りに失敗することがある（errorがtrueになる）。
// 失敗したときの扱いを決めるため，温度への変換関数を用意した。
//
// 課題：シナリオでは7秒以降に温度センサが故障するが，この初期コードは故障に気づかず，
//       警報まで止めてしまう。失敗を「特別な値」で表すのをやめ，
//       値があるかないかを戻り値の型で表して，呼び出し側が確認を忘れたら
//       コンパイラが警告するようにせよ。故障に気づいたら故障表示LEDを点灯させること。
#include <cstdint>

#include "board.hpp"
#include "hw.hpp"
#include "isr_queue.hpp"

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

static IsrQueue<Sample, 16> g_queue;
static std::int16_t g_temp_x10 = 0;
static std::uint32_t g_last_motion_ms = 0;

static void sensor_isr(std::uint8_t id, std::int16_t value, bool error) {
    g_queue.push(Sample{static_cast<Sensor>(id), value, error, hw::now_ms()});
}

// 温度センサの値を0.1℃単位で返す。読み取りに失敗したときは -1 を返す
static std::int16_t temperature_x10(const Sample& s) {
    if (s.error) return -1;
    return s.value;
}

static void process(const Sample& s) {
    switch (s.sensor) {
        case Sensor::Temperature:
            g_temp_x10 = temperature_x10(s);
            break;
        case Sensor::Motion:
            if (s.value != 0) g_last_motion_ms = s.time_ms;
            break;
    }
}

static void main_loop() {
    Sample s;
    while (g_queue.pop(s)) process(s);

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
