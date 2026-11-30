#include "Experiments.h"
#include "Baseline.h"
#include <iostream>
#include <stdexcept>

namespace gameui {
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
}
int runTests() {
    int passed=0;
    auto test=[&](const char* name, auto body) {
        body(); ++passed; std::cout << "PASS " << name << '\n';
    };
    test("dialog consumes Esc without closing inventory", [] {
        UIState s{true,true,false,false}; auto r=dispatch(normalOrder(), {Key::Escape}, s);
        require(s == UIState{false,true,false,false} && r.visited==1 && r.handledCount==1, "dialog priority");
        require(r.steps[1].status==StepStatus::NotVisited, "successors must not be visited");
    });
    test("inventory forwards exactly once", [] {
        UIState s{false,true,false,false}; auto r=dispatch(normalOrder(), {Key::Escape}, s);
        require(s==UIState{} && r.visited==2 && r.steps[0].before==r.steps[0].after, "forward is side-effect free");
    });
    test("pause consumes Esc and resumes", [] {
        UIState s{false,false,true,false}; auto r=dispatch(normalOrder(), {Key::Escape}, s);
        require(s==UIState{} && r.visited==3 && r.handledCount==1, "pause must stop before game");
    });
    test("game opens pause", [] {
        UIState s; auto r=dispatch(normalOrder(), {Key::Escape}, s);
        require(s.pauseOpen && r.visited==4 && r.handledCount==1, "game fallback");
    });
    test("unbound F2 is unhandled and leaves state unchanged", [] {
        UIState s; auto r=dispatch(normalOrder(), {Key::F2}, s);
        require(!r.handled() && r.visited==4 && s==UIState{}, "unhandled behavior");
    });
    test("empty chain returns unhandled", [] {
        UIState s{true,true,false,false}; auto old=s; auto r=dispatch({}, {Key::Escape}, s);
        require(!r.handled() && r.visited==0 && s==old, "empty chain");
    });
    test("head returns success when a successor handles", [] {
        auto head=makeHandler(HandlerKind::Dialog);
        head->setSuccessor(makeHandler(HandlerKind::Inventory));
        UIState s{false,true,false,false}; DispatchReport r;
        require(head->handleRequest({Key::Escape},s,r), "forwarded result must reach the caller");
        require(s==UIState{} && r.visited==2 && r.handledCount==1, "polymorphic forwarding");
    });
    test("a terminal handler returns false when it cannot handle", [] {
        auto head=makeHandler(HandlerKind::Dialog);
        UIState s; DispatchReport r;
        require(!head->handleRequest({Key::Escape},s,r), "unhandled result at chain end");
        require(s==UIState{} && r.visited==1 && r.handledCount==0, "terminal handler leaves state unchanged");
    });
    test("wrong order produces the documented counterexample", [] {
        UIState s{true,true,false,false}; auto r=dispatch(wrongOrder(), {Key::Escape}, s);
        require(s==UIState{true,false,false,false} && r.handledCount==1, "order counterexample");
    });
    test("deliberate no-stop bug produces three actions", [] {
        UIState s{true,true,false,false}; auto r=dispatchWithoutStop(normalOrder(), {Key::Escape}, s);
        require(s==UIState{false,false,true,false} && r.handledCount==3 && r.visited==4, "bug must be observable");
    });
    test("new map handler closes the map before game", [] {
        UIState s{false,false,false,true}; auto r=dispatch(mapOrder(), {Key::Escape}, s);
        require(s==UIState{} && r.visited==3 && r.steps[2].handler==HandlerKind::Map, "map extension");
    });
    test("four distinct events change state sequentially", [] {
        UIState s{true,true,false,false};
        const UIState expected[]={{false,true,false,false},{},{false,false,true,false},{}};
        for (const auto& next:expected) {
            auto r=dispatch(normalOrder(), {Key::Escape}, s);
            require(s==next && r.handledCount==1, "sequence states");
        }
    });
    test("F2 never mutates any of the sixteen UI states", [] {
        for (int mask=0; mask<16; ++mask) {
            UIState s{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)}; auto old=s;
            auto r=dispatch(mapOrder(), {Key::F2}, s);
            require(s==old && !r.handled() && r.visited==5, "F2 property");
        }
    });
    test("normal dispatch has one consumer across all UI states", [] {
        for (int mask=0; mask<16; ++mask) {
            UIState s{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};
            auto r=dispatch(mapOrder(), {Key::Escape}, s);
            require(r.handledCount==1 && r.visited>=1 && r.visited<=5, "single consumer property");
            for (const auto& step:r.steps) {
                if (step.status!=StepStatus::Handled) require(step.before==step.after, "non-consumers cannot mutate");
            }
        }
    });
    test("duplicate nodes are rejected by demo builder", [] {
        bool caught=false;
        try { auto c=buildChain({HandlerKind::Dialog,HandlerKind::Dialog}); }
        catch(const std::invalid_argument&) { caught=true; }
        require(caught, "duplicate order must be rejected");
    });
    test("direct if-else and the normal chain agree", [] {
        for (int mask=0; mask<16; ++mask) for (Key key:{Key::Escape,Key::F2}) {
            UIState direct{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};
            UIState chained=direct;
            const bool handled=handleDirectly({key},direct);
            const auto report=dispatch(normalOrder(),{key},chained);
            require(direct==chained && handled==report.handled(), "baseline equivalence");
        }
    });
    std::cout << "All " << passed << " test groups passed.\n";
    return 0;
}
} // namespace gameui
