#include <iostream>
#include <cmath>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

// 抽象组件：所有饮料和配料的共同接口。
class Beverage {
public:
    virtual ~Beverage() = default;

    virtual std::string getDescription() const {
        return description;
    }

    virtual double cost() const = 0;

protected:
    std::string description = "Unknown Beverage";
};

using BeveragePtr = std::shared_ptr<Beverage>;

class Espresso : public Beverage {
public:
    Espresso() { description = "Espresso"; }
    double cost() const override { return 1.99; }
};

class DarkRoast : public Beverage {
public:
    DarkRoast() { description = "Dark Roast Coffee"; }
    double cost() const override { return 0.99; }
};

class HouseBlend : public Beverage {
public:
    HouseBlend() { description = "House Blend Coffee"; }
    double cost() const override { return 0.89; }
};

class Decaf : public Beverage {
public:
    Decaf() { description = "Decaf Coffee"; }
    double cost() const override { return 1.05; }
};

class CondimentDecorator : public Beverage {
public:
    std::string getDescription() const override = 0;

protected:
    explicit CondimentDecorator(BeveragePtr beverage)
        : beverage(std::move(beverage)) {
        if (!this->beverage) {
            throw std::invalid_argument("Beverage must not be null");
        }
    }

    // 被包装的对象既可以是基础咖啡，也可以是另一个装饰器。
    const BeveragePtr beverage;
};

class Mocha : public CondimentDecorator {
public:
    explicit Mocha(BeveragePtr beverage)
        : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Mocha";
    }

    double cost() const override {
        return beverage->cost() + 0.20;
    }
};

class Milk : public CondimentDecorator {
public:
    explicit Milk(BeveragePtr beverage)
        : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Milk";
    }

    double cost() const override {
        return beverage->cost() + 0.10;
    }
};

class Soy : public CondimentDecorator {
public:
    explicit Soy(BeveragePtr beverage)
        : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Soy";
    }

    double cost() const override {
        return beverage->cost() + 0.15;
    }
};

class Whip : public CondimentDecorator {
public:
    explicit Whip(BeveragePtr beverage)
        : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Whip";
    }

    double cost() const override {
        return beverage->cost() + 0.10;
    }
};

// 客户端只依赖 Beverage，不关心具体咖啡与配料的组合。
void printOrder(const Beverage& beverage) {
    std::cout << beverage.getDescription()
              << " $" << std::fixed << std::setprecision(2)
              << beverage.cost() << '\n';
}

// 自动检查描述与价格。浮点价格使用误差容限，避免直接用 == 比较。
// 使用异常而非 assert，即使编译时定义 NDEBUG，检查仍然有效。
void checkOrder(const Beverage& beverage, const std::string& expectedDescription,
                double expectedCost) {
    printOrder(beverage);
    if (beverage.getDescription() != expectedDescription ||
        !(std::abs(beverage.cost() - expectedCost) < 1e-9)) {
        throw std::runtime_error("Order check failed: " + expectedDescription);
    }
}

void textbookOrders() {
    std::cout << "=== Textbook orders ===\n";
    // 订单一：不添加任何配料。
    BeveragePtr beverage1 = std::make_shared<Espresso>();
    checkOrder(*beverage1, "Espresso", 1.99);

    // 订单二：深焙咖啡 + 双倍摩卡 + 奶泡。
    BeveragePtr beverage2 = std::make_shared<DarkRoast>();
    beverage2 = std::make_shared<Mocha>(beverage2);
    beverage2 = std::make_shared<Mocha>(beverage2);
    beverage2 = std::make_shared<Whip>(beverage2);
    checkOrder(*beverage2, "Dark Roast Coffee, Mocha, Mocha, Whip", 1.49);

    // 订单三：综合咖啡 + 豆浆 + 摩卡 + 奶泡。
    BeveragePtr beverage3 = std::make_shared<HouseBlend>();
    beverage3 = std::make_shared<Soy>(beverage3);
    beverage3 = std::make_shared<Mocha>(beverage3);
    beverage3 = std::make_shared<Whip>(beverage3);
    checkOrder(*beverage3, "House Blend Coffee, Soy, Mocha, Whip", 1.34);

}

// 实验一：运行时逐层包装，并检查原始对象不被修改。
void testDynamicWrapping() {
    std::cout << "\n=== Test 1: Dynamic wrapping ===\n";
    BeveragePtr coffee = std::make_shared<DarkRoast>();
    BeveragePtr original = coffee;
    checkOrder(*coffee, "Dark Roast Coffee", 0.99);

    coffee = std::make_shared<Mocha>(coffee);
    checkOrder(*coffee, "Dark Roast Coffee, Mocha", 1.19);

    coffee = std::make_shared<Whip>(coffee);
    checkOrder(*coffee, "Dark Roast Coffee, Mocha, Whip", 1.29);

    std::cout << "Original beverage: ";
    checkOrder(*original, "Dark Roast Coffee", 0.99);
    std::cout << "[PASS] Dynamic wrapping\n";
}

// 实验二：同一种装饰者可以重复使用，不需要 DoubleMocha 等新类。
void testRepeatedDecoration() {
    std::cout << "\n=== Test 2: Repeated decoration ===\n";
    BeveragePtr coffee = std::make_shared<DarkRoast>();
    std::string expectedDescription = "Dark Roast Coffee";
    checkOrder(*coffee, expectedDescription, 0.99);

    for (int i = 1; i <= 3; ++i) {
        coffee = std::make_shared<Mocha>(coffee);
        expectedDescription += ", Mocha";
        checkOrder(*coffee, expectedDescription, 0.99 + i * 0.20);
    }
    std::cout << "[PASS] Repeated decoration\n";
}

// 实验三：交换装饰顺序。本例固定金额加法的总价相同，但描述顺序不同。
void testDecorationOrder() {
    std::cout << "\n=== Test 3: Decoration order ===\n";
    BeveragePtr coffee1 = std::make_shared<DarkRoast>();
    coffee1 = std::make_shared<Mocha>(coffee1);
    coffee1 = std::make_shared<Whip>(coffee1);

    BeveragePtr coffee2 = std::make_shared<DarkRoast>();
    coffee2 = std::make_shared<Whip>(coffee2);
    coffee2 = std::make_shared<Mocha>(coffee2);

    checkOrder(*coffee1, "Dark Roast Coffee, Mocha, Whip", 1.29);
    checkOrder(*coffee2, "Dark Roast Coffee, Whip, Mocha", 1.29);

    if (!(std::abs(coffee1->cost() - coffee2->cost()) < 1e-9) ||
        coffee1->getDescription() == coffee2->getDescription()) {
        throw std::runtime_error("Decoration order check failed");
    }
    std::cout << "[PASS] Decoration order\n";
}

int main() {
    try {
        textbookOrders();
        testDynamicWrapping();
        testRepeatedDecoration();
        testDecorationOrder();
        std::cout << "\nAll tests passed.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "[FAIL] " << e.what() << '\n';
        return 1;
    }
}
