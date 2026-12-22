#pragma once
#include "common.hpp"
#include <thread>
#include <mutex>
#include <condition_variable>
struct Audio {
    std::atomic<int> volume{70};
    ~Audio();
    void start(const string &name);
    void push(const uint8_t *data, int bytes);
    void clear();

  private:
    std::array<int16_t, 8192> ring{};
    size_t head = 0, count = 0;
    int phase = 0;
    std::thread thread;
    std::mutex lock;
    std::condition_variable ready;
    std::atomic<bool> done{false}, enabled{false};
    void run(string name);
};
