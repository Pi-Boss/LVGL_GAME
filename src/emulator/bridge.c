#define _GNU_SOURCE
#include "bridge.h"
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "defs.h"
#include "regs.h"
#include "hw.h"
#include "cpu.h"
#include "lcd.h"
#include "rtc.h"
#include "fb.h"
#include "pcm.h"
#include "sound.h"
#include "save.h"
struct fb fb;
struct pcm pcm;
static uint32_t pixels[160 * 144], palette[256];
static byte samples[4096], sram[16 * 8192];
static size_t battery_size;
static jmp_buf trap;
void die(char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    longjmp(trap, 1);
}
void vid_setpal(int i, int r, int g, int b) {
    palette[i & 255] = (r << 16) | (g << 8) | b;
}
int pcm_submit(void) {
    pcm.pos = 0;
    return 1;
}
void core_release(void) {
    pad_set(255, 0);
}
void core_reset(void) {
    memset(pixels, 0, sizeof pixels);
    memset(&cpu, 0, sizeof cpu);
    memset(&snd, 0, sizeof snd);
    memset(ram.ibank, 0, sizeof ram.ibank);
    mbc.model = hw.hdma = rtc.sel = rtc.latch = pcm.pos = 0;
    hw_reset();
    REG(RI_BOOT) = 1;
    lcd_reset();
    cpu_reset();
    mbc_reset();
    sound_reset();
    lcd_begin();
}
int core_open(byte *data, size_t bytes) {
    if (bytes < 32768 || data[0x148] > 8 || bytes != (32768u << data[0x148]) || data[0x149] > 5)
        return 0;
    int type = data[0x147], bank;
    switch (type) {
    case 0:
    case 8:
    case 9:
        bank = 0;
        break;
    case 1:
    case 2:
    case 3:
        bank = MBC_MBC1;
        break;
    case 5:
    case 6:
        bank = MBC_MBC2;
        break;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        bank = MBC_MBC3;
        break;
    case 25:
    case 26:
    case 27:
        bank = MBC_MBC5;
        break;
    case 28:
    case 29:
    case 30:
        bank = MBC_RUMBLE;
        break;
    case 254:
        bank = MBC_HUC3;
        break;
    case 255:
        bank = MBC_HUC1;
        break;
    default:
        return 0;
    }
    static const int sizes[] = {1, 1, 1, 4, 16, 8};
    memset(&mbc, 0, sizeof mbc);
    memset(&rtc, 0, sizeof rtc);
    memset(&hw, 0, sizeof hw);
    memset(sram, 255, sizeof sram);
    rom.bank = (void *)data;
    ram.sbank = (void *)sram;
    mbc.type = bank;
    mbc.romsize = bytes / 16384;
    mbc.ramsize = sizes[data[0x149]];
    mbc.batt = type == 3 || type == 6 || type == 9 || type == 16 || type == 19 || type == 27 ||
               type == 30 || type >= 254;
    battery_size = mbc.batt ? mbc.ramsize * 8192 : 0;
    rtc.batt = type == 15 || type == 16;
    hw.cgb = data[0x143] == 128 || data[0x143] == 192;
    fb = (struct fb){.ptr = (byte *)pixels,
                     .pelsize = 4,
                     .w = 160,
                     .h = 144,
                     .pitch = 640,
                     .cc = {{16, 0}, {8, 0}, {0, 0}},
                     .enabled = 1};
    pcm = (struct pcm){.hz = 32768, .len = sizeof samples, .stereo = 1, .buf = samples};
    core_reset();
    return 1;
}
// Follow emu_run through vblank. Limit pathological LCD toggles.
int core_frame(unsigned mask) {
    if (setjmp(trap))
        return 0;
    pcm.pos = 0;
    for (int k = 1; k <= 128; k *= 2)
        pad_set(k, k & mask);
    cpu_emulate(2280);
    int steps = 0;
    while (R_LY > 0 && R_LY < 144 && ++steps < 4096)
        cpu_emulate(cpu.lcdc);
    if (!(R_LCDC & 128))
        cpu_emulate(32832);
    while (R_LY > 0 && ++steps < 4096)
        cpu_emulate(cpu.lcdc);
    sound_mix();
    return steps < 4096;
}
const uint32_t *core_pixels(void) {
    return pixels;
}
const byte *core_samples(int *len) {
    *len = pcm.pos;
    return samples;
}
byte *core_ram(size_t *size) {
    *size = battery_size;
    return sram;
}
int core_clock(unsigned *seconds, int *flags) {
    *seconds = ((rtc.d * 24 + rtc.h) * 60 + rtc.m) * 60 + rtc.s;
    *flags = rtc.stop | rtc.carry * 2;
    return rtc.batt;
}
void core_set_clock(uint64_t s, int flags) {
    rtc.stop = flags & 1;
    rtc.carry = (flags & 2) || s >= 512u * 86400;
    rtc.s = s % 60;
    rtc.m = s / 60 % 60;
    rtc.h = s / 3600 % 24;
    rtc.d = s / 86400 % 512;
}
void core_elapsed(uint64_t delta) {
    unsigned s;
    int flags;
    if (core_clock(&s, &flags) && !rtc.stop)
        core_set_clock(s + delta, flags);
}
size_t core_state_size(void) {
    return (1 + (hw.cgb ? 12 : 4) + mbc.ramsize * 2) * 4096;
}
int core_state(byte *buf, int save) {
    size_t n = core_state_size();
    FILE *fp = fmemopen(buf, n + 1, save ? "wb" : "rb");
    if (!fp)
        return 0;
    if (save)
        savestate(fp);
    else {
        loadstate(fp);
        vram_dirty();
        pal_dirty();
        sound_dirty();
        mem_updatemap();
        lcd_begin();
    }
    int ok = !ferror(fp) && ftell(fp) == (long)n;
    return fclose(fp) == 0 && ok;
}
