#pragma once
#include "Model.h"

namespace gameui {
// 用于 PPT 的集中判断写法，与不含地图的正常链比较。
// [card:baseline]
inline bool handleDirectly(const KeyEvent& event, UIState& state) {
    if (event.key != Key::Escape) return false;

    if (state.dialogOpen)         state.dialogOpen = false;
    else if (state.inventoryOpen) state.inventoryOpen = false;
    else if (state.pauseOpen)     state.pauseOpen = false;
    else                         state.pauseOpen = true;

    return true;
}
// [/card:baseline]
} // namespace gameui
