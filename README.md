# Monopoly

这是一个基于 EasyX 的 Windows 大富翁小游戏，适合已经学习 C/C++ 基础和面向对象思想的同学阅读、复现和继续扩展。

项目采用接近 MVC 的分层方式：

- `window`：负责 EasyX 窗口、地图、玩家状态、事件提示等界面显示。
- `controller`：负责将点击和弹窗选择交给回合状态机，并根据状态刷新窗口。
- `turn`：负责校验操作、结算落点、等待选择、切换玩家和终止对局。
- `game`：负责保存游戏状态和处理移动、买房、升级、卡片、新闻事件等规则。
- `model`：负责玩家、地图、骰子、房屋、卡片等基础实体。

## 目录结构

```text
.
├── CMakeLists.txt
├── README.md
├── docs/
│   └── design/
│       └── V10-helper.mdj
├── include/
│   ├── app.h
│   ├── controller.h
│   ├── game.h
│   ├── turn.h
│   ├── window.h
│   └── model/
│       ├── card.h
│       ├── dice.h
│       ├── house.h
│       ├── map.h
│       └── player.h
└── src/
    ├── app.cpp
    ├── controller.cpp
    ├── game.cpp
    ├── game_internal.h
    ├── turn.cpp
    ├── main.cpp
    ├── window.cpp
    └── model/
        ├── card.cpp
        ├── dice.cpp
        ├── house.cpp
        ├── map.cpp
        └── player.cpp
```

## 回合状态机

每局游戏独立保存回合状态。以 Alice 掷骰后落到空地为例，游戏先移动棋子，再等待 Alice 决定是否买房。只有她确认后才会扣款。随后轮到 Bob，如果他手里有卡，可以先用卡或保留，再掷骰。

| 阶段 | 谁推动流程 | 下一步 |
| --- | --- | --- |
| `AwaitRoll` | 当前玩家提交 `Roll` | 移动后进入 `ResolveLanding`。住院或坐牢时直接进入 `EndTurn` |
| `ResolveLanding` | 游戏循环调用 `turn_advance` | 结算落点。可选操作等待玩家回答，其他结果进入 `EndTurn` 或 `GameOver` |
| `BuyHouse`、`UpgradeHouse`、`BuyCard`、`BuyLottery` | 当前玩家提交 `Accept` 或 `Decline` | 处理选择后进入 `EndTurn` |
| `EndTurn` | 游戏循环展示通知后调用 `turn_advance` | 若本次停回合，扣减一天。切换玩家，按持卡情况进入 `UseCard` 或 `AwaitRoll` |
| `UseCard` | 新玩家提交 `Accept` 或 `Decline` | 使用或保留卡片，由同一玩家继续掷骰 |
| `GameOver` | 无 | 保留触发破产的玩家和事件，拒绝后续操作 |

`turn_state(g)` 返回当前阶段、步骤编号 `revision` 和事件通知。每次成功提交或自动推进后，编号加一。调用 `turn_submit(g, actor, revision, action)` 时应使用显示操作提示时的编号。玩家不符、编号过期或操作与阶段不符时，函数返回 `false`，不会消耗随机数或修改对局。

本地窗口由 `src/controller.cpp` 同步处理弹窗。无窗口调用示例见 `tests/turns.cpp`。当前接口使用进程内的玩家指针，尚未实现网络传输。后续接入服务端时，应由服务端根据连接确定玩家，并串行处理同一局的操作。

## 构建环境

该项目依赖 Windows、EasyX 和 Windows API。推荐使用 Visual Studio 或支持 MSVC 的 CMake 环境构建。

```bash
cmake -S . -B build
cmake --build build
```

Windows 下请安装带有 `ExMessage` 和 `peekmessage` 的 EasyX，使用多字节字符集。MinGW 构建时需要匹配编译器架构与运行库的 `libeasyx.a`，窗口中文字符串按 GBK 编译。源文件为 UTF-8。macOS 和 Linux 可构建核心库和规则测试，游戏窗口仍依赖 Windows。

## 运行资源

界面代码会从 `images/` 目录读取地图、玩家、骰子和事件图片。如果仓库中只有压缩包，请先将资源解压到项目根目录下的 `images/` 目录，再运行游戏。

## 规则测试

`rules` 使用模拟窗口测试控制器，`turns` 直接测试回合状态机。两组测试都不需要 EasyX 和图片。可在项目根目录执行以下命令。

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target monopoly_tests turn_tests --config Debug
cd build
ctest -C Debug --output-on-failure
```

测试覆盖 38 个位置与 6 种点数的移动、支付租金后的回合顺序、商店抽卡、抢夺后的房屋统计、升级上限和彩票结算。回合测试还覆盖错误玩家、过期操作、拒绝购买、连续停回合、用卡时机和破产后禁止操作。

- 现金低于零时立即结束游戏，余额为零仍可继续。
- 普通升级和升级卡的上限均为 5 级。商店可抽取四种卡片。
- 从起点顺时针走 6 格进入彩票格。每张花费 200 现金，中奖概率为 1%，奖金为 10000 现金。现金不足时不购票。
