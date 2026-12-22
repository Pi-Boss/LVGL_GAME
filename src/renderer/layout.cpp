#include "layout.hpp"
static Rect center(int x, int y, int w, int h) {
    return {x - w / 2, y - h / 2, w, h};
}
Layout::Layout(int W, int H, bool k, bool f)
    : w(W), h(H), unit(std::min(w, h)), wide(w * 10 >= h * 13), keys(k && !f), full(f) {
    int u = unit;
    wing = std::min(int(w * .228), int(.46 * u));
    int mw = w - 2 * (wide && keys ? wing : u / 30), mh = h - u / 12, mid = h / 2;
    if (!wide || !keys) {
        int header = u * .125;
        mh = h - header - (keys ? std::min(int(h * .39), int(.75 * u)) : u / 22);
        mid = header + mh / 2;
    }
    if (full) {
        mw = w;
        mh = h;
        mid = h / 2;
    }
    double scale = std::min(mw / 160., mh / 144.);
    if (!full && floor(scale) >= .87 * scale)
        scale = floor(scale);
    int sw = std::max(10, int(scale * 16) * 10);
    screen = center(w / 2, mid, sw, sw * 9 / 10);
    if (full)
        return;
    int bar = std::min(int(.105 * u), wing / 3), top = wide && keys ? u / 9 : u / 16;
    int right = wide && keys ? w - wing / 2 : w - bar * 3 / 2;
    pause = center(right + bar * 2 / 3, top, bar, bar);
    settings = center(right - bar * 2 / 3, top, bar, bar);
    int deck = screen.y + screen.h + u / 28;
    int cy = wide ? h * .515 : deck + (h - deck) * .435;
    bool compact = h < w * 1.26;
    int x = wide ? wing / 2 : (compact ? w * .194 : w * .228);
    int d = wide ? wing * .73 : std::min(w * .35, (h - deck) * (compact ? .53 : .63));
    pad = center(x, cy, d, d);
    int r = d * .46;
    a = center(w - x + d * .30, cy - d * .14, r, r);
    b = center(w - x - d * .30, cy + d * .14, r, r);
    int cap = wide ? wing * .52 : std::min(w * (compact ? .153 : .196), d * .87);
    int bottom = wide ? h * .845 : deck + (h - deck) * .83;
    int sx = wide ? x : w / 2 - int(cap * .68);
    select = center(sx, bottom, cap, cap * .32);
    start = center(w - sx, bottom, cap, cap * .32);
}
unsigned Layout::hit(Point p) const {
    if (full)
        return GB_MENU;
    if (pause.grow(unit / 60).has(p))
        return GB_MENU;
    if (settings.grow(unit / 60).has(p))
        return GB_SETTINGS;
    if (!keys)
        return 0;
    if (select.grow(select.h / 2).has(p))
        return GB_KEY_SELECT;
    if (start.grow(start.h / 2).has(p))
        return GB_KEY_START;
    for (auto q : {a, b})
        if (std::hypot(p.x - q.cx(), p.y - q.cy()) <= q.w * .64)
            return q.x == a.x ? GB_KEY_A : GB_KEY_B;
    if (!pad.grow(pad.w / 11).has(p))
        return 0;
    int dx = p.x - pad.cx(), dy = p.y - pad.cy(), ax = abs(dx), ay = abs(dy);
    if (std::max(ax, ay) < pad.w / 10)
        return 0;
    unsigned m = 0;
    if (ax * 2 >= ay)
        m |= dx > 0 ? GB_KEY_RIGHT : GB_KEY_LEFT;
    if (ay * 2 >= ax)
        m |= dy > 0 ? GB_KEY_DOWN : GB_KEY_UP;
    return m;
}
Scale::Scale(Rect r) : dst(r) {
    for (int x = 0; x < r.w; x++)
        cols.push_back(x * 160 / r.w);
    for (int y = 0; y < r.h; y++)
        rows.push_back(y * 144 / r.h * 160);
}
void Scale::draw(const Pixel *frame, Pixel *out, int pitch) const {
    for (int y = 0; y < dst.h; y++) {
        auto p = out + (y + dst.y) * pitch + dst.x;
        if (y && rows[y] == rows[y - 1]) {
            memcpy(p, p - pitch, dst.w * 4);
            continue;
        }
        auto line = frame + rows[y];
        for (int x = 0; x < dst.w; x++)
            p[x] = line[cols[x]] | 0xff000000;
    }
}
