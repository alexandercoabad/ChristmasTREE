// Bit-exact C model of tt_um_XmasTree_MaligayangPasko (Alexander Co Abad).
// scene_eval() returns the same 6-bit {R1R0 G1G0 B1B0} colour the chip's
// combinational "rgb" would give for pixel (x,y) at animation frame `frame`.
#pragma once
#include <stdint.h>
#include <stdbool.h>

// with_flake=false leaves the falling snow out (it is drawn separately).
// *sky_plain is set when nothing but the sky/snow layer is visible there.
uint8_t scene_eval(int x, int y, int frame, bool with_flake, bool *sky_plain);
// Plain night-sky colour (what is under a snow flake).
uint8_t sky_colour(int x, int y);
