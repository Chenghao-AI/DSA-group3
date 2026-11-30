#pragma once

#include "Model.h"
#include <memory>

namespace gameui {

// [card:handler]
class Handler {
public:
    explicit Handler(HandlerKind kind) : kind_(kind) {}
    virtual ~Handler() = default;

    void setSuccessor(std::unique_ptr<Handler> successor);
    virtual bool handleRequest(const KeyEvent& event, UIState& state,
                               DispatchReport& report) = 0;

protected:
    std::unique_ptr<Handler> successor_;

    // 仅用于可视化实验记录，不决定处理或转发。
    void recordAttempt(DispatchReport& report, bool handled,
                       const std::string& action,
                       const UIState& before, const UIState& after) const;
private:
    HandlerKind kind_;
};
// [/card:handler]

std::unique_ptr<Handler> makeHandler(HandlerKind kind);
std::unique_ptr<Handler> buildChain(const ChainOrder& order);
bool handleGameUI(const KeyEvent& event, UIState& state, DispatchReport& report);
DispatchReport dispatch(const ChainOrder& order, const KeyEvent& event, UIState& state);

} // namespace gameui
