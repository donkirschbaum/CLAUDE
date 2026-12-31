#include "../Engine/knurr.h"
#include "../Engine/midi.h"
using namespace knurr; static Engine E; static Transport T; static float L[2048],R[2048],st[4];
#define X extern "C" __attribute__((visibility("default")))
X void k_init(float sr){ E.prepare(sr);} X void k_reset(){E.reset();}
X float* k_params(){return E.p;} X unsigned* k_steps(){return E.steps;} X float* k_l(){return L;} X float* k_r(){return R;}
X void k_process(int n){ E.process(L,R,n,T);} X void k_on(int n,float v){E.noteOn(n,v);} X void k_off(int n){E.noteOff(n);} X void k_alloff(){E.allOff();}
X float* k_state(){ st[0]=(float)E.curStep; st[1]=E.lfoNow; st[2]=E.cutNow; st[3]=E.peak; return st;}
X int k_np(){return NP;} X const char* k_str(int i,int w){ return w==0?defs[i].id:w==1?defs[i].name:w==2?defs[i].unit:defs[i].choices; }
X float k_num(int i,int w){ return w==0?(float)defs[i].kind:w==1?defs[i].lo:w==2?defs[i].hi:defs[i].def; }
X void k_generate(unsigned seed,int style,int scale,float d,int len){ generatePattern(seed,style,scale,d,len,E.steps);} X void k_mutate(unsigned seed,float a){ mutate(E.p,seed,a);}
X int k_snap(int s,int sc){return snap(s,sc);} X int k_root(int r){return rootMidi(r);} X const char* k_styles(){return styleNames;}
static unsigned char mid[16384]; X unsigned char* k_mid(){return mid;} X int k_midi(){ return buildMidi(E.p,E.steps,mid,sizeof mid);}
