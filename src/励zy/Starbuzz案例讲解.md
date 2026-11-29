# Starbuzz——星巴兹咖啡订单系统

Starbuzz（星巴兹）是《Head First 设计模式》第 3 章用来介绍装饰者模式的咖啡订单案例。顾客先选择一种基础咖啡，再根据个人喜好添加牛奶、摩卡、豆浆或奶泡。系统需要计算整杯饮料的价格，并给出包含所有配料的完整描述。

## 一、装饰者模式的核心使用场景

当一个对象已经具备基本功能，但还需要根据实际需求为**不同对象动态附加不同的功能，而且这些功能可以自由组合、重复添加**时，就可以考虑装饰者模式。

星巴兹的基础咖啡相对稳定，配料及其组合却经常变化。同样是深焙咖啡，有的顾客不加任何配料，有的顾客加入摩卡和奶泡，还有的顾客需要双倍摩卡。我们希望这些订单都能通过相同的接口计算价格，而不必为每一种订单组合重新设计一个类。

教材中的菜单如下，金额单位为美元。

| 基础饮料 | 价格 | 配料 | 价格 |
| --- | ---: | --- | ---: |
| HouseBlend（综合咖啡） | 0.89 | Milk（牛奶） | 0.10 |
| DarkRoast（深焙咖啡） | 0.99 | Mocha（摩卡） | 0.20 |
| Decaf（低咖啡因咖啡） | 1.05 | Soy（豆浆） | 0.15 |
| Espresso（浓缩咖啡） | 1.99 | Whip（奶泡） | 0.10 |

### 为每一种组合创建子类

最直接的做法是让所有饮料继承 `Beverage`，然后为每一种配料组合创建一个子类，例如 `DarkRoastWithMocha`、`DarkRoastWithMochaAndWhip` 和 `EspressoWithMochaAndWhip`。

假设有 $n$ 种基础饮料、$m$ 种配料，每种配料只能选择加或不加，且所有组合都允许，那么就可能需要 $n\times 2^m$ 个具体饮料类。星巴兹有 4 种基础饮料和 4 种配料，仅在这种简化条件下就有 $4\times 2^4=64$ 种组合。如果允许双倍摩卡，情况会更加复杂。

这种做法还会让摩卡的价格散落在多个类中。一旦摩卡涨价，所有包含摩卡的饮料类都可能需要修改。

### 在基类中保存配料状态

另一种做法是在 `Beverage` 中保存 `milk`、`mocha`、`soy` 和 `whip` 四个布尔变量，让基类的 `cost()` 根据这些变量计算配料价格，再由各个咖啡子类加上基础价格。

这种做法避免了类爆炸，却仍然存在几个问题：新增配料需要修改 `Beverage` 的成员变量、接口和计价逻辑；以后加入不适合某些配料的饮料，也会继承相应的接口；布尔变量只能表示是否添加，不能直接表达双倍摩卡。虽然可以改用数量变量解决最后一个问题，但配料的变化仍然集中在基类中。

问题的根源是把不断变化的配料功能固定在饮料类的定义里。装饰者模式采用另一种思路：让每一种配料独立成为一个对象，再根据顾客的订单组合这些对象。

## 二、用装饰者模式构造饮料

先取出一杯 `DarkRoast`，使用 `Mocha` 装饰它，再使用 `Whip` 包装已经加了摩卡的饮料。最后调用最外层对象的 `cost()`，就可以获得整杯咖啡的价格。

此时，`Mocha` 和 `Whip` 不只是记录一种配料，它们都具有与基础咖啡相同的 `Beverage` 接口，而且内部各自持有一个 `Beverage` 对象。这个对象既可以是基础咖啡，也可以是另一个配料装饰器。

因此，无论一杯咖啡被装饰了多少次，对于客户端而言，它始终可以作为 `Beverage` 使用。同一种装饰器也可以重复添加，例如使用两个 `Mocha` 对象表示双倍摩卡。

## 三、C++ 实现

下面沿用教材中的四种角色和命名。代码使用 C++17，采用 `std::shared_ptr` 持有被包装对象。第三节和第五节的 C++ 代码块按出现顺序拼接后，就是一个完整的 `starbuzz.cpp`，无需额外的项目文件。

### 抽象组件

