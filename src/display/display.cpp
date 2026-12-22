#include "display.hpp"
#include <fcntl.h>
#include <glob.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <unistd.h>
std::vector<string> paths(string pattern) {
    glob_t g{};
    std::vector<string> out;
    if (!glob(pattern.c_str(), 0, nullptr, &g))
        for (size_t i = 0; i < g.gl_pathc; i++)
            out.emplace_back(g.gl_pathv[i]);
    globfree(&g);
    return out;
}
static unsigned channel(unsigned val, fb_bitfield f) {
    if (!f.length)
        return 0;
    val = (val & 255) >> (8 - f.length);
    if (f.msb_right) {
        unsigned rev = 0;
        for (unsigned i = 0; i < f.length; i++)
            rev = rev * 2 + ((val >> i) & 1);
        val = rev;
    }
    return val << f.offset;
}
void Target::copy(const Pixel *src, Rect q, int rot) {
    int width = rot % 180 ? h : w;
    bool fast = bpp == 4 && r.offset == 16 && g.offset == 8 && !b.offset && r.length == 8 &&
                g.length == 8 && b.length == 8 && !(r.msb_right | g.msb_right | b.msb_right);
    // Transpose small tiles into contiguous destination spans on portrait panels.
    if (fast && rot % 180) {
        for (int top = q.y; top < q.y + q.h; top += 16) {
            int bottom = std::min(top + 16, q.y + q.h);
            for (int x = q.x; x < q.x + q.w; ++x) {
                uint8_t *dest =
                    ptr + pitch * (rot == 90 ? x : h - 1 - x) + 4 * (rot == 90 ? w - bottom : top);
                for (int j = 0; j < bottom - top; ++j) {
                    int y = rot == 90 ? bottom - 1 - j : top + j;
                    Pixel c = src[y * width + x] | 0xff000000;
                    memcpy(dest + 4 * j, &c, 4);
                }
            }
        }
        return;
    }
    for (int y = q.y; y < q.y + q.h; y++) {
        const Pixel *row = src + width * y;
        if (fast && !rot) {
            auto out = ptr + pitch * y + 4 * q.x;
            if (!a.length)
                memcpy(out, row + q.x, 4 * q.w);
            else
                for (int x = 0; x < q.w; x++) {
                    Pixel c = row[q.x + x] | 0xff000000;
                    memcpy(out + 4 * x, &c, 4);
                }
            continue;
        }
        for (int x = q.x; x < q.x + q.w; x++) {
            Point d = logical({x, y}, width, rot % 180 ? w : h, (360 - rot) % 360);
            Pixel c = row[x];
            if (!fast)
                c = channel(c >> 16, r) | channel(c >> 8, g) | channel(c, b) | channel(255, a);
            else
                c |= 0xff000000;
            memcpy(ptr + pitch * d.y + d.x * bpp, &c, bpp);
        }
    }
}
Display::~Display() {
    if (fd >= 0)
        close(fd);
}
bool Display::present(const Pixel *s, const std::vector<Rect> &dirty, int r) {
    for (auto q : dirty)
        target.copy(s, q, r);
    return true;
}
bool Display::capture(const string &path) {
    if (offscreen.empty())
        return false;
    FILE *f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    fprintf(f, "P6\n%d %d\n255\n", target.w, target.h);
    for (Pixel c : offscreen) {
        putc(c >> 16, f);
        putc(c >> 8, f);
        putc(c, f);
    }
    bool ok = !ferror(f);
    return !fclose(f) && ok;
}
struct FB : Display {
    void *map = MAP_FAILED;
    size_t bytes = 0;
    ~FB() {
        if (map != MAP_FAILED)
            munmap(map, bytes);
    }
    bool init() {
        fb_var_screeninfo v{};
        fb_fix_screeninfo f{};
        if (ioctl(fd, FBIOGET_VSCREENINFO, &v) || ioctl(fd, FBIOGET_FSCREENINFO, &f))
            return false;
        if (f.type != FB_TYPE_PACKED_PIXELS || f.visual != FB_VISUAL_TRUECOLOR ||
            !(v.bits_per_pixel == 16 || v.bits_per_pixel == 24 || v.bits_per_pixel == 32))
            return false;
        for (auto c : {v.red, v.green, v.blue, v.transp})
            if (c.length > 8 || c.offset > 32 || c.length + c.offset > v.bits_per_pixel)
                return false;
        if (!v.red.length || !v.green.length || !v.blue.length || !v.xres || !v.yres)
            return false;
        unsigned n = v.bits_per_pixel / 8;
        if ((uint64_t(v.xoffset) + v.xres) * n > f.line_length ||
            (uint64_t(v.yoffset) + v.yres) * f.line_length > f.smem_len)
            return false;
        bytes = f.smem_len;
        map = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (map == MAP_FAILED)
            return false;
        target = {int(v.xres),
                  int(v.yres),
                  int(f.line_length),
                  int(n),
                  (uint8_t *)map + v.yoffset * f.line_length + v.xoffset * n,
                  v.red,
                  v.green,
                  v.blue,
                  v.transp};
        return true;
    }
};
Screen chooseDisplay(const Config &c, std::function<Screen(string, string)> probe) {
    for (string kind : {"drm", "fb"}) {
        if (c.display != "auto" && c.display != kind)
            continue;
        if (!c.device.empty() && c.display == "auto" &&
            (c.device.find("/fb") != string::npos) != (kind == "fb"))
            continue;
        if (auto d =
                probe(kind, c.device.empty() ? (kind == "drm" ? "/dev/dri/card*" : "/dev/fb*") : c.device))
            return d;
    }
    return {};
}
Screen openDisplay(const Config &c) {
    if (c.display == "headless") {
        auto d = std::make_unique<Display>();
        d->offscreen.resize(c.w * c.h);
        d->target = {c.w, c.h, c.w * 4, 4, (uint8_t *)d->offscreen.data()};
        return d;
    }
    return chooseDisplay(c, [](string kind, string pattern) -> Screen {
        for (auto path : paths(pattern)) {
            int fd = open(path.c_str(), O_RDWR | O_CLOEXEC);
            if (fd < 0) {
                perror(path.c_str());
                continue;
            }
            if (kind == "drm") {
#ifdef GB_DRM
                if (auto d = kms(fd))
                    return d;
#else
 close(fd);
#endif
            } else {
                auto d = std::make_unique<FB>();
                d->fd = fd;
                if (d->init())
                    return d;
            }
            fprintf(stderr, "%s init failed on %s\n", kind.c_str(), path.c_str());
        }
        return {};
    });
}
