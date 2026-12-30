# EasyX Monopoly

EasyX Monopoly 是一款用 C++11 编写的本地双人大富翁游戏，供学过面向对象基础的同学练习游戏开发。

两名玩家在同一台电脑上轮流掷骰、买房、收租和使用卡片。一方现金低于零时，另一方获胜。目前支持 Windows 图形版和跨平台命令行版，暂不支持联机。

## 构建与运行

### Windows 图形版

1. 安装 [CMake](https://cmake.org/download/) 3.16 或更高版本并加入 PATH。编译器可选 Visual Studio 的“使用 C++ 的桌面开发”组件，或带有 `g++`、`mingw32-make` 和 `windres` 的 MinGW-w64。
2. 双击项目根目录的 **`play.cmd`**。首次构建会联网下载 [EasyX](https://easyx.cn/easyx)，完成后自动启动游戏。

之后可以直接双击 `build-win\Release\monopoly.exe`。图片已包含在程序里，无需解压 `images.zip`。修改源码后重新运行 `play.cmd` 即可。

点击骰子或按空格掷骰，在弹窗中确认或取消。按 `P` 暂停或继续，按 `Esc` 退出。结算后按回车再来一局。

如果自动下载失败，可将 [EasyX 26.10.25 安装包](https://easyx.cn/download/EasyX_26.10.25.exe) 保存为 `build-win\EasyX_26.10.25.7z`，再运行 `play.cmd`。无需运行安装包。

### 命令行版

适用于 Windows、Linux 和 macOS。准备 CMake 3.16 或更高版本和支持 C++11 的编译器，在项目根目录执行以下命令，无需 EasyX。

```sh
cmake -S . -B build -DBUILD_EASYX_CLIENT=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

| 构建环境 | 启动命令 |
| --- | --- |
| Windows · Visual Studio | `.\build\Release\monopoly_cli.exe` |
| Windows · MinGW Makefiles | `.\build\monopoly_cli.exe` |
| Linux / macOS · Make 或 Ninja | `./build/monopoly_cli` |

输入 `roll` 掷骰，按提示输入 `yes` 或 `no` 做选择。输入 `pause` 暂停、`resume` 继续、`quit` 退出。

## 运行测试

完成命令行版构建后，在项目根目录执行以下命令。

```sh
cd build
ctest -C Release --output-on-failure
```
