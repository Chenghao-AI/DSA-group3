#include "Model.h"

namespace gameui {
bool operator==(const UIState& a, const UIState& b) {
    return a.dialogOpen == b.dialogOpen && a.inventoryOpen == b.inventoryOpen
        && a.pauseOpen == b.pauseOpen && a.mapOpen == b.mapOpen;
}
std::string stateText(const UIState& s) {
    return std::string("弹窗=") + (s.dialogOpen ? "开" : "关")
        + "  背包=" + (s.inventoryOpen ? "开" : "关")
        + "  暂停=" + (s.pauseOpen ? "开" : "关")
        + "  地图=" + (s.mapOpen ? "开" : "关");
}
std::string handlerId(HandlerKind k) {
    switch (k) {
        case HandlerKind::Dialog: return "Dialog";
        case HandlerKind::Inventory: return "Inventory";
        case HandlerKind::Pause: return "Pause";
        case HandlerKind::Game: return "Game";
        case HandlerKind::Map: return "Map";
    }
    return "Unknown";
}
std::string handlerLabel(HandlerKind k) {
    switch (k) {
        case HandlerKind::Dialog: return "确认弹窗";
        case HandlerKind::Inventory: return "背包";
        case HandlerKind::Pause: return "暂停菜单";
        case HandlerKind::Game: return "游戏";
        case HandlerKind::Map: return "地图";
    }
    return "未知";
}
ChainOrder normalOrder() {
    return {HandlerKind::Dialog, HandlerKind::Inventory, HandlerKind::Pause, HandlerKind::Game};
}
ChainOrder wrongOrder() {
    return {HandlerKind::Inventory, HandlerKind::Dialog, HandlerKind::Pause, HandlerKind::Game};
}
ChainOrder mapOrder() {
    return {HandlerKind::Dialog, HandlerKind::Inventory, HandlerKind::Map,
            HandlerKind::Pause, HandlerKind::Game};
}
} // namespace gameui
