// SPDX-License-Identifier: CC0-1.0
// Original public-domain homebrew test cartridge. No boot logo or commercial data.
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <map>
#include <vector>
#include <cstdint>
using byte = uint8_t;
using Tile = std::array<byte, 16>;
byte pic[144][160];
int colors[8][4] = {{0x22255e, 0x4946aa, 0x8573da, 0xffebcd}, {0x8573da, 0xe97bb6, 0xffb280, 0xfff5b5},
                    {0xffb280, 0xff9267, 0xd65b82, 0xfff5b5}, {0xffa972, 0xed7085, 0x933e82, 0x532f73},
                    {0x643782, 0x352955, 0x231f48, 0x985091}, {0x534797, 0xdc6597, 0xffac75, 0xfff5b5},
                    {0x181936, 0x303059, 0x42657b, 0x65caba}, {0x534797, 0xc84846, 0xff803d, 0xfff5ce}};
void art() {
    unsigned seed = 104;
    auto rnd = [&](int n) {
        seed = seed * 1664525 + 1013904223;
        return (seed >> 10) % n;
    };
    for (int y = 0; y < 144; y++)
        for (int x = 0; x < 160; x++) {
            int c = 0, d = (x - 88) * (x - 88) + (y - 56) * (y - 56);
            if (y < 32)
                c = y < 11 ? 0 : y < 24 ? 1 : 2;
            else if (y < 48)
                c = y < 41 ? 5 : 6;
            else if (y < 64)
                c = y < 57 ? 8 : 9;
            else if (y < 80)
                c = 12;
            else if (y < 96)
                c = 19;
            else if (y < 120)
                c = 20;
            else
                c = 25;
            if (y >= 32 && y < 64 && d < 19 * 19)
                c = y < 48 ? 7 : 11;
            if (y >= 64 && y < 80) {
                int a = 60 + int(17 * sin(x * .045) + 6 * sin(x * .15) + 3 * cos(x * .34));
                if (y > a)
                    c = 14;
                else if (d < 19 * 19)
                    c = 12;
                else
                    c = 13;
                if (y > 76 + 6 * sin(x * .13))
                    c = 15;
            }
            if (y >= 80 && y < 96) {
                c = y > 79 + 6 * sin(.098 * x) + 2 * cos(.23 * x) ? 16 : 19;
                if (y > 86 + 5 * cos(x * .071))
                    c = 17;
                if (y > 93 + 2 * cos(x * .17))
                    c = 18;
            }
            if (y >= 96 && y < 120) {
                c = 20 + (y < 101);
                if (abs(x - 87) < 9 + rnd(8) + (y - 96) / 3)
                    c = 21 + rnd(3);
                if (y % 3 == 0)
                    c = 20;
            }
            if (y >= 120)
                c = y < 124 ? 27 : y < 126 + rnd(6) ? 26 : y < 131 + rnd(8) ? 25 : 24;
            pic[y][x] = c;
        }
    for (int i = 0; i < 64; i++) {
        int x = 1 + rnd(158), y = 1 + rnd(28);
        pic[y][x] = 3;
        if (i % 8 == 0)
            pic[y + 1][x] = pic[y - 1][x] = pic[y][x + 1] = pic[y][x - 1] = 3;
    }
    for (int i = 0; i < 23; i++) {
        int x = rnd(160), y = 32 + rnd(15);
        for (int j = 0; j < 5 + rnd(17) && x + j < 160; j++)
            pic[y][x + j] = y < 40 ? 6 : 7;
    }
    for (int x : {3, 12, 26, 129, 145, 157}) {
        int h = 28 + rnd(34);
        for (int y = 120 - h; y < 120; y++) {
            int b = (y - 120 + h) / 5 + (y % 7) / 3;
            for (int j = std::max(0, x - b); j <= std::min(159, x + b); j++) {
                if (y < 64)
                    pic[y][j] = 10;
                else if (y < 80)
                    pic[y][j] = 15;
                else if (y < 96)
                    pic[y][j] = 18;
                else
                    pic[y][j] = 20;
            }
        }
    }
    // A small fox facing the lake.
    const char *fox[] = {"      2       2     ", "      22     22     ", "      222222222     ",
                         "      212222212     ", "     22222222222    ", "     22222222222    ",
                         "      122222221  3  ", "       1111111   33 ", "       3222223   332",
                         "       3222223  2222", "      32222222322221", "      1222222212211 ",
                         "      11111111111   "};
    for (int y = 0; y < 13; y++)
        for (int x = 0; x < 20; x++)
            if (fox[y][x] != ' ')
                pic[107 + y][48 + x] = 28 + fox[y][x] - '0';
    for (int y = 104; y < 120; y++)
        for (int x = 48; x < 72; x++)
            if (pic[y][x] < 28)
                pic[y][x] = 28;
    for (int i = 0; i < 60; i++)
        pic[126 + rnd(15)][rnd(160)] = 26;
}
int main(int argc, char **argv) {
    if (argc != 3)
        return 1;
    art();
    bool gbc = std::strstr(argv[1], ".gbc") != nullptr;
    std::vector<byte> rom(32768);
    rom[256] = 0xc3;
    rom[257] = 0x50;
    rom[258] = 1;
    memcpy(&rom[0x134], "DUSK TEST", 9);
    rom[0x143] = gbc ? 0x80 : 0;
    rom[0x147] = gbc ? 0x10 : 3;
    rom[0x149] = 3;
    int ptr = 0x150;
    auto emit = [&](std::initializer_list<int> bytes) {
        for (int b : bytes)
            rom.at(ptr++) = b;
    };
    auto reg = [&](int r, int v) { emit({0x3e, v, 0xe0, r}); };
    auto copy = [&](int src, int dst, int len) {
        emit({0x21, src, src >> 8, 0x11, dst, dst >> 8, 1, len, len >> 8, 0x2a, 0x12, 0x13, 0x0b, 0x78,
              0xb1, 0x20, 0xf8});
    };
    emit({0xf3});
    reg(0x40, 0);
    reg(0x47, 0x1b);
    if (gbc) {
        reg(0x68, 0x80);
        for (auto &row : colors)
            for (int c : row) {
                int v = ((c >> 19) & 31) | ((c >> 6) & 992) | ((c << 7) & 31744);
                reg(0x69, v);
                reg(0x69, v >> 8);
            }
        reg(0x4f, 1);
        copy(0x3000, 0x9800, 0x400);
        reg(0x4f, 0);
    }
    std::map<Tile, int> index;
    for (int y = 0; y < 18; y++)
        for (int x = 0; x < 20; x++) {
            Tile t{};
            for (int j = 0; j < 8; j++)
                for (int k = 0; k < 8; k++)
                    for (int b = 0; b < 2; b++)
                        t[j * 2 + b] |= ((pic[y * 8 + j][x * 8 + k] >> b) & 1) << (7 - k);
            int pos = index.size();
            auto it = index.emplace(t, pos);
            int id = it.first->second;
            assert(id < 256);
            memcpy(&rom[0x1000 + id * 16], t.data(), 16);
            rom[0x2000 + y * 32 + x] = id;
            rom[0x3000 + y * 32 + x] = pic[y * 8][x * 8] / 4;
        }
    copy(0x1000, 0x8000, 4096);
    copy(0x2000, 0x9800, 1024);
    reg(0x40, 0x91);
    reg(0x26, 128);
    reg(0x24, 0x77);
    reg(0x25, 0x11);
    reg(0x11, 128);
    reg(0x12, 0x82);
    reg(0x13, 0xd6);
    reg(0x14, 0x86);
    // Enable RAM, increment persistent boot counter and publish A/B/Select/Start.
    emit({0x3e, 10, 0xea, 0, 0, 0x21, 0, 0xa0, 0x34});
    int loop = ptr;
    reg(0, 0x10);
    emit({0xf0, 0, 0xf0, 0, 0xea, 1, 0xa0});
    if (gbc) {
        // Latch MBC3 seconds into SRAM[2].
        emit({0xaf, 0xea, 0,    0x60, 0x3c, 0xea, 0, 0x60, 0x3e, 8,    0xea, 0,   0x40,
              0xfa, 0,    0xa0, 0x47, 0xaf, 0xea, 0, 0x40, 0x78, 0xea, 2,    0xa0});
    }
    emit({0xc3, loop, loop >> 8});
    for (int i = 0x134; i <= 0x14c; i++)
        rom[0x14d] -= rom[i] + 1;
    unsigned sum = 0;
    for (auto v : rom)
        sum += v;
    rom[0x14e] = sum >> 8;
    rom[0x14f] = sum;
    FILE *f = fopen(argv[1], "wb");
    if (!f)
        return 2;
    bool ok = fwrite(rom.data(), 1, rom.size(), f) == rom.size();
    fprintf(stderr, "%s, %zu tiles, %s\n", argv[1], index.size(), argv[2]);
    return fclose(f) || !ok;
}
