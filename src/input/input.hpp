#pragma once
#include "renderer/layout.hpp"
#include <linux/input.h>
#include <memory>
struct Contact {
    int x = 0, y = 0;
    bool down = false, begin = false;
};
struct EventDevice {
    string path;
    int fd = -1, slot = 0;
    bool touch = false, mt = false, stick = false, ignore = false;
    input_absinfo x{}, y{};
    std::array<Contact, 32> fingers{};
    std::array<bool, KEY_MAX + 1> held{};
    unsigned axes[4] = {}, mask = 0;
    ~EventDevice();
    bool setup(string path, const Config &cfg);
    void event(const input_event &e);
    unsigned report(const Layout &l, int rotation, std::vector<Point> &taps);
};
struct Input {
    std::vector<std::unique_ptr<EventDevice>> devices;
    std::vector<Point> taps;
    unsigned held = 0, edge = 0, blocked = 0;
    long long scanAt = 0;
    void poll(const Config &cfg, const Layout &l);
    void release();
};
