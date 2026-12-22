#include "art.hpp"
#include "../../assets/fonts/han.inc"
namespace art {
Pixel mix(Pixel a, Pixel b, int t) {
    unsigned l = 255 - t;
    return ((((a & 0xff00ff) * l + (b & 0xff00ff) * t) >> 8) & 0xff00ff) |
           ((((a & 0xff00) * l + (b & 0xff00) * t) >> 8) & 0xff00);
}
void Paint::pixel(int x, int y, Pixel c, int opacity) {
    if (unsigned(x) >= unsigned(w) || unsigned(y) >= unsigned(h))
        return;
    auto &d = data[y * w + x];
    d = (opacity == 255 ? c : mix(d, c, opacity)) | 0xff000000;
}
void Paint::box(Rect q, Pixel c, int radius, Pixel bottom) {
    int r = std::max(0, std::min({radius, q.w / 2, q.h / 2}));
    for (int j = 0; j < q.h; j++) {
        int y = q.y + j;
        if (y < 0 || y >= h)
            continue;
        double dy = std::max(0., r - .5 - std::min(j, q.h - 1 - j));
        double inset = r - sqrt(r * r - dy * dy);
        int k = ceil(inset);
        int l = std::max(0, q.x + k), end = std::min(w, q.x + q.w - k);
        Pixel col = bottom ? mix(c, bottom, j * 255 / q.h) : c;
        if (l < end)
            std::fill(data.begin() + y * w + l, data.begin() + y * w + end, col | 0xff000000);
        if (k) {
            pixel(q.x + k - 1, y, col, (k - inset) * 255);
            pixel(q.x + q.w - k, y, col, (k - inset) * 255);
        }
    }
}
void Paint::disc(int x, int y, int r, Pixel c, Pixel bottom) {
    box({x - r, y - r, 2 * r, 2 * r}, c, r, bottom);
}
void Paint::text(int x, int y, int size, string s, Pixel c, int maxWidth, bool center) {
    static const lv_font_t *fonts[] = {
        &lv_font_montserrat_10, &lv_font_montserrat_12, &lv_font_montserrat_14, &lv_font_montserrat_16,
        &lv_font_montserrat_18, &lv_font_montserrat_20, &lv_font_montserrat_24, &lv_font_montserrat_28,
        &lv_font_montserrat_32, &lv_font_montserrat_38, &lv_font_montserrat_44, &lv_font_montserrat_48};
    const lv_font_t *f = fonts[0];
    for (auto font : fonts)
        if (font->line_height <= size * 1.29)
            f = font;
    // Reserve a fixed cell for each CJK ideograph. Other UI glyphs come from LVGL.
    int cell = std::max(14, size);
    std::vector<unsigned> chars;
    for (size_t i = 0; i < s.size();) {
        unsigned char ch = s[i++];
        if (ch >= 32 && ch < 127)
            chars.push_back(ch);
        else if ((ch & 240) == 224 && i + 1 < s.size()) {
            unsigned code = ((ch & 15) << 12) | ((s[i] & 63) << 6) | (s[i + 1] & 63);
            i += 2;
            chars.push_back(code >= 0x4e00 && code <= 0x9fff ? code : '?');
        } else if ((ch & 192) != 128)
            chars.push_back('?');
    }
    auto width = [&]() {
        int n = 0;
        for (size_t i = 0; i < chars.size(); i++)
            n += chars[i] > 127
                     ? cell
                     : lv_font_get_glyph_width(f, chars[i], i + 1 < chars.size() ? chars[i + 1] : 0);
        return n;
    };
    if (width() > maxWidth) {
        int dots = 3 * lv_font_get_glyph_width(f, '.', 0);
        while (!chars.empty() && width() + dots > maxWidth)
            chars.pop_back();
        chars.insert(chars.end(), 3, '.');
    }
    if (center)
        x -= width() / 2;
    int baseline = y + f->line_height / 2 - f->base_line;
    for (size_t i = 0; i < chars.size(); i++) {
        if (chars[i] > 127) {
            auto rows = han[chars[i] - 0x4e00];
            for (int j = 0; j < cell; j++)
                for (int k = 0; k < cell; k++)
                    if (rows[j * 16 / cell] & (1 << (k * 16 / cell)))
                        pixel(x + k, y - cell / 2 + j, c);
            x += cell;
            continue;
        }
        lv_font_glyph_dsc_t g{};
        if (!lv_font_get_glyph_dsc(f, &g, chars[i], i + 1 < chars.size() ? chars[i + 1] : 0))
            continue;
        if (g.box_w && g.box_h) {
            uint8_t alpha[64 * 64];
            lv_draw_buf_t buf{};
            lv_draw_buf_init(&buf, g.box_w, g.box_h, LV_COLOR_FORMAT_A8, 0, alpha, sizeof alpha);
            if (lv_font_get_glyph_bitmap(&g, &buf)) {
                for (int j = 0; j < g.box_h; j++)
                    for (int k = 0; k < g.box_w; k++)
                        pixel(x + g.ofs_x + k, baseline - g.box_h - g.ofs_y + j, c,
                              alpha[j * buf.header.stride + k]);
            }
        }
        lv_font_glyph_release_draw_data(&g);
        x += g.adv_w;
    }
}
void Paint::logo(int x, int y, int width) {
    // LVGLGAME in two colors, one five-bit mask per scanline.
    static constexpr int rows[][7] = {
        {16, 16, 16, 16, 16, 16, 31}, // L
        {17, 17, 17, 17, 17, 10, 4},  // V
        {14, 17, 16, 23, 17, 17, 14}, // G
        {16, 16, 16, 16, 16, 16, 31}, // L
        {14, 17, 16, 23, 17, 17, 14}, // G
        {14, 17, 17, 31, 17, 17, 17}, // A
        {17, 27, 21, 21, 17, 17, 17}, // M
        {31, 16, 16, 30, 16, 16, 31}, // E
    };
    constexpr int count = sizeof(rows) / sizeof(rows[0]);
    constexpr int columns = count * 6;
    const int p = std::max(1, width / columns);
    x -= columns * p / 2;
    y -= 7 * p / 2;
    for (int layer = 2; layer >= 0; --layer)
        for (int i = 0; i < count; i++)
            for (int j = 0; j < 7; j++)
                for (int k = 0; k < 5; k++)
                    if (rows[i][j] & (16 >> k)) {
                        const int col = i * 6 + (i >= 4) + k;
                        Rect dot{x + col * p, y + j * p, p, p};
                        if (layer == 2)
                            box(dot.grow(std::max(1, p * 2 / 3)), ink);
                        else {
                            dot.y += layer * p;
                            box(dot, layer ? 0x7139a1 : i < 4 ? foam : mint);
                        }
                    }
}
void Paint::sky(bool fx) {
    box({0, 0, w, h}, 0x111434, 0, 0x4b3985);
    if (!fx)
        return;
    int s = std::max(1, u / 145);
    unsigned seed = 137;
    auto rnd = [&](unsigned n) {
        seed = seed * 1664525 + 1013904223;
        return int((seed >> 8) % n);
    };
    for (int y = h / 3; y < h * .84; y += s)
        box({0, y, w, s}, mix(0x242053, 0xb65998, (y - h / 3) * 420 / h));
    for (int i = 0; i < 180 * w / u; i++) {
        int x = rnd(w), y = rnd(h * 3 / 4), r = i % 14 ? 0 : s * 2;
        Pixel col = i % 5 ? 0x7d70c4 : i % 2 ? foam : mint;
        box({x - r, y, 2 * r + s, s}, col);
        box({x, y - r, s, 2 * r + s}, col);
    }
    for (int i = 0; i < 14; i++) {
        int x = rnd(w), y = h / 2 + rnd(h / 4);
        for (int j = 0; j < 3; j++)
            box({x + rnd(20) * s, y + j * 2 * s, (8 + rnd(30)) * s, s}, 0xae599c);
    }
    for (int layer = 0; layer < 3; layer++) {
        Pixel tones[] = {0x684290, 0x422e74, 0x251f50};
        for (int x = 0; x < w; x += s) {
            double t = double(x) / u + layer * 3.4;
            double ridge = .074 * sin(12 * t) + .032 * cos(t * 25) + .016 * sin(t * 42);
            int y = int(h * (.745 + layer * .092 + ridge) / s) * s;
            box({x, y, s, h - y}, tones[layer]);
            if (layer < 2 && sin(t * 12 + 1.5) > -.1)
                box({x, y, s, s * (1 + rnd(4))}, layer ? 0x583887 : 0x9955a2);
            if (layer == 2 && rnd(4) == 1) {
                int height = 4 + rnd(10);
                for (int j = 0; j < height; j++) {
                    int b = j / 3;
                    box({x - b * s, y + (j - height) * s, (2 * b + 1) * s, s}, 0x251f50);
                }
            }
        }
    }
    for (int y = h - 5 * s; y < h; y += 2 * s)
        box({0, y, w, s}, 0x191939);
}
void Paint::planet(int x, int y, int r) {
    int p = std::max(1, r / 22);
    for (int j = -22; j <= 22; j++)
        for (int i = -22; i <= 22; i++) {
            int d = i * i + j * j;
            if (d > 484)
                continue;
            int t = std::clamp((j + 22) / 6, 0, 7);
            Pixel shades[] = {0xffedab, 0xffcb92, 0xff9c87, 0xf27891,
                              0xe95390, 0xb9438f, 0x8a398e, 0x643585};
            Pixel c = shades[t];
            if (i + j > 20 || d > 452)
                c = shades[std::min(t + 1, 7)];
            if ((j == -9 && i < 3) || (j == 3 && i > -7) || (j == 6 && i > 4))
                c = shades[t - 1];
            box({x + i * p, y + j * p, p, p}, c);
        }
    for (int i = -35; i <= 35; i++) {
        int arc = int(6 * sqrt(1. - i * i / 1225.));
        for (int j : {-arc, arc}) {
            int b = j - i / 3;
            if (j < 0 && i * i + b * b < 484)
                continue;
            box({x + i * p, y + b * p, p, p * 3}, j > 0 ? 0xffddb0 : 0xda8db2);
            box({x + i * p, y + (b + 3) * p, p, p}, 0x9f5fa3);
        }
    }
}
void Paint::cart(int x, int y, int size, Pixel color) {
    int p = std::max(1, size / 11);
    Pixel detail = color == ink ? mint : ink;
    box({x - 5 * p, y - 5 * p, 10 * p, 11 * p}, color, p);
    box({x - 3 * p, y - 5 * p, 6 * p, 3 * p}, detail);
    box({x - p, y - 5 * p, p, 2 * p}, color);
    box({x - 3 * p, y, 6 * p, 4 * p}, detail);
    box({x - 2 * p, y + p, 4 * p, p}, color);
}
} // namespace art
