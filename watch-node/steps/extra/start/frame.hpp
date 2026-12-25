// 見守りサーバへの通知フレーム（段階4で作成）
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

// ---- CRC-8（多項式0x07）：テーブルをコンパイル時に計算する ----
constexpr std::array<std::uint8_t, 256> make_crc8_table(std::uint8_t poly) {
    std::array<std::uint8_t, 256> table{};
    for (int i = 0; i < 256; ++i) {
        auto c = static_cast<std::uint8_t>(i);
        for (int b = 0; b < 8; ++b) {
            c = (c & 0x80) ? static_cast<std::uint8_t>((c << 1) ^ poly) : static_cast<std::uint8_t>(c << 1);
        }
        table[i] = c;
    }
    return table;
}

// constexpr変数なので，計算結果は読み出し専用領域（ROM，.rodata）に置かれる
inline constexpr auto kCrc8Table = make_crc8_table(0x07);

constexpr std::uint8_t crc8(const std::uint8_t* data, std::size_t len) {
    std::uint8_t c = 0;
    for (std::size_t i = 0; i < len; ++i) c = kCrc8Table[c ^ data[i]];
    return c;
}

// テーブルが正しいことをコンパイル時に検査する（"123456789"のCRC-8は0xF4）
constexpr std::uint8_t kCrcCheckInput[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
static_assert(crc8(kCrcCheckInput, sizeof(kCrcCheckInput)) == 0xF4, "CRC-8テーブルが誤っている");

// ---- フレーム ----
enum class FrameType : std::uint8_t { Periodic = 1, HighTemp = 2, NoMotion = 3, SensorFault = 4 };

struct Frame {
    std::uint8_t type;
    std::uint8_t node_id;
    std::int16_t temp_x10;
    std::uint8_t motion;
    std::uint8_t seq;  // 時刻が必要なら，受信側の仕様を変えてから足す
    std::uint8_t reserved;
    std::uint8_t crc;
};

// 受信側の仕様（8バイト，CRCが末尾）に合わなくなったらコンパイルエラーにする
static_assert(sizeof(Frame) == 8, "受信側は8バイトのフレームを想定している");
static_assert(offsetof(Frame, crc) == 7, "CRCはフレームの末尾に置く");
static_assert(std::is_trivially_copyable_v<Frame>, "フレームはバイト列として送れる型にする");

inline void seal(Frame& f) { f.crc = crc8(reinterpret_cast<const std::uint8_t*>(&f), sizeof(Frame) - 1); }
