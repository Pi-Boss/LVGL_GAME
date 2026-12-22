#include "app/app.hpp"
#include <cassert>
#include <unistd.h>
int main(int argc, char **argv) {
    if (argc != 6)
        return 2;
    Config c;
    c.display = "headless";
    c.mute = true;
    c.roms = argv[1];
    c.saves = argv[2];
    c.w = atoi(argv[3]);
    c.h = atoi(argv[4]);
    string dest = argv[5];
    auto d = openDisplay(c);
    App app(c, *d);
    auto capture = [&](string name) {
        lv_refr_now(app.ui.disp);
        assert(!app.ui.failed && d->capture(dest + "/" + name + ".ppm"));
    };
    app.library();
    assert(app.launch(c.roms + "/Dusk.gbc"));
    for (int i = 0; i < 200 && app.emu.frames < 14; i++)
        usleep(5000);
    app.emu.pause();
    assert(app.emu.frames >= 14);
    assert(app.emu.take(app.frame));
    app.ui.frame(app.frame.data());
    capture("game");
    app.ui.controls(GB_KEY_A | GB_KEY_UP | GB_KEY_LEFT);
    capture("pressed");
    app.show(Page::Pause);
    capture("pause");
    app.action(Slots);
    app.action(Save1);
    app.selected = 1;
    app.show(Page::Slots);
    capture("slots");
    app.action(Back);
    app.action(Settings);
    capture("settings");
    app.library();
    capture("library");
    c.roms = "roms";
    app.roms.clear();
    app.show(Page::Library);
    capture("empty");
}