`Beverage` 定义所有饮料都需要提供的两个操作：`getDescription()` 返回饮料描述，`cost()` 返回饮料价格。`cost()` 是纯虚函数，由具体组件和装饰器实现。`BeveragePtr` 让基础咖啡与各种配料装饰器使用相同的指针类型。

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
#include <iostream>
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
```

</details>

虚析构函数确保通过基类指针管理派生类对象时具有正确的析构行为。这里为了与教材中的价格和接口对应，使用 `double` 表示美元；实际订单系统通常应使用整数美分或专门的十进制定点金额类型，避免浮点舍入误差。

### 具体组件

`Espresso`、`DarkRoast`、`HouseBlend` 和 `Decaf` 分别代表四种基础咖啡。它们只负责自身的描述和基础价格，不需要知道以后会添加哪些配料。

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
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
```

</details>

### 抽象装饰者

`CondimentDecorator` 继承 `Beverage`，同时通过 `BeveragePtr beverage` 持有被装饰的饮料。它将 `getDescription()` 重新声明为纯虚函数，要求具体装饰器提供包含自身配料的描述；`cost()` 则仍然是继承自 `Beverage` 的纯虚函数。

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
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
```

</details>

这里同时使用了继承和对象组合。继承 `Beverage` 是为了让装饰器能够通过饮料接口使用，而持有 `BeveragePtr` 是为了复用被包装对象的行为。将持有对象的成员统一放在抽象装饰者中，是本例的 C++ 实现选择，可以避免在每个具体装饰器中重复定义。

**继承解决类型兼容问题，组合与委托解决行为扩展问题。**

### 具体装饰者

每一种配料都是一个独立的装饰器。先看摩卡：`Mocha` 的构造函数接收内层饮料，`getDescription()` 先获得内层饮料的完整描述，再追加 `, Mocha`；`cost()` 先获得内层饮料的价格，再加上摩卡的价格。

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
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
```

</details>

`Mocha` 并不知道自己包装的是深焙咖啡、综合咖啡，还是另一层摩卡。它只知道内层对象提供 `Beverage` 接口。这就是委托（delegation）：将已有行为交给被包装对象完成，再在其基础上增加自己的行为。

其余三种配料采用同样的方式，每一种装饰器只关心自身的描述和价格。

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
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
```

</details>

## 四、对象怎样包装，价格怎样返回

以教材中一杯摩卡奶泡深焙咖啡为例，依次执行以下三行语句：

```cpp
BeveragePtr coffee = std::make_shared<DarkRoast>();
coffee = std::make_shared<Mocha>(coffee);
coffee = std::make_shared<Whip>(coffee);
```

第一行创建基础咖啡。第二行创建一个 `Mocha` 对象，让它持有原来的 `DarkRoast`，再让 `coffee` 指向这个新的外层对象。第三行以同样的方式添加奶泡。

此时一共有三个对象，而不是一个对象被反复修改。虽然 `coffee` 的指向发生了变化，原来的对象仍被外层装饰器通过共享指针持有，不会因为赋值而销毁。

当客户端调用 `coffee->cost()` 时，虚函数首先进入最外层的 `Whip::cost()`，奶泡把请求交给摩卡，摩卡再向内取得深焙咖啡的基础价格。

| 返回顺序 | 当前对象 | 计算结果 |
| --- | --- | ---: |
| 1 | `DarkRoast` | $0.99 |
| 2 | `Mocha` | $0.99 + $0.20 = $1.19 |
| 3 | `Whip` | $1.19 + $0.10 = $1.29 |

`getDescription()` 采用相同的委托方式，最终返回 `Dark Roast Coffee, Mocha, Whip`。

**函数调用由外向内，本例中价格和描述的扩展由内向外。** 客户端不需要遍历配料，也不需要逐项调用每一个对象；只需要访问最外层的 `Beverage`。一般的装饰器也可以在委托内层之前执行额外行为，并不一定都在内层返回后才处理。

## 五、三笔订单的完整实现

下面对应教材的三个测试订单：不加配料的浓缩咖啡、双倍摩卡奶泡深焙咖啡，以及豆浆摩卡奶泡综合咖啡。

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
// 客户端只依赖 Beverage，不关心具体咖啡与配料的组合。
void printOrder(const Beverage& beverage) {
    std::cout << beverage.getDescription()
              << " $" << std::fixed << std::setprecision(2)
              << beverage.cost() << '\n';
}

int main() {
    // 订单一：不添加任何配料。
    BeveragePtr beverage1 = std::make_shared<Espresso>();
    printOrder(*beverage1);

    // 订单二：深焙咖啡 + 双倍摩卡 + 奶泡。
    BeveragePtr beverage2 = std::make_shared<DarkRoast>();
    beverage2 = std::make_shared<Mocha>(beverage2);
    beverage2 = std::make_shared<Mocha>(beverage2);
    beverage2 = std::make_shared<Whip>(beverage2);
    printOrder(*beverage2);

    // 订单三：综合咖啡 + 豆浆 + 摩卡 + 奶泡。
    BeveragePtr beverage3 = std::make_shared<HouseBlend>();
    beverage3 = std::make_shared<Soy>(beverage3);
    beverage3 = std::make_shared<Mocha>(beverage3);
    beverage3 = std::make_shared<Whip>(beverage3);
    printOrder(*beverage3);

    return 0;
}
```

