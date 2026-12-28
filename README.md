# EasyX Monopoly

EasyX Monopoly 是一款用 C++11 编写的本地双人大富翁游戏，供学过面向对象基础的同学练习游戏开发。

两名玩家在同一台电脑上轮流掷骰、买房、收租和使用卡片。一方现金低于零时，另一方获胜。目前支持 Windows 图形版和跨平台命令行版，暂不支持联机。

## 构建与运行

准备 CMake 3.16 或更高版本和支持 C++11 的编译器。在项目根目录下执行命令，任选一个版本即可。

### Windows 图形版

以下示例使用 Visual Studio。安装 [EasyX](https://easyx.cn/) 后，在 PowerShell 中执行以下命令。

```powershell
Expand-Archive -Path .\images.zip -DestinationPath .\images
cmake -S . -B build-win -DBUILD_EASYX_CLIENT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-win --target monopoly --config Release
.\build-win\Release\monopoly.exe
```

点击骰子掷骰，在弹窗中确认或取消。切换到控制台后，按 `P` 暂停或继续，按 `Esc` 退出。

- 若图片不显示，请从项目根目录启动游戏，并确认 `images/window/land.jpg` 存在。
- 使用 MinGW 时，请安装与编译器架构和运行库匹配的 EasyX 库，配置时指定 `-G "MinGW Makefiles"`，启动路径为 `.\build-win\monopoly.exe`。

### 命令行版

适用于 Windows、Linux 和 macOS，无需安装 EasyX 或解压图片。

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
