// 割込みハンドラとメインループで共有する固定長キュー（段階2で作成）
// 要素数Nを型に持ち，ヒープを使わない。
#pragma once
#include <array>
#include <cstddef>

#include "irq_guard.hpp"

template <typename T, std::size_t N>
class IsrQueue {
public:
    // 割込みハンドラから呼ぶ（割込み中なので禁止は不要）
    bool push(const T& value) {
        if (count_ == N) return false;
        buf_[head_] = value;
        head_ = (head_ + 1) % N;
        ++count_;
        return true;
    }

    // メインループから呼ぶ
    bool pop(T& out) {
        IrqGuard guard;  // ここから関数を抜けるまで割込み禁止
        if (count_ == 0) return false;  // ここで抜けても許可される
        out = buf_[tail_];
        tail_ = (tail_ + 1) % N;
        --count_;
        return true;
    }

    static constexpr std::size_t capacity() { return N; }

private:
    std::array<T, N> buf_{};
    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t count_ = 0;
};
