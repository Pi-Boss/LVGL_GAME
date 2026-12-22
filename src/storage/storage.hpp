#pragma once
#include "common.hpp"
using Bytes = std::vector<uint8_t>;
bool atomicWrite(const string &path, const void *data, size_t len);
Bytes readBytes(const string &path, size_t max);
std::vector<string> games(const string &folder);
struct Storage {
    Bytes rom, previous;
    string dir;
    uint64_t id = 0;
    long long tick = 0;
    bool load(const Config &cfg, string path);
    void update();
    bool flush();
    string slot(int n) const;
    bool snapshot(int n, bool save);
};
