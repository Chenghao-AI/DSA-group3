#include <algorithm>
#include <array>
#include <cassert>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <optional>
#include <utility>

namespace {

constexpr int orderCount = 100;

// 统计演示对象的生命周期，所有计数字段都以对象个数为单位。
struct LifetimeStats {
    int created = 0;
    int alive = 0;
    int peak = 0;

    void recordConstruction() {
        ++created;
        ++alive;
        peak = std::max(peak, alive);
    }

    void print(const char* label) const {
        std::cout << label << ": created=" << created << ", alive=" << alive
                  << ", peak=" << peak << '\n';
    }
};

class Beverage {
public:
    Beverage(const Beverage&) = delete;
    Beverage& operator=(const Beverage&) = delete;
    virtual ~Beverage() { --stats_.alive; }
    virtual int costInCents() const = 0;

protected:
    explicit Beverage(LifetimeStats& stats) : stats_(stats) {
        stats_.recordConstruction();
    }

private:
    LifetimeStats& stats_;
};

class DarkRoast : public Beverage {
public:
    explicit DarkRoast(LifetimeStats& stats) : Beverage(stats) {}
    int costInCents() const override { return 99; }
};

class Mocha final : public Beverage {
public:
    Mocha(LifetimeStats& stats, std::shared_ptr<Beverage> wrapped)
        : Beverage(stats), wrapped_(std::move(wrapped)) {}

    int costInCents() const override { return wrapped_->costInCents() + 20; }

private:
    std::shared_ptr<Beverage> wrapped_;
};

template <typename Base>
class StaticMocha : public Base {
public:
    using Base::Base;

    int costInCents() const override {
        return Base::costInCents() + 20;
    }
};

std::shared_ptr<Beverage> makeDoubleMocha(LifetimeStats& stats) {
    auto coffee = std::make_shared<DarkRoast>(stats);
    auto singleMocha = std::make_shared<Mocha>(stats, coffee);
    return std::make_shared<Mocha>(stats, singleMocha);
}

void demonstrateDecorator() {
    [[maybe_unused]] constexpr int objectsPerOrder = 3;
    std::cout << "=== Decorator ===\n";

    LifetimeStats serial;
    for (int orderNumber = 0; orderNumber < orderCount; ++orderNumber) {
        std::shared_ptr<Beverage> order = makeDoubleMocha(serial);
        assert(order->costInCents() == 139);
    }
    assert(serial.created == orderCount * objectsPerOrder);
    assert(serial.alive == 0 && serial.peak == objectsPerOrder);
    serial.print("100 orders, one at a time");

    LifetimeStats retained;
    {
        std::array<std::shared_ptr<Beverage>, orderCount> orders;
        for (auto& order : orders) {
            order = makeDoubleMocha(retained);
        }
        assert(retained.alive == orderCount * objectsPerOrder);
        retained.print("100 orders, all retained");
    }
    assert(retained.alive == 0);
    retained.print("After releasing all orders");
}

void demonstrateSharedLifetime() {
    std::cout << "\n=== Shared ownership ===\n";
    LifetimeStats stats;
    auto coffee = std::make_shared<DarkRoast>(stats);
    auto single = std::make_shared<Mocha>(stats, coffee);
    auto order = std::make_shared<Mocha>(stats, single);

    // 深焙咖啡从此只由内层 Mocha 持有，便于单独观察 single 的作用。
    coffee.reset();
    assert(stats.alive == 3 && order->costInCents() == 139);
    stats.print("Keep inner Mocha");

    order.reset();
    assert(stats.alive == 2 && single->costInCents() == 119);
    stats.print("After order.reset()");

    single.reset();
    assert(stats.alive == 0);
    stats.print("After single.reset()");
}

void demonstrateStaticDecorator() {
    using DoubleMocha = StaticMocha<StaticMocha<DarkRoast>>;
    std::cout << "\n=== Static decorator ===\n";

    LifetimeStats dynamicStats;
    LifetimeStats staticStats;
    {
        const auto dynamicOrder = makeDoubleMocha(dynamicStats);
        const std::shared_ptr<Beverage> staticOrder = std::make_shared<DoubleMocha>(staticStats);
        const int dynamicPrice = dynamicOrder->costInCents();
        const int staticPrice = staticOrder->costInCents();

        assert(dynamicPrice == 139 && staticPrice == dynamicPrice);
        assert(dynamicStats.alive == 3 && staticStats.alive == 1);
        std::cout << "Dynamic double mocha: " << dynamicPrice
                  << " cents, complete objects=" << dynamicStats.alive << '\n';
        std::cout << "Static double mocha: " << staticPrice
                  << " cents, complete objects=" << staticStats.alive << '\n';
    }
    assert(dynamicStats.alive == 0 && staticStats.alive == 0);
}

void demonstrateRecipeSharing() {
    std::cout << "\n=== Shared recipe layers ===\n";
    for (const bool shareInnerMocha : {false, true}) {
        LifetimeStats stats;
        std::shared_ptr<Beverage> common = std::make_shared<DarkRoast>(stats);
        if (shareInnerMocha) {
            common = std::make_shared<Mocha>(stats, std::move(common));
        }

        // 每单保留自己的外层，公共层只保存配方行为。
        std::array<std::shared_ptr<Beverage>, orderCount> orders;
        for (auto& order : orders) {
            auto inner = shareInnerMocha ? common : std::make_shared<Mocha>(stats, common);
            order = std::make_shared<Mocha>(stats, std::move(inner));
            assert(order->costInCents() == 139);
        }

        [[maybe_unused]] const int expected = shareInnerMocha ? orderCount + 2 : 2 * orderCount + 1;
        assert(stats.created == expected && stats.alive == expected && stats.peak == expected);
        stats.print(shareInnerMocha ? "Share inner Mocha" : "Share only DarkRoast");
        common.reset();
        orders.fill(nullptr);
        assert(stats.alive == 0);
    }
}

enum class MailKind { spam, fan, complaint, newLocation, other };

class Handler {
public:
    Handler(LifetimeStats& stats, MailKind kind, std::shared_ptr<Handler> next = nullptr)
        : stats_(stats), kind_(kind), next_(std::move(next)) {
        stats_.recordConstruction();
    }

