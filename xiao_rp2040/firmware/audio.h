// Tiny music-box synthesiser: one duty value per audio sample (31.25 kHz), meant to
// drive a 250 kHz PWM carrier into the Tiny Tapeout Audio Pmod's low-pass filter.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define AUDIO_FS          31250      // samples/s = 250 kHz carrier / 8
#define AUDIO_PWM_TOP     1007       // 252 MHz / 1008 = 250 kHz carrier
#define AUDIO_VOLUME_PCT  50         // 0..100, lower if it is too loud

void     audio_init(void);
uint16_t audio_next_duty(void);      // call exactly AUDIO_FS times per second
void     audio_next_note(uint32_t *freq_x4, uint32_t *eighths);   // square-wave mode
#define  AUDIO_EIGHTH_US 189000u                                   // length of one eighth note

// Run-time controls (used by the gamepad build; safe to call from the other core)
void     audio_request_next_song(void);   // jump to the next song at once
void     audio_request_prev_song(void);   // jump to the previous song at once
void     audio_request_restart_song(void);// play the current song again from its start
void     audio_toggle_mute(void);         // mute / unmute (the volume step is kept)
bool     audio_is_muted(void);
int      audio_take_skip(void);           // (audio core) +1 / -1 / 2 (restart) once after a request, else 0
void     audio_start_song_offset(int dir);// (audio core) switch the sequencer by dir songs (2 = restart this song)
void     audio_volume_up(void);
void     audio_volume_down(void);
int      audio_volume_step(void);         // 0 (mute) .. 5 (full)
int      audio_duty_pct(void);            // square-wave duty for the current volume step
