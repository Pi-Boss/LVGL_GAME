#pragma once
#include "ui.hpp"
namespace art {
constexpr Pixel ink = 0x12132e, foam = 0xfff4dc, mint = 0x57f5d0, lilac = 0xb9b4eb, berry = 0xff4987;
Pixel mix(Pixel a, Pixel b, int t);
struct Paint {
    int w, h, u;
    std::vector<Pixel> &data;
    explicit Paint(UI &ui) : w(ui.w), h(ui.h), u(ui.u), data(ui.scene) {}
    void pixel(int x, int y, Pixel c, int opacity = 255);
    void box(Rect q, Pixel c, int radius = 0, Pixel bottom = 0);
    void disc(int x, int y, int r, Pixel c, Pixel bottom = 0);
    void text(int x, int y, int size, string s, Pixel c, int maxWidth, bool center = true);
    void logo(int x, int y, int width);
    void sky(bool fx);
    void planet(int x, int y, int r);
    void cart(int x, int y, int size, Pixel color);
};
} // namespace art
