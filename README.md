# Monopoly

一个基于 C++11 的本地双人回合制游戏。Windows 图形客户端和跨平台命令行客户端使用同一套游戏规则。当前版本支持本地对局，尚未实现网络传输。

## 快速开始

在项目根目录使用 CMake 3.16 或更高版本构建。以下命令只需要 C++ 编译器和 CMake，无须 EasyX、窗口或图片。

```sh
cmake -S . -B build -DBUILD_EASYX_CLIENT=OFF -DBUILD_TESTING=ON
cmake --build build --config Debug
cd build
ctest -C Debug --output-on-failure
```

在上述 build 目录中，Linux 或 macOS 的单配置生成器使用 `./monopoly_cli`，Windows 的 Visual Studio 生成器使用 `.\Debug\monopoly_cli.exe`。

- 输入 `roll` 掷骰，遇到提问输入 `yes` 或 `no`。
- 输入 `pause` 暂停，`resume` 恢复，`quit` 退出。暂停期间保留当前玩家和未回答的问题。
- 两位玩家共用终端。界面显示当前回合、现金、点券、房屋、位置和持有的卡片。

### Windows 图形客户端

安装 EasyX，使用 MSVC、多字节字符集和 UTF-8 源文件。请将图片解压到项目根目录下的 `images/`，从项目根目录启动。

```powershell
cmake -S . -B build-win -DBUILD_EASYX_CLIENT=ON
cmake --build build-win --target monopoly --config Debug
.\build-win\Debug\monopoly.exe
```

鼠标点击骰子完成一次掷骰。轮到玩家决策时用弹窗确认或取消。在控制台按 P 暂停或恢复，Esc 退出。弹窗打开期间须先关闭弹窗才能继续处理控制台输入。

## 两个状态机

[include/session.h](include/session.h) 声明接口，[src/session.cpp](src/session.cpp) 实现状态转换。每个 `game` 拥有一个 `GameSession`，会话内部管理一个 `TurnMachine`。

### 整局游戏

```mermaid
stateDiagram-v2
    [*] --> Ready
    Ready --> Playing: start
    Playing --> Paused: pause
    Paused --> Playing: resume
    Playing --> Finished: 现金低于零
    Finished --> [*]
```

创建对局时完成初始化。仅在 Playing 状态允许推进回合或提交操作。暂停不会重置回合。终局后所有操作均被拒绝，再开一局需新建 game。

### 玩家回合

```mermaid
stateDiagram-v2
    [*] --> Start
    Start --> End: 住院或入狱，扣减一次
    Start --> AwaitDecision: 持卡
    Start --> AwaitRoll: 无卡
    AwaitDecision --> AwaitRoll: 使用或保留卡片
    AwaitRoll --> ResolveTile: 掷骰并移动
    ResolveTile --> AwaitDecision: 可购买或升级
    AwaitDecision --> End: 接受或放弃地块操作
    ResolveTile --> End: 自动事件结算
    ResolveTile --> Finished: 破产
    End --> Start: 换人并增加回合号
    Finished --> [*]
```

- 住院或入狱期间不能用卡。连续跳过回合时，每次只扣减当前玩家一次停留天数。
- 换人只发生在 End。破产后保留破产玩家为当前玩家，下一位玩家没有用卡机会。余额为零仍可继续。
- 买房需 500 现金，升级需 300 现金，普通升级和升级卡的上限都是 5 级。无法执行的操作不会弹出确认框。
- 商店抽卡需要 50 点券，已有卡片时不能再抽。彩票格位于从起点顺时针第 6 格，票价 200，中奖概率 1%，奖金 10000。

## 接入游戏核心

`monopoly_core` 只编译 game、session 和 model。只需要核心静态库时，从项目根目录执行以下命令。

```sh
cmake -S . -B build-core -DBUILD_EASYX_CLIENT=OFF -DBUILD_CLI=OFF -DBUILD_TESTING=OFF
cmake --build build-core --target monopoly_core --config Release
```

1. 用 `game_create()` 创建对局，确认成功后通过 `game_session(board)` 获取引用并调用一次 `start()`。
2. 对 Start、ResolveTile、End 调用 `advance()`，按 `StepResult.notice` 和 `value` 显示事件。游戏自动处理移动与结算，动画时长由客户端决定。
3. 在 AwaitRoll 等待 `Action::Roll`。在 AwaitDecision 读取 `turn().decision()`，等待 `Action::Accept` 或 `Action::Decline`。输入到达时调用 `submit(actor, action)`。等待期间调用 `advance()` 不会替玩家回答。
4. 非当前玩家、错误阶段和暂停期间的行动返回 `accepted == false`。Finished 时显示结果。用 `game_destroy()` 释放对局后，其内部引用全部失效。

完整示例见 [src/cli.cpp](src/cli.cpp)。[src/controller.cpp](src/controller.cpp) 将 EasyX 鼠标事件和弹窗答案转换成相同的核心操作。底层规则函数供核心和测试使用，客户端应通过会话提交操作。

## 自动测试

- [tests/rules.cpp](tests/rules.cpp) 使用模拟窗口，检查 228 种移动组合、租金、跳过回合、房屋升级、商店、卡片和彩票。
- [tests/session.cpp](tests/session.cpp) 仅链接核心，检查非法操作、暂停恢复、拒绝决策、破产终止以及 100 个固定随机种子的完整对局。
