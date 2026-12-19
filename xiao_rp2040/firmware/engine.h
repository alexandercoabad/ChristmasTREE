// Half-resolution (320x240) frame-buffer engine for the Xmas tree scene.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define FB_W        320
#define FB_H        240
#define FB_STRIDE   400   // 320 pixel samples + 80 blanking samples (see vga.c)

// Pixel byte layout (matches the PIO "out pins, 8" onto GP0..GP7):
//   bit0 R1  bit1 R0  bit2 G1  bit3 G0  bit4 B1  bit5 (GP5, not on XIAO)  bit6 B0  bit7 HSYNC(idle=1)
static inline uint8_t px_from_rgb6(uint8_t c) {
    return 0x80 | ((c >> 5) & 1) << 0 | ((c >> 4) & 1) << 1 |
                  ((c >> 3) & 1) << 2 | ((c >> 2) & 1) << 3 |
                  ((c >> 1) & 1) << 4 | ((c >> 0) & 1) << 6;
}
static inline uint8_t rgb6_from_px(uint8_t p) {
    return ((p >> 0) & 1) << 5 | ((p >> 1) & 1) << 4 | ((p >> 2) & 1) << 3 |
           ((p >> 3) & 1) << 2 | ((p >> 4) & 1) << 1 | ((p >> 6) & 1) << 0;
}

// Renders the static scene into fb (rows FB_STRIDE bytes apart). Returns the
// number of "twinkling" pixels found, or -1 if the table overflowed.
int  engine_init(uint8_t *fb);
// Brings the picture to animation frame number `frame` (any value; uses frame & 511).
void engine_update(uint8_t *fb, unsigned frame);

// Optional run-time controls (used by the gamepad build)
void engine_set_snow(bool on);                    // falling snow on/off (applied at the next engine_update)
bool engine_get_snow(void);
void engine_set_black_sky(uint8_t *fb, bool on);  // plain black sky instead of the night-sky colours

// Animation clock with adjustable speed (gamepad Up/Down). Steps 0..4 = 1/4x, 1/2x, 1x, 2x, 4x.
typedef struct { uint32_t acc; int step; } anim_clock_t;
#define ANIM_STEP_NORMAL 2
uint32_t anim_clock_advance(anim_clock_t *c, uint32_t dt_frames);   // returns the animation frame number
