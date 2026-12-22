#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int core_open(unsigned char *data, size_t bytes);
void core_reset(void);
void core_release(void);
int core_frame(unsigned mask);
const uint32_t *core_pixels(void);
const unsigned char *core_samples(int *len);
unsigned char *core_ram(size_t *size);
int core_clock(unsigned *seconds, int *flags);
void core_set_clock(uint64_t seconds, int flags);
void core_elapsed(uint64_t seconds);
size_t core_state_size(void);
int core_state(unsigned char *buf, int save);
#ifdef __cplusplus
}
#endif
