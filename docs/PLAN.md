# LVGLGAME 开发计划与接口

1. 通过外部工具链和 INI 配置适配平台，独立编译树隔离主机和交叉目标。参见 [平台移植](PORTING.md)。
2. 源码取证与冻结见 THIRD_PARTY.md。参考 lv_port_linux/src/lib/display_backends/{drm,fbdev}.c 的设备选择和 lv_gba_emu/gba_emu/gba_view.c 的 btn_read_cb、gba_view_draw_frame。LVGL src/widgets/canvas/lv_canvas.c 允许长期绑定自有内存。为支持多指和 KMS 失败重试，自管输入与扫描。
3. 分层边界为主线程控制页面和 LVGL，Display 接收逻辑脏矩形并旋转到物理输出。Input 返回按键并集和点击边沿。统一 Layout 同时定义绘图与命中区域。
4. 依据 gnuboy Rules、loader.c、emu.c、save.c 编译 CPU、MBC、LCD、声音和快照模块，C 适配器屏蔽全局变量。Emulator 工作线程独占核心，以单调时钟调度 70224/4194304 秒一帧，发布最新完整帧，暂停确认后才允许保存、恢复和复位。
5. KMS 试设模式和翻页后才接管，失败释放并尝试 fbdev。Headless 共用 flush，截图从其结果导出。
6. 单一 LVGL canvas 承载持久 XRGB8888 场景，最近邻预计算索引，游戏和按键按需失效。验证 11 种尺寸及正方形。
7. 原创星空山景、层叠机壳、像素字标和立体按键，使用程序化资源。截图人工复核后调优。
8. evdev 按设备和槽位追踪。ALSA 消费有界 PCM，拥塞丢旧数据。存储按 ROM 内容隔离，临时文件同步后 rename。RTC 独立于倍速。
9. 菜单状态机包括库、运行、暂停、三个槽、设置，命令行覆盖 INI。
10. CTest 验证接口及自制公开测试卡带。执行主机、交叉、无声、消毒器、离屏截图和时序测试。
11. 汇总操作说明、依赖许可、测试证据与板端清单。实机色序、触控、功放和商业游戏兼容性分开验收。
