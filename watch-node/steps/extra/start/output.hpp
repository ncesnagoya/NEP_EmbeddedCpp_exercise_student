// 状態の出力先と，状態が変わったときだけ出力する部品（仮想関数版）
#pragma once
#include "board.hpp"
#include "frame.hpp"

void send_frame(FrameType type);  // main.cppで定義

// 出力先の共通のインタフェース
class Output {
public:
    virtual void set(bool on) = 0;

protected:
    // 基底クラスのポインタ経由でdeleteさせない（ヒープを使わないので仮想デストラクタは不要）
    ~Output() = default;
};

class PinOutput final : public Output {
public:
    explicit constexpr PinOutput(board::Pin pin) : pin_(pin) {}
    void set(bool on) override { board::write(pin_, on); }

private:
    board::Pin pin_;
};

class FrameOutput final : public Output {
public:
    explicit constexpr FrameOutput(FrameType type) : type_(type) {}
    void set(bool on) override {
        if (on) send_frame(type_);
    }

private:
    FrameType type_;
};

// 状態が変わったときだけ出力先に伝える。出力先の種類は実行時に決まる
class OnChange {
public:
    explicit constexpr OnChange(Output& out) : out_(out) {}
    void update(bool on) {
        if (on == prev_) return;
        prev_ = on;
        out_.set(on);  // 仮想関数テーブルを引いて呼び出す
    }

private:
    Output& out_;
    bool prev_ = false;
};
