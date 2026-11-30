# GameUI——游戏界面的按键分发

GameUI 把《Head First 设计模式》中的责任链用于游戏界面：多个界面都可能响应 Esc，但这一次按键应当交给谁？下面按 [PPT](GameUI责任链案例.pptx) 的 8 页展开，图和代码与页面一一对应。

## 第 1 页｜责任链案例：游戏里的 Esc

玩家打开背包，又弹出了确认窗口。此时按 Esc，应该先关闭最上层的弹窗，让背包继续显示；再按一次 Esc，才关闭背包。虽然两次按下的是同一个键，处理它的界面却不同。

![按键前：确认弹窗盖在背包上](pictures/results/01-dialog-before.png)

![按一次 Esc 后：弹窗关闭，背包保留](pictures/results/01-dialog-after.png)

这个例子要解决的是**一次输入怎样找到合适的处理者**。界面的先后关系决定检查顺序，界面的当前状态决定谁真正处理这次输入。

## 第 2 页｜先用一个函数集中判断

最直接的写法是把判断集中在一个函数里：如果弹窗开着，就关闭弹窗；否则检查背包；再否则检查暂停菜单；如果这些界面都没打开，就进入暂停。

![一个函数集中判断四种界面](pictures/code/baseline_core.png)

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
// 集中判断：一个函数处理全部界面
inline bool handleDirectly(const KeyEvent& event,
    UIState& state) {
    if (event.key != Key::Escape) return false;
    if (state.dialogOpen)         state.dialogOpen = false;
    else if (state.inventoryOpen) state.inventoryOpen = false;
    else if (state.pauseOpen)     state.pauseOpen = false;
    else                         state.pauseOpen = true;
    return true;
}
```

</details>

`event` 表示本次按键，`state` 保存各个界面的开关状态。`if / else if` 保证一次只执行一个分支，因此这段代码能够正确完成前一页的效果。完整实现见 [Baseline.h](src/Baseline.h)。

只有几种固定界面时，这样写就足够。之后每增加一种界面，都需要回到这个函数添加判断；想调整优先级，也要调整分支位置。责任链把各个界面的处理逻辑拆到独立对象里，再通过连接顺序安排优先级。

## 第 3 页｜责任链：两次 Esc 的传递过程

本例把对象按“弹窗 → 背包 → 暂停菜单 → 游戏”的顺序连起来。收到按键后，每个对象只决定两件事：自己能不能处理；处理不了时，交给谁。

![两次 Esc 分别在 Dialog 和 Inventory 处完成处理](pictures/diagrams/route-flow.png)

第一次 Esc 从弹窗处理者开始。弹窗开着，它关闭弹窗并结束传递，后面的背包处理者不会收到这次按键。

第二次 Esc **仍然从链头开始**。这次弹窗已经关闭，弹窗处理者把请求交给背包处理者；背包开着，于是背包处理者关闭背包并结束传递。

两次请求使用相同的检查顺序，界面状态不同，所以找到的处理者不同。这里采用教材所示的“自己处理，或者交给后继”的形式；到链尾仍无人处理时，返回未处理。

## 第 4 页｜每种界面对应一个处理者类

要让不同对象用同一种方式接收和转交请求，先定义抽象处理者 `Handler`。它声明共同的 `handleRequest()` 接口，并持有一个后继 `successor_`。

![Handler 与四种具体处理者的类图](pictures/diagrams/class-diagram.png)

类图中的具体处理者对应游戏里的四种职责：

| 类 | 在本例中负责什么 |
| --- | --- |
| `DialogHandler` | 弹窗打开时，按 Esc 关闭弹窗 |
| `InventoryHandler` | 背包打开时，按 Esc 关闭背包 |
| `PauseHandler` | 暂停菜单打开时，按 Esc 恢复游戏 |
| `GameHandler` | 前面的界面都未处理 Esc 时，打开暂停菜单 |

空心三角指向 `Handler`，表示各个具体处理者**继承**同一个抽象类。通过 `Handler` 指针调用虚函数，实际执行的是相应子类的实现。

弧形箭头表示 `Handler` **持有另一个 Handler 作为后继**。后继可能是背包处理者，也可能是暂停处理者；当前对象通过共同接口向它转交请求。这里画的是类之间的关系，具体对象怎样连起来放在第 6 页。

类声明见 [Handler.h](src/Handler.h) 和 [Handlers.h](src/Handlers.h)。

## 第 5 页｜弹窗处理者：两次 Esc，两个分支

以弹窗处理者为例，`handleRequest()` 先检查是否按下 Esc，以及弹窗是否打开。满足条件就关闭弹窗并返回；否则调用后继的同名函数。

![DialogHandler 自己处理或者交给后继](pictures/code/dialog_core.png)

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
// DialogHandler 继承 Handler，负责确认弹窗
bool DialogHandler::handleRequest(const KeyEvent& event,
    UIState& state, DispatchReport& report) {
    if (event.key == Key::Escape && state.dialogOpen) {
        state.dialogOpen = false;
        return true;
    }
    if (successor_) {
        return successor_->handleRequest(event, state, report);
    }
    return false;
}
```

</details>

第一次 Esc 进入第一个分支：`dialogOpen` 是 `true`，将它改为 `false`，随后 `return true`。函数已经返回，所以不会再调用后继。

