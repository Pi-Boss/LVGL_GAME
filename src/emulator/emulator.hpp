#pragma once
#include "audio/audio.hpp"
#include "storage/storage.hpp"
struct Emulator {
    Audio audio;
    Storage files;
    std::atomic<unsigned> mask{0}, pulses{0}, frames{0}, dropped{0};
    std::atomic<bool> fault{false}, saveError{false};
    bool loaded = false;
    ~Emulator() { close(); }
    bool open(const Config &cfg, string path);
    void pause();
    void resume(const Config &cfg);
    bool close();
    bool take(Frame &dst);
    void reset();

  private:
    Frame published{};
    std::mutex mutex;
    bool fresh = false;
    std::atomic<bool> stop{false};
    std::thread worker;
    long long synced = 0;
};
