#include "Handler.h"

#include <set>
#include <stdexcept>
#include <utility>

namespace gameui {
// 记录实验信息；不决定是否继续传递。
void Handler::recordAttempt(DispatchReport& r, bool done,
                            const std::string& action,
                            const UIState& before, const UIState& after) const {
    ++r.visited;
    if (done) ++r.handledCount;
    r.steps.push_back({kind_, done ? StepStatus::Handled : StepStatus::Forwarded,
                       action, before, after});
}
void Handler::setSuccessor(std::unique_ptr<Handler> successor) {
    successor_ = std::move(successor);
}

std::unique_ptr<Handler> buildChain(const ChainOrder& order) {
    if (std::set<HandlerKind>(order.begin(), order.end()).size() != order.size()) {
        throw std::invalid_argument("Each handler may occur at most once in this demo chain.");
    }
    std::unique_ptr<Handler> head;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        auto node = makeHandler(*it);
        node->setSuccessor(std::move(head));
        head = std::move(node);
    }
    return head;
}

DispatchReport dispatch(const ChainOrder& order, const KeyEvent& event, UIState& state) {
    DispatchReport report;
    report.event = event;
    report.before = state;
    if (order == normalOrder()) {
        handleGameUI(event, state, report); // PPT 展示的正常组链与发送过程
    } else {
        auto head = buildChain(order); // 换序、地图和空链等实验
        if (head) head->handleRequest(event, state, report);
    }
    report.after = state;
    // 未访问节点由展示层补齐，没有再次调用处理者。
    for (std::size_t i = report.steps.size(); i < order.size(); ++i) {
        report.steps.push_back({order[i], StepStatus::NotVisited, "未收到事件", state, state});
    }
    return report;
}
} // namespace gameui
