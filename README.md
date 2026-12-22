<h1 align="center">LVGLGAME</h1>

<p align="center">
  <strong>把一块 Linux 触摸屏变成 GB / GBC 掌机</strong><br>
  Game Boy &amp; Game Boy Color emulator for embedded Linux
</p>

<p align="center">
  <a href="README.en.md">English</a> ·
  <a href="#快速开始">快速开始</a> ·
  <a href="docs/screenshots/README.md">截图集</a> ·
  <a href="docs/PORTING.md">移植指南</a> ·
  <a href="docs/TEST_REPORT.md">测试报告</a>
</p>

<p align="center">
  <a href="docs/screenshots/1280x720-game.png"><img src="docs/screenshots/800x480-game.png" width="70%" alt="横屏掌机，画面居中，左右两侧为十字键和 A、B 键"></a>
  <a href="docs/screenshots/720x1280-game.png"><img src="docs/screenshots/480x800-game.png" width="25.2%" alt="竖屏掌机，游戏画面在上，操作区在下"></a>
</p>

<p align="center"><sub>同一张原创测试卡带 Dusk.gbc 在两种屏幕上的实际输出。点击预览可查看大图。</sub></p>

**LVGLGAME** 使用 [gnuboy](https://github.com/rofl0r/gnuboy) 模拟掌机，使用 [LVGL v9.3.0](https://github.com/lvgl/lvgl/tree/v9.3.0) 绘制界面。它能在没有桌面环境和 GPU 的 Linux 设备上直接显示，也能在普通 PC 或 CI 中离屏运行。

| | 你可以做什么 |
|---|---|
| **画面** | 从 DRM/KMS 自动回退到 Framebuffer。160 × 144 原画按 10∶9 等比放大，优先整数倍，保留像素边缘。 |
| **操控** | 多指同时按方向和 A/B，支持斜向、滑动换向、键盘与 USB 手柄。旋转画面时同步映射触点。 |
| **进度** | 自动读写电池存档，支持 MBC3 实时时钟、每款游戏三个即时存档槽，以及最近运行记录。 |
| **运行** | 暂停、重启、全屏，切换 1×、2×、4×。ALSA 音量可调，倍速时静音，无声卡也可运行。 |
| **移植** | C99 / C++17、CMake、纯软件渲染。核心源码和字体随仓库提供，构建过程无需下载依赖源码。 |

## 快速开始

在仓库根目录执行。需要小端 Linux、CMake 3.18+、支持 C++17 的编译器。以 Debian / Ubuntu 为例。

```bash
sudo apt-get install build-essential cmake libdrm-dev libasound2-dev
./build.sh
ctest --test-dir build --output-on-failure
```

### 在电脑上先看一帧

主机构建自动生成两张原创测试卡带，无需另找 ROM。下面的命令会运行 120 帧，打印统计并保存一张 PPM 图片。离屏模式不会弹出窗口。

```bash
./run.sh --display headless --size 800x480 --mute \
  --rom build/tests/roms/Dusk.gbc --frames 120 --stats --shot dusk.ppm
```

如果只想离屏验证，或系统没有 ALSA 和 libdrm 开发包，可以单独构建精简版。

```bash
BUILD_DIR=build-min ./build.sh -DGB_DRM=OFF -DGB_ALSA=OFF
ctest --test-dir build-min --output-on-failure
```

### 在设备上开始游戏

将自己有权使用的原始 `.gb` 或 `.gbc` 文件放入 `roms/`，从游戏库点选启动。没有 ROM 时仍能进入设置。默认依次尝试 DRM/KMS、Framebuffer，需要访问显示和输入设备的权限。

```bash
./run.sh
```

也可以直接指定游戏、设备、旋转角度或帧率显示。

```bash
./lvglgame --rom ./roms/game.gbc --show-fps
./lvglgame --display drm --device /dev/dri/card0
./lvglgame --display fb --device /dev/fb0 --rotation 90
./lvglgame --help
```

> [!NOTE]
> 仓库不提供商业 ROM 或 BIOS。`Dawn.gb` 与 `Dusk.gbc` 由[原创测试程序](tests/cartridge.cpp)生成，分别验证 DMG/MBC1 和 CGB/MBC3。它们不会自动加入个人游戏库。

## 界面与操作

| 游戏库 | 暂停 | 即时存档 |
|:---:|:---:|:---:|
| [![游戏库](docs/screenshots/480x272-library.png)](docs/screenshots/1024x600-library.png) | [![暂停](docs/screenshots/480x272-pause.png)](docs/screenshots/1024x600-pause.png) | [![存档](docs/screenshots/480x272-slots.png)](docs/screenshots/1024x600-slots.png) |

[查看 12 种分辨率的 84 张截图](docs/screenshots/README.md) · [组合键反馈](docs/screenshots/800x480-pressed.png) · [设置页](docs/screenshots/480x800-settings.png)

| 操作 | 键盘 | 触屏 / 手柄 |
|---|---|---|
| 方向、菜单选择 | 方向键 | 十字键、左摇杆，或菜单底部箭头 |
| A / B | `Z` / `X` | 对应圆键，或手柄南键 / 东键 |
| START / SELECT | `Enter` / `Space` 或 `Backspace` | 同名按键 |
| 确认 / 返回 | `Enter` 或 `Z` / `X` | 点选菜单行 / 标题栏返回箭头 |
| 暂停 / 设置 | `Esc` 或 `P` / `F1` | 暂停图标 / 滑杆图标，或手柄左肩 / 右肩 |

全屏模式下轻触屏幕即可暂停，游戏操作使用实体按键。返回游戏库可切换卡带，选择 **Exit player** 退出程序。

<details>
<summary><strong>配置、存档与常见问题</strong></summary>

- **配置**　默认读取 [config/lvglgame.ini](config/lvglgame.ini)。`--config` 选择另一份 INI，命令行优先。菜单设置只在当前进程有效。`run.sh` 会切换到脚本所在目录，直接运行二进制则保留当前工作目录。
- **显示**　触摸方向不对时尝试 `--rotation 0|90|180|270`。无可用显示设备时自动模式返回 2。在桌面 PC 上可先用 `--display headless`，或检查 DRM master 占用与设备权限。
- **输入**　用 `--touch-device /dev/input/event1` 指定节点，`--calibration xmin,xmax,ymin,ymax` 校准原始轴。`--no-touch` 仍保留实体输入。
- **音频**　默认探测 ALSA。可用 `--pcm plughw:0,0` 指定设备，`--volume 50` 调节音量，`--mute` 静音。
- **进度**　`saves/` 下按 ROM 内容分目录。同一文件改名仍能找到存档。游戏内存档与即时槽独立，读档会恢复当时的 SRAM 和 RTC。备份时请保留整个目录。
- **性能**　`--stats` 输出核心与 UI 帧率、进程 CPU、峰值 RSS、丢帧和刷新耗时。`--no-effects` 可关闭复杂背景。

</details>

## 交叉编译与部署

仓库提供 ARM hard-float、AArch64 和 RISC-V 64 的通用 Linux 工具链示例。以 AArch64 为例，先准备对应交叉编译器、目标头文件和库。

```bash
./build.sh --toolchain cmake/toolchains/aarch64-linux.cmake
cmake --install build-aarch64-linux --prefix "$PWD/stage/aarch64"
```

将 `stage/aarch64/` 的内容复制到设备上的可写目录，在其中执行 `./run.sh`。自定义 SDK 可通过 `CROSS_COMPILE`、`GB_SYSROOT` 或仓库外的 CMake 工具链文件接入。

[交叉编译与板端检查](docs/PORTING.md) · [线程与渲染架构](docs/ARCHITECTURE.md) · [输入 C API](src/input/input.h)

## 参与开发

```bash
BUILD_DIR=build-debug ./build.sh --debug
ctest --test-dir build-debug --output-on-failure
```

修改界面后，用 `scripts/screenshots.sh` 重新生成截图，需要 FFmpeg。提交问题时请附上 CPU 架构、分辨率、显示后端、复现命令和日志，避免上传个人存档、商业游戏与私有 SDK。

## 许可证

项目按 [GNU GPL v2](LICENSE) 分发。感谢 [gnuboy](https://github.com/rofl0r/gnuboy)、[LVGL](https://github.com/lvgl/lvgl)、[lv_port_linux](https://github.com/lvgl/lv_port_linux) 和 [lv_gba_emu](https://github.com/FASTSHIFT/lv_gba_emu)。字体、测试卡带和第三方代码的来源及许可见[第三方声明](docs/THIRD_PARTY.md)。
