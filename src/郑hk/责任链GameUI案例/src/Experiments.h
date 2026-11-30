#pragma once
#include "Handler.h"
#include <filesystem>

namespace gameui {
struct Experiment {
    std::string id;
    std::string title;
    ChainOrder order;
    DispatchReport report;
    bool deliberateBug = false;
};
DispatchReport dispatchWithoutStop(const ChainOrder&, const KeyEvent&, UIState&);
std::vector<Experiment> runExperiments();
void writeExperiments(const std::vector<Experiment>&, const std::filesystem::path& directory);
int runTests();
} // namespace gameui
