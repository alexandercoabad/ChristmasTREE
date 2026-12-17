// Tiny music-box synthesiser: one duty value per audio sample (31.25 kHz), meant to
// drive a 250 kHz PWM carrier into the Tiny Tapeout Audio Pmod's low-pass filter.
#pragma once
#include <stdint.h>

#define AUDIO_FS          31250      // samples/s = 250 kHz carrier / 8
#define AUDIO_PWM_TOP     1007       // 252 MHz / 1008 = 250 kHz carrier
#define AUDIO_VOLUME_PCT  50         // 0..100, lower if it is too loud

void     audio_init(void);
uint16_t audio_next_duty(void);      // call exactly AUDIO_FS times per second
void     audio_next_note(uint32_t *freq_x4, uint32_t *eighths);   // square-wave mode
#define  AUDIO_EIGHTH_US 189000u                                   // length of one eighth note
