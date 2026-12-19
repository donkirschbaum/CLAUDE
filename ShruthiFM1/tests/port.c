// SPDX-License-Identifier: GPL-3.0-or-later
// The C port (shr.c, built with -DSHR_TEST): the same notes as ref.cpp, its first voice raw, floats to stdout.
#include "shr.h"
#include <stdio.h>
#include <stdlib.h>
void shr_render_raw(float*,uint32_t);
static float L[132352]; static int32_t buf[512];
int main(int argc,char**argv){ int prog=atoi(argv[1]); int brd=atoi(argv[2]);
 shr_init(44100); shr_set_voices(1); shr_patch_t cur; shr_patch_init(&cur); cur.v[k_brd]=brd; shr_factory_load(prog,shr_patch(),&cur);
 for(int i=0;i<3*44100;i+=256){ int t=i;
   if(t==0) shr_note_on(48,100); if(t>=22016&&t<22272) shr_note_on(55,90); if(t>=44032&&t<44288) shr_note_off(48); if(t>=66048&&t<66304) shr_note_off(55); if(t>=88064&&t<88320){shr_note_on(60,120);} if(t>=110080&&t<110336) shr_note_off(60);
   shr_render_raw(&L[i],256); }
 fwrite(L,4,132352,stdout);}
