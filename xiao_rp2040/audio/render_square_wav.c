// Renders the three songs as the firmware plays them: 50 % square waves, 7/8 of each note sounding, then a gap.
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "../firmware/audio.h"
int main(int argc, char **argv){
  enum { FS = 22050 }; audio_init();
  FILE *f = fopen(argc > 1 ? argv[1] : "square.wav", "wb");
  static int16_t buf[FS * 90]; long n = 0;
  uint32_t f4, e; double total = 0;
  for (int k = 0; k < 130; k++) {               // all notes of the 3 songs (52 + 31 + 35 = 118 + margin)
    audio_next_note(&f4, &e);
    double dur = e * AUDIO_EIGHTH_US / 1e6; long len = (long)(dur * FS), on = len - len / 8;
    for (long i = 0; i < len && n < (long)sizeof buf / 2; i++, n++) {
      int16_t v = 0;
      if (f4 && i < on) { double ph = fmod((i / (double)FS) * (f4 / 4.0), 1.0); v = ph < 0.5 ? 5000 : -5000; }
      buf[n] = v;
    }
    total += dur;
    if (total > 80) break;
  }
  uint32_t dl = n * 2, rate = FS, br = FS * 2, riff = 36 + dl, sixteen = 16; uint16_t one = 1, bits = 16, ba = 2;
  fwrite("RIFF",1,4,f); fwrite(&riff,4,1,f); fwrite("WAVEfmt ",1,8,f); fwrite(&sixteen,4,1,f); fwrite(&one,2,1,f); fwrite(&one,2,1,f);
  fwrite(&rate,4,1,f); fwrite(&br,4,1,f); fwrite(&ba,2,1,f); fwrite(&bits,2,1,f); fwrite("data",1,4,f); fwrite(&dl,4,1,f);
  fwrite(buf, 2, n, f); fclose(f); printf("%.1f s written\n", n / (double)FS); return 0; }
