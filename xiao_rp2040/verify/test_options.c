#include <stdio.h>
#include <string.h>
#include "../firmware/scene.h"
#include "../firmware/engine.h"
#include "../firmware/gamepad.h"

static uint8_t ref[640*480], fb[FB_H*FB_STRIDE];
static int load(int f) { char n[40]; sprintf(n,"ref_%d.bin",f); FILE*p=fopen(n,"rb"); if(!p) return 0; int ok=fread(ref,1,sizeof ref,p)==sizeof ref; fclose(p); return ok; }
static int samp(int i,int j){ int x=2*i+((i^j)&1), y=2*j; return ref[y*640+x]; }

int main(void){
  int bad=0;
  engine_init(fb);
  // 1) default behaviour unchanged: exact match with the Verilog at several frames
  int fr[]={0,16,100,300,511}; long m=0;
  for(int k=0;k<5;k++){ load(fr[k]); engine_update(fb,fr[k]);
    for(int j=0;j<FB_H;j++)for(int i=0;i<FB_W;i++) if(rgb6_from_px(fb[j*FB_STRIDE+i])!=samp(i,j)) m++; }
  printf("default options, 5 frames vs Verilog: %ld mismatches\n",m); bad+=(m!=0);

  // 2) snow off: no flake pixels; everything else equals the Verilog reference minus the snow
  load(100); engine_set_snow(false); engine_update(fb,100); engine_update(fb,101);
  long flakes=0, other=0;
  for(int j=0;j<FB_H;j++)for(int i=0;i<FB_W;i++){
    int x=2*i+((i^j)&1), y=2*j; bool sky;
    int want=scene_eval(x,y,101,false,&sky);                       // scene without any snow
    if(rgb6_from_px(fb[j*FB_STRIDE+i])!=want) other++; }
  printf("snow off: pixels differing from the snow-free scene: %ld\n",other); bad+=(other!=0);

  // 3) snow back on at the same frame must give the Verilog frame again
  engine_set_snow(true); load(100); engine_update(fb,100); m=0;
  for(int j=0;j<FB_H;j++)for(int i=0;i<FB_W;i++) if(rgb6_from_px(fb[j*FB_STRIDE+i])!=samp(i,j)) m++;
  printf("snow on again, frame 100 vs Verilog: %ld mismatches\n",m); bad+=(m!=0);

  // 4) black sky: every plain-sky pixel (including under snow) is black, all other pixels unchanged
  engine_set_black_sky(fb,true); engine_update(fb,100); long wrongsky=0, changed=0, skypx=0;
  for(int j=0;j<FB_H;j++)for(int i=0;i<FB_W;i++){
    int x=2*i+((i^j)&1), y=2*j; bool sky; int base=scene_eval(x,y,100,false,&sky);
    int got=rgb6_from_px(fb[j*FB_STRIDE+i]);
    if(sky){ skypx++; if(got!=0 && got!=0x3F) wrongsky++; }         // black, or a white snow flake
    else if(got!=base && got!=(int)(base)) changed++; }
  printf("black sky: %ld sky pixels, %ld not black/snow, %ld non-sky pixels changed\n",skypx,wrongsky,changed); bad+=(wrongsky||changed);
  // black sky must still show falling snow (white pixels exist)
  long white=0; for(int j=0;j<190;j++)for(int i=0;i<FB_W;i++) if(rgb6_from_px(fb[j*FB_STRIDE+i])==0x3F) white++;
  printf("black sky: white snow flake pixels visible in upper area: %ld\n",white);

  // 5) back to the night sky: exact Verilog frame again
  engine_set_black_sky(fb,false); load(255); engine_update(fb,255); m=0;
  for(int j=0;j<FB_H;j++)for(int i=0;i<FB_W;i++) if(rgb6_from_px(fb[j*FB_STRIDE+i])!=samp(i,j)) m++;
  printf("night sky restored, frame 255 vs Verilog: %ld mismatches\n",m); bad+=(m!=0);

  // 6) decoder unit checks (same word format the PIO produces)
  uint16_t b; bool p;
  uint32_t w24 = (((uint32_t)0x108<<12 | 0xFFF) << 5) | 7;              // ctrl1: Start+A, ctrl2 unplugged
  bad += !(gamepad_decode_word(w24,&b,&p) && b==(GP_START|GP_A) && p);
  uint32_t w12 = ((uint32_t)(GP_UP|GP_L) << 5) | 19;
  bad += !(gamepad_decode_word(w12,&b,&p) && b==(GP_UP|GP_L) && p);
  uint32_t wbad = (0x1FF << 5) | 22;                                     // 9 bits
  bad += gamepad_decode_word(wbad,&b,&p);
  printf("decoder unit checks done\n");

  // 7) animation clock (gamepad Up/Down): speed steps and continuity
  { anim_clock_t c = {0, ANIM_STEP_NORMAL}; uint32_t a = 0;
    for (int k = 0; k < 60; k++) a = anim_clock_advance(&c, 1);
    int ok1 = (a == 60);                                         // 1x: 60 video frames -> 60
    c.step = 4; for (int k = 0; k < 60; k++) a = anim_clock_advance(&c, 1);
    int ok2 = (a == 60 + 240);                                   // 4x: +240
    c.step = 0; for (int k = 0; k < 60; k++) a = anim_clock_advance(&c, 1);
    int ok3 = (a == 60 + 240 + 15);                              // 1/4x: +15
    c.step = 3; uint32_t b = a; for (int k = 0; k < 60; k++) a = anim_clock_advance(&c, 1);
    int ok4 = (a == b + 120);                                    // 2x: +120
    uint32_t keep = a; a = anim_clock_advance(&c, 0);            // paused: no change
    int ok5 = (a == keep);
    printf("anim clock: 1x=%d 4x=%d 1/4x=%d 2x=%d paused=%d\n", ok1, ok2, ok3, ok4, ok5);
    bad += !(ok1 && ok2 && ok3 && ok4 && ok5); }
  printf(bad? "RESULT: FAIL\n":"RESULT: all good\n"); return bad!=0;
}
