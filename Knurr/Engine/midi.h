// Writes the pattern as a standard MIDI file (one pass, 480 ticks per beat)
#pragma once
#include "params.h"
#include <math.h>
namespace knurr {
inline int buildMidi(const float* p,const unsigned* steps,unsigned char* out,int cap){
  struct Ev{ int t,on,n,v; }; static Ev ev[600]; int ne=0; int L=(int)(p[LENGTH]+.5f); float sl=rateBeats[(int)(p[RATE]+.5f)]*480; int sc=(int)(p[SCALE]+.5f), base=rootMidi((int)(p[ROOT]+.5f))+12*(int)floorf(p[OCT]+.5f);
  auto start=[&](int i){ return (i/2*2+((i&1)?1+0.6f*p[SWING]:0))*sl; };
  for(int i=0;i<L;i++){ Step s=unpack(steps[i]); if(!s.on) continue; float a=start(i),b=start(i+1),w=(b-a)/s.ratchet; int n=base+snap(s.semi,sc);
    for(int r=0;r<s.ratchet;r++){ bool tie=s.slide&&r==s.ratchet-1&&i+1<L; float e=tie? b+sl*0.1f : a+w*(r+(p[GATE]>0.98f?0.98f:p[GATE])); if(e>start(L)-1)e=start(L)-1; ev[ne++]={(int)(a+w*r),1,n,s.accent?120:90}; ev[ne++]={(int)e,0,n,0}; } }
  // same pitch tied twice: end the first note before the second starts
  for(int i=0;i<ne;i+=2) for(int j=i+2;j<ne;j+=2) if(ev[j].n==ev[i].n&&ev[i+1].t>=ev[j].t&&ev[j].t>ev[i].t) ev[i+1].t=ev[j].t;
  for(int i=1;i<ne;i++){ Ev x=ev[i]; int j=i-1; while(j>=0&&(ev[j].t>x.t||(ev[j].t==x.t&&ev[j].on>x.on))){ ev[j+1]=ev[j]; j--; } ev[j+1]=x; }
  int k=0; auto B=[&](int b){ if(k<cap) out[k]=(unsigned char)b; k++; }; auto S=[&](const char* s,int n){ for(int i=0;i<n;i++)B(s[i]); }; auto U=[&](unsigned v){ B(v>>24&255);B(v>>16&255);B(v>>8&255);B(v&255); };
  auto V=[&](unsigned v){ unsigned char t[5]; int n=0; do{ t[n++]=v&127; v>>=7; }while(v); while(n--) B(t[n]|(n?128:0)); };
  S("MThd",4);U(6);B(0);B(0);B(0);B(1);B(480>>8);B(480&255); S("MTrk",4); int lenAt=k; U(0); unsigned us=(unsigned)(60000000/p[TEMPO]); B(0);B(255);B(0x51);B(3);B(us>>16&255);B(us>>8&255);B(us&255);
  int t=0; for(int i=0;i<ne;i++){ V(ev[i].t-t); t=ev[i].t; B(ev[i].on?0x90:0x80);B(ev[i].n);B(ev[i].v); } V((int)start(L)-t); B(255);B(0x2F);B(0);
  if(k>cap) return 0; unsigned n=k-lenAt-4; for(int i=0;i<4;i++) out[lenAt+i]=(unsigned char)(n>>(24-8*i)&255); return k; }
}
