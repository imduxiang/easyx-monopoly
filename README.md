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

安装支持 `ExMessage`、`peekmessage` 和 `flushmessage` 的 EasyX。源文件为 UTF-8，MSVC 使用多字节字符集。MinGW 需要匹配架构和运行库的 `libeasyx.a`，CMake 为图形客户端设置 GBK 执行字符集。请将图片解压到项目根目录下的 `images/`，从项目根目录启动。

```powershell
cmake -S . -B build-win -DBUILD_EASYX_CLIENT=ON
cmake --build build-win --target monopoly --config Debug
.\build-win\Debug\monopoly.exe
```

鼠标点击骰子完成一次掷骰。轮到玩家决策时用弹窗确认或取消。在控制台按 P 暂停或恢复，Esc 退出。弹窗打开期间须先关闭弹窗才能继续处理控制台输入。

## 两个状态机

[GameSession](include/session.h) 管理开局、暂停、恢复和回合号。[TurnState](include/turn.h) 记录当前阶段、版本号及事件。两个客户端都通过 [turn.cpp](src/turn.cpp) 推进同一套回合规则。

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

创建对局时完成初始化。推荐显式调用 `start()`。为兼容旧的回合接口，初始玩家无卡时，首次有效掷骰也能启动对局。暂停不会重置回合。终局后所有操作均被拒绝，再开一局需新建 game。

### 玩家回合

```mermaid
stateDiagram-v2
    [*] --> Check
    Check --> SkipTurn: 住院或入狱
    SkipTurn --> EndTurn: 提示剩余天数
    Check --> UseCard: 持卡
    UseCard --> AwaitRoll: 使用或保留卡片
    Check --> AwaitRoll: 无卡
    AwaitRoll --> ResolveLanding: 掷骰并移动
    ResolveLanding --> Choice: 购买或升级
    Choice --> EndTurn: 确认或取消
    ResolveLanding --> EndTurn: 自动结算
    ResolveLanding --> GameOver: 破产
    EndTurn --> Check: 换人并增加回合号
    GameOver --> [*]
```

图中 Check 表示 `begin_turn()` 的即时判断。Choice 概括 BuyHouse、UpgradeHouse、BuyLottery、BuyCard 四种互斥选择。

- 住院或入狱期间不能用卡。连续跳过回合时，每次只扣减当前玩家一次停留天数。
- 换人只发生在 EndTurn。破产后保留破产玩家为当前玩家，下一位玩家没有用卡机会。余额为零仍可继续。
- 买房需 500 现金，升级需 300 现金，普通升级和升级卡的上限都是 5 级。无法执行的操作不会弹出确认框。
- 商店抽卡需要 50 点券，已有卡片时不能再抽。彩票格位于从起点顺时针第 6 格，票价 200，中奖概率 1%，奖金 10000。

## 接入游戏核心

`monopoly_core` 只编译 game、session、turn 和 model。只需要核心静态库时，从项目根目录执行以下命令。

```sh
cmake -S . -B build-core -DBUILD_EASYX_CLIENT=OFF -DBUILD_CLI=OFF -DBUILD_TESTING=OFF
cmake --build build-core --target monopoly_core --config Release
```

1. 用 `game_create()` 创建对局，确认成功后通过 `game_session(board)` 获取引用并调用一次 `start()`。
2. 调用 `turn_state(board)` 读取快照。对 ResolveLanding、SkipTurn、EndTurn 调用 `turn_advance(board, state.revision)`，然后读取新快照的 notice 和 variant。
3. 在 AwaitRoll 等待 Roll。用卡、购买或升级时等待 Accept 或 Decline。记录展示提示时的玩家和版本号，调用 `turn_submit(board, actor, state.revision, action)`。自动推进不会替玩家回答问题。
4. 非当前玩家、过期版本、错误阶段和暂停期间的操作会返回 false。暂停及恢复都会更新版本号，恢复后应重新获取快照。GameOver 时显示结果。用 `game_destroy()` 释放对局后，内部引用全部失效。

完整示例见 [src/cli.cpp](src/cli.cpp)。[src/controller.cpp](src/controller.cpp) 将 EasyX 鼠标事件和弹窗答案转换成相同的核心操作。底层规则函数供核心和测试使用，客户端应通过回合接口提交操作。

## 自动测试

- [tests/rules.cpp](tests/rules.cpp) 使用模拟窗口，检查 228 种移动组合、租金、跳过回合、房屋升级、商店、卡片和彩票。
- [tests/turns.cpp](tests/turns.cpp) 检查过期指令、玩家身份、回合切换、住院、入狱和破产事件。
- [tests/session.cpp](tests/session.cpp) 仅链接核心，检查非法操作、暂停恢复、拒绝决策、破产终止以及 100 个固定随机种子的完整对局。