    Handler(const Handler&) = delete;
    Handler& operator=(const Handler&) = delete;
    ~Handler() { --stats_.alive; }

    std::optional<MailKind> handle(std::initializer_list<MailKind> kinds, int& visited) const {
        ++visited;
        if (std::find(kinds.begin(), kinds.end(), kind_) != kinds.end()) {
            return kind_;
        }
        return next_ ? next_->handle(kinds, visited) : std::nullopt;
    }

private:
    LifetimeStats& stats_;
    MailKind kind_;
    std::shared_ptr<Handler> next_;
};

void demonstrateChain() {
    std::cout << "\n=== Chain of Responsibility ===\n";
    LifetimeStats stats;
    {
        auto newLocation = std::make_shared<Handler>(stats, MailKind::newLocation);
        auto complaint = std::make_shared<Handler>(stats, MailKind::complaint, std::move(newLocation));
        auto fan = std::make_shared<Handler>(stats, MailKind::fan, std::move(complaint));
        auto spam = std::make_shared<Handler>(stats, MailKind::spam, std::move(fan));
        stats.print("Chain built once");

        struct MailCase {
            MailKind kind;
            const char* label;
            int expectedVisits;
            bool expectedHandled;
        };
        constexpr MailCase cases[] = {
            {MailKind::spam, "Spam", 1, true},
            {MailKind::complaint, "Complaint", 3, true},
            {MailKind::other, "Other mail", 4, false},
        };

        for (const auto& mail : cases) {
            int visited = 0;
            const bool handled = spam->handle({mail.kind}, visited).has_value();
            assert(visited == mail.expectedVisits && handled == mail.expectedHandled);
            assert(stats.created == 4 && stats.alive == 4);
            std::cout << mail.label << ": visited=" << visited
                      << ", handled=" << (handled ? "yes" : "no")
                      << ", handlers alive=" << stats.alive << '\n';
        }
    }
    assert(stats.alive == 0 && stats.peak == 4);
    stats.print("After releasing the chain");
}

void demonstrateChainPriority() {
    std::cout << "\n=== Overlapping rules ===\n";
    const auto kinds = {MailKind::spam, MailKind::complaint};
    for (const auto first : kinds) {
        const bool spamFirst = first == MailKind::spam;
        const auto second = spamFirst ? MailKind::complaint : MailKind::spam;
        LifetimeStats stats;
        const auto next = std::make_shared<Handler>(stats, second);
        const auto head = std::make_shared<Handler>(stats, first, next);
        int visited = 0;
        const auto matched = head->handle(kinds, visited).value();
        assert(matched == first && visited == 1 && stats.alive == 2);
        const char* matchedName = matched == MailKind::spam ? "spam" : "complaint";
        std::cout << (spamFirst ? "Spam -> Complaint" : "Complaint -> Spam")
                  << ": matched=" << matchedName << ", visited=" << visited << '\n';
    }
}

} // namespace

int main() {
    demonstrateDecorator();
    demonstrateSharedLifetime();
    demonstrateStaticDecorator();
    demonstrateRecipeSharing();
    demonstrateChain();
    demonstrateChainPriority();
}
