#include "app/app.hpp"
#include <csignal>
#include <unistd.h>
static volatile sig_atomic_t finished = 0;
static void stop(int) {
    finished = 1;
}
int main(int argc, char **argv) {
    Config c;
    bool help = argc == 2 && string(argv[1]) == "--help";
    if (help || !c.parse(argc, argv)) {
        fprintf(
            stderr,
            "LVGLGAME\nUsage: lvglgame [--config FILE] [--rom PATH] [--roms DIR] [--saves DIR]\n"
            "  [--display auto|drm|fb|headless] [--device NODE] [--rotation 0|90|180|270]\n"
            "  [--mute] [--pcm NAME] [--volume 0..100] [--speed 1|2|4] [--no-touch] [--touch-device NODE]\n"
            "  [--calibration xmin,xmax,ymin,ymax] [--fullscreen] [--show-fps] [--no-keys] [--no-effects]\n"
            "  [--stats] [--size WxH] [--frames N] [--shot FILE.ppm]\n");
        return help ? 0 : 1;
    }
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    auto display = openDisplay(c);
    if (!display || std::min(display->target.w, display->target.h) < 240 ||
        std::max(display->target.w, display->target.h) > 8192) {
        fprintf(stderr,
                "No usable display. Check DRM master, fbdev and permissions or use --display headless.\n");
        return 2;
    }
    App app(c, *display);
    if (!c.mute || c.display != "headless")
        app.emu.audio.start(c.pcm);
    if (c.rom.empty())
        app.library();
    else if (!app.launch(c.rom) && c.display == "headless")
        return 3;
    int loops = 0;
    bool running = app.emu.loaded;
    while (!finished && !app.quit && !app.ui.failed) {
        app.tick();
        loops++;
        if (c.frames &&
            (running ? (!app.emu.loaded || app.emu.frames >= unsigned(c.frames)) : loops >= c.frames))
            break;
        if (!c.frames && !c.shot.empty() && loops >= 40)
            break;
        usleep(3000);
    }
    app.emu.pause();
    if (app.page == Page::Game && app.emu.loaded && app.emu.take(app.frame))
        app.ui.frame(app.frame.data());
    lv_refr_now(app.ui.disp);
    if (!c.shot.empty() && !display->capture(c.shot)) {
        fprintf(stderr, "Capture requires headless display and writable path\n");
        return 4;
    }
    if (!app.emu.close())
        return 5;
    if (app.ui.failed || app.emu.fault)
        return 6;
    return 0;
}
