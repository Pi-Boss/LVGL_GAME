#include "app.hpp"
#include <sys/resource.h>
#include <unistd.h>
static string toggle(bool on) {
    return on ? "ON" : "OFF";
}
static string basenameOf(string path) {
    return path.substr(path.find_last_of('/') + 1);
}
void App::library(string info) {
    if (!emu.close())
        info = "Save failed";
    roms = games(cfg.roms);
    auto b = readBytes(cfg.saves + "/recent", 4096);
    string recent(b.begin(), b.end());
    auto it = std::find(roms.begin(), roms.end(), recent);
    if (it != roms.end())
        std::rotate(roms.begin(), it, it + 1);
    selected = 0;
    show(Page::Library, info);
}
bool App::launch(string path) {
    if (!emu.open(cfg, path)) {
        fprintf(stderr, "Cannot load ROM or save data: %s\n", path.c_str());
        library("Load failed");
        return false;
    }
    atomicWrite(cfg.saves + "/recent", path.data(), path.size());
    frame.fill(0xff101426);
    oldFrames = 0;
    lastStat = micros();
    show(Page::Game);
    return true;
}
void App::show(Page p, string info) {
    input.release();
    emu.mask = 0;
    if (p != page)
        selected = 0;
    page = p;
    if (p == Page::Game) {
        ui.game();
        ui.frame(frame.data());
        emu.resume(cfg);
        return;
    }
    emu.pause();
    if (emu.saveError)
        info = "Save failed";
    items.clear();
    auto add = [&](int key, string label, string value = "") { items.push_back({label, value, key}); };
    if (p == Page::Library) {
        auto b = readBytes(cfg.saves + "/recent", 4096);
        string recent(b.begin(), b.end());
        for (size_t i = 0; i < roms.size(); i++) {
            auto name = basenameOf(roms[i]);
            auto end = name.rfind('.');
            add(i, name.substr(0, end),
                roms[i] == recent                               ? "RECENT"
                : end != string::npos && name.size() - end == 4 ? "GBC"
                                                                : "GB");
        }
        add(Settings, "Settings");
        add(Quit, "Exit player");
    } else if (p == Page::Pause) {
        add(Resume, "Resume", std::to_string(cfg.speed) + "x");
        add(Slots, "Save states");
        add(Restart, "Restart");
        add(Settings, "Settings");
        add(Home, "Game library");
    } else if (p == Page::Slots) {
        for (int n = 1; n <= 3; n++) {
            string label = "  0" + std::to_string(n);
            bool exists = !access(emu.files.slot(n).c_str(), R_OK);
            add(Save1 - n + 1, "Save" + label, exists ? "USED" : "FREE");
            add(Load1 - n + 1, "Load" + label, exists ? "READY" : "EMPTY");
        }
        add(Back, "Back");
    } else {
        add(Quieter, "Volume -", std::to_string(cfg.volume) + "%");
        add(Louder, "Volume +", std::to_string(cfg.volume) + "%");
        add(Mute, "Mute", toggle(cfg.mute));
        add(Speed, "Speed", std::to_string(cfg.speed) + "x");
        add(ShowFPS, "Show FPS", toggle(cfg.fps));
        add(Keys, "Virtual keys", toggle(cfg.keys));
        add(Full, "Full screen", toggle(cfg.full));
        add(Effects, "Sky effects", toggle(cfg.fx));
        add(Back, "Back");
    }
    selected = std::clamp(selected, 0, int(items.size()) - 1);
    ui.menu(page, items, selected, info);
}
void App::action(int k) {
    if (k >= 0) {
        if (size_t(k) < roms.size())
            launch(roms[k]);
        return;
    }
    if (k == Prev || k == Next) {
        int n = items.size();
        selected = (selected + n + (k == Prev ? -1 : 1)) % n;
        ui.menu(page, items, selected, "");
        return;
    }
    if (k <= Save1) {
        bool save = k > Load1;
        int slot = (save ? Save1 : Load1) - k + 1;
        bool ok = emu.files.snapshot(slot, save);
        if (ok && !save)
            show(Page::Game);
        else
            show(Page::Slots, ok ? "Saved" : save ? "Save failed" : "Load failed");
        return;
    }
    switch (k) {
    case Quit:
        quit = true;
        return;
    case Back:
        if (page == Page::Pause)
            show(Page::Game);
        else if (emu.loaded)
            show(Page::Pause);
        else {
            library();
        }
        return;
    case Home:
        library();
        return;
    case Settings:
        show(Page::Settings);
        return;
    case Slots:
        show(Page::Slots);
        return;
    case Restart:
        emu.reset();
        frame.fill(0xff15142b);
        show(Page::Game);
        return;
    case Resume:
        show(Page::Game);
        return;
    case Quieter:
        cfg.volume = std::max(0, cfg.volume - 10);
        break;
    case Louder:
        cfg.volume = std::min(100, cfg.volume + 10);
        break;
    case Speed:
        cfg.speed = cfg.speed == 4 ? 1 : cfg.speed * 2;
        break;
    case Mute:
        cfg.mute = !cfg.mute;
        break;
    case Keys:
        cfg.keys = !cfg.keys;
        break;
    case ShowFPS:
        cfg.fps = !cfg.fps;
        break;
    case Full:
        cfg.full = !cfg.full;
        break;
    case Effects:
        cfg.fx = !cfg.fx;
        break;
    default:
        return;
    }
    show(Page::Settings);
}
void App::tick() {
    input.poll(cfg, ui.layout);
    unsigned e = input.edge;
    if (page == Page::Game) {
        if (emu.fault) {
            library("Core stopped");
        } else if (e & GB_MENU)
            show(Page::Pause);
        else if (e & GB_SETTINGS)
            show(Page::Settings);
        else {
            // Keep very short taps until the next emulated frame consumes them.
            emu.pulses.fetch_or(e & 255);
            emu.mask = input.held & 255;
            ui.controls(emu.mask);
            if (emu.take(frame))
                ui.frame(frame.data());
        }
    } else if (!input.taps.empty()) {
        for (auto button : ui.buttons)
            if (button.box.has(input.taps.front())) {
                int k = button.action;
                if (k != Prev && k != Next)
                    for (size_t i = 0; i < items.size(); i++)
                        if (items[i].action == k)
                            selected = i;
                action(k);
                break;
            }
    } else if (e & (GB_KEY_UP | GB_KEY_LEFT))
        action(Prev);
    else if (e & (GB_KEY_DOWN | GB_KEY_RIGHT))
        action(Next);
    else if (e & (GB_KEY_START | GB_KEY_A))
        action(items[selected].action);
    else if (e & (GB_KEY_B | GB_MENU))
        action(Back);
    stats();
    ui.refresh();
}
void App::stats() {
    auto now = micros();
    if (now - lastStat < 1000000)
        return;
    double seconds = (now - lastStat) * 1e-6;
    lastStat = now;
    unsigned current = emu.frames.load();
    double fps = (current - oldFrames) / seconds;
    oldFrames = current;
    if (cfg.fps && page == Page::Game)
        ui.fps(std::to_string(int(fps + .5)) + " FPS");
    if (cfg.stats) {
        rusage usage{};
        getrusage(RUSAGE_SELF, &usage);
        double cpu = double(clock()) / CLOCKS_PER_SEC;
        fprintf(stderr, "emu=%.2f ui=%.2f cpu=%.1f%% maxrss=%ldKiB dropped=%u scale=%.1fus flush=%.1fus\n",
                fps, ui.refreshes / seconds, 100 * (cpu - oldCpu) / seconds, usage.ru_maxrss,
                emu.dropped.load(), double(ui.scaleUs) / std::max(1, ui.refreshes),
                double(ui.flushUs) / std::max(1, ui.refreshes));
        oldCpu = cpu;
    }
    ui.refreshes = ui.flushUs = ui.scaleUs = 0;
}
