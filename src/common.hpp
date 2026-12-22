#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using std::string;
using Clock = std::chrono::steady_clock;
using Pixel = uint32_t;
using Frame = std::array<Pixel, 160 * 144>;
inline long long micros() {
    return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now().time_since_epoch()).count();
}
struct Point {
    int x, y;
};
struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    int cx() const { return x + w / 2; }
    int cy() const { return y + h / 2; }
    bool has(Point p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
    Rect grow(int n) const { return {x - n, y - n, w + 2 * n, h + 2 * n}; }
};
inline Point logical(Point p, int w, int h, int r) {
    switch (r) {
    case 90:
        return {p.y, w - 1 - p.x};
    case 180:
        return {w - 1 - p.x, h - 1 - p.y};
    case 270:
        return {h - 1 - p.y, p.x};
    default:
        return p;
    }
}
struct Config {
    string display = "auto", device, rom, roms = "roms", saves = "saves", shot, pcm = "default",
           touchDevice;
    int w = 800, h = 480, rotation = 0, speed = 1, volume = 70, frames = 0;
    int xmin = 0, xmax = 0, ymin = 0, ymax = 0;
    bool mute = false, fps = false, full = false, keys = true, touch = true, fx = true, stats = false;
    bool parse(int argc, char **argv);
};
std::vector<string> paths(string pattern);
