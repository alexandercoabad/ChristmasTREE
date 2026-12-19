#include "engine.h"
#include "scene.h"
#include <string.h>

#define MAX_DYN 1024

typedef struct { uint32_t off; uint8_t col[4]; } dyn_t;   // colour per frame[5:4]

static dyn_t   dyn[MAX_DYN];
static int     ndyn;
static uint8_t skymask[FB_W * FB_H / 8];
static uint8_t flake_row[FB_W];
static int     cur_phase;
static bool    snow_on = true;
static bool    black_sky = false;

// Sampling rule: one scene sample per half-res pixel. x gets a +0/+1 offset
// so the 1-pixel sky dither survives the halving; y is the even row.
static inline int sx_of(int i, int j) { return 2 * i + ((i ^ j) & 1); }

// Colour of a plain sky pixel (also what is under a snow flake)
static inline uint8_t sky_px(int i, int j) {
    return black_sky ? px_from_rgb6(0) : px_from_rgb6(sky_colour(sx_of(i, j), 2 * j));
}

int engine_init(uint8_t *fb) {
    ndyn = 0; cur_phase = 0;
    memset(skymask, 0, sizeof skymask);
    memset(flake_row, 0xFF, sizeof flake_row);
    for (int j = 0; j < FB_H; j++) {
        uint8_t *row = fb + j * FB_STRIDE;
        for (int i = 0; i < FB_W; i++) {
            int x = sx_of(i, j), y = 2 * j;
            bool sky;
            uint8_t c0 = scene_eval(x, y, 0 << 4, false, &sky);
            row[i] = px_from_rgb6(c0);
            if (sky) skymask[(j * FB_W + i) >> 3] |= 1 << (i & 7);
            if (sky) continue;                      // sky never twinkles
            uint8_t c1 = scene_eval(x, y, 1 << 4, false, 0);
            uint8_t c2 = scene_eval(x, y, 2 << 4, false, 0);
            uint8_t c3 = scene_eval(x, y, 3 << 4, false, 0);
            if (c1 != c0 || c2 != c0 || c3 != c0) {
                if (ndyn >= MAX_DYN) return -1;
                dyn[ndyn].off = j * FB_STRIDE + i;
                dyn[ndyn].col[0] = px_from_rgb6(c0);
                dyn[ndyn].col[1] = px_from_rgb6(c1);
                dyn[ndyn].col[2] = px_from_rgb6(c2);
                dyn[ndyn].col[3] = px_from_rgb6(c3);
                ndyn++;
            }
        }
    }
    return ndyn;
}

static inline bool is_sky(int i, int j) {
    return skymask[(j * FB_W + i) >> 3] & (1 << (i & 7));
}

void engine_update(uint8_t *fb, unsigned fnum) {
    int frame = fnum & 511;

    // 1) lights / baubles / star: switch palette every 16 frames
    int ph = (frame >> 4) & 3;
    if (ph != cur_phase) {
        for (int k = 0; k < ndyn; k++) fb[dyn[k].off] = dyn[k].col[ph];
        cur_phase = ph;
    }

    // 2) snow: one flake per column pair; erase the old one, draw the new one
    for (int i = 0; i < FB_W; i++) {
        if (flake_row[i] != 0xFF) {
            int j = flake_row[i];
            fb[j * FB_STRIDE + i] = sky_px(i, j);
            flake_row[i] = 0xFF;
        }
        int sx = i;                                   // == x >> 1
        int rev = 0;
        for (int b = 0; b < 8; b++) rev |= ((sx >> b) & 1) << (7 - b);
        int phase = rev ^ (((sx >> 8) & 1) << 7) ^ (((sx >> 2) & 7) << 4);
        int j = (phase + ((frame + 1) >> 1)) & 0xFF;
        if (snow_on && j < 190 && is_sky(i, j)) {
            fb[j * FB_STRIDE + i] = px_from_rgb6(0x3F);
            flake_row[i] = j;
        }
    }
}

void engine_set_snow(bool on) { snow_on = on; }
bool engine_get_snow(void)    { return snow_on; }

void engine_set_black_sky(uint8_t *fb, bool on) {
    // take the flakes off first (they sit on the old sky colour) ...
    for (int i = 0; i < FB_W; i++)
        if (flake_row[i] != 0xFF) {
            int j = flake_row[i];
            fb[j * FB_STRIDE + i] = sky_px(i, j);
            flake_row[i] = 0xFF;
        }
    black_sky = on;
    // ... then repaint every sky pixel; the next engine_update puts the snow back
    for (int j = 0; j < FB_H; j++)
        for (int i = 0; i < FB_W; i++)
            if (is_sky(i, j)) fb[j * FB_STRIDE + i] = sky_px(i, j);
}

uint32_t anim_clock_advance(anim_clock_t *c, uint32_t dt_frames) {
    static const uint16_t q8[5] = {64, 128, 256, 512, 1024};     // speed x 256
    c->acc += dt_frames * q8[c->step];
    return c->acc >> 8;
}
