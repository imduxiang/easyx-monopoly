# Monopoly

这是一个基于 EasyX 的 Windows 大富翁小游戏，适合已经学习 C/C++ 基础和面向对象思想的同学阅读、复现和继续扩展。

项目采用接近 MVC 的分层方式：

- `window`：负责 EasyX 窗口、地图、玩家状态、事件提示等界面显示。
- `controller`：负责处理用户点击骰子后的回合流程，并协调界面和游戏数据。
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
    ├── main.cpp
    ├── window.cpp
    └── model/
        ├── card.cpp
        ├── dice.cpp
        ├── house.cpp
        ├── map.cpp
        └── player.cpp
```

## 构建环境

该项目依赖 Windows、EasyX 和 Windows API。推荐使用 Visual Studio 或支持 MSVC 的 CMake 环境构建。

```bash
cmake -S . -B build
cmake --build build
```

Windows 下请安装 EasyX，使用多字节字符集。源文件为 UTF-8。macOS 和 Linux 可构建核心库和规则测试，游戏窗口仍依赖 Windows。

## 运行资源

界面代码会从 `images/` 目录读取地图、玩家、骰子和事件图片。如果仓库中只有压缩包，请先将资源解压到项目根目录下的 `images/` 目录，再运行游戏。

## 规则测试

测试用模拟窗口执行控制器逻辑，不需要 EasyX 和图片。可在项目根目录执行以下命令。

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target monopoly_tests --config Debug
cd build
ctest -C Debug --output-on-failure
```

测试覆盖 38 个位置与 6 种点数的移动、支付租金后的回合顺序、商店抽卡、抢夺后的房屋统计、升级上限和彩票结算。

- 现金低于零时立即结束游戏，余额为零仍可继续。
- 普通升级和升级卡的上限均为 5 级。商店可抽取四种卡片。
- 从起点顺时针走 6 格进入彩票格。每张花费 200 现金，中奖概率为 1%，奖金为 10000 现金。现金不足时不购票。
