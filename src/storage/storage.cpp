#include "storage.hpp"
#include "emulator/bridge.h"
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctime>
#include <sstream>
#include <cstdlib>
namespace {
uint64_t fingerprint(const uint8_t *d, size_t n, uint64_t seed = 14695981039346656037ULL) {
    while (n--)
        seed = (seed ^ *d++) * 1099511628211ULL;
    return seed;
}
bool makeDir(const string &path) {
    for (size_t i = 1; i <= path.size(); i++)
        if (i == path.size() || path[i] == '/')
            if (mkdir(path.substr(0, i).c_str(), 0755) && errno != EEXIST)
                return false;
    return !path.empty();
}
bool suffix(const string &path) {
    size_t i = path.rfind('.');
    return i != string::npos &&
           (!strcasecmp(path.c_str() + i, ".gb") || !strcasecmp(path.c_str() + i, ".gbc"));
}
} // namespace
bool atomicWrite(const string &path, const void *data, size_t len) {
    string tmp = path + ".tmp.XXXXXX";
    int fd = mkstemp(tmp.data());
    if (fd < 0) {
        perror(path.c_str());
        return false;
    }
    auto src = (const uint8_t *)data;
    while (len) {
        ssize_t n = write(fd, src, len);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        len -= n;
        src += n;
    }
    bool ok = !len && !fsync(fd);
    if (close(fd) || !ok || rename(tmp.c_str(), path.c_str())) {
        perror(path.c_str());
        unlink(tmp.c_str());
        return false;
    }
    string parent = path.find('/') == string::npos ? "." : path.substr(0, path.rfind('/'));
    fd = open(parent.c_str(), O_DIRECTORY | O_RDONLY);
    if (fd >= 0) {
        fsync(fd);
        close(fd);
    }
    return true;
}
Bytes readBytes(const string &path, size_t max) {
    Bytes b;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return b;
    if (!fseek(f, 0, SEEK_END)) {
        long n = ftell(f);
        rewind(f);
        if (n > 0 && size_t(n) <= max) {
            b.resize(n);
            if (fread(b.data(), 1, n, f) != size_t(n))
                b.clear();
        }
    }
    fclose(f);
    return b;
}
std::vector<string> games(const string &folder) {
    std::vector<string> out;
    DIR *d = opendir(folder.c_str());
    if (!d)
        return out;
    while (auto e = readdir(d)) {
        string path = folder + "/" + e->d_name;
        struct stat st {};
        if (suffix(path) && !stat(path.c_str(), &st) && S_ISREG(st.st_mode))
            out.push_back(path);
    }
    closedir(d);
    std::sort(out.begin(), out.end());
    return out;
}
bool Storage::load(const Config &cfg, string path) {
    if (!suffix(path))
        return false;
    rom = readBytes(path, 8388608);
    if (rom.size() < 32768)
        return false;
    uint8_t check = 0;
    for (int i = 0x134; i <= 0x14c; i++)
        check -= rom[i] + 1;
    if (check != rom[0x14d] || !core_open(rom.data(), rom.size()))
        return false;
    id = fingerprint(rom.data(), rom.size());
    char key[24];
    snprintf(key, sizeof key, "/%016llx/", (unsigned long long)id);
    dir = cfg.saves + key;
    if (!makeDir(dir))
        return false;
    size_t n;
    auto ptr = core_ram(&n);
    previous.clear();
    if (n && access((dir + "battery.sav").c_str(), F_OK) == 0) {
        previous = readBytes(dir + "battery.sav", n);
        if (previous.size() != n)
            return false;
        memcpy(ptr, previous.data(), n);
    }
    tick = micros();
    Bytes b = readBytes(dir + "clock.rtc", 128);
    if (!b.empty()) {
        std::istringstream ss(string(b.begin(), b.end()));
        unsigned s;
        int flags;
        long long then, now = time(nullptr);
        if (ss >> s >> flags >> then && s < 512 * 86400 && flags >= 0 && flags < 4) {
            core_set_clock(s, flags);
            if (then >= 946684800 && now >= then && now - then <= 10LL * 366 * 86400)
                core_elapsed(now - then);
        }
    }
    return true;
}
void Storage::update() {
    auto elapsed = (micros() - tick) / 1000000;
    if (elapsed > 0) {
        core_elapsed(elapsed);
        tick += elapsed * 1000000;
    }
}
bool Storage::flush() {
    update();
    bool ok = true;
    size_t n;
    auto ptr = core_ram(&n);
    if (n && (previous.size() != n || memcmp(ptr, previous.data(), n))) {
        if (atomicWrite(dir + "battery.sav", ptr, n))
            previous.assign(ptr, ptr + n);
        else
            ok = false;
    }
    unsigned s;
    int flags;
    if (core_clock(&s, &flags)) {
        string clock =
            std::to_string(s) + " " + std::to_string(flags) + " " + std::to_string(time(nullptr)) + "\n";
        ok = atomicWrite(dir + "clock.rtc", clock.data(), clock.size()) && ok;
    }
    return ok;
}
string Storage::slot(int n) const {
    return dir + "slot_0" + std::to_string(n) + ".state";
}
bool Storage::snapshot(int n, bool save) {
    if (n < 1 || n > 3)
        return false;
    update();
    auto path = slot(n);
    size_t size = core_state_size();
    uint64_t tag;
    if (save) {
        Bytes data(size + 8);
        if (!core_state(data.data(), 1))
            return false;
        tag = fingerprint(data.data(), size, id);
        memcpy(data.data() + size, &tag, 8);
        return atomicWrite(path, data.data(), data.size());
    }
    Bytes data = readBytes(path, size + 8);
    if (data.size() != size + 8)
        return false;
    memcpy(&tag, data.data() + size, 8);
    if (tag != fingerprint(data.data(), size, id) || memcmp(data.data(), "GbSs", 4))
        return false;
    tick = micros();
    return core_state(data.data(), 0);
}
