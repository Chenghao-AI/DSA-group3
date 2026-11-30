#include "Experiments.h"
#include "Handlers.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace gameui {

// [card:bug]
// 对照实验专用：故意忽略“已处理”，不作为正常分发入口。
DispatchReport dispatchWithoutStop(const ChainOrder& order,
                                  const KeyEvent& event, UIState& state) {
    DispatchReport report;
    report.event = event;
    report.before = state;
    for (auto kind : order) {
        auto node = makeHandler(kind); // 单节点，没有后继
        node->handleRequest(event, state, report); // 错误：忽略返回值
    }
    report.after = state;
    return report;
}
// [/card:bug]

std::vector<Experiment> runExperiments() {
    std::vector<Experiment> output;
    auto add = [&](std::string id, std::string title, ChainOrder order,
                   UIState state, Key key = Key::Escape, bool bug = false) {
        auto report = bug ? dispatchWithoutStop(order, {key}, state)
                          : dispatch(order, {key}, state);
        output.push_back({id, title, order, report, bug});
    };
    add("01-dialog", "弹窗优先：只关闭确认弹窗", normalOrder(), {true,true,false,false});
    add("02-inventory", "只有背包：检查两层后停止", normalOrder(), {false,true,false,false});
    add("03-game", "普通画面：游戏打开暂停菜单", normalOrder(), {});
    add("04-pause", "暂停菜单：恢复游戏", normalOrder(), {false,false,true,false});
    add("05-wrong-order", "错误顺序：背包先于弹窗", wrongOrder(), {true,true,false,false});
    add("06-no-stop", "错误传递：一次 Esc 触发三个动作", normalOrder(), {true,true,false,false}, Key::Escape, true);
    add("07-unhandled", "F2：整条链未处理", normalOrder(), {}, Key::F2);
    add("08-map", "地图扩展：新增处理者", mapOrder(), {false,false,false,true});
    UIState state{true,true,false,false};
    for (int i = 1; i <= 4; ++i) {
        auto report = dispatch(normalOrder(), {Key::Escape}, state);
        output.push_back({"09-sequence-" + std::to_string(i),
                          "连续第 " + std::to_string(i) + " 次 Esc", normalOrder(), report, false});
    }
    return output;
}

namespace {
std::string quote(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        switch(c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += static_cast<char>(c);
        }
    }
    return out + "\"";
}
std::string stateJson(const UIState& s) {
    std::ostringstream o;
    o << std::boolalpha << "{\"dialog\":" << s.dialogOpen << ",\"inventory\":" << s.inventoryOpen
      << ",\"pause\":" << s.pauseOpen << ",\"map\":" << s.mapOpen << '}';
    return o.str();
}
std::string statusId(StepStatus s) {
    return s == StepStatus::Handled ? "handled" : s == StepStatus::Forwarded ? "forwarded" : "not-visited";
}
} // namespace

void writeExperiments(const std::vector<Experiment>& experiments, const std::filesystem::path& dir) {
    std::filesystem::create_directories(dir);
    std::ofstream json(dir / "experiments.json", std::ios::binary);
    std::ofstream log(dir / "demo-log.txt", std::ios::binary);
    if (!json || !log) throw std::runtime_error("Cannot write experiment files.");
    json << "{\"schema\":1,\"producer\":\"GameUI C++17\",\"experiments\":[\n";
    bool first = true;
    for (const auto& e : experiments) {
        if (!first) json << ",\n";
        first = false;
        const auto& r = e.report;
        json << "{\"id\":" << quote(e.id) << ",\"title\":" << quote(e.title)
             << ",\"bug\":" << (e.deliberateBug ? "true" : "false")
             << ",\"key\":" << quote(r.event.key == Key::Escape ? "Esc" : "F2")
             << ",\"before\":" << stateJson(r.before) << ",\"after\":" << stateJson(r.after)
             << ",\"visited\":" << r.visited << ",\"handledCount\":" << r.handledCount << ",\"steps\":[";
        log << e.id << " | " << e.title << "\nBefore: " << stateText(r.before) << '\n';
        for (std::size_t i=0; i<r.steps.size(); ++i) {
            const auto& s=r.steps[i];
            if (i) json << ',';
            json << "{\"handler\":" << quote(handlerId(s.handler)) << ",\"label\":" << quote(handlerLabel(s.handler))
                 << ",\"status\":" << quote(statusId(s.status)) << ",\"action\":" << quote(s.action)
                 << ",\"before\":" << stateJson(s.before) << ",\"after\":" << stateJson(s.after) << '}';
            log << "  " << handlerId(s.handler) << ": " << statusId(s.status) << " / " << s.action << '\n';
        }
        json << "]}";
        log << "After:  " << stateText(r.after) << "\nVisited=" << r.visited << ", handled=" << r.handledCount << "\n\n";
    }
    json << "\n]}\n";
}
} // namespace gameui
