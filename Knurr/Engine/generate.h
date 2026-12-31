// Bassline and sound generators
#pragma once
namespace knurr {
// styles: 0 Rolling 1 Acid 2 Wobble 3 Offbeat 4 Broken 5 Techno 6 Funk 7 Halftime 8 Arp 9 Pedal
constexpr int NSTYLES=10;
static const char* const styleNames="Rolling|Acid|Wobble|Offbeat|Broken|Techno|Funk|Halftime|Arp|Pedal";
inline void generatePattern(unsigned seed,int style,int scale,float density,int len,unsigned* out){
  Rng r; r.s=hash(seed*2654435761U+style*97); Step a[32];
  int deg[24],nd=0; for(int s=0;s<24;s++) if(scaleMask[scale]>>(s%12)&1) deg[nd++]=s; int per=0; while(per<nd&&deg[per]<12)per++;
  int fifth=0; for(int i=0;i<per;i++) if(deg[i]<=7) fifth=i;
  auto D=[&](int i){ int o=0; while(i<0){i+=per;o-=12;} while(i>=per){i-=per;o+=12;} int v=deg[i]+o; return v>24?v-12:(v<-24?v+12:v); };
  int phrase=(r.chance(0.6f)||len<16)?8:16; if(style==7||style==2) phrase=16;
  // a small motif of scale degrees that the phrase reuses, so lines sound written and not random
  int motif[4]={0,0,0,0}; int pool[6]={0,2,fifth,per,per-1,1}; for(int i=1;i<4;i++) motif[i]=pool[r.n(r.chance(0.5f)?4:6)]; if(!motif[1]) motif[1]=pool[1+r.n(4)];
  static const float kick[16]={1,.15f,.45f,.6f,.35f,.2f,.75f,.3f,.7f,.2f,.6f,.5f,.4f,.3f,.7f,.35f};
  static const float brk[16]={1,.1f,.3f,.7f,.1f,.25f,.8f,.1f,.2f,.7f,.85f,.1f,.3f,.5f,.2f,.6f};
  for(int i=0;i<phrase;i++){ Step& s=a[i]; int q=i&15; float d=density;
    switch(style){
      case 0: s.on=(i&3)!=0; s.accent=(i&3)==2; s.semi=D(r.chance(0.22f+0.35f*d)?motif[1+r.n(3)]:0); if(r.chance(0.12f))s.on=!s.on; break;
      case 1: s.on=r.chance(0.5f+0.45f*d); s.semi=D(motif[r.n(4)]); if(r.chance(0.28f))s.semi+=12; else if(r.chance(0.1f))s.semi-=12; s.accent=r.chance(0.32f); s.slide=r.chance(0.3f); break;
      case 2: { int g=r.chance(0.5f)?4:(r.chance(0.5f)?2:3); (void)g; bool head=(i%4==0)||(i%4==3&&r.chance(0.25f*d))||(i%4==2&&r.chance(0.35f*d)); s.on=true; s.slide=true; if(head||i==0){ static const int w[7]={4,6,7,9,10,12,2}; s.wob=w[r.n(7)]; s.semi=(i<8)?(r.chance(0.65f)?0:D(motif[1])):D(motif[r.n(4)]); s.accent=r.chance(0.3f);} else { s.semi=a[i-1].semi; s.wob=a[i-1].wob; } if(i>0&&head) a[i-1].slide=r.chance(0.35f); if(q==12&&r.chance(0.3f)) s.on=false; break; }
      case 3: s.on=(i&3)==2||((i&3)==3&&r.chance(0.35f*d))||((i&3)==1&&r.chance(0.2f*d)); s.semi=D((i&7)==6?motif[r.n(4)]:0); s.accent=(i&3)==2; break;
      case 4: s.on=r.chance(brk[q]*(0.55f+0.75f*d)); s.semi=D(motif[(i/3)&3]); s.accent=brk[q]>0.75f; s.slide=r.chance(0.18f); if(r.chance(0.1f))s.ratchet=2; break;
      case 5: s.on=r.chance(0.45f+0.5f*d)||(i&3)==2; s.semi=D(r.chance(0.72f)?0:motif[1+r.n(3)]); s.accent=(i%3)==0; if(r.chance(0.07f))s.ratchet=2+r.n(2); break;
      case 6: s.on=r.chance(kick[q]*(0.6f+0.6f*d))||i==0; s.semi=D(motif[r.n(4)]); if(r.chance(0.22f))s.semi+=12; s.accent=kick[q]>=0.7f; s.slide=r.chance(0.15f); break;
      case 7: s.on=(q==0||q==6||q==10)||r.chance(0.15f+0.2f*d); s.semi=D(q<8?0:motif[r.n(4)]); s.slide=r.chance(0.5f); s.accent=q==0; if(r.chance(0.4f)) s.wob=4+r.n(7); break;
      case 8: { int seq[4]={0,2,fifth,per}; int k=i%(3+(int)(seed&1)); s.on=!r.chance(0.12f*(1-d)); s.semi=D(seq[k&3]+((i/8)&1?motif[1]%2:0)); s.accent=k==0; break; }
      default: s.on=(i&1)==0||r.chance(d*0.7f); s.semi=(i&7)>=6?D(motif[r.n(4)]):0; s.accent=(i&7)==0; if(r.chance(0.08f))s.semi=12; }
    if(style!=2&&r.chance(0.04f))s.chance=5+r.n(4);
    if(s.semi>24)s.semi-=12; if(s.semi<-24)s.semi+=12; }
  if(!a[0].on&&style!=0&&style!=3){ a[0].on=true; a[0].semi=0; } if(style!=0&&style!=3&&style!=8&&r.chance(0.85f)) a[0].semi=0;
  for(int i=phrase;i<32;i++){ a[i]=a[i-phrase]; } // repeat with small turnarounds at the phrase ends
  for(int i=phrase;i<32;i++){ bool turn=(i%16)>=13||(i>=28); if(r.chance(turn?0.35f:0.05f)){ if(style==2){ static const int w[4]={7,9,10,12}; a[i].wob=w[r.n(4)]; } else { a[i].semi=D(motif[r.n(4)]); if(r.chance(0.3f))a[i].on=!a[i].on; } } }
  bool any=false; for(auto& s:a) any|=s.on; if(!any) a[0].on=true;
  for(int i=0;i<32;i++) out[i]=pack(a[i]); }

inline void mutate(float* p,unsigned seed,float amt){ Rng r; r.s=hash(seed); for(int i=0;i<LEVEL;i++){ const ParamDef& d=defs[i];
    if(i==V_A||i==V_R||i==SUB||i==BOTTOM||i==B_FINE) continue; 
    if(d.kind==CHOICE){ if(r.chance(amt*0.22f)) p[i]=(float)r.n((int)d.hi+1); }
    else if(d.kind==INT){ if(r.chance(amt*0.25f)){ static const int v[7]={-12,0,7,12,19,24,-5}; p[i]=(float)v[r.n(7)]; } }
    else if(r.chance(0.6f)){ float t=d.kind==LOG?logf(p[i]/d.lo)/logf(d.hi/d.lo):(p[i]-d.lo)/(d.hi-d.lo); float w=(i==R_MIX||i==E_MIX||i==NOISE)?0.25f:0.6f; t=clampf(t+(r.f()-0.5f)*amt*w,0,1); p[i]=d.kind==LOG?d.lo*powf(d.hi/d.lo,t):d.lo+t*(d.hi-d.lo); } }
  if(p[CUT]<140&&p[ENVAMT]<0.3f) p[CUT]=140; if(p[A_LVL]<0.4f) p[A_LVL]=0.4f; if(p[V_S]<0.1f&&p[V_D]<120)p[V_D]=120; }
}
