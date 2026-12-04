// 责任链模式（Chain of Responsibility）——《Head First 设计模式》附录 A pp.616 场景复现
// 场景：万能糖果公司要按类别把邮件分派给不同部门。
// 编译：g++ -std=c++17 -O2 -o chain "书上责任链例子.cpp"

#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

//请求
struct Email {
    std::string from;
    std::string subject;
    std::string body;

    bool contains(const std::string& keyword) const {
        return subject.find(keyword) != std::string::npos ||
               body.find(keyword) != std::string::npos;
    }
};

//处理结果
struct Result {
    bool handled = false;
    std::string message;
};

//基类：
class Handler {
public:
    virtual ~Handler() = default;
    //设置后继处理器
    void setSuccessor(Handler* next) { successor_ = next; }
    //处理请求
    virtual Result handleRequest(const Email& email) = 0;

protected:
    // 该处理器处理不了，传给后继；没有后继即说明无人认领
    Result passToNext(const Email& email) const {
        if (successor_) {
            return successor_->handleRequest(email);
        }
        return Result{false, "没有后继，无人认领"};
    }

    Handler* successor_ = nullptr;
};

//垃圾邮件处理器
class SpamHandler : public Handler {
public:
    //判断是否是垃圾邮件，若是则处理，否则传给后继
    Result handleRequest(const Email& email) override {
        if (email.contains("中奖") || email.contains("免费") || email.contains("促销")) {
            return Result{true, "SpamHandler 判定垃圾邮件 -> 直接删除"};
        }
        return passToNext(email);
    }
};

//粉丝来信、投诉信、新机器请求处理器
class FanHandler : public Handler {
public:
    Result handleRequest(const Email& email) override {
        if (email.contains("1 in 10") || email.contains("游戏")) {
            return Result{true, "FanHandler 判定粉丝来信 -> 转交 CEO"};
        }
        return passToNext(email);
    }
};
//投诉信处理器
class ComplaintHandler : public Handler {
public:
    Result handleRequest(const Email& email) override {
        if (email.contains("抱怨") || email.contains("孩子") || email.contains("沉迷")) {
            return Result{true, "ComplaintHandler 判定投诉信 -> 转交法务部"};
        }
        return passToNext(email);
    }
};
//新机器请求处理器
class NewLocHandler : public Handler {
public:
    Result handleRequest(const Email& email) override {
        if (email.contains("机器") || email.contains("放一台") || email.contains("摆设")) {
            return Result{true, "NewLocHandler 判定新机器请求 -> 转交业务部"};
        }
        return passToNext(email);
    }
};

//---------------------组装------------------------------
using HandlerPtr = std::unique_ptr<Handler>;

//列出 4 种邮件处理器的类型标签
enum class Kind { Spam, Fan, Complaint, NewLoc };

//工厂函数：将类型标签转为对应的处理器对象
HandlerPtr makeHandler(Kind kind) {
    switch (kind) {
        case Kind::Spam:      return std::make_unique<SpamHandler>();
        case Kind::Fan:       return std::make_unique<FanHandler>();
        case Kind::Complaint: return std::make_unique<ComplaintHandler>();
        case Kind::NewLoc:    return std::make_unique<NewLocHandler>();
    }
    return nullptr;
}

// 按给定顺序把处理器串成链，返回链头
//order为传入期望的处理器顺序
//storage:传入基类指针数组
Handler* buildChain(const std::vector<Kind>& order, std::vector<HandlerPtr>& storage) {
    //释放所有旧节点
    storage.clear();
    //将 所有Kind 转为对应的处理器对象
    for (Kind kind : order) {
        storage.push_back(makeHandler(kind));
    }
    //处理器相连
    for (std::size_t i = 0; i + 1 < storage.size(); ++i) {
        storage[i]->setSuccessor(storage[i + 1].get());
    }
    //只要链条非空，就显示把最后一个处理器的后继设为 nullptr（终点）
    if (!storage.empty()) {
        storage.back()->setSuccessor(nullptr);   
    }
    return storage.empty() ? nullptr : storage.front().get();
}

