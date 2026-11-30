#include "Experiments.h"
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
#else
int main(int argc, char* argv[]) {
#endif
    try {
        const std::string command=argc>1 ? std::filesystem::path(argv[1]).u8string() : "--help";
        if(command=="--test") return gameui::runTests();
        if(command=="--demo") {
            const auto dir=argc>2 ? std::filesystem::path(argv[2]) : std::filesystem::path("results");
            auto experiments=gameui::runExperiments();
            gameui::writeExperiments(experiments,dir);
            for(const auto& e:experiments) {
                std::cout<<e.id<<" | "<<e.title<<" | visited="<<e.report.visited
                         <<" handled="<<e.report.handledCount<<'\n';
            }
            std::cout<<"Wrote experiments.json and demo-log.txt\n";
            return 0;
        }
        std::cout<<"GameUI --test\nGameUI --demo [output-directory]\n"
                 <<"For the interactive window, launch GameUIVisualizer.exe.\n";
        return command=="--help" ? 0 : 2;
    } catch(const std::exception& e) {
        std::cerr<<"GameUI: "<<e.what()<<'\n';return 1;
    }
}
