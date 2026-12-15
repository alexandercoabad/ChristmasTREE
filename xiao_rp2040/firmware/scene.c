#include "scene.h"
#include "tables.h"

#define C_BLACK   0x00
#define C_WHITE   0x3F
#define C_GOLD    0x3C
#define C_AMBER   0x38
#define C_DKRED   0x10
#define C_DKGREEN 0x04
#define C_GREEN   0x08
#define C_LTGREEN 0x1D
#define C_BROWN   0x24
#define C_DKBROWN 0x10
#define C_SNOW    0x3F

#define M10 0x3FF
#define BIT(v,n) (((v) >> (n)) & 1)

uint8_t sky_colour(int x, int y) {
    if (y < 300) return 0x01;
    if (y < 330) return ((x ^ y) & 1) ? 0x02 : 0x01;
    return 0x02;
}

uint8_t scene_eval(int x, int y, int frame, bool with_flake, bool *sky_plain) {
    frame &= 511;
    // ---- geometry -------------------------------------------------------
    int rel_x = (x >= 320) ? x - 320 : 320 - x;
    int saw   = BIT(rel_x,4) ? (~rel_x & 15) : (rel_x & 15);
    int droop = saw >> 1;

    int dy1 = (y - 52)  & M10;
    int dy2 = (y - 112) & M10;
    int dy3 = (y - 196) & M10;
    int hw1 = ((dy1 >> 1) + (dy1 >> 3)) & 0xFF;
    int hw2 = (24 + (dy2 >> 1) + (dy2 >> 3)) & 0xFF;
    int hw3 = (52 + (dy3 >> 1) + (dy3 >> 3)) & 0xFF;

    bool in_t1 = (y >= 52)  && (y < 150 + droop) && (rel_x < hw1);
    bool in_t2 = (y >= 112) && (y < 236 + droop) && (rel_x < hw2);
    bool in_t3 = (y >= 196) && (y < 340 + droop) && (rel_x < hw3);
    bool in_tree = in_t1 | in_t2 | in_t3;
    int hw_sel = in_t1 ? hw1 : (in_t2 ? hw2 : hw3);

    bool skirt  = in_t1 ? (y + 6 >= 150 + droop) :
                  in_t2 ? (y + 6 >= 236 + droop) :
                          (y + 6 >= 340 + droop);
    bool shadow = (!in_t1 && in_t2 && (y < 160 + droop)) ||
                  (!in_t1 && !in_t2 && in_t3 && (y < 246 + droop));
    bool edge_dark = ((rel_x + 3) & M10) >= hw_sel;

    int tex = (y - (rel_x >> 1)) & M10;
    uint8_t foliage;
    if (skirt || shadow || edge_dark) foliage = C_DKGREEN;
    else switch ((tex >> 2) & 3) {
        case 0:  foliage = C_GREEN; break;
        case 1:  foliage = C_GREEN; break;
        case 2:  foliage = (x < 320) ? C_LTGREEN : C_GREEN; break;
        default: foliage = C_DKGREEN; break;
    }

    // ---- twinkling lights ----------------------------------------------
    int lx = (x + (BIT(y,5) ? 16 : 0)) & M10;
    bool lamp = (((lx >> 2) & 7) == 3) && (((y >> 2) & 7) == 3) &&
                !(BIT(lx,1) && BIT(lx,0) && BIT(y,1) && BIT(y,0)) &&
                !(!BIT(lx,1) && !BIT(lx,0) && !BIT(y,1) && !BIT(y,0));
    int lhash = ((BIT(lx,5) ^ BIT(y,6)) << 2) |
                ((BIT(lx,6) ^ BIT(y,5) ^ BIT(y,7)) << 1) |
                 (BIT(lx,7) ^ BIT(lx,5));
    bool lamp_on = lamp && in_tree && (BIT(lhash,2) ^ BIT(frame,5));
    uint8_t lamp_rgb;
    switch (((lhash & 3) + BIT(frame,4)) & 3) {
        case 0:  lamp_rgb = 0x30; break;   // red
        case 1:  lamp_rgb = 0x3C; break;   // yellow
        case 2:  lamp_rgb = 0x0B; break;   // cyan-blue
        default: lamp_rgb = 0x37; break;   // pink
    }

    // ---- baubles --------------------------------------------------------
    int bcx = (x >> 5) & 31, bcy = (y >> 5) & 15;
    bool ball_present = false; int ball_col = 0;
    for (unsigned k = 0; k < sizeof(BALLS)/sizeof(BALLS[0]); k++)
        if (BALLS[k].cx == bcx && BALLS[k].cy == bcy) { ball_present = true; ball_col = BALLS[k].col; break; }
    int ux = BIT(x,4) ? (x & 15) : (~x & 15);
    int uy = BIT(y,4) ? (y & 15) : (~y & 15);
    int bw;
    switch (uy) { case 0: case 1: bw = 5; break; case 2: case 3: bw = 4; break;
                  case 4: bw = 3; break; case 5: bw = 1; break; default: bw = 0; }
    bool is_ball   = ball_present && (uy <= 5) && (ux <= bw);
    bool ball_hl   = !BIT(x,4) && !BIT(y,4) && ((ux >> 1) == 1) && ((uy >> 1) == 1);
    bool ball_dark = BIT(x,4) && BIT(y,4) && (BIT(ux,2) || BIT(uy,2));
    int bcol = (ball_col + BIT(frame,5)) & 3;
    uint8_t ball_rgb;
    if (ball_hl) ball_rgb = C_WHITE;
    else switch (bcol) {
        case 0:  ball_rgb = ball_dark ? 0x20 : 0x30; break;
        case 1:  ball_rgb = ball_dark ? 0x24 : 0x38; break;
        case 2:  ball_rgb = ball_dark ? 0x02 : 0x1B; break;
        default: ball_rgb = ball_dark ? 0x2A : 0x3F; break;
    }

    // ---- star -----------------------------------------------------------
    int srow = (((y - 20) & M10) >> 1) & 31;
    int s_in = STAR_IN[srow], s_out = STAR_OUT[srow];
    bool is_star = (y >= 20) && (y < 58) && (rel_x >= s_in) && (rel_x < s_out);
    bool star_core = is_star && (rel_x < 4) && (y >= 32) && (y < 46);
    uint8_t star_rgb = star_core ? (BIT(frame,4) ? C_WHITE : C_GOLD)
                                 : (BIT(frame,4) ? C_GOLD  : C_AMBER);

    // ---- trunk and mound -----------------------------------------------
    bool is_trunk = (y >= 330) && (rel_x < 18);
    uint8_t trunk_rgb = (rel_x >= 13) ? C_DKBROWN :
                        ((((x & 7) + BIT(y,4)) & 7) == 2 ? C_DKBROWN : C_BROWN);
    bool is_mound = y >= ((374 + ((rel_x >> 4) & 63)) & M10);

    // ---- falling snow (full-resolution rule of the chip) ----------------
    bool is_flake = false;
    if (with_flake) {
        int fy = (y - frame) & M10;
        int sx = (x >> 1) & 511;
        int rev = 0;
        for (int b = 0; b < 8; b++) rev |= BIT(sx, b) << (7 - b);
        int phase = rev ^ ((BIT(sx,8) << 7) | (((sx >> 2) & 7) << 4));
        is_flake = (((fy >> 1) & 0xFF) == phase) && (y < 380);
    }

    // ---- banner and text ------------------------------------------------
    bool in_banner = (x >= 160) && (x < 480) && (y >= 390) && (y < 458);
    bool in_panel  = (x >= 162) && (x < 478) && (y >= 392) && (y < 456);
    bool line1 = ((y >> 4) & 63) == 25;
    bool line2 = ((y >> 4) & 63) == 27;
    int xs = line2 ? ((x + 8) & M10) : x;
    int ci = (xs >> 4) & 63;
    int fc = (xs >> 1) & 7;
    int fr = (y >> 1) & 7;
    int code = 0;
    if (line1) code = TEXT1[ci]; else if (line2) code = TEXT2[ci];
    int gi = code * 8 + fr;
    int glyph = (gi < (int)sizeof(GLYPH)) ? GLYPH[gi] : 0;
    bool font_bit = (line1 || line2) && in_panel && BIT(glyph, 7 - fc);

    // ---- compose (same override order as the Verilog) ------------------
    uint8_t rgb = sky_colour(x, y);
    bool over = false;
    if (is_flake)               rgb = C_WHITE;
    if (is_mound)             { rgb = C_SNOW; over = true; }
    if (is_trunk && !is_mound){ rgb = trunk_rgb; over = true; }
    if (in_tree)              { rgb = foliage; over = true; }
    if (lamp_on)                rgb = lamp_rgb;
    if (is_ball && in_tree)     rgb = ball_rgb;
    if (is_star)              { rgb = star_rgb; over = true; }
    if (in_banner)            { rgb = C_GOLD;  over = true; }
    if (in_panel)               rgb = C_DKRED;
    if (font_bit)               rgb = line1 ? C_GOLD : C_WHITE;

    if (sky_plain) *sky_plain = !over && !(x >= 638 || y >= 480);
    // the chip blanks anything outside the 640x480 window and the last 2 columns
    if (x >= 638 || y >= 480) rgb = 0;
    return rgb;
}
