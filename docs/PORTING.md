# LVGLGAME 移植指南

工程面向小端 Linux。编译器、sysroot、CPU 参数和硬件开关由构建者提供。程序通过 Linux 标准接口访问设备，板级启动顺序、功放和特殊 GPIO 由系统管理。

## 选择工具链

| 目标 | 工具链文件 | GCC/G++ 默认前缀 |
|---|---|---|
| ARM hard-float | `cmake/toolchains/arm-linux.cmake` | `arm-linux-gnueabihf-` |
| AArch64 | `cmake/toolchains/aarch64-linux.cmake` | `aarch64-linux-gnu-` |
| RISC-V 64 | `cmake/toolchains/riscv64-linux.cmake` | `riscv64-linux-gnu-` |

通用脚本从 PATH 查找编译器。使用自有 SDK 时，可在构建前传入两个环境变量。`CROSS_COMPILE` 包含末尾的连字符，`GB_SYSROOT` 应指向目标根文件系统的开发目录。

```bash
export CROSS_COMPILE=/path/to/sdk/bin/arm-linux-gnueabihf-
export GB_SYSROOT=/path/to/sdk/sysroot
./build.sh --toolchain cmake/toolchains/arm-linux.cmake
cmake --install build-arm-linux --prefix "$PWD/stage/arm"
```

若厂商已有完整的 CMake 工具链文件，可直接传给 `--toolchain`。`BUILD_DIR=build-board` 用于隔离不同工具链的缓存。建议将私有文件保留在仓库外，或在 Git 忽略的 `local/` 内管理。

```bash
BUILD_DIR=build-board ./build.sh --toolchain /path/to/board.cmake
cmake --install build-board --prefix "$PWD/stage/board"
cp local/panel.local.ini stage/board/config/lvglgame.ini
```

最后一行仅在有自定义配置时使用。安装规则只分发默认的 `config/lvglgame.ini`。不需要修改核心、提交私有配置或复制 SDK。

| CMake 参数 | 用途 |
|---|---|
| `GB_DRM`、`GB_ALSA` | 默认 ON，可独立设为 OFF。fbdev、evdev 和 Headless 保留。 |
| `DRM_INCLUDE`、`DRM_UAPI` | 分别指向包含 `xf86drm.h`、`drm.h` 的目录。 |
| `DRM_LIBRARY` | 指向目标 libdrm 的完整路径。 |
| `ALSA_INCLUDE`、`ALSA_LIBRARY` | 包含 `alsa/asoundlib.h` 的目录和目标 libasound 完整路径。 |
| `BUILD_TESTING` | 主机构建默认生成测试工具与 CC0 卡带。交叉编译跳过主机测试。 |

## 验证新设备

1. 在设备上检查动态加载器、运行库和写入 `saves/` 的权限。用 `--display headless --mute --frames 10 --shot menu.ppm` 验证程序可以启动。
2. 默认 `--display auto` 会实际尝试 KMS 模式和翻页，失败时尝试 FB。可指定 `--display drm --device /dev/dri/card0` 或 `--display fb --device /dev/fb0`。检查色序、边缘、撕裂和退出恢复。KMS 需要 DRM master、Dumb Buffer 和传统 page flip，单缓冲 FB 可能撕裂。
3. 用 `--rotation 90` 等参数设置方向，检查四角、两指组合、滑动和断开。`--touch-device` 可限制触摸节点，`--calibration` 可指定原始坐标范围。多点操作需要 Type B 槽位。全屏需要实体操作时可从 [input.h](../src/input/input.h) 接入设备按键。
4. 用低音量检查 `--pcm default` 或 `--pcm plughw:0,0`。设备路由、功放使能和混音器按目标系统的说明配置。实际延迟和听感需现场确认。
5. 用自己的游戏验证存档、跨日、暂停、三个即时槽和长时间稳定性。用 `--stats` 记录目标设备帧率、内存和刷新耗时。

## 打包

在有提交记录的 Git 工作区运行。源码包使用 `git archive HEAD`，不会混入未跟踪文件。二进制来自指定构建目录，发布前请在同一提交上重新构建。第二个参数给出平台标签，交叉构建请显式传入。

```bash
scripts/package.sh build x86_64
scripts/package.sh build-arm-linux armhf
(cd dist && sha256sum -c SHA256SUMS)
```

`dist/` 下的运行包不含个人游戏、存档和板级配置。在无 Git 元数据的源码压缩包中运行此脚本时，只生成运行包。分发二进制时请同时保留对应版本的源码、构建方式与授权文件。

## 接入 gnuboy

按上游 Rules 保留 cpu.c、hw.c、mem.c、lcd.c、lcdc.c、refresh.c、palette.c、sound.c、rtc.c、save.c 和 debug.c 及必要头文件。编译时 IS_LITTLE_ENDIAN、-fwrapv、-fno-strict-aliasing。未编入上游 main、RC 命令、压缩包解码、桌面视频和 OSS。

* 对照 loader.c 的 rom_load 选择 mapper 和 CGB 标志，使用自有加载器，限制 ROM 长度，按真实 64 KiB 处理 RAM 代码 5。无外部 BIOS，复位时设 RI_BOOT，保持首个 ROM bank 映射。
* 对照 emu.c 的 emu_reset、emu_run 实现 core_reset、core_frame，用 cpu_emulate 推进 LCD 行，在 vblank 后发布完整帧。连续异常行循环有上限，遇到非法指令返回游戏库。使用原有 pad_set、sound_mix、fb.cc。平台函数由 bridge.c 提供。
* save.c 的 savestate/loadstate 作用于内存流，外围追加校验后原子写入。恢复时依次刷新 VRAM、调色板、声音和内存映射，并重新定位 LCD 缓冲。
* 唯一修改的上游核心文件为 third_party/gnuboy/rtc.c。rtc_latch 和 rtc_write 的日期高位从移位 9 修正为移位 8。rtc_tick 和 rtc_load_internal 的日数回绕从 365 修正为 512。前端实际使用 core_elapsed 和自有 clock.rtc，直接按秒补计，避免原逐帧计时在倍速下加速及离线逐 tick 追赶。
