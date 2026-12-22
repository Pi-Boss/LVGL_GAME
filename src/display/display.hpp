#pragma once
#include "common.hpp"
#include <linux/fb.h>
#include <memory>
#include <functional>
struct Target {
    int w = 0, h = 0, pitch = 0, bpp = 4;
    uint8_t *ptr = nullptr;
    fb_bitfield r{16, 8, 0}, g{8, 8, 0}, b{0, 8, 0}, a{24, 8, 0};
    void copy(const Pixel *src, Rect area, int rotation);
};
struct Display {
    int fd = -1;
    Target target;
    std::vector<Pixel> offscreen;
    virtual ~Display();
    virtual bool present(const Pixel *src, const std::vector<Rect> &dirty, int rotation);
    bool capture(const string &path);
};
using Screen = std::unique_ptr<Display>;
Screen chooseDisplay(const Config &, std::function<Screen(string, string)> probe);
Screen openDisplay(const Config &);
Screen kms(int fd);