// ------------------------------------------------------------------ 验证
namespace {

// 期望"真的被某个处理器接走了"，并且说明文字符合预期
void expectHandled(const Result& actual, const std::string& expected, const std::string& what) {
    if (!actual.handled) {
        throw std::runtime_error(what + "：期望被处理，实际无人认领 [" + actual.message + "]");
    }
    if (actual.message != expected) {
        throw std::runtime_error(what + "：期望 [" + expected + "]，实际 [" + actual.message + "]");
    }
    std::cout << "  [PASS] " << what << "  ->  " << actual.message << '\n';
}

// 期望"整条链都没人接"，且说明文字正是链尾给的那句
void expectUnhandled(const Result& actual, const std::string& expected, const std::string& what) {
    if (actual.handled) {
        throw std::runtime_error(what + "：期望无人认领，实际被处理 [" + actual.message + "]");
    }
    if (actual.message != expected) {
        throw std::runtime_error(what + "：期望 [" + expected + "]，实际 [" + actual.message + "]");
    }
    std::cout << "  [PASS] " << what << "  ->  " << actual.message
              << "（handled = false）\n";
}

// 书本场景：邮件按 Spam -> Fan -> Complaint -> NewLoc 依次流转
void testTextbookRouting() {
    std::cout << "\n[1] 书本场景：四类邮件各归其位\n";

    std::vector<HandlerPtr> chain;
    Handler* head = buildChain({Kind::Spam, Kind::Fan, Kind::Complaint, Kind::NewLoc}, chain);

    expectHandled(head->handleRequest({"fan@candy.com", "我打到第 9 关了",
                                       "你们这个 1 in 10 游戏太好玩了"}),
                  "FanHandler 判定粉丝来信 -> 转交 CEO", "粉丝来信");

    expectHandled(head->handleRequest({"dad@mail.com", "管管你们的产品",
                                       "我孩子沉迷你们的糖果机，我要抱怨"}),
                  "ComplaintHandler 判定投诉信 -> 转交法务部", "家长投诉");

    expectHandled(head->handleRequest({"shop@candy.com", "想摆一台",
                                       "我们店里想放一台你们的机器"}),
                  "NewLocHandler 判定新机器请求 -> 转交业务部", "新机器请求");

    expectHandled(head->handleRequest({"ads@spam.com", "恭喜中奖",
                                       "点击领取免费糖果"}),
                  "SpamHandler 判定垃圾邮件 -> 直接删除", "垃圾邮件");
}

// 缺陷验证：书上的"不保证请求一定会被执行"
void testFallsOffChain() {
    std::cout << "\n[2] 缺陷验证：没有任何处理器认领时，请求落到链尾之外\n";

    std::vector<HandlerPtr> chain;
    Handler* head = buildChain({Kind::Spam, Kind::Fan, Kind::Complaint, Kind::NewLoc}, chain);

    // handled == false 让"没被处理"依然可判断，message 又保留了链尾给出的原因
    expectUnhandled(head->handleRequest({"someone@mail.com", "你好", "请问公司地址在哪里？"}),
                    "没有后继，无人认领", "无人认领的邮件");
}

// 优点验证：书上的"调动链内成员的次序，动态改变责任归属"
void testOrderChangesOwner() {
    std::cout << "\n[3] 优点验证：调整链内次序，同一封邮件归到不同部门\n";

    // 这封邮件同时踩中两类规则：标题像垃圾邮件，正文像粉丝来信
    Email ambiguous{"promo@x.com", "恭喜中奖", "参与 1 in 10 抽奖"};

    std::vector<HandlerPtr> spamFirstChain;
    std::vector<HandlerPtr> fanFirstChain;

    Handler* spamFirst = buildChain({Kind::Spam, Kind::Fan, Kind::Complaint, Kind::NewLoc},
                                    spamFirstChain);
    Handler* fanFirst = buildChain({Kind::Fan, Kind::Spam, Kind::Complaint, Kind::NewLoc},
                                   fanFirstChain);

    expectHandled(spamFirst->handleRequest(ambiguous),
                  "SpamHandler 判定垃圾邮件 -> 直接删除", "Spam 排在前面");
    expectHandled(fanFirst->handleRequest(ambiguous),
                  "FanHandler 判定粉丝来信 -> 转交 CEO", "Fan 排在前面");
}

// 边界检查：一条空链没有链头，调用方必须先判空，否则就是空指针解引用
void testEmptyChain() {
    std::cout << "\n[4] 边界检查：空链\n";

    std::vector<HandlerPtr> chain;
    Handler* head = buildChain({}, chain);
    if (head != nullptr) {
        throw std::runtime_error("空链应当返回空指针");
    }
    std::cout << "  [PASS] 空链  ->  head == nullptr，调用前必须判空\n";
}

}  // namespace

int main() {
    try {
        testTextbookRouting();
        testFallsOffChain();
        testOrderChangesOwner();
        testEmptyChain();
        std::cout << "\n全部验证通过。\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n[FAIL] " << e.what() << '\n';
        return 1;
    }
}
