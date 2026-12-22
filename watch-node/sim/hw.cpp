// 仮想ハードウェアのシミュレータ（受講者は変更しない）
//
// シナリオ（10秒間）
//   温度   : 0〜4秒は24.0℃から26.0℃へ緩やかに上昇，4〜7秒で31.5℃まで上昇，
//            7秒以降はセンサが故障して読み取りに失敗し続ける
//   人感   : 見守り対象の人は10秒間ずっと動いている
#include "hw.hpp"

#include <cstdio>

namespace hw {
namespace {

constexpr std::uint32_t kTickMs = 10;
constexpr int kSensorCount = 2;

struct Pending {
    bool valid = false;
    std::int16_t value = 0;
    bool error = false;
};

std::uint32_t g_now = 0;
std::uint32_t g_period[kSensorCount] = {0, 0};
SensorIsr g_isr = nullptr;
bool g_irq_enabled = true;
std::uint32_t g_irq_disabled_since = 0;
std::uint32_t g_irq_disabled_max = 0;
bool g_irq_warned = false;
Pending g_pending[kSensorCount];
bool g_gpio[8] = {};
bool g_preemption = false;
bool g_motion_due = false;  // 人感センサの割込みがpreempt_pointを待っている

unsigned g_delivered = 0;
unsigned g_lost = 0;
unsigned g_frames_ok = 0;
unsigned g_frames_bad = 0;

void log_time() { std::printf("[%5u ms] ", static_cast<unsigned>(g_now)); }

std::int16_t temperature_x10(std::uint32_t t) {
    if (t < 4000) return static_cast<std::int16_t>(240 + t * 20 / 4000);
    if (t < 7000) return static_cast<std::int16_t>(260 + (t - 4000) * 55 / 3000);
    return 0;
}

void deliver(int id, std::int16_t value, bool error) {
    if (g_isr == nullptr) return;
    ++g_delivered;
    g_isr(static_cast<std::uint8_t>(id), value, error);
}

void raise(int id, std::int16_t value, bool error) {
    if (g_irq_enabled) {
        deliver(id, value, error);
        return;
    }
    // 割込み禁止中：センサは最新の1件だけを保持できる
    if (g_pending[id].valid) ++g_lost;
    g_pending[id] = Pending{true, value, error};
}

void update_irq_watch() {
    if (g_irq_enabled) return;
    std::uint32_t d = g_now - g_irq_disabled_since;
    if (d > g_irq_disabled_max) g_irq_disabled_max = d;
    if (d >= 1000 && !g_irq_warned) {
        g_irq_warned = true;
        log_time();
        std::printf("警告: 割込み禁止のまま1秒以上経過（%u msから）。センサの値が失われている\n",
                    static_cast<unsigned>(g_irq_disabled_since));
    }
}

std::uint8_t crc8_reference(const std::uint8_t* d, std::size_t n) {
    std::uint8_t c = 0;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= d[i];
        for (int b = 0; b < 8; ++b) c = (c & 0x80) ? static_cast<std::uint8_t>((c << 1) ^ 0x07) : static_cast<std::uint8_t>(c << 1);
    }
    return c;
}

const char* frame_type_name(std::uint8_t t) {
    switch (t) {
        case 1: return "定期報告";
        case 2: return "高温警報";
        case 3: return "無動作警報";
        case 4: return "センサ故障";
        default: return "不明";
    }
}

}  // namespace

void sensor_set_rate(std::uint8_t sensor_id, std::uint8_t rate_code) {
    log_time();
    if (sensor_id >= kSensorCount) {
        std::printf("警告: センサ番号 %u は存在しない（設定は無視された）\n", sensor_id);
        return;
    }
    std::uint32_t period = rate_code == 1 ? 100 : rate_code == 2 ? 1000 : 0;
    if (period == 0) {
        std::printf("警告: 周期コード %u は無効（センサ %u は停止したまま）\n", rate_code, sensor_id);
        return;
    }
    g_period[sensor_id] = period;
    std::printf("センサ %u（%s）を %u ms周期に設定\n", sensor_id, sensor_id == 0 ? "温度" : "人感",
                static_cast<unsigned>(period));
}

void attach_sensor_isr(SensorIsr isr) { g_isr = isr; }

void gpio_write(std::uint8_t pin, bool level) {
    if (pin >= 8 || g_gpio[pin] == level) return;
    g_gpio[pin] = level;
    log_time();
    const char* name = pin == 2 ? "故障表示LED" : pin == 3 ? "警報ブザー" : "GPIO";
    std::printf("%s %s\n", name, level ? "ON" : "OFF");
}

void irq_disable() {
    if (g_irq_enabled) {
        g_irq_enabled = false;
        g_irq_disabled_since = g_now;
    }
}

void irq_enable() {
    if (g_irq_enabled) return;
    g_irq_enabled = true;
    g_irq_warned = false;
    for (int id = 0; id < kSensorCount; ++id) {
        if (g_pending[id].valid) {
            Pending p = g_pending[id];
            g_pending[id].valid = false;
            deliver(id, p.value, p.error);
        }
    }
}

void set_preemption(bool enabled) { g_preemption = enabled; }

void preempt_point() {
    if (!g_motion_due) return;
    g_motion_due = false;
    raise(1, 1, false);
}

void uart_send(const std::uint8_t* data, std::size_t len) {
    log_time();
    if (len != 8) {
        ++g_frames_bad;
        std::printf("受信側: 長さ %zu バイトのフレームを破棄（8バイトを期待）\n", len);
        return;
    }
    if (crc8_reference(data, 7) != data[7]) {
        ++g_frames_bad;
        std::printf("受信側: CRC不一致のフレームを破棄\n");
        return;
    }
    ++g_frames_ok;
    std::int16_t temp = static_cast<std::int16_t>(data[2] | (data[3] << 8));
    std::printf("受信側: %s（ノード%u，温度 %d.%d℃，動き %u，通番 %u）\n", frame_type_name(data[0]), data[1],
                temp / 10, temp < 0 ? -temp % 10 : temp % 10, data[4], data[5]);
}

std::uint32_t now_ms() { return g_now; }

void run(std::uint32_t duration_ms, MainLoop main_loop) {
    std::printf("---- シミュレーション開始（%u ms）----\n", static_cast<unsigned>(duration_ms));
    for (g_now = 0; g_now <= duration_ms; g_now += kTickMs) {
        if (g_now > 0) {
            if (g_period[0] != 0 && g_now % g_period[0] == 0) {
                bool failed = g_now >= 7000;
                raise(0, temperature_x10(g_now), failed);
            }
            if (g_period[1] != 0 && g_now % g_period[1] == 0) {
                g_motion_due = true;
                if (!g_preemption) preempt_point();
            }
        }
        if (main_loop != nullptr) main_loop();
        preempt_point();
        update_irq_watch();
    }
    g_now = duration_ms;
    std::printf("---- 結果 ----\n");
    std::printf("届いたセンサ割込み   : %u 件\n", g_delivered);
    std::printf("失われたセンサ値     : %u 件\n", g_lost);
    std::printf("最長の割込み禁止時間 : %u ms\n", static_cast<unsigned>(g_irq_disabled_max));
    std::printf("受信できたフレーム   : %u 件（破棄 %u 件）\n", g_frames_ok, g_frames_bad);
}

}  // namespace hw
