// 仮想ハードウェア（見守りセンサーノードのボード）
// マイコンベンダが提供するC言語風のHAL（Hardware Abstraction Layer）を模している。
// 受講者はこのファイルとhw.cppを変更しない。
//
// ボードの仕様
//   センサ番号   0: 温度センサ（値は0.1℃単位，読み取りに失敗するとerror=true）
//               1: 人感センサ（値は 1=動きあり，0=動きなし）
//   GPIO番号     2: 故障表示LED
//               3: 警報ブザー
//   周期コード   1: 100ms周期，2: 1秒周期（それ以外は無効）
//   UART         見守りサーバへのフレーム送信（受信側は8バイトのフレームを想定）
#pragma once
#include <cstddef>
#include <cstdint>

namespace hw {

// センサの割込みハンドラの型
using SensorIsr = void (*)(std::uint8_t sensor_id, std::int16_t value, bool error);

// センサのサンプリング周期を設定する（周期を設定したセンサだけが割込みを発生させる）
void sensor_set_rate(std::uint8_t sensor_id, std::uint8_t rate_code);

// センサの割込みハンドラを登録する
void attach_sensor_isr(SensorIsr isr);

// GPIOの出力を設定する
void gpio_write(std::uint8_t pin, bool level);

// 割込みの禁止，許可（入れ子にはならない。irq_enableで必ず許可される）
void irq_disable();
void irq_enable();

// 割込みが処理の途中に入る様子を再現する（段階2の実演 step2_race_* だけで使う）
//   set_preemption(true) にすると，人感センサの割込みはmain_loopの前ではなく，
//   main_loopの中で最初にpreempt_pointを通った時点で発生する。
//   割込み禁止中に通った場合は保留され，割込みが許可された時点で発生する。
//   1回も通らなかったときは，main_loopの後に発生する。
//   実機ではどの命令の間でも割込みが入り得る。毎回同じ結果にするため，位置を固定している。
void set_preemption(bool enabled);
void preempt_point();

// UARTでフレームを送信する
void uart_send(const std::uint8_t* data, std::size_t len);

// 起動からの経過時間[ms]
std::uint32_t now_ms();

// シミュレーションを実行する。10msごとに，割込みを発生させたあとmain_loopを呼ぶ
using MainLoop = void (*)();
void run(std::uint32_t duration_ms, MainLoop main_loop);

}  // namespace hw
