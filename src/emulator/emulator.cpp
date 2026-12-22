#include "emulator.hpp"
#include "bridge.h"
bool Emulator::open(const Config &cfg, string path) {
    if (!close() || !files.load(cfg, path))
        return false;
    loaded = true;
    frames = dropped = 0;
    fault = saveError = false;
    fresh = false;
    synced = micros();
    return true;
}
bool Emulator::close() {
    pause();
    if (!loaded)
        return true;
    bool ok = files.flush();
    loaded = false;
    files.rom.clear();
    return ok;
}
void Emulator::pause() {
    stop = true;
    mask = pulses = 0;
    if (worker.joinable())
        worker.join();
    if (loaded)
        core_release();
    audio.clear();
}
void Emulator::reset() {
    pause();
    core_reset();
    fresh = false;
}
void Emulator::resume(const Config &cfg) {
    if (!loaded || worker.joinable())
        return;
    stop = false;
    fault = false;
    audio.volume = cfg.mute ? 0 : cfg.volume;
    worker = std::thread([this, speed = cfg.speed] {
        auto deadline = Clock::now();
        auto interval = std::chrono::nanoseconds(16742706 / speed);
        while (!stop) {
            files.update();
            if (!core_frame(mask.load() | pulses.exchange(0))) {
                fault = true;
                break;
            }
            int len;
            auto samples = core_samples(&len);
            if (speed == 1)
                audio.push(samples, len);
            {
                std::lock_guard<std::mutex> g(mutex);
                if (fresh)
                    ++dropped;
                memcpy(published.data(), core_pixels(), sizeof published);
                fresh = true;
            }
            ++frames;
            if (micros() - synced >= 120000000) {
                saveError = !files.flush();
                synced = micros();
            }
            deadline += interval;
            if (Clock::now() - deadline > std::chrono::milliseconds(100))
                deadline = Clock::now();
            std::this_thread::sleep_until(deadline);
        }
    });
}
bool Emulator::take(Frame &dst) {
    std::lock_guard<std::mutex> g(mutex);
    if (!fresh)
        return false;
    dst = published;
    fresh = false;
    return true;
}
