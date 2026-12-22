# 第三方来源与裁剪

* https://github.com/rofl0r/gnuboy 4c2f6c441eb3b364e3c8e211ec39241718d5e189，Version 1.0.3，GPL v2（见 COPYING）。仅保留核心 C、所需头及原始许可。修改见 PORTING.md。
* https://github.com/lvgl/lvgl v9.3.0 c033a98afddd65aaafeebea625382a94020fe4a7，MIT。git archive 取 src、lvgl.h、lv_version.h、LICENCE.txt、COPYRIGHTS.md，离线解压。附带模块授权见压缩包 COPYRIGHTS.md，未启用外部引擎。
* https://github.com/lvgl/lv_port_linux bf74e1da285e12254a7d8b0819cccf9e777a213e，MIT。https://github.com/FASTSHIFT/lv_gba_emu 5d3910774e93a8a945deaaeff0a2b206d52afa68，MIT。两者仅阅读，未分发代码、ROM 或素材。
* 系统动态接口为 libdrm (MIT 类) 与 alsa-lib (LGPL)，由目标系统提供。其版本依 sysroot，未捆绑二进制。使用系统 Linux UAPI、libc、libstdc++ 和 pthread。
* 新编写的前端与整合程序采用 GPL-2.0，随附 LICENSE。分发二进制请同时提供对应完整源码、构建配置、修改说明与原许可。用户游戏、固件、专有 SDK 不在分发范围内。

## 离线包和字体

LVGL 归档 SHA-256 为 438507d39a8dd7606c30d8a74c483f2b7a03870fec2f19100b6ebdb1ece9a689。上文 git archive 后另去除未使用的 src/font/lv_font_simsun_14_cjk.c 和 lv_font_simsun_16_cjk.c，最终 gzip -n -9。独立 MIT 文件为 third_party/LVGL-LICENSE.txt。运行时使用该版本内建 Montserrat Medium 及其附带 Font Awesome 5 字形，字体采用 SIL OFL 1.1。许可证从同一提交 scripts/built_in_font/font_license 复制至 assets/fonts/licenses。

assets/fonts/han.inc 为本项目命名的 Pocket Han 16 点阵衍生字体，按 SIL OFL 1.1 单独授权。来自同一 LVGL 提交 scripts/built_in_font/SourceHanSansSC-Normal.otf，Adobe 2014–2021。可选再生成需要开发环境 FreeType，不需要目标端 FreeType。

```bash
g++ scripts/han.cpp $(pkg-config --cflags --libs freetype2) -o /tmp/han
/tmp/han /path/to/lvgl/scripts/built_in_font/SourceHanSansSC-Normal.otf > assets/fonts/han.inc
```

LVGLGAME 字标、星空、山脉、行星、控件均由 src/ui 的原创绘图代码生成，随前端授权。tests/cartridge.cpp 和其生成的 Dawn.gb、Dusk.gbc 为原创公开测试程序，按 CC0 1.0 提供（assets/CC0-1.0.txt）。截图中的狐狸和湖景来自该程序，无商业角色、厂商开机标识或商业游戏数据。
