// 発展課題：仮想関数とテンプレートのコスト比較（初期コード：仮想関数）
//
// 段階4では，警報や故障の状態を「前回の値」と比べる処理が出力先ごとに並んでいた。
// この処理を「状態が変わったときだけ出力先に伝える」部品（OnChange）にまとめ，
// 出力先（GPIO，見守りサーバ）は基底クラスOutputの仮想関数で切り替えている。
//
// 課題：出力先の種類はコンパイル時に決まっており，実行中に変わらない。
//       output.hppのOnChangeをクラステンプレートに書き直して仮想関数をなくし，
//       実行結果を変えずに，sizeof(PinOutput)とsizeof(OnChange)がどう変わるかを調べよ。
#include <cstdint>

#include "board.hpp"
#include "frame.hpp"
#include "hw.hpp"
#include "isr_queue.hpp"
#include "output.hpp"
#include "sample.hpp"
#include "temperature.hpp"

using board::Pin;
using board::Rate;
using board::Sensor;

constexpr std::int16_t kTempLimitX10 = 300;
constexpr std::uint32_t kNoMotionLimitMs = 5000;

static IsrQueue<Sample, 16> g_queue;
static std::int16_t g_temp_x10 = 0;
static std::uint32_t g_last_motion_ms = 0;
static bool g_sensor_fault = false;
static std::uint8_t g_seq = 0;

void send_frame(FrameType type) {
    Frame f{};
    f.type = static_cast<std::uint8_t>(type);
    f.node_id = 7;
    f.temp_x10 = g_temp_x10;
    f.motion = hw::now_ms() - g_last_motion_ms < kNoMotionLimitMs ? 1 : 0;
    f.seq = g_seq++;
    seal(f);
    hw::uart_send(reinterpret_cast<const std::uint8_t*>(&f), sizeof(f));
}

// 出力先の実体と，それを基底クラスへの参照で持つ部品
static PinOutput g_buzzer_out{Pin::Alarm};
static PinOutput g_fault_led_out{Pin::FaultLed};
static FrameOutput g_hot_out{FrameType::HighTemp};
static FrameOutput g_still_out{FrameType::NoMotion};
static FrameOutput g_fault_out{FrameType::SensorFault};

static OnChange g_buzzer{g_buzzer_out};
static OnChange g_fault_led{g_fault_led_out};
static OnChange g_notify_hot{g_hot_out};
static OnChange g_notify_still{g_still_out};
static OnChange g_notify_fault{g_fault_out};

static void sensor_isr(std::uint8_t id, std::int16_t value, bool error) {
    g_queue.push(Sample{static_cast<Sensor>(id), value, error, hw::now_ms()});
}

static void process(const Sample& s) {
    switch (s.sensor) {
        case Sensor::Temperature:
            if (auto t = temperature_x10(s)) {  // 値があるときだけ取り出せる
                g_temp_x10 = *t;
                g_sensor_fault = false;
            } else {
                g_sensor_fault = true;  // 故障に気づける
            }
            // temperature_x10(s);  // ← 戻り値を無視すると [[nodiscard]] の警告が出る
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

    // 状態が変わった出力先だけに伝える
    g_buzzer.update(too_hot || no_motion);
    g_fault_led.update(g_sensor_fault);
    g_notify_hot.update(too_hot);
    g_notify_still.update(no_motion);
    g_notify_fault.update(g_sensor_fault);

    // 2秒ごとの定期報告
    if (hw::now_ms() > 0 && hw::now_ms() % 2000 == 0) send_frame(FrameType::Periodic);
}

int main() {
    hw::attach_sensor_isr(sensor_isr);
    board::configure(Sensor::Temperature, Rate::Every100ms);
    board::configure(Sensor::Motion, Rate::Every1s);
    hw::run(10000, main_loop);
    return 0;
}
