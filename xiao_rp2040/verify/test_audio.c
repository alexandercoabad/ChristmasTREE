#include <stdio.h>
#include <stdint.h>
#include "../firmware/audio.h"
// Host test of the song sequencer: order of the songs, content of the new song, next/previous jumps.
static int first_note[8]; 
int main(void){
  int bad=0; uint32_t f,e;
  audio_init();
  // walk one whole cycle and record where each song starts (notes with a rest of 8 eighths end a song)
  int song_starts[8], ns=0, n=0, at_start=1; long total=0; int notes_in_song[8]={0};
  for(int k=0;k<400 && ns<=3;k++){
    audio_next_note(&f,&e);
    if(at_start){ if(ns<3) {song_starts[ns]=f; } ns++; at_start=0; }
    if(ns<=3) notes_in_song[ns-1]++;
    if(f==0 && e==8) at_start=1;
  }
  printf("first note (Hz x4) of songs 1..3 and again of song 1: %d %d %d / cycle ok=%d\n", song_starts[0], song_starts[1], song_starts[2], ns>=4);
  bad += !(song_starts[0]==2637 && song_starts[1]==1568 && song_starts[2]==3136);   // E5, G4, G5
  // new song: 2 refrains x 17 notes + rest = 35 notes
  printf("notes per song: %d %d %d\n", notes_in_song[0], notes_in_song[1], notes_in_song[2]);
  bad += (notes_in_song[2]!=35);
  // total length of the three songs, in eighths
  audio_init(); long eighths[3]={0,0,0}; int s=0, at=1;
  for(int k=0;k<400;k++){ audio_next_note(&f,&e); eighths[s]+=e; if(f==0&&e==8){ s++; if(s==3) break; } }
  printf("song lengths in eighths: %ld %ld %ld  (about %.0f s, %.0f s, %.0f s)\n", eighths[0],eighths[1],eighths[2], eighths[0]*0.189, eighths[1]*0.189, eighths[2]*0.189);
  // next/previous jumps: after reading some note of song k, a jump must start song k+1 / k-1 from its first note
  int exp_first[3]={2637,1568,3136};
  for(int from=0; from<3; from++) for(int dir=-1; dir<=1; dir+=2) for(int depth=0; depth<6; depth++){
    audio_init();
    for(int k=0;k<from;k++){ for(;;){ audio_next_note(&f,&e); if(f==0&&e==8) break; } }   // finish songs before `from`
    for(int k=0;k<=depth;k++) audio_next_note(&f,&e);                                      // now playing a note of song `from`
    audio_start_song_offset(dir); audio_next_note(&f,&e);
    int want=exp_first[(from+dir+3)%3];
    if((int)f!=want){ bad++; printf("FAIL from song %d dir %d depth %d: got %u want %d\n",from,dir,depth,f,want); }
  }
  // jump while the LAST note of a song is playing (the case that used to skip a song)
  audio_init(); for(;;){ audio_next_note(&f,&e); if(f==0&&e==8) break; }   // consumed song 0 completely (rest note = last)
  audio_start_song_offset(+1); audio_next_note(&f,&e);
  printf("next during last note of song 1 -> starts song with first note %u (want 1568)\n", f); bad += (f!=1568);
  // request flags
  audio_request_next_song(); int d1=audio_take_skip(); int d2=audio_take_skip(); audio_request_prev_song(); int d3=audio_take_skip();
  printf("skip flags: %d %d %d (want 1 0 -1)\n", d1,d2,d3); bad += !(d1==1&&d2==0&&d3==-1);
  // restart (Y) and mute (X)
  audio_init(); audio_next_note(&f,&e); audio_next_note(&f,&e); audio_next_note(&f,&e);   // 3rd note of song 1
  audio_request_restart_song(); int r=audio_take_skip(); audio_start_song_offset(r); audio_next_note(&f,&e);
  printf("restart: request code %d, next note %u (want 2637 = first note of the same song)\n", r, f); bad += !(r==2 && f==2637);
  audio_init(); for(;;){ audio_next_note(&f,&e); if(f==0&&e==8) break; } audio_next_note(&f,&e);   // now in song 2 (first note read)
  audio_request_restart_song(); audio_start_song_offset(audio_take_skip()); audio_next_note(&f,&e);
  printf("restart in song 2 -> first note %u (want 1568)\n", f); bad += (f!=1568);
  int m0=audio_duty_pct(); audio_toggle_mute(); int m1=audio_duty_pct(); int mm=audio_is_muted(); audio_volume_down(); int m2=audio_duty_pct(); int unm=!audio_is_muted();
  audio_toggle_mute(); int m3=audio_duty_pct(); audio_toggle_mute(); int m4=audio_duty_pct();
  printf("duty: normal %d, muted %d, after volume down %d, mute again %d, unmute %d\n", m0,m1,m2,m3,m4);
  bad += !(m0==50 && m1==0 && mm && m2==35 && unm && m3==0 && m4==35);
  printf(bad? "RESULT: FAIL\n":"RESULT: all good\n"); return bad!=0;
}
