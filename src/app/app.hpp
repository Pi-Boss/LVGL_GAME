#pragma once
#include "input/input.hpp"
#include "emulator/emulator.hpp"
#include "ui/ui.hpp"
enum Action {
    Prev = -1,
    Next = -2,
    Settings = -3,
    Quit = -4,
    Back = BackAction,
    Resume = -6,
    Restart = -7,
    Slots = -8,
    Home = -9,
    Quieter = -10,
    Louder = -11,
    Mute = -12,
    Speed = -13,
    ShowFPS = -14,
    Keys = -15,
    Full = -16,
    Effects = -17,
    Save1 = -20,
    Load1 = -30
};
struct App {
    Config &cfg;
    UI ui;
    Emulator emu;
    Input input;
    Page page = Page::Library;
    bool quit = false;
    int selected = 0;
    std::vector<Item> items;
    std::vector<string> roms;
    Frame frame{};
    App(Config &c, Display &d) : cfg(c), ui(d, c) {}
    void library(string info = "");
    bool launch(string path);
    void show(Page p, string info = "");
    void action(int key);
    void tick();
    void stats();

  private:
    long long lastStat = micros();
    unsigned oldFrames = 0;
    double oldCpu = 0;
};
