# GameUI 责任链案例

用 C++ 实现游戏界面的 Esc 分发：弹窗、背包、暂停菜单和游戏依次判断，找到能够处理这次按键的对象后停止传递。

## 文件夹结构

| 文件或目录 | 内容 |
| --- | --- |
| [GameUI责任链案例.pptx](GameUI责任链案例.pptx) | 8 页课堂演示文稿，主讲约 6～8 分钟 |
| [GameUI案例讲解.md](GameUI案例讲解.md) | 与 PPT 的 8 页逐页对应的讲解、配图和代码 |
| [GameUIVisualizer.exe](GameUIVisualizer.exe) | Windows 交互演示，双击即可运行 |
| [CMakeLists.txt](CMakeLists.txt) | C++17 构建与测试入口 |
| [src/](src/) | 责任链、界面状态、窗口绘制和测试源码 |
| [pictures/code/](pictures/code/) | PPT 使用的 3 张 macOS 风格代码图 |
| [pictures/diagrams/](pictures/diagrams/) | PPT 使用的 4 张结构图及[可编辑的 draw.io 图稿](pictures/diagrams/GameUI.drawio) |
| [pictures/results/](pictures/results/) | PPT 使用的 4 张游戏画面 |

## 交互演示

双击 `GameUIVisualizer.exe`，选择“弹窗与背包”。按一次 Esc，弹窗关闭而背包保留；再按一次，背包关闭，回到游戏。也可以点击窗口下方的“Esc”按钮。

勾选“调用记录”可查看按键经过了哪些处理者。第 8 页的地图扩展可选择“地图”，再按 Esc 关闭。程序内其他对照开关用于自行探索，不属于这 8 页 PPT 的主讲内容。

## 源码入口

| 内容 | 文件 |
| --- | --- |
| 集中判断的起点 | [Baseline.h](src/Baseline.h) |
| 抽象处理者、连接后继与请求分发 | [Handler.h](src/Handler.h)、[Handler.cpp](src/Handler.cpp) |
| 具体处理者与 PPT 中的组链函数 | [Handlers.h](src/Handlers.h)、[Handlers.cpp](src/Handlers.cpp) |
| 按键、界面状态与链顺序 | [Model.h](src/Model.h)、[Model.cpp](src/Model.cpp) |
| Windows 窗口与游戏画面绘制 | [Visualizer.cpp](src/Visualizer.cpp)、[VisualizerView.h](src/VisualizerView.h) |
| 场景、控制台入口与行为测试 | [Experiments.cpp](src/Experiments.cpp)、[main.cpp](src/main.cpp)、[Tests.cpp](src/Tests.cpp) |

## 编译和运行

直接使用交付的演示程序无需编译。修改源码后，可在本目录用 CMake 和支持 C++17 的编译器重新构建；图形界面使用 Windows 自带的 Win32 / GDI+。

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

新生成的 `GameUIVisualizer.exe` 和控制台 `GameUI.exe` 位于 `build/`，使用 Visual Studio 等多配置生成器时位于 `build/Release/`。

案例结构参考《Head First 设计模式》附录 A 的责任链模式。合并演示文稿时以当前 PPT 为准，保留副本后再修改指定页面。
