#include "audio.h"
#include <math.h>
#include <stdbool.h>

// Note frequencies in Hz x 4 (keeps tuning within 0.1 %)
#define C4 1047
#define D4 1175
#define E4 1319
#define F4 1397
#define G4 1568
#define A4 1760
#define B4 1976
#define C5 2093
#define D5 2349
#define E5 2637
#define F5 2794
#define G5 3136
#define R  0

typedef struct { uint16_t f4; uint8_t eighths; } note_t;   // duration in eighth notes

#define EIGHTH_SAMPLES 5900          // ~189 ms per eighth note (~158 bpm quarter notes)

// "Jingle Bells" (J. Pierpont, 1857, public domain) - refrain twice, one octave up
static const note_t jingle[] = {
    {E5,2},{E5,2},{E5,4},  {E5,2},{E5,2},{E5,4},  {E5,2},{G5,2},{C5,3},{D5,1}, {E5,8},
    {F5,2},{F5,2},{F5,3},{F5,1},  {F5,2},{E5,2},{E5,2},{E5,1},{E5,1},
    {E5,2},{D5,2},{D5,2},{E5,2},  {D5,4},{G5,4},
    {E5,2},{E5,2},{E5,4},  {E5,2},{E5,2},{E5,4},  {E5,2},{G5,2},{C5,3},{D5,1}, {E5,8},
    {F5,2},{F5,2},{F5,3},{F5,1},  {F5,2},{E5,2},{E5,2},{E5,1},{E5,1},
    {G5,2},{G5,2},{F5,2},{D5,2},  {C5,8},
    {R,8},
};
// "We Wish You a Merry Christmas" (traditional, public domain)
static const note_t wish[] = {
    {G4,2},
    {C5,2},{C5,1},{D5,1},{C5,1},{B4,1},  {A4,2},{A4,2},{A4,2},
    {D5,2},{D5,1},{E5,1},{D5,1},{C5,1},  {B4,2},{G4,2},{G4,2},
    {E5,2},{E5,1},{F5,1},{E5,1},{D5,1},  {C5,2},{A4,2},{G4,1},{G4,1},
    {A4,2},{D5,2},{B4,2},  {C5,6},
    {R,8},
};
// "Deck the Halls" (traditional Welsh melody, public domain): the tune of "Deck the halls with boughs of
// holly" is the same as "'Tis the season to be jolly", so the refrain is played twice. "Fa la la la la" is
// four quick notes, a long one, a short one, then "la la la" (rhythm corrected from the user's feedback)
static const note_t deck[] = {
    {G5,3},{F5,1},{E5,2},{D5,2},  {C5,2},{D5,2},{E5,2},{C5,2},
    {D5,1},{E5,1},{F5,1},{D5,1},{E5,3},{D5,1},  {C5,2},{B4,2},{C5,4},
    {G5,3},{F5,1},{E5,2},{D5,2},  {C5,2},{D5,2},{E5,2},{C5,2},
    {D5,1},{E5,1},{F5,1},{D5,1},{E5,3},{D5,1},  {C5,2},{B4,2},{C5,4},
    {R,8},
};
static const struct { const note_t *n; int len; } songs[] = {
    { jingle, sizeof jingle / sizeof jingle[0] },
    { wish,   sizeof wish   / sizeof wish[0]   },
    { deck,   sizeof deck   / sizeof deck[0]   },
};
#define NSONGS 3

static int16_t  sine_tab[256];
static int      song, idx;
static uint32_t left, age, phase, step, env;     // env: Q24

void audio_init(void) {
    for (int i = 0; i < 256; i++) sine_tab[i] = (int16_t)lroundf(16384.0f * sinf(6.2831853f * i / 256.0f));
    song = 0; idx = 0; left = 0; phase = 0; step = 0; env = 0; age = 0;
}

static void next_note(void) {
    const note_t *n = &songs[song].n[idx];
    left = (uint32_t)n->eighths * EIGHTH_SAMPLES;
    age = 0; phase = 0; env = 1u << 24;
    step = n->f4 ? (uint32_t)(((uint64_t)n->f4 << 30) / AUDIO_FS) : 0;
    if (++idx >= songs[song].len) { idx = 0; song = (song + 1) % NSONGS; }
}

uint16_t audio_next_duty(void) {
    if (left == 0) next_note();
    int32_t v = 0;
    if (step) {
        uint32_t p = phase; phase += step;
        // fundamental + 2nd + 3rd harmonic: soft, bell-like tone
        int32_t w = (sine_tab[p >> 24] * 10 + sine_tab[(p << 1) >> 24] * 3 + sine_tab[(p * 3) >> 24]) >> 4;
        int32_t e = (int32_t)(env >> 9);            // Q15
        if (age < 64)   e = (e * (int32_t)age) >> 6;      // click-free attack
        if (left < 256) e = (e * (int32_t)left) >> 8;     // click-free release
        v = (w * e) >> 15;
        env -= env >> 14;                            // music-box decay (~0.5 s)
    }
    age++; left--;
    const int32_t amp = (AUDIO_PWM_TOP / 2) * AUDIO_VOLUME_PCT / 100;
    return (uint16_t)(AUDIO_PWM_TOP / 2 + ((v * amp) >> 14));
}

// Sequencer access for square-wave mode: next note's frequency (Hz x 4, 0 = rest) and length in eighths.
static int play_song = 0;                        // song the most recently returned note belongs to
void audio_next_note(uint32_t *freq_x4, uint32_t *eighths) {
    play_song = song;
    const note_t *n = &songs[song].n[idx];
    *freq_x4 = n->f4; *eighths = n->eighths;
    if (++idx >= songs[song].len) { idx = 0; song = (song + 1) % NSONGS; }
}

// ---- run-time controls -------------------------------------------------------------------
static volatile int  skip_req = 0;                       // +1 next, -1 previous, 2 restart, 0 none
static volatile bool muted = false;
static volatile int  vol_step = 5;                       // 0..5
static const uint8_t vol_duty[6] = {0, 5, 10, 20, 35, 50};   // square-wave duty in %, 50 % = loudest

void audio_request_next_song(void) { skip_req = 1; }
void audio_request_prev_song(void) { skip_req = -1; }
void audio_request_restart_song(void) { skip_req = 2; }
void audio_toggle_mute(void)       { muted = !muted; }
bool audio_is_muted(void)          { return muted; }
int  audio_take_skip(void)         { int d = skip_req; skip_req = 0; return d; }
void audio_start_song_offset(int dir) { int off = (dir == 2) ? 0 : dir; song = (play_song + off + NSONGS) % NSONGS; idx = 0; left = 0; }
void audio_volume_up(void)        { muted = false; if (vol_step < 5) vol_step++; }
void audio_volume_down(void)      { muted = false; if (vol_step > 0) vol_step--; }
int  audio_volume_step(void)      { return vol_step; }
int  audio_duty_pct(void)         { return muted ? 0 : vol_duty[vol_step]; }
