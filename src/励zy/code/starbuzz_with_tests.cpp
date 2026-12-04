#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

// 基类：所有基底咖啡和调料的共同接口
class Beverage {
public:
    virtual ~Beverage() = default;

    virtual std::string getDescription() const { return description; }
    virtual double cost() const = 0;

protected:
    std::string description = "Unknown Beverage";
};

using BeveragePtr = std::shared_ptr<Beverage>;

//基底咖啡1
class Espresso : public Beverage {
public:
    Espresso() { description = "Espresso"; }
    double cost() const override { return 1.99; }
};

//基底咖啡2、3、4
class HouseBlend : public Beverage {
public:
    HouseBlend() { description = "House Blend Coffee"; }
    double cost() const override { return .89; }
};

class DarkRoast : public Beverage {
public:
    DarkRoast() { description = "Dark Roast Coffee"; }
    double cost() const override { return .99; }
};

class Decaf : public Beverage {
public:
    Decaf() { description = "Decaf Coffee"; }
    double cost() const override { return 1.05; }
};

// 所有调料都必须重新实现 getDescription()，
//实际上，调料类的 getDescription() 是对被装饰者的 getDescription() 的扩展。
class CondimentDecorator : public Beverage {
public:
    std::string getDescription() const override = 0;

protected:
    explicit CondimentDecorator(BeveragePtr beverage) : beverage(std::move(beverage)) {}

    const BeveragePtr beverage; //所有调料都组合了一个 Beverage 对象
};

//调料1 
class Mocha : public CondimentDecorator {
public:
    explicit Mocha(BeveragePtr beverage) : CondimentDecorator(std::move(beverage)) {}

    //描述 = 被装饰者的描述 + 自己的名字
    std::string getDescription() const override {
        return beverage->getDescription() + ", Mocha";
    }
    //价格 = 被装饰者的价格 + 自己的价格
    double cost() const override { return .20 + beverage->cost(); }
};

//调料2、3、4
class Milk : public CondimentDecorator {
public:
    explicit Milk(BeveragePtr beverage) : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Milk";
    }
    double cost() const override { return .10 + beverage->cost(); }
};

class Soy : public CondimentDecorator {
public:
    explicit Soy(BeveragePtr beverage) : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Soy";
    }
    double cost() const override { return .15 + beverage->cost(); }
};

class Whip : public CondimentDecorator {
public:
    explicit Whip(BeveragePtr beverage) : CondimentDecorator(std::move(beverage)) {}

    std::string getDescription() const override {
        return beverage->getDescription() + ", Whip";
    }
    double cost() const override { return .10 + beverage->cost(); }
};

// ---------------------------------------------------------------- 测试
// 格式化成 "$1.99" 的样子，好和书上终端输出逐字对照。
std::string price(double value) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "$%.2f", value);
    return buffer;
}

int failures = 0;

// 打印这一杯咖啡，并和书上的输出比对。
void check(const BeveragePtr& beverage, const std::string& expected) {
    std::string actual = beverage->getDescription() + " " + price(beverage->cost());
    std::cout << actual << '\n';
    if (actual != expected) {
        std::cout << "    ^ 与书上不一致，应为：" << expected << '\n';
        ++failures;
    }
}

int main() {
    // 订一杯奶泡+摩卡+深焙咖啡
    BeveragePtr beverage2 = std::make_shared<DarkRoast>();//价格 = 0.99
    beverage2 = std::make_shared<Mocha>(beverage2);//价格 = 0.99 + 0.20
    beverage2 = std::make_shared<Whip>(beverage2);//价格 = 0.99 + 0.20 + 0.10 = 1.29
    check(beverage2, "Dark Roast Coffee, Mocha, Whip $1.29");

    // 订一杯 Espresso，不需要调料
    BeveragePtr beverage = std::make_shared<Espresso>();
    check(beverage, "Espresso $1.99");

    // 综合咖啡 + 豆浆 + 摩卡 + 奶泡
    BeveragePtr beverage3 = std::make_shared<HouseBlend>();
    beverage3 = std::make_shared<Soy>(beverage3);
    beverage3 = std::make_shared<Mocha>(beverage3);
    beverage3 = std::make_shared<Whip>(beverage3);
    check(beverage3, "House Blend Coffee, Soy, Mocha, Whip $1.34");

    // 书上是 Java，靠 GC 回收；这里用 shared_ptr，离开作用域自动释放整条链。
    std::cout << "\n与书上 pp.99 终端输出一致：" << (3 - failures) << "/3\n";
    return failures;
}
