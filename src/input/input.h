#pragma once
#ifdef __cplusplus
extern "C" {
#endif
enum {
    GB_KEY_RIGHT = 1,
    GB_KEY_LEFT = 2,
    GB_KEY_UP = 4,
    GB_KEY_DOWN = 8,
    GB_KEY_A = 16,
    GB_KEY_B = 32,
    GB_KEY_SELECT = 64,
    GB_KEY_START = 128,
    GB_MENU = 256,
    GB_SETTINGS = 512
};
void gb_input_press(unsigned key);
void gb_input_release(unsigned key);
void gb_input_set_mask(unsigned mask);
#ifdef __cplusplus
}
#endif
