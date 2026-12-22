#pragma once
#include "common.hpp"
#include "input/input.h"
struct Layout {
    int w, h, unit, wing;
    bool wide, keys, full;
    Rect screen, pad, a, b, start, select, pause, settings;
    Layout(int w, int h, bool keys = true, bool full = false);
    unsigned hit(Point p) const;
};
struct Scale {
    Rect dst;
    std::vector<int> cols, rows;
    explicit Scale(Rect r);
    void draw(const Pixel *frame, Pixel *out, int pitch) const;
};
