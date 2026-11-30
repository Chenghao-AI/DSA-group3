#pragma once
#include "Handler.h"

namespace gameui {
class DialogHandler final : public Handler {
public:
    DialogHandler() : Handler(HandlerKind::Dialog) {}
    bool handleRequest(const KeyEvent&, UIState&, DispatchReport&) override;
};
class InventoryHandler final : public Handler {
public:
    InventoryHandler() : Handler(HandlerKind::Inventory) {}
    bool handleRequest(const KeyEvent&, UIState&, DispatchReport&) override;
};
class PauseHandler final : public Handler {
public:
    PauseHandler() : Handler(HandlerKind::Pause) {}
    bool handleRequest(const KeyEvent&, UIState&, DispatchReport&) override;
};
class GameHandler final : public Handler {
public:
    GameHandler() : Handler(HandlerKind::Game) {}
    bool handleRequest(const KeyEvent&, UIState&, DispatchReport&) override;
};
class MapHandler final : public Handler {
public:
    MapHandler() : Handler(HandlerKind::Map) {}
    bool handleRequest(const KeyEvent&, UIState&, DispatchReport&) override;
};
} // namespace gameui
