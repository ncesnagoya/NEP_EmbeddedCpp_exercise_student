// 段階1：周辺装置の設定（初期コード）
//
// 見守りセンサーノードは，温度センサと人感センサを読み，
//   ・室温が30.0℃以上
//   ・5秒以上動きがない（実機では数時間だが，演習では短くしている）
// のどちらかになったら警報ブザーを鳴らす。
//
// 課題：このコードは「人感センサを1秒周期に設定」したつもりだが，警報が誤って鳴る。
//       原因を見つけ，C言語のマクロ定数ではなく型で設定値を区別して，
//       同じ誤りがコンパイルエラーになるようにせよ。
#include <cstdint>

#include "hw.hpp"

#define SENSOR_TEMP   0
#define SENSOR_MOTION 1
#define PIN_FAULT_LED 2
#define PIN_ALARM     3
#define RATE_100MS    1
#define RATE_1S       2

#define TEMP_LIMIT_X10      300   // 30.0℃
#define NO_MOTION_LIMIT_MS  5000

static std::int16_t g_temp_x10 = 0;
static std::uint32_t g_last_motion_ms = 0;

static void sensor_isr(std::uint8_t id, std::int16_t value, bool error) {
    (void)error;
    if (id == SENSOR_TEMP) {
        g_temp_x10 = value;
    } else if (id == SENSOR_MOTION && value != 0) {
        g_last_motion_ms = hw::now_ms();
    }
}

static void main_loop() {
    bool too_hot = g_temp_x10 >= TEMP_LIMIT_X10;
    bool no_motion = hw::now_ms() - g_last_motion_ms >= NO_MOTION_LIMIT_MS;
    hw::gpio_write(PIN_ALARM, too_hot || no_motion);
}

int main() {
    hw::attach_sensor_isr(sensor_isr);
    hw::sensor_set_rate(SENSOR_TEMP, RATE_100MS);
    hw::sensor_set_rate(PIN_ALARM, RATE_1S);  // 人感センサを1秒周期に設定
    hw::run(10000, main_loop);
    return 0;
}
