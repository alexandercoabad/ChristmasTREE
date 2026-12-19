#include "gamepad.h"

bool gamepad_decode_word(uint32_t w, uint16_t *buttons, bool *present) {
    int n = 31 - (int)(w & 31);                  // bits in the report
    uint32_t bits = w >> 5;
    uint16_t g[2]; int ng;
    if (n == 12)      { g[0] = bits & 0xFFF; ng = 1; }
    else if (n == 24) { g[0] = (bits >> 12) & 0xFFF; g[1] = bits & 0xFFF; ng = 2; }
    else return false;
    uint16_t b = 0; bool p = false;
    for (int i = 0; i < ng; i++)
        if (g[i] != 0xFFF) { b |= g[i]; p = true; }     // all ones = no controller plugged in
    *buttons = b; *present = p;
    return true;
}
