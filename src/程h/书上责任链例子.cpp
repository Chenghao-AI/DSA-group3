// 责任链模式（Chain of Responsibility）——《Head First 设计模式》附录 A pp.616 场景复现
// 场景：万能糖果公司要按类别把邮件分派给不同部门。
// 编译：g++ -std=c++17 -O2 -o chain "书上责任链分析.cpp"

#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// ------------------------------------------------------------------ 请求
struct Email {
    std::string from;
    std::string subject;
    std::string body;

    bool contains(const std::string& keyword) const {
        return subject.find(keyword) != std::string::npos ||
               body.find(keyword) != std::string::npos;
    }
};

// ------------------------------------------------------------------ Handler
// 处理器基类：持有同类型的后继，对应类图中 Handler 指向自身的自关联。
class Handler {
public:
    virtual ~Handler() = default;

    void setSuccessor(Handler* next) { successor_ = next; }

    // 沿链处理请求。
    //   返回非空字符串 —— 本对象（或其下的某个后继）已经处理，内容是处理结果；
    //   返回空字符串   —— 整条链都没人认领，请求落到了链尾之外。
    // 书上 write 的是 void，这里改成返回结果，是为了让"请求不保证被处理"
    // 这一缺陷能被上层感知、也能被测试断言。
    virtual std::string handleRequest(const Email& email) = 0;

protected:
    // 我处理不了，交给后继；没有后继即说明无人认领
    std::string passToNext(const Email& email) const {
        return successor_ ? successor_->handleRequest(email) : std::string{};
    }

    Handler* successor_ = nullptr;
};

// ------------------------------------------------------------------ 具体处理器
class SpamHandler : public Handler {
public:
    std::string handleRequest(const Email& email) override {
        if (email.contains("中奖") || email.contains("免费") || email.contains("促销")) {
            return "SpamHandler 判定垃圾邮件 -> 直接删除";
        }
        return passToNext(email);
    }
};

class FanHandler : public Handler {
public:
    std::string handleRequest(const Email& email) override {
        if (email.contains("1 in 10") || email.contains("游戏")) {
            return "FanHandler 判定粉丝来信 -> 转交 CEO";
        }
        return passToNext(email);
    }
};

class ComplaintHandler : public Handler {
public:
    std::string handleRequest(const Email& email) override {
        if (email.contains("抱怨") || email.contains("孩子") || email.contains("沉迷")) {
            return "ComplaintHandler 判定投诉信 -> 转交法务部";
        }
        return passToNext(email);
    }
};

class NewLocHandler : public Handler {
public:
    std::string handleRequest(const Email& email) override {
        if (email.contains("机器") || email.contains("放一台") || email.contains("摆设")) {
            return "NewLocHandler 判定新机器请求 -> 转交业务部";
        }
        return passToNext(email);
    }
};

// ------------------------------------------------------------------ 组装
using HandlerPtr = std::unique_ptr<Handler>;

enum class Kind { Spam, Fan, Complaint, NewLoc };

HandlerPtr makeHandler(Kind kind) {
    switch (kind) {
        case Kind::Spam:      return std::make_unique<SpamHandler>();
        case Kind::Fan:       return std::make_unique<FanHandler>();
        case Kind::Complaint: return std::make_unique<ComplaintHandler>();
        case Kind::NewLoc:    return std::make_unique<NewLocHandler>();
    }
    return nullptr;
}

// 按给定顺序把处理器串成链，返回链头。storage 必须比返回的链头活得久。
Handler* buildChain(const std::vector<Kind>& order, std::vector<HandlerPtr>& storage) {
    storage.clear();
    for (Kind kind : order) {
        storage.push_back(makeHandler(kind));
    }
    for (std::size_t i = 0; i + 1 < storage.size(); ++i) {
        storage[i]->setSuccessor(storage[i + 1].get());
    }
    if (!storage.empty()) {
        storage.back()->setSuccessor(nullptr);   // 链尾没有后继
    }
    return storage.empty() ? nullptr : storage.front().get();
}

// ------------------------------------------------------------------ 验证
namespace {

void expect(const std::string& actual, const std::string& expected, const std::string& what) {
    if (actual != expected) {
        throw std::runtime_error(what + "：期望 [" + expected + "]，实际 [" + actual + "]");
    }
    std::cout << "  [PASS] " << what << "  ->  "
              << (actual.empty() ? "无人处理" : actual) << '\n';
}

// 书本场景：邮件按 Spam -> Fan -> Complaint -> NewLoc 依次流转
void testTextbookRouting() {
    std::cout << "\n[1] 书本场景：四类邮件各归其位\n";

    std::vector<HandlerPtr> chain;
    Handler* head = buildChain({Kind::Spam, Kind::Fan, Kind::Complaint, Kind::NewLoc}, chain);

    expect(head->handleRequest({"fan@candy.com", "我打到第 9 关了",
                                "你们这个 1 in 10 游戏太好玩了"}),
           "FanHandler 判定粉丝来信 -> 转交 CEO", "粉丝来信");

    expect(head->handleRequest({"dad@mail.com", "管管你们的产品",
                                "我孩子沉迷你们的糖果机，我要抱怨"}),
           "ComplaintHandler 判定投诉信 -> 转交法务部", "家长投诉");

    expect(head->handleRequest({"shop@candy.com", "想摆一台",
                                "我们店里想放一台你们的机器"}),
           "NewLocHandler 判定新机器请求 -> 转交业务部", "新机器请求");

    expect(head->handleRequest({"ads@spam.com", "恭喜中奖",
                                "点击领取免费糖果"}),
           "SpamHandler 判定垃圾邮件 -> 直接删除", "垃圾邮件");
}

// 缺陷验证：书上的"不保证请求一定会被执行"
void testFallsOffChain() {
    std::cout << "\n[2] 缺陷验证：没有任何处理器认领时，请求落到链尾之外\n";

    std::vector<HandlerPtr> chain;
    Handler* head = buildChain({Kind::Spam, Kind::Fan, Kind::Complaint, Kind::NewLoc}, chain);

    expect(head->handleRequest({"someone@mail.com", "你好", "请问公司地址在哪里？"}),
           "", "无人认领的邮件");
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

    expect(spamFirst->handleRequest(ambiguous),
           "SpamHandler 判定垃圾邮件 -> 直接删除", "Spam 排在前面");
    expect(fanFirst->handleRequest(ambiguous),
           "FanHandler 判定粉丝来信 -> 转交 CEO", "Fan 排在前面");
}

}  // namespace

int main() {
    try {
        testTextbookRouting();
        testFallsOffChain();
        testOrderChangesOwner();
        std::cout << "\n全部验证通过。\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n[FAIL] " << e.what() << '\n';
        return 1;
    }
}
