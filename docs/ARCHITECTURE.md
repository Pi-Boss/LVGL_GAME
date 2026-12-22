# 软件架构

## 运行边界

* src/main.cpp 解析参数、安装 SIGINT/SIGTERM 标志、探测显示、启动 App。主线程约每 3 ms 轮询输入和 lv_timer_handler。KMS 等待翻页可以延长一次迭代，核心独立计时。src/common.hpp 的 micros() 使用 steady_clock。运行诊断及统计写 stderr。
* src/app/app.cpp 管理 Library、Game、Pause、Slots、Settings。游戏库读取 src/storage/storage.cpp 的 games，最近启动的路径放在首行。切出 Game 会将输入清零、停止并 join 工作线程、清除待播 PCM。此后菜单线程才操作核心的复位或快照。进程中同一时刻只有一个卡带实例。
* src/emulator/bridge.c 提供纯 C 接口。ROM 字节由 Storage 持有，gnuboy 只在已载入期间借用。对 CPU、LCD、MBC、声音和 pad 逐帧驱动，core_frame 捕捉 gnuboy 的 die，并向上报告失败。src/emulator/emulator.cpp 按 steady_clock 绝对期限运行，周期约 16.743 ms，2x 和 4x 除以相应倍率。落后超过 100 ms 重置期限，避免无限追帧。
* 核心渲染到固定 160×144 缓冲，发布时仅持锁复制 92160 字节到最新帧槽。UI 在锁内取完整副本后解锁。未取的旧帧可被替换，dropped 只统计此类替换。UI、文件、音频 I/O 不在帧锁内。没有从核心线程调用 LVGL 的路径。
* src/audio/audio.cpp 把 gnuboy 的 32768 Hz 无符号 8 位立体声按相位累加转换成 48 kHz S16_LE，以 4096 帧有界环形队列交给 ALSA 线程。满时淘汰最旧样本，256 帧一批，非阻塞写、限时等待和 underrun 恢复。默认尝试 default 和各卡 plughw，显式指定设备只用该设备，双声道失败尝试单声道。无输出继续模拟。暂停会清空软件队列，设备已接收的尾音可能短暂播放。倍速静音。
* src/input/input.cpp 每两秒扫描新增 event 节点，读取能力和轴范围。每设备最多 32 个 Type B 槽位。在 SYN_REPORT 汇总当前触点、键盘、摇杆及外部掩码，短按边沿一直保留到核心消费。方向区域以中心死区和角度划分八向，滑出立即释放。断开移除设备，SYN_DROPPED 清状态。页间屏蔽尚未释放的键。触摸菜单用按下边沿，游戏用持续掩码。

## 渲染与显示

src/renderer/layout.cpp 计算逻辑坐标。宽高比达到 1.3 采用两翼，否则使用上下布局。目标比例固定为 10:9，整数倍可利用至少 87% 可用线性尺寸时优先选用，否则按 10×9 像素步长等比取整。Scale 在切换布局时生成列、行索引，最近邻重复行直接拷贝。全屏优先最大化。

src/ui/ui.cpp 以 lv_canvas_set_buffer 绑定常驻 XRGB8888 场景。src/ui/art.cpp 和 pages.cpp 使用 LVGL 字形位图和自绘的渐变、星空、像素图案，游戏开始时缓存背景。按键状态改变时只复原局部并重画。游戏更新只失效画面矩形，FPS 每秒更新。LVGL DIRECT 缓冲提供带完整背景的当前图像，flush 累积脏区，在最后一个区域调用 Display::present，随后 flush_ready。1080p 下场景、背景和 DIRECT 三块缓冲约 24 MiB，另计输出和核心。低性能设备可关背景效果、隐藏按键，实际显示帧数由 UI 消费能力决定。

src/display/kms.cpp 先检查 DUMB 能力，优先当前连接的 CRTC 与有效模式，否则 preferred 或首个模式。使用 libdrm 传统 KMS modeset 和同步 page flip，初始化实际提交两块缓冲。上一帧只在前缓冲更新的区域，会从当前 DIRECT 图像补到下一块后缓冲，覆盖重合区域时跳过重复写。资源由析构回收，尽可能恢复旧 CRTC 和连接关系。src/display/display.cpp 在失败后尝试下一个设备或 fbdev，按 smem_len、line_length 和 offsets 检查边界，支持 16/24/32 位真彩色。90°、270° 的 32 位常见格式按 16 行小块转置。Headless 使用相同 Target::copy，PPM 来自最终输出内存。

## 持久化

每次加载校验扩展名、头校验、ROM/RAM 尺寸、MBC 类型，支持未压缩的标准二次幂大小 32 KiB 至 8 MiB。按 ROM 全内容 FNV-1a 64 位标识建目录，相同内容改名仍共用存档，不同内容同名通常隔离。当前版本不导入其他模拟器的专用文件。battery.sav 按 RAM bank 写入，原有文件大小不符会拒绝加载。clock.rtc 存储计秒值、停止和进位标志、Unix 时间。运行用单调时钟，每次恢复补计暂停时间，退出重开只补计起点不早于 2000 年且不超过十年的非负间隔。无可信系统时间时延续上次值。512 天循环保留进位。

三个 slot_0N.state 保存 gnuboy 状态并附加绑定内容标识的 8 字节校验值。尺寸、标记和校验匹配才读入，读档会恢复当时 SRAM 与 RTC，之后的正常保存会覆盖电池进度。仅使用可信的本项目存档，校验用于发现意外损坏。每 120 秒运行时间检查写回，退出游戏和正常退出也写回。SRAM 与上次内容相同则跳过。临时文件与目标同目录，写完 fsync、关闭、rename，并尽力同步目录。各文件独立原子替换，无跨文件事务。突然掉电可能丢失本周期内未提交进度。
