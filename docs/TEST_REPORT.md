# LVGLGAME 测试报告

本轮检查覆盖 Linux x86_64、ARM hard-float 交叉编译、模拟设备事件和离屏输出。主机使用 GCC/G++ 7.5 与 CMake 3.22.1。

## 结果

| 配置 | 覆盖 | 结果 |
|---|---|---|
| x86_64 Release | DRM、ALSA 开启，使用内存显示与 ALSA null | CTest 6/6 |
| x86_64 精简版 | `GB_DRM=OFF`、`GB_ALSA=OFF` | CTest 6/6 |
| ARM hard-float | 通用工具链传入交叉前缀、sysroot 与库路径 | 编译、链接和 QEMU 运行通过 |
| ARM 外部工具链 | 使用仓库外配置，未将厂商 SDK 或板级文件打包 | 编译、链接和 QEMU 运行通过 |
| UI 截图 | 12 种尺寸 × 7 种界面状态 | [84 张截图](screenshots/README.md) |

在相同初始条件下，两个 ARM 版本和主机版本均运行 `Dusk.gbc` 35 帧。以 800×480、离屏、静音参数输出 PPM，`cmp` 比较三份文件一致。QEMU 使用目标系统运行库，仅验证用户态兼容性。

## 本地复现

```bash
./build.sh
ctest --test-dir build --output-on-failure
BUILD_DIR=build-min ./build.sh -DGB_DRM=OFF -DGB_ALSA=OFF
ctest --test-dir build-min --output-on-failure
./run.sh --display headless --size 800x480 --mute \
  --rom build/tests/roms/Dusk.gbc --frames 35 --shot dusk.ppm
scripts/screenshots.sh
```

- **integration** 检查 14 组布局、10∶9 缩放、按键边界、模拟多点触摸和滑动、四种旋转、颜色通道、行跨度、模拟 DRM 到 FB 回退、GB/GBC 核心运行、按键寄存器、SRAM、RTC、三槽读写与倍速时序。
- **empty、invalid_rom、no_display** 检查空游戏库、无效卡带和不可用显示节点。
- **screens** 驱动实际应用页面，运行自制卡带，保存帧和按压反馈。截图脚本仅用 FFmpeg 将离屏输出转换为 PNG。
- **process** 检查命令行错误码、正常终止时写回，以及强制中断后旧存档仍可读取。

## 验证边界

- 真实 DRM / FB 成功显示、触控精度、按键手感、扬声器和功耗需在目标设备检查。模拟探测和内存像素测试不覆盖实际驱动时序。参见[移植指南](PORTING.md)。
- 本轮未执行 AArch64 和 RISC-V 64 实机测试。提供的是通用工具链示例。
- 两张 CC0 卡带只验证部分指令、显示、声音及 MBC 路径。未据此判断商业游戏兼容性。加载器接受未压缩的标准二次幂大小 ROM，范围为 32 KiB 至 8 MiB。
- 短边至少 240 像素。界面使用英文标签，文件名支持 ASCII 和点阵库覆盖的汉字，长名称会省略。
- 如果提交新设备测试结果，请附 CPU 架构、工具链、显示后端、分辨率及 `--stats` 输出。请勿上传 ROM、存档或私有配置。
