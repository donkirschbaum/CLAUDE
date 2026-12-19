// SPDX-License-Identifier: GPL-3.0-or-later
// The plugin's engine: three seconds of notes on program argv[1], filter board argv[2], raw floats to stdout.
#include "ShruthiEngine.h"
#include "ShruthiBank.h"
#include <cstdio>
#include <vector>
using namespace shruthi;
int main(int argc,char**argv){ int prog=atoi(argv[1]); int brd=atoi(argv[2]);
 Engine e(44100); Patch p; Patch cur; loadFactory(prog,p,cur); e.setPatch(p); Sys s; s.brd=brd; e.setSys(s);
 std::vector<float> L(132352);
 for(int i=0;i<3*44100;i+=256){ int t=i;
   if(t==0) e.noteOn(48,100); if(t>=22016&&t<22272) e.noteOn(55,90); if(t>=44032&&t<44288) e.noteOff(48); if(t>=66048&&t<66304) e.noteOff(55); if(t>=88064&&t<88320){e.noteOn(60,120);} if(t>=110080&&t<110336) e.noteOff(60);
   e.process(&L[i],nullptr,256);}
 fwrite(L.data(),4,L.size(),stdout);}
