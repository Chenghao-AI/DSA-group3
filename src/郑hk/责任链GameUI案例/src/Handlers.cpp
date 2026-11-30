#include "Handlers.h"
#include <stdexcept>
#include <utility>

namespace gameui {

// [card:dialog]
bool DialogHandler::handleRequest(const KeyEvent& event,
                                  UIState& state, DispatchReport& report) {
    if (event.key == Key::Escape && state.dialogOpen) {
        const UIState before = state;
        state.dialogOpen = false;
        recordAttempt(report, true, "关闭确认弹窗", before, state);
        return true; // 自己处理，结束这次传递
    }
    recordAttempt(report, false, "不满足处理条件，转交", state, state);
    if (successor_) {
        return successor_->handleRequest(event, state, report);
    }
    return false;
}
// [/card:dialog]

bool InventoryHandler::handleRequest(const KeyEvent& event, UIState& state,
                                     DispatchReport& report) {
    if (event.key == Key::Escape && state.inventoryOpen) {
        const UIState before = state;
        state.inventoryOpen = false;
        recordAttempt(report, true, "关闭背包", before, state);
        return true;
    }
    recordAttempt(report, false, "不满足处理条件，转交", state, state);
    if (successor_) {
        return successor_->handleRequest(event, state, report);
    }
    return false;
}
bool PauseHandler::handleRequest(const KeyEvent& event, UIState& state,
                                 DispatchReport& report) {
    if (event.key == Key::Escape && state.pauseOpen) {
        const UIState before = state;
        state.pauseOpen = false;
        recordAttempt(report, true, "关闭暂停菜单，恢复游戏", before, state);
        return true;
    }
    recordAttempt(report, false, "不满足处理条件，转交", state, state);
    if (successor_) {
        return successor_->handleRequest(event, state, report);
    }
    return false;
}
bool GameHandler::handleRequest(const KeyEvent& event, UIState& state,
                                DispatchReport& report) {
    if (event.key == Key::Escape) {
        const UIState before = state;
        state.pauseOpen = true;
        recordAttempt(report, true, "打开暂停菜单", before, state);
        return true;
    }
    recordAttempt(report, false, "未绑定这个按键，转交", state, state);
    if (successor_) {
        return successor_->handleRequest(event, state, report);
    }
    return false;
}

// [card:map]
bool MapHandler::handleRequest(const KeyEvent& event,
                               UIState& state, DispatchReport& report) {
    if (event.key == Key::Escape && state.mapOpen) {
        const UIState before = state;
        state.mapOpen = false;
        recordAttempt(report, true, "关闭地图", before, state);
        return true;
    }
    recordAttempt(report, false, "不满足处理条件，转交", state, state);
    if (successor_) {
        return successor_->handleRequest(event, state, report);
    }
    return false;
}
// [/card:map]

// [card:chain]
bool handleGameUI(const KeyEvent& event, UIState& state,
                  DispatchReport& report) {
    auto dialog = std::make_unique<DialogHandler>();
    auto inventory = std::make_unique<InventoryHandler>();
    auto pause = std::make_unique<PauseHandler>();
    auto game = std::make_unique<GameHandler>();
    pause->setSuccessor(std::move(game));
    inventory->setSuccessor(std::move(pause));
    dialog->setSuccessor(std::move(inventory));
    return dialog->handleRequest(event, state, report);
}
// [/card:chain]

std::unique_ptr<Handler> makeHandler(HandlerKind k) {
    switch (k) {
        case HandlerKind::Dialog: return std::make_unique<DialogHandler>();
        case HandlerKind::Inventory: return std::make_unique<InventoryHandler>();
        case HandlerKind::Pause: return std::make_unique<PauseHandler>();
        case HandlerKind::Game: return std::make_unique<GameHandler>();
        case HandlerKind::Map: return std::make_unique<MapHandler>();
    }
    throw std::invalid_argument("Unknown handler kind.");
}
} // namespace gameui
