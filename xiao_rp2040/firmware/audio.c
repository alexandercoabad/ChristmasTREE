#include "audio.h"
#include <math.h>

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
static const struct { const note_t *n; int len; } songs[] = {
    { jingle, sizeof jingle / sizeof jingle[0] },
    { wish,   sizeof wish   / sizeof wish[0]   },
};
#define NSONGS 2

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
void audio_next_note(uint32_t *freq_x4, uint32_t *eighths) {
    const note_t *n = &songs[song].n[idx];
    *freq_x4 = n->f4; *eighths = n->eighths;
    if (++idx >= songs[song].len) { idx = 0; song = (song + 1) % NSONGS; }
}
