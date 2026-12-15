#include <stdio.h>
#include <stdint.h>
#include "../firmware/audio.h"
int main(void){
  audio_init(); int n = AUDIO_FS*42; FILE*f=fopen("tune.wav","wb");
  uint32_t dl=n*2, rate=AUDIO_FS, br=rate*2; uint16_t one=1, bits=16, ba=2; uint32_t sixteen=16, riff=36+dl;
  fwrite("RIFF",1,4,f); fwrite(&riff,4,1,f); fwrite("WAVEfmt ",1,8,f); fwrite(&sixteen,4,1,f);
  fwrite(&one,2,1,f); fwrite(&one,2,1,f); fwrite(&rate,4,1,f); fwrite(&br,4,1,f); fwrite(&ba,2,1,f); fwrite(&bits,2,1,f);
  fwrite("data",1,4,f); fwrite(&dl,4,1,f);
  int mn=9999,mx=-1;
  for(int i=0;i<n;i++){ int d=audio_next_duty(); if(d<mn)mn=d; if(d>mx)mx=d; int16_t s=(d-AUDIO_PWM_TOP/2)*64; fwrite(&s,2,1,f);}
  fclose(f); printf("duty range %d..%d (valid 0..%d)\n",mn,mx,AUDIO_PWM_TOP);
}