第二次 Esc 时，`dialogOpen` 已经是 `false`，于是走到 `successor_->handleRequest(...)`。同一次按键和同一份界面状态被交给后继，后继的处理结果再返回给调用者。没有后继时，`return false` 表示这次请求未被处理。

图中省略了调用记录语句；`report` 用于展示访问过程，不负责决定转交。可运行的完整函数见 [Handlers.cpp](src/Handlers.cpp)。

## 第 6 页｜把对象接成链，只向链头发送

类图描述有哪些类型，这一页创建实际对象，并把它们连起来。四个对象共用 `Handler` 接口，但各自保留自己的处理逻辑。

![dialog、inventory、pause 和 game 组成对象链](pictures/diagrams/assembly-chain.png)

![创建对象、连接后继，并从 dialog 发出请求](pictures/code/chain_core.png)

<details>
<summary>展开并复制 C++ 代码</summary>

```cpp
bool handleGameUI(const KeyEvent& event, UIState& state,
    DispatchReport& report) {
    auto dialog = std::make_unique<DialogHandler>();
    auto inventory = std::make_unique<InventoryHandler>();
    auto pause = std::make_unique<PauseHandler>();
    auto game = std::make_unique<GameHandler>();
    pause->setSuccessor(std::move(game));
    inventory->setSuccessor(std::move(pause));
    dialog->setSuccessor(std::move(inventory));
    return dialog->handleRequest(event, state, report);
}
```

</details>

前四行创建对象；中间三行连接后继；最后一行把请求发给链头 `dialog`。发送方不需要判断最终由弹窗、背包还是其他界面处理。

这里可以类比单链表：对象相当于结点，`successor_` 相当于指向下一个结点的指针。责任链还规定了每个结点收到请求后的行为——能处理就处理，否则转交。

`std::unique_ptr` 管理对象的生命周期，`std::move` 把后继对象的所有权交给前一个对象。代码从尾部向前连接，是为了在移动一个指针之前，先把它后面的部分接好。请求发送时仍然从头向后传递。

完整组链函数见 [Handlers.cpp](src/Handlers.cpp)；设置后继的实现见 [Handler.cpp](src/Handler.cpp)。

## 第 7 页｜运行演示：连续按两次 Esc

现在把前面的结构和代码放回实际画面。从“弹窗与背包都打开”的状态出发，连续按两次 Esc：

| 时刻 | 按键经过的处理者 | 画面变化 |
| --- | --- | --- |
| 初始状态 | 尚未发送 | 弹窗盖在背包上 |
| 第 1 次 Esc | Dialog 处理 | 弹窗关闭，背包保留 |
| 第 2 次 Esc | Dialog 转交 → Inventory 处理 | 背包关闭，回到游戏 |

![第二次 Esc 后：背包关闭，回到游戏](pictures/results/09-sequence-2-after.png)

初始画面和第一次按键后的画面见第 1 节；PPT 第 7 页把这三个状态并排展示。第一次只访问一个处理者，第二次访问两个处理者，已经处理成功的请求都不会再传到暂停菜单和游戏处理者。

双击 [GameUIVisualizer.exe](GameUIVisualizer.exe)，选择“弹窗与背包”即可复现。勾选“调用记录”可以观察上述路径。两次输入的结果说明：**连接顺序给出优先级，当前状态决定这一次由谁处理。**

## 第 8 页｜加入地图后，哪些代码要改？

现在增加地图界面。地图打开时，按 Esc 应当关闭地图；地图关闭时，地图处理者继续把请求交给后继。

![新增的地图界面](pictures/results/map-window.png)

新增 `MapHandler`，让它继承 `Handler`，在自己的 `handleRequest()` 中判断 `state.mapOpen`，并沿用“自己处理或转交”的规则。然后把它接到背包与暂停菜单之间：

`Dialog → Inventory → Map → Pause → Game`

![加入地图前后的责任链顺序](pictures/diagrams/extension-diff.png)

本例具体需要修改三处：

| 位置 | 改动 |
| --- | --- |
| [Handlers.h](src/Handlers.h)、[Handlers.cpp](src/Handlers.cpp) | 增加 `MapHandler` 的声明与实现 |
| [Model.h](src/Model.h)、[Handlers.cpp](src/Handlers.cpp) | 增加地图类型，并在 `makeHandler()` 中注册创建方式 |
| [Model.cpp](src/Model.cpp) | 用 `mapOrder()` 指定加入地图后的链顺序 |

原有的 `DialogHandler`、`InventoryHandler`、`PauseHandler` 和 `GameHandler` 的处理逻辑可以保留。新增界面的状态和绘制也要实现；责任链让新增处理逻辑集中在新处理者中，并通过组链接入。

PPT 用“链表插入新结点”作类比：新对象只需接入相邻位置，就能参与请求传递。但整个功能仍需要新类、类型注册和链配置，不能理解为整个项目只改一行。

这种拆分适合处理者会增加、组合或调整顺序的情况。代价是类和对象更多，而且顺序必须符合界面的优先级；只有少量固定分支时，第 2 页的集中判断仍然很合适。

沿长度为 `n` 的链查找处理者，最多访问 `n` 个对象；这段递归转交的时间和调用栈空间最坏都是 `O(n)`。这是对传递过程的分析，演示程序每次还会重新创建对象；实际项目可以在界面初始化或配置变化时组链，再复用它。责任链在这里改善的是职责划分和扩展方式。
