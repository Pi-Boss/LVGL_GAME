<h1 align="center">LVGLGAME</h1>
<p align="center">
  <strong>A Game Boy and Game Boy Color emulator for embedded Linux</strong><br>
  <a href="README.md">简体中文</a> · <a href="docs/screenshots/README.md">Gallery</a> · <a href="docs/THIRD_PARTY.md">Credits</a>
</p>

<p align="center">
  <img src="docs/screenshots/800x480-game.png" width="70%" alt="Landscape layout with a D-pad and A and B buttons">
  <img src="docs/screenshots/480x800-game.png" width="25.2%" alt="Portrait layout with controls below the display">
</p>

LVGLGAME pairs [gnuboy](https://github.com/rofl0r/gnuboy) with [LVGL 9.3.0](https://github.com/lvgl/lvgl/tree/v9.3.0). It draws directly to DRM/KMS or a Linux framebuffer using software rendering. It also runs headless for screenshots and tests. No desktop, GPU or SDL is required.

- Rotate the screen in 90° steps. Touch coordinates follow the display.
- Use multitouch controls, a USB gamepad, a keyboard or the [C input API](src/input/input.h).
- Keep battery saves, MBC3 clock data and three save states per ROM.
- Switch between 1×, 2× and 4× speed. ALSA playback is optional and muted during fast-forward.

## Try it without a display

On a little-endian Linux host, install a C++17 compiler and CMake 3.18 or newer. The repository includes the emulator core, LVGL sources and fonts.

```bash
sudo apt-get install build-essential cmake libdrm-dev libasound2-dev
./build.sh
ctest --test-dir build --output-on-failure
./run.sh --display headless --mute --size 800x480 \
  --rom build/tests/roms/Dusk.gbc --frames 120 --shot dusk.ppm
```

Open `dusk.ppm` to see the rendered frame. The native build generates two original CC0 test cartridges from [source](tests/cartridge.cpp). No commercial games or BIOS files are included.

For a minimal build with only framebuffer and headless output, use `BUILD_DIR=build-min ./build.sh -DGB_DRM=OFF -DGB_ALSA=OFF`. The executable will be `build-min/lvglgame`.

## Play on a device

Place your own legally obtained, uncompressed `.gb` and `.gbc` files in `roms/`. Run `./run.sh` for the library or `./lvglgame --rom roms/game.gbc` to start a game. Automatic display selection tries DRM/KMS first and falls back to fbdev. Direct display access may require releasing the display from another compositor.

| Action | Keyboard |
|---|---|
| Move | Arrow keys |
| A / B | Z / X |
| Start / Select | Enter / Space |
| Pause / Settings | Escape / F1 |

Tap the pause icon to save, load, restart or switch games. In full-screen mode, tap anywhere to pause. Loading a state also restores the battery memory and clock from that state. Back up the entire `saves/` directory.

Edit [config/lvglgame.ini](config/lvglgame.ini) for persistent defaults. Command-line options take precedence. Run `./lvglgame --help` for the full list.

## Cross-compile

Provide the target compiler, headers and libraries. Choose `arm-linux.cmake`, `aarch64-linux.cmake` or `riscv64-linux.cmake` from [cmake/toolchains](cmake/toolchains). Override the compiler prefix with `CROSS_COMPILE` and the sysroot with `GB_SYSROOT`, or pass an external toolchain file.

```bash
./build.sh --toolchain cmake/toolchains/arm-linux.cmake
cmake --install build-arm-linux --prefix "$PWD/stage/arm"
```

Copy the installed directory to the target and run `./run.sh` from there. The [porting notes](docs/PORTING.md) and [test report](docs/TEST_REPORT.md) include the tested configurations and hardware checks.

## License

Distributed under [GNU GPL v2](LICENSE). See [third-party notices](docs/THIRD_PARTY.md) for upstream revisions, font licenses and test cartridge licensing.
