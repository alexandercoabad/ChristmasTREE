// Tiny Tapeout Gamepad Pmod (SNES-style controller) reader for the XIAO RP2040.
// Wiring: Pmod CLOCK (pin 8) -> D3 (GP29), Pmod DATA (pin 9) -> D2 (GP28), 3V3 and GND.
// The Pmod's LATCH (pin 7) is not needed.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define GAMEPAD_PIN_DATA   28      // D2  (CLOCK must be the next GPIO: GP29 = D3)

// Bits of a 12-bit controller report (the first bit sent is bit 11); 1 = pressed.
#define GP_B       (1u << 11)
#define GP_Y       (1u << 10)
#define GP_SELECT  (1u << 9)
#define GP_START   (1u << 8)
#define GP_UP      (1u << 7)
#define GP_DOWN    (1u << 6)
#define GP_LEFT    (1u << 5)
#define GP_RIGHT   (1u << 4)
#define GP_A       (1u << 3)
#define GP_X       (1u << 2)
#define GP_L       (1u << 1)
#define GP_R       (1u << 0)

typedef struct {
    uint16_t buttons;     // pressed buttons (of any connected controller)
    bool     present;     // at least one controller is connected
    uint32_t reports;     // number of valid reports received so far
} gamepad_t;

// Pure decoder (no hardware): turns one PIO word into buttons/present. Returns false if the
// report does not have 12 or 24 bits.
bool gamepad_decode_word(uint32_t word, uint16_t *buttons, bool *present);

void gamepad_init(void);
// Reads every report that arrived since the last call and keeps the newest state.
void gamepad_poll(gamepad_t *st);
