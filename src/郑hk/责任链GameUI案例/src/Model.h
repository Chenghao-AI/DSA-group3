#pragma once

#include <string>
#include <vector>

namespace gameui {

// 一次输入只携带按键；窗口开关属于 UIState，不属于请求。
enum class Key { Escape, F2 };
struct KeyEvent { Key key = Key::Escape; };

struct UIState {
    bool dialogOpen = false;
    bool inventoryOpen = false;
    bool pauseOpen = false;
    bool mapOpen = false;
};
bool operator==(const UIState& a, const UIState& b);
std::string stateText(const UIState& state);

enum class HandlerKind { Dialog, Inventory, Pause, Game, Map };
std::string handlerId(HandlerKind kind);
std::string handlerLabel(HandlerKind kind);

enum class StepStatus { Forwarded, Handled, NotVisited };
struct TraceStep {
    HandlerKind handler;
    StepStatus status;
    std::string action;
    UIState before;
    UIState after;
};

struct DispatchReport {
    KeyEvent event;
    UIState before;
    UIState after;
    std::vector<TraceStep> steps;
    int visited = 0;
    int handledCount = 0;
    bool handled() const { return handledCount != 0; }
};

using ChainOrder = std::vector<HandlerKind>;
ChainOrder normalOrder();
ChainOrder wrongOrder();
ChainOrder mapOrder();

} // namespace gameui
