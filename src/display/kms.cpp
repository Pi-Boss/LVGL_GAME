#include "display.hpp"
#ifdef GB_DRM
#include <xf86drm.h>
#include <xf86drmMode.h>
#include <drm_fourcc.h>
#include <poll.h>
#include <sys/mman.h>
#include <unistd.h>
namespace {
struct Buffer {
    uint32_t handle = 0, id = 0;
    size_t bytes = 0;
    Target pixels;
    bool create(int fd, int w, int h) {
        drm_mode_create_dumb c{};
        c.width = w;
        c.height = h;
        c.bpp = 32;
        if (drmIoctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &c))
            return false;
        handle = c.handle;
        bytes = c.size;
        uint32_t handles[4] = {handle}, pitches[4] = {c.pitch}, offsets[4] = {};
        if (c.pitch < unsigned(w * 4) || c.size < uint64_t(c.pitch) * h)
            return false;
        bool alpha = drmModeAddFB2(fd, w, h, DRM_FORMAT_XRGB8888, handles, pitches, offsets, &id, 0) != 0;
        if (alpha && drmModeAddFB2(fd, w, h, DRM_FORMAT_ARGB8888, handles, pitches, offsets, &id, 0))
            return false;
        drm_mode_map_dumb m{};
        m.handle = handle;
        if (drmIoctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &m))
            return false;
        auto p = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, m.offset);
        if (p == MAP_FAILED)
            return false;
        pixels = {w, h, int(c.pitch), 4, (uint8_t *)p};
        if (!alpha)
            pixels.a = {};
        memset(p, 0, bytes);
        return true;
    }
    void release(int fd) {
        if (pixels.ptr)
            munmap(pixels.ptr, bytes);
        if (id)
            drmModeRmFB(fd, id);
        if (handle) {
            drm_mode_destroy_dumb d{};
            d.handle = handle;
            drmIoctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &d);
        }
    }
};
struct KMS : Display {
    drmModeCrtc *old = nullptr;
    std::vector<uint32_t> routes;
    Buffer buf[2];
    int front = 0;
    bool active = false, waiting = false;
    std::vector<Rect> stale;
    ~KMS() {
        if (active && drmModeSetCrtc(fd, old->crtc_id, old->buffer_id, old->x, old->y, routes.data(),
                                     routes.size(), old->mode_valid ? &old->mode : nullptr))
            perror("restore CRTC");
        if (old)
            drmModeFreeCrtc(old);
        for (auto &b : buf)
            b.release(fd);
    }
    bool flip() {
        if (drmModePageFlip(fd, old->crtc_id, buf[1 - front].id, DRM_MODE_PAGE_FLIP_EVENT, this))
            return false;
        drmEventContext ctx{};
        ctx.version = 2;
        ctx.page_flip_handler = [](int, unsigned, unsigned, unsigned, void *p) {
            static_cast<KMS *>(p)->waiting = false;
        };
        pollfd evt{fd, POLLIN, 0};
        waiting = true;
        auto until = micros() + 500000;
        while (waiting) {
            int left = (until - micros()) / 1000;
            if (left < 0 || poll(&evt, 1, left) <= 0 || !(evt.revents & POLLIN) || drmHandleEvent(fd, &ctx))
                return false;
        }
        front ^= 1;
        return true;
    }
    bool present(const Pixel *s, const std::vector<Rect> &dirty, int rotation) override {
        auto &next = buf[1 - front].pixels;
        // Both buffers must include unchanged damage from the preceding flip.
        for (auto p : stale)
            if (std::none_of(dirty.begin(), dirty.end(), [p](Rect q) {
                    return q.has({p.x, p.y}) && q.has({p.x + p.w - 1, p.y + p.h - 1});
                }))
                next.copy(s, p, rotation);
        for (auto q : dirty)
            next.copy(s, q, rotation);
        stale = dirty;
        return flip();
    }
    bool start(drmModeRes *r, drmModeConnector *c, uint32_t crtc) {
        old = drmModeGetCrtc(fd, crtc);
        if (!old)
            return false;
        for (int i = 0; i < r->count_connectors; i++) {
            auto conn = drmModeGetConnector(fd, r->connectors[i]);
            if (!conn)
                continue;
            auto enc = conn->encoder_id ? drmModeGetEncoder(fd, conn->encoder_id) : nullptr;
            if (enc) {
                if (enc->crtc_id == crtc)
                    routes.push_back(conn->connector_id);
                drmModeFreeEncoder(enc);
            }
            drmModeFreeConnector(conn);
        }
        if (!routes.empty() && std::find(routes.begin(), routes.end(), c->connector_id) == routes.end())
            return false;
        drmModeModeInfo mode = c->modes[0];
        for (int i = 0; i < c->count_modes; i++)
            if (c->modes[i].type & DRM_MODE_TYPE_PREFERRED) {
                mode = c->modes[i];
                break;
            }
        if (old->mode_valid && !routes.empty())
            mode = old->mode;
        for (auto &b : buf)
            if (!b.create(fd, mode.hdisplay, mode.vdisplay))
                return false;
        target = buf[0].pixels;
        if (drmModeSetCrtc(fd, crtc, buf[0].id, 0, 0, &c->connector_id, 1, &mode))
            return false;
        active = true;
        return flip();
    }
};
} // namespace
Screen kms(int fd) {
    Screen out;
    uint64_t cap = 0;
    auto r = (!drmGetCap(fd, DRM_CAP_DUMB_BUFFER, &cap) && cap) ? drmModeGetResources(fd) : nullptr;
    if (r) {
        for (int i = 0; i < r->count_connectors && !out; i++) {
            auto c = drmModeGetConnector(fd, r->connectors[i]);
            if (!c)
                continue;
            std::vector<uint32_t> ids;
            if (c->connection == DRM_MODE_CONNECTED && c->count_modes) {
                for (int j = -1; j < c->count_encoders; j++) {
                    auto id = j < 0 ? c->encoder_id : c->encoders[j];
                    if (!id)
                        continue;
                    auto e = drmModeGetEncoder(fd, id);
                    if (!e)
                        continue;
                    if (j < 0 && e->crtc_id)
                        ids.push_back(e->crtc_id);
                    for (int k = 0; k < r->count_crtcs && k < 32; k++)
                        if (e->possible_crtcs & (1u << k))
                            ids.push_back(r->crtcs[k]);
                    drmModeFreeEncoder(e);
                }
                for (auto id : ids) {
                    auto d = std::make_unique<KMS>();
                    d->fd = dup(fd);
                    if (d->fd >= 0 && d->start(r, c, id)) {
                        out = std::move(d);
                        break;
                    }
                }
            }
            drmModeFreeConnector(c);
        }
        drmModeFreeResources(r);
    }
    close(fd);
    return out;
}
#endif
