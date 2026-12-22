#include "art.hpp"
using namespace art;
static Rect moveY(Rect a, int n) {
    a.y += n;
    return a;
}
void UI::game() {
    layout = Layout(w, h, cfg.keys, cfg.full);
    scale = Scale(layout.screen);
    auto &l = layout;
    Paint p(*this);
    p.sky(cfg.fx);
    int edge = std::max(2, u / 50), line = std::max(1, u / 220);
    if (!cfg.full) {
        Rect q = l.screen;
        p.box(moveY(q.grow(edge), edge / 3), 0x161330, edge);
        p.box(q.grow(edge), 0x8583c5, edge, 0x514785);
        p.box(q.grow(edge - line), 0x242444, edge - line, 0x111029);
        p.box(q.grow(edge / 2), 0x080b1c, edge / 3);
        bool side = l.wide && l.keys;
        int x = side ? l.wing / 2 : w / 2, y = l.pause.cy();
        p.logo(x, y, side ? l.wing * .90 : u * .37);
        int ledX = side ? x - u / 13 : u / 15, ledY = side ? y + u / 12 : y;
        p.disc(ledX, ledY, u / 55, 0x1e2642);
        p.disc(ledX, ledY, u / 85, 0x91ff94);
        p.text(ledX + u / 34, ledY, u / 34, "POWER", lilac, u / 5, false);
        for (auto q : {l.settings, l.pause}) {
            p.box(moveY(q, line * 2), ink, q.w / 3);
            p.box(q, 0x716aa6, q.w / 3, 0x46427c);
            p.box(q.grow(-line), 0x373362, q.w / 3);
            int s = std::max(1, q.w / 10);
            if (q.x == l.pause.x) {
                for (int i : {-2, 1})
                    p.box({q.cx() + i * s, q.cy() - s * 2, s, 4 * s + 1}, foam);
            } else
                for (int i = -1; i <= 1; i++) {
                    p.box({q.cx() - 2 * s, q.cy() + 2 * s * i, 4 * s, s}, mint);
                    p.disc(q.cx() + (i ? 1 : -1) * s, q.cy() + 2 * s * i + s / 2, s, mint);
                }
        }
        if (!l.wide && l.keys) {
            int s = u / 80;
            for (int i = 0; i < 5; i++)
                p.box({w - u / 5 + i * s * 2, l.start.cy() - s * 2 - i * s / 2, s, 6 * s}, ink, s / 2);
        }
    }
    base = scene;
    digits.clear();
    last = 0;
    buttons.clear();
    controls(0, true);
    lv_obj_invalidate(canvas);
}
void UI::controls(unsigned mask, bool all) {
    if (!layout.keys)
        return;
    Paint p(*this);
    auto &l = layout;
    int line = std::max(1, u / 190);
    auto restore = [&](Rect q) {
        if (all)
            return;
        q = q.grow(std::max(line * 4, q.h / 8));
        int left = std::max(0, q.x), right = std::min(w, q.x + q.w);
        for (int y = std::max(0, q.y); y < std::min(h, q.y + q.h); y++)
            std::copy_n(base.data() + w * y + left, right - left, scene.data() + w * y + left);
        invalidate(q);
    };
    if (all || ((last ^ mask) & 15)) {
        Rect q = l.pad;
        restore(q);
        int x = q.cx(), y = q.cy(), r = q.w / 2, b = q.w / 6;
        p.disc(x, y, r + line * 3, 0x171333, 0x7466ac);
        p.disc(x, y, r + line * 2, 0x302955);
        for (int i = 0; i < 3; i++) {
            int d = i == 0 ? line * 3 : i == 1 ? -line : 0;
            int k = i == 2 ? line : 0;
            auto color = i == 0 ? 0x090b1a : i == 1 ? 0x575a7c : 0x1e2137;
            p.box({x - r + k, y - b + d + k, 2 * (r - k), 2 * (b - k)}, color, b / 4);
            p.box({x - b + k, y - r + d + k, 2 * (b - k), 2 * (r - k)}, color, b / 4);
        }
        p.disc(x, y, b * 2 / 3, 0x0c1020, 0x3c3c5d);
        for (int i = 0; i < 4; i++) {
            int dx = i == 0 ? 1 : i == 1 ? -1 : 0, dy = i == 2 ? -1 : i == 3 ? 1 : 0;
            bool down = mask & (1 << i);
            if (down)
                p.box({x + dx * 2 * b - b + line, y + dy * 2 * b - b + line, 2 * b - 2 * line,
                       2 * b - 2 * line},
                      0x386479, b / 4);
            for (int j = 0; j < b * 3 / 4; j++)
                for (int k = -j; k <= j; k++)
                    p.pixel(x + dx * (r - b / 2 - j) + dy * k, y + dy * (r - b / 2 - j) + dx * k,
                            down ? mint : 0x9296ba);
        }
    }
    for (int key : {GB_KEY_A, GB_KEY_B, GB_KEY_START, GB_KEY_SELECT}) {
        if (!all && !((last ^ mask) & key))
            continue;
        bool down = key & mask;
        Rect q = key == 16 ? l.a : key == 32 ? l.b : key == 64 ? l.select : l.start;
        restore(q);
        int x = q.cx(), y = q.cy(), r = q.w / 2, d = down ? line * 2 : 0;
        if (key <= 32) {
            p.disc(x, y + line, r + line * 3, 0x17122d, 0x8570ba);
            p.disc(x, y + line, r + line * 2, 0x130e2c);
            p.disc(x, y + line, r, 0x7d1854);
            p.disc(x, y - line + d, r - line, down ? mint : 0xff9cbf, 0xb71962);
            p.disc(x, y - line + d, r - line * 2, down ? 0xcc3166 : 0xff528a, down ? 0xab0c50 : 0xe41868);
            p.text(x, y - line + d, r * .94, key == 16 ? "A" : "B", foam, q.w);
        } else {
            p.box(q.grow(line * 2), 0x15122e, q.h);
            p.box(moveY(q, d - line), down ? mint : 0xaaa2db, q.h, down ? 0x32b2ad : 0x7467af);
            p.text(x, y + d - line, q.h * .52, key == 64 ? "SELECT" : "START", ink, q.w - 2);
        }
    }
    last = mask;
}
void UI::fps(string s) {
    Paint p(*this);
    Rect q{w / 2 - u / 8, 0, u / 4, u / 16};
    if (!cfg.full) {
        q.x = u / 50;
        q.y = layout.wide && layout.keys ? u / 4 : u / 32;
    }
    p.box(q, ink, u / 100);
    p.text(q.cx(), q.cy(), u / 30, s, mint, q.w);
    if (cfg.full) {
        overlay = q;
        digits.resize(q.w * q.h);
        for (int j = 0; j < q.h; j++)
            std::copy_n(scene.data() + (q.y + j) * w + q.x, q.w, digits.data() + j * q.w);
    }
    invalidate(q);
}
void UI::menu(Page page, const std::vector<Item> &list, int sel, string info) {
    Paint p(*this);
    buttons.clear();
    p.sky(cfg.fx);
    bool wide = w >= 1.25 * h;
    int ph = wide ? h * .88 : std::min(double(h * .71), w * 1.11);
    int pw = wide ? std::min(w * .555, h * 1.04) : w * .90;
    int px = wide ? w * .945 - pw : (w - pw) / 2, py = wide ? (h - ph) / 2 : h - ph - u / 14;
    int x = wide ? px / 2 : w / 2;
    int r = std::max(1, ph / 25), line = std::max(1, ph / 180);
    string title = page == Page::Library    ? "Game library"
                   : page == Page::Pause    ? "Paused"
                   : page == Page::Settings ? "Settings"
                                            : "Save states";
    if (wide) {
        p.planet(x, h * .35, std::min(px * .235, h * .175));
        p.logo(x, h * .65, std::min(int(px * .83), int(h * .65)));
        p.text(x, h * .784, u / 26, "P O C K E T    /    0 8", foam, px * .85);
    } else {
        p.planet(w * .20, py / 2, std::min(py * .25, w * .09));
        p.logo(w * .62, py * .48, std::min(w * .55, py * 1.5));
    }
    Rect panel{px, py, pw, ph};
    p.box(moveY(panel, line * 4), ink, r);
    p.box(panel, 0x877aca, r, 0x524581);
    p.box(panel.grow(-line), 0x24244b, r, 0x171935);
    int m = std::min(pw / 15, ph / 20), inner = pw - 2 * m;
    p.text(px + m, py + ph * .092, ph * .068, title, foam, inner * .80, false);
    if (page != Page::Library) {
        Rect back{px + pw - m - ph / 8, py + ph / 25, ph / 8, ph / 10};
        buttons.push_back({back, BackAction});
        p.box(back, 0x3b3a64, r / 2);
        int span = ph / 40;
        for (int j = -span; j <= span; j++)
            p.box({back.cx() - span / 2 + abs(j), back.cy() + j, std::max(2, span / 2), 1}, mint);
    } else
        for (int i = 0; i < 3; i++)
            p.box({px + pw - m - ph / 10 + i * ph / 27, py + ph / 13, ph / 48, ph / 31},
                  i == 0   ? berry
                  : i == 1 ? 0xffbb71
                           : mint,
                  line);
    int n = list.size(), count = std::min(n, 5);
    int begin = std::clamp(sel - 2, 0, std::max(0, n - count));
    int step = ph * .137, top = py + ph * .175;
    if (page == Page::Library && !list.empty() && list.front().action < 0) {
        p.cart(panel.cx(), top + step / 2, ph / 9, lilac);
        p.text(panel.cx(), top + step * 1.45, ph * .051, "No games yet", foam, inner);
        p.text(panel.cx(), top + step * 2.05, ph * .041, "Add .gb or .gbc files to", lilac, inner);
        p.text(panel.cx(), top + step * 2.61, ph * .047, cfg.roms, mint, inner);
        top += 3 * step;
    }
    if (page == Page::Library && list.front().action >= 0)
        step = ph * .685 / count;
    for (int j = 0; j < count; j++) {
        int i = j + begin;
        auto &item = list[i];
        bool on = i == sel;
        Rect q{px + m, top + j * step, inner, step - ph / 60};
        buttons.push_back({q, item.action});
        p.box(moveY(q, line * 2), on ? 0x248998 : 0x10132d, r / 2);
        p.box(q, on ? 0x86ffe0 : 0x393761, r / 2, on ? 0x4ce0c6 : 0x302f56);
        int left = q.x + q.h / 3;
        if (item.action >= 0) {
            p.cart(left + q.h / 8, q.cy(), q.h * .59, on ? ink : lilac);
            left += q.h * .64;
        } else if (on) {
            for (int k = 0; k < q.h / 6; k++)
                p.box({left + k, q.cy() - q.h / 6 + k, 1, 2 * (q.h / 6 - k)}, ink);
            left += q.h / 3;
        } else
            left += q.h / 3;
        int valueW = item.value.empty() ? 0 : q.w * .30;
        p.text(left, q.cy(), ph * .048, item.name, on ? ink : foam, q.x + q.w - left - valueW - q.h / 4,
               false);
        if (valueW)
            p.text(q.x + q.w - valueW / 2 - q.h / 8, q.cy(), ph * .041, item.value, on ? 0x25455b : mint,
                   valueW);
    }
    int by = py + ph * .918;
    if (info.empty())
        info = std::to_string(sel + 1) + "  /  " + std::to_string(n);
    p.text(panel.cx(), by, ph * .042, info, lilac, inner * .62);
    for (int i : {-1, 1}) {
        Rect q{panel.cx() + i * (inner / 2 - ph / 14) - ph / 14, by - ph / 20, ph / 7, ph / 10};
        buttons.push_back({q, i < 0 ? -1 : -2});
        p.box(q, 0x363459, q.h / 3);
        for (int k = 0; k < ph / 45; k++)
            p.box({q.cx() - k, q.cy() + i * (ph / 90 - k), 2 * k + 1, 1}, foam);
    }
    lv_obj_invalidate(canvas);
}
