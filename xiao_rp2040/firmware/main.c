// Maligayang Pasko / Merry Xmas VGA tree -- Tiny Tapeout design by Alexander Co Abad,
// ported to the Seeed XIAO RP2040 (PIO + DMA VGA, 640x480@60 Hz, 320x240 image).
//
// Wiring (XIAO pin label -> RP2040 GPIO -> signal):
//   D6  GP0  R1    D7  GP1  R0    D8  GP2  G1    D10 GP3  G0
//   D9  GP4  B1    D4  GP6  B0    D5  GP7  HSYNC D0  GP26 VSYNC
//   D1  GP27 audio PWM -> Tiny Tapeout Audio Pmod (pin 10), GND to GND
// i.e. the TinyVGA Pmod: top row R1 G1 B1 VS, bottom row R0 G0 B0 HS, + GND.
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/clocks.h"
#include "hardware/vreg.h"
#include "hardware/irq.h"
#include "vga.pio.h"
#include "engine.h"
#include "audio.h"
#include "pico/multicore.h"
#include "hardware/pwm.h"

#define PIN_PIXEL_BASE   0     // GP0..GP7  (pixel byte, bit7 = HSYNC)
#define PIN_VSYNC        26    // D0
#define PIN_AUDIO        27    // D1 -> Audio Pmod (PWM, 250 kHz carrier)
#define PIN_LED          25    // XIAO user LED (active low): on while starting, then blinks once a second
#define SYS_KHZ          252000        // 10 x 25.2 MHz pixel clock
#define PIO_CLKDIV       10.0f         // 25.2 MHz PIO clock, 2 cycles per sample

#define LINES_TOTAL      525
#define LINES_ACTIVE     480
#define VSYNC_FIRST      490           // lines 490 and 491 carry vsync (active low)
#define WORDS_PER_LINE   (FB_STRIDE / 4)

static uint8_t  fb[FB_H * FB_STRIDE]   __attribute__((aligned(4)));
static uint8_t  blank_line[FB_STRIDE]  __attribute__((aligned(4)));
static uint32_t line_ptr[LINES_TOTAL]  __attribute__((aligned(4)));

static int dma_data, dma_ctrl;
static volatile uint32_t frames;
static volatile int next_irq_line;

// Fills in the horizontal blanking tail: 8 front porch, 48 sync (low), 24 back porch samples.
static void make_tail(uint8_t *line) {
    for (int k = 0; k < 8;  k++) line[FB_W + k]          = 0x80;
    for (int k = 0; k < 48; k++) line[FB_W + 8 + k]      = 0x00;
    for (int k = 0; k < 24; k++) line[FB_W + 8 + 48 + k] = 0x80;
}

// Runs when the data channel has finished sending line L; the control channel has
// already started line L+1 on its own, so there is a whole line of time to spare.
static void __not_in_flash_func(dma_line_irq)(void) {
    dma_hw->ints0 = 1u << dma_data;
    int L = next_irq_line;
    next_irq_line = (L == LINES_TOTAL - 1) ? 0 : L + 1;

    if (L == VSYNC_FIRST - 1)     gpio_put(PIN_VSYNC, 0);
    if (L == VSYNC_FIRST + 2 - 1) gpio_put(PIN_VSYNC, 1);
    if (L == LINES_ACTIVE - 1)    frames++;                    // vertical blanking starts
    if (L == LINES_TOTAL - 2)                                   // last line is now running:
        dma_channel_set_read_addr(dma_ctrl, &line_ptr[0], false); // restart the table
}

