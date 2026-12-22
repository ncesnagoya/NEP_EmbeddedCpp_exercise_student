// 割込み禁止区間をRAIIで表すガード（段階2で作成）
// コンストラクタで割込みを禁止し，デストラクタで許可する。
// returnや途中のbreakで区間を抜けても，デストラクタが必ず呼ばれる。
#pragma once
#include "hw.hpp"

class IrqGuard {
public:
    IrqGuard() { hw::irq_disable(); }
    ~IrqGuard() { hw::irq_enable(); }

    // ガードがコピーされると許可が二重になるので，コピーを禁止する（C++11の= delete）
    IrqGuard(const IrqGuard&) = delete;
    IrqGuard& operator=(const IrqGuard&) = delete;
};
