// 段階4：見守りサーバへの通知フレーム（初期コード）
//
// 警報や故障を見守りサーバへ通知するため，CRC-8付きの8バイトのフレームを送る。
// 受信側の仕様：[0]種別 [1]ノード番号 [2-3]温度(0.1℃，リトルエンディアン)
//               [4]動き [5]通番 [6]予約 [7]CRC-8（多項式0x07，[0]〜[6]が対象）
//
// 課題：・機能追加で時刻のフィールドを足したら，受信側がフレームをすべて破棄するようになった。
//         フレームの大きさが仕様と合わなくなったらコンパイルエラーになるようにし，フレームを直せ。
//       ・CRCテーブルを起動時にRAMへ計算している。コンパイル時に計算してROMに置け。
#include <cstdint>

#include "board.hpp"
#include "hw.hpp"
#include "isr_queue.hpp"
#include "sample.hpp"
#include "temperature.hpp"

#include <cstddef>

using board::Pin;
using board::Rate;
using board::Sensor;

constexpr std::int16_t kTempLimitX10 = 300;
constexpr std::uint32_t kNoMotionLimitMs = 5000;

static IsrQueue<Sample, 16> g_queue;
static std::int16_t g_temp_x10 = 0;
static std::uint32_t g_last_motion_ms = 0;
static bool g_sensor_fault = false;

// ---- 通知フレーム（C言語風） ----
static std::uint8_t g_crc_table[256];

static void crc_init() {
    for (int i = 0; i < 256; i++) {
        std::uint8_t c = static_cast<std::uint8_t>(i);
        for (int b = 0; b < 8; b++) c = (c & 0x80) ? static_cast<std::uint8_t>((c << 1) ^ 0x07) : static_cast<std::uint8_t>(c << 1);
        g_crc_table[i] = c;
    }
}

static std::uint8_t crc8(const std::uint8_t* data, std::size_t len) {
    std::uint8_t c = 0;
    for (std::size_t i = 0; i < len; i++) c = g_crc_table[c ^ data[i]];
    return c;
}

#define FRAME_PERIODIC    1
#define FRAME_HIGH_TEMP    2
#define FRAME_NO_MOTION    3
#define FRAME_SENSOR_FAULT 4

struct Frame {
    std::uint8_t type;
    std::uint8_t node_id;
    std::int16_t temp_x10;
    std::uint8_t motion;
    std::uint8_t seq;
    std::uint32_t timestamp_ms;  // 機能追加で足したフィールド
    std::uint8_t reserved;
    std::uint8_t crc;
};

static std::uint8_t g_seq = 0;

static void send_frame(std::uint8_t type) {
    Frame f{};
    f.type = type;
    f.node_id = 7;
    f.temp_x10 = g_temp_x10;
    f.motion = hw::now_ms() - g_last_motion_ms < kNoMotionLimitMs ? 1 : 0;
    f.seq = g_seq++;
    f.timestamp_ms = hw::now_ms();
    f.crc = crc8(reinterpret_cast<const std::uint8_t*>(&f), sizeof(f) - 1);
    hw::uart_send(reinterpret_cast<const std::uint8_t*>(&f), sizeof(f));
}
// --------------------------------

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
    board::write(Pin::Alarm, too_hot || no_motion);
    board::write(Pin::FaultLed, g_sensor_fault);

    // 見守りサーバへの通知：状態が変わったときと，2秒ごとの定期報告
    static bool prev_hot = false, prev_still = false, prev_fault = false;
    if (too_hot && !prev_hot) send_frame(FRAME_HIGH_TEMP);
    if (no_motion && !prev_still) send_frame(FRAME_NO_MOTION);
    if (g_sensor_fault && !prev_fault) send_frame(FRAME_SENSOR_FAULT);
    prev_hot = too_hot;
    prev_still = no_motion;
    prev_fault = g_sensor_fault;
    if (hw::now_ms() > 0 && hw::now_ms() % 2000 == 0) send_frame(FRAME_PERIODIC);
}

int main() {
    crc_init();
    hw::attach_sensor_isr(sensor_isr);
    board::configure(Sensor::Temperature, Rate::Every100ms);
    board::configure(Sensor::Motion, Rate::Every1s);
    hw::run(10000, main_loop);
    return 0;
}
