#include "gamepad.h"
#include "hardware/pio.h"
#include "hardware/gpio.h"
#include "gamepad.pio.h"

#define GP_PIO   pio1
static uint gp_sm;

void gamepad_init(void) {
    uint offset = pio_add_program(GP_PIO, &gamepad_rx_program);
    gp_sm = pio_claim_unused_sm(GP_PIO, true);
    // 252 MHz / 100 = 2.52 MHz: 0.4 us per instruction, a 8 us clock period is ~20 cycles
    gamepad_rx_program_init(GP_PIO, gp_sm, offset, GAMEPAD_PIN_DATA, 100.0f);
}

void gamepad_poll(gamepad_t *st) {
    while (!pio_sm_is_rx_fifo_empty(GP_PIO, gp_sm)) {
        uint32_t w = pio_sm_get(GP_PIO, gp_sm);
        uint16_t b; bool p;
        if (gamepad_decode_word(w, &b, &p)) { st->buttons = b; st->present = p; st->reports++; }
    }
}
