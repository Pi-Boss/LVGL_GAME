#pragma once
#include <lvgl.h>
#include "display/display.hpp"
#include "renderer/layout.hpp"
constexpr int BackAction = -5;
enum class Page { Library, Game, Pause, Slots, Settings };
struct Item {
    string name, value;
    int action;
};
struct Button {
    Rect box;
    int action;
};
struct UI {
    Display &display;
    Config &cfg;
    int w, h, u;
    Layout layout;
    Scale scale;
    lv_display_t *disp;
    lv_obj_t *canvas;
    std::vector<Pixel> scene, render, base;
    std::vector<Rect> damage;
    Rect overlay;
    std::vector<Pixel> digits;
    std::vector<Button> buttons;
    unsigned last = 0;
    bool failed = false;
    long long flushUs = 0, scaleUs = 0;
    int refreshes = 0;
    UI(Display &d, Config &c);
    ~UI();
    void game();
    void controls(unsigned mask, bool all = false);
    void frame(const Pixel *src);
    void fps(string s);
    void menu(Page page, const std::vector<Item> &list, int sel, string info);
    void refresh();

  private:
    void invalidate(Rect q);
};
