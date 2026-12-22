#include "common.hpp"
#include <fstream>
#include <stdexcept>
namespace {
int number(string s) {
    size_t n = 0;
    int v = std::stoi(s, &n);
    if (n != s.size())
        throw std::invalid_argument(s);
    return v;
}
void set(Config &c, string k, string v) {
    if (k == "display")
        c.display = v;
    else if (k == "device")
        c.device = v;
    else if (k == "touch-device")
        c.touchDevice = v;
    else if (k == "rom")
        c.rom = v;
    else if (k == "roms")
        c.roms = v;
    else if (k == "saves")
        c.saves = v;
    else if (k == "pcm")
        c.pcm = v;
    else if (k == "shot")
        c.shot = v;
    else if (k == "frames")
        c.frames = number(v);
    else if (k == "rotation")
        c.rotation = number(v);
    else if (k == "speed")
        c.speed = number(v);
    else if (k == "volume")
        c.volume = number(v);
    else if (k == "effects")
        c.fx = number(v);
    else if (k == "keys")
        c.keys = number(v);
    else if (k == "touch")
        c.touch = number(v);
    else if (k == "fullscreen")
        c.full = number(v);
    else if (k == "show-fps")
        c.fps = number(v);
    else if (k == "mute")
        c.mute = number(v);
    else if (k == "stats")
        c.stats = number(v);
    else if (k == "size" && sscanf(v.c_str(), "%dx%d", &c.w, &c.h) == 2)
        return;
    else if (k == "calibration" &&
             sscanf(v.c_str(), "%d,%d,%d,%d", &c.xmin, &c.xmax, &c.ymin, &c.ymax) == 4)
        return;
    else
        throw std::invalid_argument(k);
}
} // namespace
bool Config::parse(int argc, char **argv) {
    try {
        string path = "config/lvglgame.ini";
        bool explicitFile = false;
        for (int i = 1; i + 1 < argc; i++)
            if (string(argv[i]) == "--config") {
                path = argv[i + 1];
                explicitFile = true;
            }
        std::ifstream file(path);
        if (!file && explicitFile)
            throw std::invalid_argument(path);
        string line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty() || line[0] == '#')
                continue;
            auto pos = line.find('=');
            if (pos == string::npos)
                throw std::invalid_argument(line);
            set(*this, line.substr(0, pos), line.substr(pos + 1));
        }
        for (int i = 1; i < argc; i++) {
            string arg = argv[i];
            if (arg.substr(0, 2) != "--")
                return false;
            string k = arg.substr(2);
            if (k == "no-touch")
                touch = false;
            else if (k == "no-effects")
                fx = false;
            else if (k == "no-keys")
                keys = false;
            else if (k == "mute" || k == "fullscreen" || k == "stats" || k == "show-fps")
                set(*this, k, "1");
            else if (i + 1 >= argc)
                return false;
            else {
                string v = argv[++i];
                if (k != "config")
                    set(*this, k, v);
            }
        }
        return (display == "auto" || display == "fb" || display == "drm" || display == "headless") &&
               rotation >= 0 && rotation <= 270 && rotation % 90 == 0 && volume >= 0 && volume <= 100 &&
               (speed == 1 || speed == 2 || speed == 4) && w >= 240 && h >= 240 && w <= 4096 && h <= 4096 &&
               frames >= 0 && !roms.empty() && !saves.empty();
    } catch (const std::exception &e) {
        fprintf(stderr, "Invalid setting %s\n", e.what());
        return false;
    }
}
