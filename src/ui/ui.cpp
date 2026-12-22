#include "ui.hpp"
static uint32_t ticks() {
    return micros() / 1000;
}
UI::UI(Display &d, Config &c)
    : display(d), cfg(c), w(c.rotation % 180 ? d.target.h : d.target.w),
      h(c.rotation % 180 ? d.target.w : d.target.h), u(std::min(w, h)), layout(w, h, c.keys, c.full),
      scale(layout.screen), scene(w * h), render(w * h) {
    lv_init();
    lv_tick_set_cb(ticks);
    disp = lv_display_create(w, h);
    lv_display_set_user_data(disp, this);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, render.data(), nullptr, render.size() * 4, LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(disp, [](lv_display_t *d, const lv_area_t *a, uint8_t *) {
        auto &ui = *static_cast<UI *>(lv_display_get_user_data(d));
        ui.damage.push_back({a->x1, a->y1, a->x2 - a->x1 + 1, a->y2 - a->y1 + 1});
        if (lv_display_flush_is_last(d)) {
            auto t = micros();
            if (!ui.display.present(ui.render.data(), ui.damage, ui.cfg.rotation))
                ui.failed = true;
            ui.flushUs += micros() - t;
            ui.refreshes++;
            ui.damage.clear();
        }
        lv_display_flush_ready(d);
    });
    auto root = lv_screen_active();
    lv_obj_remove_style_all(root);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    canvas = lv_canvas_create(root);
    lv_canvas_set_buffer(canvas, scene.data(), w, h, LV_COLOR_FORMAT_XRGB8888);
    lv_obj_set_pos(canvas, 0, 0);
    lv_obj_update_layout(root);
}
UI::~UI() {
    lv_display_delete(disp);
    lv_deinit();
}
void UI::invalidate(Rect q) {
    lv_area_t a{q.x, q.y, q.x + q.w - 1, q.y + q.h - 1};
    lv_obj_invalidate_area(canvas, &a);
}
void UI::frame(const Pixel *src) {
    auto t = micros();
    scale.draw(src, scene.data(), w);
    if (!digits.empty()) {
        for (int j = 0; j < overlay.h; j++)
            std::copy_n(digits.data() + j * overlay.w, overlay.w,
                        scene.data() + (overlay.y + j) * w + overlay.x);
    }
    scaleUs += micros() - t;
    invalidate(layout.screen);
}
void UI::refresh() {
    lv_timer_handler();
}