</details>

将第三节和第五节的 C++ 代码块依次拼接为 `starbuzz.cpp`（第四节的三行演示语句不需要拼入），使用以下命令编译运行：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic starbuzz.cpp -o starbuzz
./starbuzz
```

运行结果：

```text
Espresso $1.99
Dark Roast Coffee, Mocha, Mocha, Whip $1.49
House Blend Coffee, Soy, Mocha, Whip $1.34
```

第二笔订单的两个 `Mocha` 是两个独立的对象，分别增加 0.20 美元，所以双倍摩卡不需要一个名为 `DoubleMocha` 的类。第三笔订单则表明，相同的装饰器可以用于另一种基础咖啡。

在实际点单系统中，是否创建某一层装饰器可以由顾客的输入决定。例如，顾客每选择一次摩卡，程序就在当前饮料外面增加一层 `Mocha`。这就是运行时组合：预先定义好单个功能的实现，具体对象的组合在程序运行时决定。

## 六、顺序、重复与功能扩展

### 函数复合

把每一种配料的计价操作视为一个函数。设基础咖啡的价格为 $x$，摩卡和奶泡分别对应 $M(x)=x+0.20$ 和 $W(x)=x+0.10$。一杯摩卡奶泡深焙咖啡的价格为

$$
W(M(0.99))=(0.99+0.20)+0.10=1.29.
$$

最外层的奶泡装饰器对应 $W$，而最内层的深焙咖啡提供初始值。

### 交换与重复

在星巴兹的简化计价规则中，所有配料都增加固定的金额，因此交换摩卡和奶泡的包装顺序不会改变数学上的总价。不过描述字符串的顺序会改变，装饰者模式本身并不保证所有行为都可以交换。

重复添加摩卡则会继续增加价格：$M(M(x))=x+0.40$，不同于 $M(x)=x+0.20$。装饰器的重复使用是否产生新效果，取决于它自身的行为。

### 新增配料

假设星巴兹新增焦糖配料，只需新增一个继承 `CondimentDecorator` 的 `Caramel`，在原有描述后追加焦糖名称，并在原有价格上增加焦糖的费用。`DarkRoast`、`Espresso` 以及已有的 `Mocha` 等类都不需要修改。负责创建订单的客户端需要增加选择焦糖的入口，但通用的 `printOrder()` 无需改变。

如果新增的是一种基础咖啡，也只需实现一个新的 `Beverage` 子类，已有配料就可以继续包装它。这体现了开放—关闭原则：在已有接口和计价模型允许的扩展范围内，对扩展开放，对修改关闭。

## 七、总结：什么时候应该使用装饰者模式？

星巴兹案例中，稳定的部分是饮料接口，变化的部分是配料以及配料的组合。装饰者模式把每一种变化独立封装为一个对象，再通过共同的接口将这些对象组合起来。

- **抽象组件 `Beverage`**：定义统一的描述和计价接口。
- **具体组件 `DarkRoast` 等**：提供基础行为。
- **抽象装饰者 `CondimentDecorator`**：既是一种 `Beverage`，又持有一个 `Beverage`。
- **具体装饰者 `Mocha`、`Whip` 等**：通过委托保留内层行为，同时增加自己的功能。

当功能可以独立增加、组合方式较多、不同对象需要不同的附加功能，并且希望客户端通过同一个接口使用包装前后的对象时，装饰者模式通常很合适。
这种模式也有代价：每增加一层装饰就多一个对象，调用链变长，调试时需要理解各层之间的关系；如果客户端依赖某个具体咖啡的专有接口，包装后也不能直接通过 `Beverage` 使用该接口。对于只有固定价格和数量的简单点单系统，使用配料列表也可能足够，不必为了使用模式而增加抽象层。

**装饰者模式的核心不是为每种新功能创建一种新的完整对象类型，而是在保持共同接口的前提下，通过对象包装与委托，为已有对象动态附加职责。**

---

参考资料：《Head First 设计模式》第 3 章“装饰者模式”。本文的 C++ 实现为基于教材案例重新编写的版本。
