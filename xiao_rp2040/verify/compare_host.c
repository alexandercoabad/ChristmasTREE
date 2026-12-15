#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../firmware/scene.h"
#include "../firmware/engine.h"

static uint8_t ref[640*480];
static uint8_t fb[FB_H * FB_STRIDE];

int main(void) {
    int targets[12] = {0,1,15,16,33,48,77,100,255,300,421,511};
    int n = engine_init(fb);
    printf("dynamic (twinkling) half-res pixels: %d  (limit 1024)\n", n);
    long bad_full = 0, bad_half = 0, tot = 0;
    for (int t = 0; t < 12; t++) {
        char name[64]; sprintf(name, "ref_%d.bin", targets[t]);
        FILE *f = fopen(name, "rb"); if (!f) { perror(name); return 1; }
        if (fread(ref, 1, sizeof ref, f) != sizeof ref) { puts("short read"); return 1; }
        fclose(f);
        // 1) full-resolution C model vs. Verilog
        long bf = 0;
        for (int y = 0; y < 480; y++) for (int x = 0; x < 640; x++)
            if (scene_eval(x, y, targets[t], true, 0) != ref[y*640+x]) bf++;
        // 2) firmware framebuffer engine vs. Verilog (sampled at its pixels)
        engine_update(fb, targets[t]);
        long bh = 0;
        for (int j = 0; j < FB_H; j++) for (int i = 0; i < FB_W; i++) {
            int x = 2*i + ((i ^ j) & 1), y = 2*j;
            if (rgb6_from_px(fb[j*FB_STRIDE+i]) != ref[y*640+x]) bh++;
        }
        printf("frame %3d: full-res mismatches %ld / %d,  half-res engine mismatches %ld / %d\n",
               targets[t], bf, 640*480, bh, FB_W*FB_H);
        bad_full += bf; bad_half += bh; tot++;
    }
    printf("TOTAL mismatches: full=%ld half=%ld\n", bad_full, bad_half);
    return (bad_full || bad_half);
}
