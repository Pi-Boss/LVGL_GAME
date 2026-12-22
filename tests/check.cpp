#include "app/app.hpp"
#include "emulator/bridge.h"
#include <cassert>
#include <unistd.h>
#include <sys/stat.h>
#include <ctime>
#include <set>
extern "C" {
void rtc_latch(unsigned char);
void rtc_write(unsigned char);
void mbc_write(int, unsigned char);
unsigned char mem_read(int);
}
static bool overlap(Rect a, Rect b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}
static void layout() {
    int sizes[][2] = {{480, 272},   {640, 480}, {800, 480}, {1024, 600}, {1280, 720},
                      {1920, 1080}, {272, 480}, {480, 800}, {600, 1024}, {720, 1280},
                      {1080, 1920}, {480, 480}, {777, 663}, {2560, 720}};
    for (auto &s : sizes) {
        Layout l(s[0], s[1]);
        Rect bounds{0, 0, l.w, l.h};
        assert(l.screen.w * 9 == l.screen.h * 10);
        for (auto a : {l.pad, l.a, l.b, l.start, l.select, l.pause, l.settings}) {
            assert(a.w > 0 && a.h > 0 && bounds.has({a.x, a.y}) &&
                   bounds.has({a.x + a.w - 1, a.y + a.h - 1}));
            assert(!overlap(a, l.screen));
        }
        auto mid = [](Rect q) { return Point{q.cx(), q.cy()}; };
        assert(l.hit(mid(l.a)) == 16 && l.hit(mid(l.b)) == 32);
        assert((l.hit(mid(l.start)) | l.hit(mid(l.select))) == 192);
        for (int dx : {-1, 1})
            for (int dy : {-1, 1})
                assert(l.hit({l.pad.cx() + dx * l.pad.w / 4, l.pad.cy() + dy * l.pad.h / 4}) ==
                       unsigned((dx < 0 ? 2 : 1) | (dy < 0 ? 4 : 8)));
        assert(!l.hit(mid(l.screen)));
    }
    Frame src;
    for (size_t i = 0; i < src.size(); i++)
        src[i] = i;
    for (int w : {80, 160, 320, 470}) {
        Scale sc({0, 0, w, w * 9 / 10});
        std::vector<Pixel> buf(w * sc.dst.h);
        sc.draw(src.data(), buf.data(), w);
        for (int y = 0; y < sc.dst.h; y++)
            for (int x = 0; x < w; x++)
                assert((buf[y * w + x] & 0xffffff) == unsigned(y * 144 / sc.dst.h * 160 + x * 160 / w));
    }
}
static void display() {
    Config c;
    int calls = 0;
    auto d = chooseDisplay(c, [&](string kind, string) -> Screen {
        ++calls;
        if (kind == "drm") {
            assert(calls == 1);
            return {};
        }
        assert(calls == 2);
        return std::make_unique<Display>();
    });
    assert(d && calls == 2);
    c.display = "drm";
    c.device = "/dev/null";
    assert(!openDisplay(c));
    c.display = "fb";
    assert(!openDisplay(c));
    uint8_t data[48];
    memset(data, 0xcc, sizeof data);
    Pixel src[] = {0xffff0000, 0xff00ff00, 0xff0000ff, 0xff123456, 0xff456789, 0xffabcdef};
    Target rgb{3, 2, 9, 2, data + 1, {11, 5, 0}, {5, 6, 0}, {0, 5, 0}, {}};
    rgb.copy(src, {0, 0, 3, 2}, 0);
    assert(data[0] == 204 && data[2] == 0xf8 && data[3] == 0xe0 && data[4] == 7 && data[5] == 31 &&
           data[7] == 204 && data[10] == 0xaa);
    Target bgr{3, 2, 12, 3, data, {0, 8, 0}, {8, 8, 0}, {16, 8, 0}, {}};
    bgr.copy(src, {0, 0, 3, 2}, 0);
    assert(data[0] == 255 && data[1] == 0 && data[2] == 0 && data[8] == 255);
    for (int r : {0, 90, 180, 270}) {
        Target t{3, 2, 16, 4, data};
        int width = r % 180 ? 2 : 3;
        t.copy(src, {0, 0, width, 6 / width}, r);
        for (int y = 0; y < 2; y++)
            for (int x = 0; x < 3; x++) {
                auto p = logical({x, y}, 3, 2, r);
                Pixel v;
                memcpy(&v, data + y * 16 + x * 4, 4);
                assert(v == src[p.y * width + p.x]);
            }
    }
}
static void input() {
    Layout l(800, 480);
    std::vector<Point> taps;
    EventDevice d;
    d.touch = d.mt = true;
    d.x.maximum = 799;
    d.y.maximum = 479;
    auto send = [&](int code, int val) {
        input_event e{};
        e.type = EV_ABS;
        e.code = code;
        e.value = val;
        d.event(e);
    };
    auto finger = [&](int i, int x, int y) {
        send(ABS_MT_SLOT, i);
        send(ABS_MT_TRACKING_ID, i);
        send(ABS_MT_POSITION_X, x);
        send(ABS_MT_POSITION_Y, y);
    };
    for (auto q : {l.a, l.b}) {
        finger(0, l.pad.x + 5, l.pad.cy());
        finger(1, q.cx(), q.cy());
        unsigned want = 2 | (q.x == l.a.x ? 16 : 32);
        assert(d.report(l, 0, taps) == want);
        assert(d.report(l, 0, taps) == want);
        send(ABS_MT_SLOT, 0);
        send(ABS_MT_POSITION_X, l.pad.x + l.pad.w - 5);
        assert(d.report(l, 0, taps) == want - 1);
        send(ABS_MT_POSITION_X, 400);
        assert(d.report(l, 0, taps) == want - 2);
        send(ABS_MT_SLOT, 1);
        send(ABS_MT_TRACKING_ID, -1);
        assert(!d.report(l, 0, taps));
    }
    finger(0, l.a.cx(), l.a.cy());
    finger(1, l.b.cx(), l.b.cy());
    assert(d.report(l, 0, taps) == 48);
    input_event e{};
    e.type = EV_SYN;
    e.code = SYN_DROPPED;
    d.event(e);
    assert(!d.report(l, 0, taps));
    e.code = SYN_REPORT;
    d.event(e);
    d.x.maximum = 958;
    d.y.maximum = 1598;
    finger(0, 2 * (479 - l.a.cy()), 2 * l.a.cx());
    assert(d.report(l, 90, taps) == 16);
    d.mt = false;
    d.x.maximum = 799;
    d.y.maximum = 479;
    send(ABS_X, l.b.cx());
    send(ABS_Y, l.b.cy());
    e.type = EV_KEY;
    e.code = BTN_TOUCH;
    e.value = 1;
    d.event(e);
    assert(d.report(l, 0, taps) == 32);
    e.value = 0;
    d.event(e);
    assert(!d.report(l, 0, taps));
    Config c;
    Input in;
    in.scanAt = micros() + 1000000;
    gb_input_press(16);
    gb_input_press(4);
    in.poll(c, l);
    assert(in.held == 20);
    gb_input_release(4);
    in.poll(c, l);
    assert(in.held == 16);
    in.release();
    in.poll(c, l);
    assert(!in.held);
}
static void core(string base, string roms) {
    Config c;
    c.saves = base;
    c.roms = roms;
    auto gb = roms + "/Dawn.gb", gbc = roms + "/Dusk.gbc";
    Emulator e;
    assert(!e.open(c, "absent.gb"));
    assert(atomicWrite(base + "/bad.gbc", "abc", 3));
    assert(!e.open(c, base + "/bad.gbc"));
    assert(e.open(c, gbc));
    string dir = e.files.dir;
    assert(e.open(c, gb));
    assert(e.files.dir != dir);
    for (int i = 0; i < 24; i++)
        assert(core_frame(0));
    std::set<Pixel> gray(core_pixels(), core_pixels() + 23040);
    assert(gray.size() >= 3);
    assert(e.open(c, gbc));
    for (int i = 0; i < 24; i++)
        assert(core_frame(16));
    std::set<Pixel> color(core_pixels(), core_pixels() + 23040);
    assert(color.size() > 12);
    size_t n;
    auto ram = core_ram(&n);
    assert(n == 32768 && ram[0] == 0 && !(ram[1] & 1));
    int samples;
    core_samples(&samples);
    assert(samples > 1050 && samples < 1150);
    unsigned s;
    int flags;
    core_set_clock(511 * 86400 + 86399, 0);
    core_elapsed(1);
    assert(core_clock(&s, &flags) && !s && flags == 2);
    core_set_clock(45, 1);
    core_elapsed(200);
    core_clock(&s, &flags);
    assert(s == 45);
    mbc_write(0x4000, 12);
    rtc_write(1);
    rtc_latch(0);
    rtc_latch(1);
    assert(mem_read(0xa000) == 1);
    core_clock(&s, &flags);
    assert(s == 256 * 86400 + 45);
    for (int i = 1; i <= 3; i++) {
        ram[300] = i;
        assert(e.files.snapshot(i, true));
    }
    for (int i = 1; i <= 3; i++) {
        assert(e.files.snapshot(i, false));
        assert(ram[300] == i);
        assert(core_frame(0));
    }
    auto bytes = readBytes(e.files.slot(1), 200000);
    bytes[100] ^= 1;
    assert(atomicWrite(e.files.slot(1), bytes.data(), bytes.size()));
    assert(!e.files.snapshot(1, false));
    core_set_clock(1234, 0);
    ram[3500] = 11;
    assert(e.close());
    assert(e.open(c, gbc));
    assert(ram[3500] == 11);
    core_clock(&s, &flags);
    assert(s >= 1234 && s <= 1236);
    assert(e.close());
    auto stamp = [&](long long t) {
        string b = "77 0 " + std::to_string(t);
        assert(atomicWrite(dir + "clock.rtc", b.data(), b.size()));
    };
    stamp(time(nullptr) - 200);
    assert(e.open(c, gbc));
    core_clock(&s, &flags);
    assert(s >= 277 && s <= 279);
    assert(e.close());
    stamp(time(nullptr) + 500);
    assert(e.open(c, gbc));
    core_clock(&s, &flags);
    assert(s == 77);
    e.resume(c);
    usleep(180000);
    e.pause();
    unsigned first = e.frames;
    assert(first > 3);
    usleep(60000);
    assert(first == e.frames);
    for (int speed : {1, 2, 4}) {
        c.speed = speed;
        e.resume(c);
        usleep(200000);
        e.pause();
        unsigned diff = e.frames - first;
        assert(diff >= unsigned(7 * speed) && diff <= unsigned(16 * speed));
        first = e.frames;
    }
    e.reset();
    assert(core_frame(0));
    assert(e.close());
    auto copy = readBytes(gbc, 8388608);
    copy[3000] ^= 17;
    assert(atomicWrite(base + "/Dusk.gbc", copy.data(), copy.size()));
    assert(e.open(c, base + "/Dusk.gbc"));
    assert(e.files.dir != dir);
}
int main(int argc, char **argv) {
    assert(argc == 2);
    char tmp[] = "/tmp/lvglgame-XXXXXX";
    assert(mkdtemp(tmp));
    layout();
    display();
    input();
    core(tmp, argv[1]);
    puts("Layout, scale, fallback, color, rotation, input, DMG/CGB, state, SRAM, RTC and timing passed");
}