#ifdef AUDIO_SQUARE_TEST
// Diagnostic: plain 1-bit square tones on the audio pin (440 Hz / 660 Hz, switching every 0.5 s),
// the same kind of signal a Tiny Tapeout design sends to the Audio Pmod.
static void __not_in_flash_func(audio_core1)(void) {
    gpio_init(PIN_AUDIO); gpio_set_dir(PIN_AUDIO, GPIO_OUT);
    uint32_t t = time_us_32(); int n = 0, half = 1136;      // 440 Hz: 1136 us half period
    for (;;) {
        t += half;
        while ((int32_t)(time_us_32() - t) < 0) tight_loop_contents();
        gpio_xor_mask(1u << PIN_AUDIO);
        if (++n >= 880) { n = 0; half = (half == 1136) ? 758 : 1136; }   // ~0.5 s per tone
    }
}
#elif defined(AUDIO_PWM_WAVE)
// Core 1: music. PWM carrier at 250 kHz, duty updated every 8th carrier period (31.25 kHz).
static void __not_in_flash_func(audio_core1)(void) {
    gpio_set_function(PIN_AUDIO, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(PIN_AUDIO);
    uint chan  = pwm_gpio_to_channel(PIN_AUDIO);
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv(&cfg, 1.0f);
    pwm_config_set_wrap(&cfg, AUDIO_PWM_TOP);
    pwm_init(slice, &cfg, true);
    pwm_set_chan_level(slice, chan, AUDIO_PWM_TOP / 2);
    const uint32_t mask = 1u << slice;
    pwm_hw->intr = mask;
    int div = 0;
    for (;;) {
        while (!(pwm_hw->intr & mask)) tight_loop_contents();   // wait for end of a carrier period
        pwm_hw->intr = mask;
        if (++div == 8) { div = 0; pwm_set_chan_level(slice, chan, audio_next_duty()); }
    }
}

#else
// Core 1: music as plain square waves (like Tiny Tapeout designs). The PWM hardware makes the
// note frequency by itself: 50 % duty, full 3.3 V swing; the CPU only changes notes.
static void __not_in_flash_func(audio_core1)(void) {
    gpio_set_function(PIN_AUDIO, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(PIN_AUDIO);
    uint chan  = pwm_gpio_to_channel(PIN_AUDIO);
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv(&cfg, 64.0f);              // 252 MHz / 64 = 3.9375 MHz counter
    pwm_config_set_wrap(&cfg, 65535);
    pwm_init(slice, &cfg, true);
    pwm_set_chan_level(slice, chan, 0);
    uint64_t t = time_us_64();
    for (;;) {
        uint32_t f4, eighths;
        audio_next_note(&f4, &eighths);
        uint32_t dur = eighths * AUDIO_EIGHTH_US;
        if (f4) {
            uint32_t wrap = 15750000u / f4 - 1;      // = 3.9375 MHz / (f4 / 4)
            pwm_set_wrap(slice, wrap);
            pwm_set_chan_level(slice, chan, wrap / 2);
            t += dur - dur / 8;                      // sound for 7/8 of the note ...
            busy_wait_until(from_us_since_boot(t));
            pwm_set_chan_level(slice, chan, 0);      // ... then a short gap
            t += dur / 8;
        } else {
            pwm_set_chan_level(slice, chan, 0);
            t += dur;
        }
        busy_wait_until(from_us_since_boot(t));
    }
}
#endif

#ifdef TEST_BARS
// Diagnostic picture: 8 colour bars (white yellow cyan green magenta red blue black) + white frame
static void fill_bars(void) {
    static const uint8_t col[8] = {0x3F, 0x3C, 0x0F, 0x0C, 0x33, 0x30, 0x03, 0x00};
    for (int j = 0; j < FB_H; j++)
        for (int i = 0; i < FB_W; i++) {
            uint8_t c = col[i / 40];
            if (j < 2 || j >= FB_H - 2 || i < 2 || i >= FB_W - 2) c = 0x3F;
            fb[j * FB_STRIDE + i] = px_from_rgb6(c);
        }
}
#endif

int main(void) {
    // 252 MHz needs a little more core voltage
    vreg_set_voltage(VREG_VOLTAGE_1_15);
    sleep_ms(10);
    set_sys_clock_khz(SYS_KHZ, true);

    gpio_init(PIN_VSYNC); gpio_set_dir(PIN_VSYNC, GPIO_OUT); gpio_put(PIN_VSYNC, 1);
    gpio_init(PIN_LED);   gpio_set_dir(PIN_LED, GPIO_OUT);   gpio_put(PIN_LED, 0);   // LED on = starting

    // Build the picture (takes a fraction of a second, screen stays black meanwhile)
    memset(blank_line, 0x80, FB_W);
    make_tail(blank_line);
    for (int j = 0; j < FB_H; j++) make_tail(fb + j * FB_STRIDE);
#ifdef TEST_BARS
    fill_bars();
#else
    engine_init(fb);
    engine_update(fb, 0);
#endif

    // One pointer per scan line: every image row is shown twice (240 -> 480 lines)
    for (int L = 0; L < LINES_TOTAL; L++)
        line_ptr[L] = (L < LINES_ACTIVE) ? (uint32_t)(fb + (L >> 1) * FB_STRIDE)
                                         : (uint32_t)blank_line;

    // PIO
    PIO pio = pio0; uint sm = 0;
    uint offset = pio_add_program(pio, &vga_out_program);
    vga_out_program_init(pio, sm, offset, PIN_PIXEL_BASE, PIO_CLKDIV);

    // DMA: data channel streams one line; on completion it triggers the control
    // channel, which loads the next line's address and restarts the data channel.
    dma_data = dma_claim_unused_channel(true);
    dma_ctrl = dma_claim_unused_channel(true);

    dma_channel_config c = dma_channel_get_default_config(dma_data);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true));
    channel_config_set_chain_to(&c, dma_ctrl);
    channel_config_set_high_priority(&c, true);
    dma_channel_configure(dma_data, &c, &pio->txf[sm], (void *)line_ptr[0], WORDS_PER_LINE, false);

    c = dma_channel_get_default_config(dma_ctrl);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    dma_channel_configure(dma_ctrl, &c, &dma_hw->ch[dma_data].al3_read_addr_trig,
                          &line_ptr[1], 1, false);

    next_irq_line = 0;
    dma_channel_set_irq0_enabled(dma_data, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_line_irq);
    irq_set_enabled(DMA_IRQ_0, true);

    dma_channel_start(dma_data);          // line 0 -> FIFO
    pio_sm_set_enabled(pio, sm, true);    // and the picture starts

    audio_init();
    multicore_launch_core1(audio_core1);

    // Animation: one engine step per video frame (60 fps), done during vertical blanking
    uint32_t last = frames;
    for (;;) {
        while (frames == last) tight_loop_contents();
        last = frames;
        if ((last % 30) == 0) gpio_xor_mask(1u << PIN_LED);      // blink = video frames are running
#ifndef TEST_BARS
        engine_update(fb, last);
#endif
    }
}
