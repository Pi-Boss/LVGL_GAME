#include "input.hpp"
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
namespace {
std::atomic<unsigned> external{0};
constexpr struct Binding {
    unsigned code, key;
} bindings[] = {
    {KEY_UP, 4},         {KEY_DOWN, 8},   {KEY_RIGHT, 1},      {KEY_LEFT, 2},      {KEY_Z, 16},
    {KEY_X, 32},         {KEY_SPACE, 64}, {KEY_BACKSPACE, 64}, {KEY_ENTER, 128},   {KEY_ESC, 256},
    {KEY_P, 256},        {KEY_F1, 512},   {BTN_DPAD_UP, 4},    {BTN_DPAD_DOWN, 8}, {BTN_DPAD_LEFT, 2},
    {BTN_DPAD_RIGHT, 1}, {BTN_SOUTH, 16}, {BTN_EAST, 32},      {BTN_START, 128},   {BTN_SELECT, 64},
    {BTN_MODE, 256},     {BTN_TL, 256},   {BTN_TR, 512},       {BTN_TRIGGER, 16},  {BTN_THUMB, 32}};
bool bit(const unsigned char *map, int key) {
    return map[key / 8] & (1 << (key % 8));
}
int mapAxis(int raw, input_absinfo a, int n) {
    if (a.minimum == a.maximum)
        return 0;
    long long p = (int64_t(raw) - a.minimum) * (n - 1) / (int64_t(a.maximum) - a.minimum);
    return std::clamp(p, 0LL, (long long)n - 1);
}
} // namespace
void gb_input_press(unsigned k) {
    external.fetch_or(k);
}
void gb_input_release(unsigned k) {
    external.fetch_and(~k);
}
void gb_input_set_mask(unsigned k) {
    external = k;
}
EventDevice::~EventDevice() {
    if (fd >= 0)
        close(fd);
}
bool EventDevice::setup(string node, const Config &cfg) {
    path = node;
    fd = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
        return false;
    unsigned char keys[KEY_MAX / 8 + 1] = {}, abs[ABS_MAX / 8 + 1] = {};
    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
    ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs);
    mt = bit(abs, ABS_MT_POSITION_X) && bit(abs, ABS_MT_POSITION_Y) && bit(abs, ABS_MT_TRACKING_ID);
    touch = mt || (bit(keys, BTN_TOUCH) && bit(abs, ABS_X) && bit(abs, ABS_Y));
    stick = !touch && (bit(keys, BTN_SOUTH) || bit(keys, BTN_TRIGGER) || bit(abs, ABS_HAT0X));
    if (touch) {
        if (!cfg.touch || (!cfg.touchDevice.empty() && cfg.touchDevice != node))
            return false;
    }
    if (touch || stick) {
        if (ioctl(fd, EVIOCGABS(mt ? ABS_MT_POSITION_X : ABS_X), &x) < 0 && touch)
            return false;
        if (ioctl(fd, EVIOCGABS(mt ? ABS_MT_POSITION_Y : ABS_Y), &y) < 0 && touch)
            return false;
        if (touch && cfg.xmin != cfg.xmax) {
            x.minimum = cfg.xmin;
            x.maximum = cfg.xmax;
        }
        if (touch && cfg.ymin != cfg.ymax) {
            y.minimum = cfg.ymin;
            y.maximum = cfg.ymax;
        }
        return true;
    }
    return bit(keys, KEY_ENTER) || bit(keys, KEY_UP) || bit(keys, KEY_Z);
}
void EventDevice::event(const input_event &e) {
    if (e.type == EV_SYN && e.code == SYN_DROPPED) {
        held.fill(false);
        fingers.fill({});
        mask = 0;
        std::fill_n(axes, 4, 0);
        ignore = true;
        slot = 0;
    }
    if (ignore) {
        if (e.type == EV_SYN && e.code == SYN_REPORT)
            ignore = false;
        return;
    }
    if (e.type == EV_KEY && e.code <= KEY_MAX)
        held[e.code] = e.value != 0;
    if (touch) {
        if (mt && e.type == EV_ABS && e.code == ABS_MT_SLOT)
            slot = e.value;
        if (unsigned(slot) >= fingers.size())
            return;
        auto &f = fingers[slot];
        if (e.type == EV_ABS && e.code == (mt ? ABS_MT_POSITION_X : ABS_X))
            f.x = e.value;
        if (e.type == EV_ABS && e.code == (mt ? ABS_MT_POSITION_Y : ABS_Y))
            f.y = e.value;
        if (mt && e.type == EV_ABS && e.code == ABS_MT_TRACKING_ID)
            f.begin = f.down = e.value >= 0;
        if (!mt && e.type == EV_KEY && e.code == BTN_TOUCH)
            f.begin = f.down = e.value != 0;
    } else if (stick && e.type == EV_ABS) {
        if (e.code == ABS_X || e.code == ABS_Y || e.code == ABS_HAT0X || e.code == ABS_HAT0Y) {
            int idx = e.code < 2 ? e.code : 2 + e.code - ABS_HAT0X;
            int v = idx < 2 ? mapAxis(e.value, idx ? y : x, 201) - 100 : e.value * 100;
            axes[idx] = idx % 2 ? (v > 40 ? 8 : v < -40 ? 4 : 0) : (v > 40 ? 1 : v < -40 ? 2 : 0);
        }
    }
}
unsigned EventDevice::report(const Layout &l, int r, std::vector<Point> &taps) {
    unsigned bits = 0;
    for (auto b : bindings)
        if (held[b.code])
            bits |= b.key;
    for (auto k : axes)
        bits |= k;
    int w = r % 180 ? l.h : l.w, h = r % 180 ? l.w : l.h;
    for (auto &f : fingers)
        if (f.down) {
            auto p = logical({mapAxis(f.x, x, w), mapAxis(f.y, y, h)}, w, h, r);
            if (f.begin)
                taps.push_back(p);
            f.begin = false;
            bits |= l.hit(p);
        }
    return mask = bits;
}
void Input::release() {
    blocked |= held;
    held = edge = 0;
    external = 0;
}
void Input::poll(const Config &cfg, const Layout &l) {
    if (micros() >= scanAt) {
        scanAt = micros() + 2000000;
        for (auto &p : paths("/dev/input/event*")) {
            if (std::any_of(devices.begin(), devices.end(), [&](auto &d) { return d->path == p; }))
                continue;
            auto d = std::make_unique<EventDevice>();
            if (d->setup(p, cfg))
                devices.push_back(std::move(d));
        }
    }
    taps.clear();
    edge = 0;
    unsigned next = external.load();
    for (auto it = devices.begin(); it != devices.end();) {
        auto &d = **it;
        input_event e{};
        ssize_t n;
        while ((n = read(d.fd, &e, sizeof e)) == sizeof e) {
            unsigned prev = d.mask;
            d.event(e);
            if (e.type == EV_SYN && e.code == SYN_REPORT)
                edge |= d.report(l, cfg.rotation, taps) & ~prev;
        }
        if (!n || (n < 0 && errno != EAGAIN && errno != EINTR)) {
            it = devices.erase(it);
            continue;
        }
        next |= d.mask;
        ++it;
    }
    edge = (edge | (next & ~held)) & ~blocked;
    blocked &= next;
    held = next & ~blocked;
}
