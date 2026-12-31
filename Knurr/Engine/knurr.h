// KNURR sound engine. Mono bass voice (2x oversampled), stereo effects, step sequencer.
#pragma once
#include <math.h>
#include <string.h>
#include "params.h"
namespace knurr {
constexpr float PI_F = 3.14159265358979f;
inline float clampf(float x,float a,float b){ return x<a?a:(x>b?b:x); }
inline float sat(float x){ x=clampf(x,-3,3); return x*(27+x*x)/(27+9*x*x); }
inline unsigned hash(unsigned x){ x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU; x^=x>>16; return x; }
struct Rng { unsigned s=1; unsigned next(){ s+=0x9e3779b9U; return hash(s);} float f(){ return (next()>>8)*(1.f/16777216.f);} int n(int k){ return (int)(f()*k);} float r(float a,float b){ return a+(b-a)*f(); } bool chance(float p){ return f()<p; } };

struct Osc { double ph=0;
  static float blep(double t,double dt){ if(t<dt){ t/=dt; return (float)(t+t-t*t-1);} if(t>1-dt){ t=(t-1)/dt; return (float)(t*t+t+t+1);} return 0; }
  float run(int wave,double inc,float pw,float pm){
    ph+=inc; if(ph>=1) ph-=floor(ph);
    double t=ph; if(pm!=0){ t+=pm; t-=floor(t); }
    switch(wave){
      case 0: { double u=t+0.5; if(u>=1)u-=1; float s=(float)(2*u-1)-blep(u,inc); // Shape bends the saw towards a hollow double saw
                double v=u+pw; v-=floor(v); float s2=(float)(2*v-1)-blep(v,inc); return s-(pw-0.5f)*s2*0.9f; }
      case 1: { float s=t<pw?1.f:-1.f; s+=blep(t,inc); double u=t+1-pw; u-=floor(u); s-=blep(u,inc); return s*0.8f-(2*pw-1)*0.8f; }
      case 2: { float x=(float)(t<0.5?4*t-1:3-4*t); float k=(pw-0.5f)*4; return k>0? sat(x*(1+2*k)) : x; }
      default:{ float x=sinf(2*PI_F*(float)t); float k=(pw-0.5f)*2; return k>0? sinf(2*PI_F*(float)t+k*2.2f*x) : x; }
    } } };

struct Svf { float a=0,b=0; // topology preserving state variable filter
  float lp,bp,hp;
  void run(float x,float g,float k){ float h=1/(1+g*(g+k)); float v1=h*(a+g*(x-b)); float v2=b+g*v1; a=2*v1-a; b=2*v2-b; a=clampf(a,-8,8); b=clampf(b,-8,8); lp=v2; bp=v1; hp=x-k*v1-v2; }
  void reset(){a=b=0;} };

struct Env { float v=0; int st=0; float ca=0,cd=0,cr=0,s=0;
  void set(float a,float d,float su,float r,float sr){ auto c=[&](float ms,float n){ return 1-expf(-n/(ms*0.001f*sr)); }; ca=c(a,1.5f); cd=c(d,3); cr=c(r,4); s=su; }
  void on(){ st=1; } void off(){ if(st) st=3; }
  float run(){ if(st==1){ v+=(1.287f-v)*ca; if(v>=1){v=1;st=2;} } else if(st==2) v+=(s-v)*cd; else if(st==3){ v-=v*cr; if(v<1e-5f){v=0;st=0;} } return v; } };

struct Half { // polyphase allpass half-band, 2x -> 1x
  float xa[4][2]={},ya[4][2]={},xb[4][2]={},yb[4][2]={}, prev=0; int i=0;
  static float ap(float x,float c,float* X,float* Y,int i){ float y=X[i]+c*(x-Y[i]); X[i]=x; Y[i]=y; return y; }
  float push(float x){ static const float A[4]={0.07711507983241622f,0.4820706250610472f,0.7968204713315797f,0.9412514277740471f}, B[4]={0.2659685265210946f,0.6651041532634957f,0.8841015085506159f,0.9820054141886075f};
    float a=x,b=prev; prev=x; for(int k=0;k<4;k++){ a=ap(a,A[k],xa[k],ya[k],i); b=ap(b,B[k],xb[k],yb[k],i);} i^=1; return 0.5f*(a+b); } };

struct Transport { bool hostPlaying=false; bool hasHost=false; double ppq=0, bpm=124; };

struct Engine {
  float p[NP]; unsigned steps[STEPS]={};
  // visual feedback
  int curStep=-1; float lfoNow=0, cutNow=0, envNow=0, peak=0;

  float sr=48000; float sm[NP];
  Osc oA,oA2,oA3,oB,oS; Svf f1,f2,f3; Env ef,ea; Half half; Rng rng;
  double lfoPh=0; float lfoS=0, shVal=0; int shIdx=-1;
  float pitch=33,target=33,vel=0.8f,velS=0.8f; bool accNow=false; int wobNow=0; bool gateOn=false,slideOut=false;
  int held[32],nHeld=0; float bend=0;
  double pos=0; long lastIdx=-999999; int lastSub=-1; bool running=false, stepActive=false; unsigned passSeed=1;
  float gF=0.1f,gT=0.1f; int ctl=0; float cr=0,crHold=0; float dcX=0,dcY=0,shelf=0;
  static constexpr int DL=1<<19; float dl[2][DL]; int dw=0; float dt=20000, dlp[2]={}, hpS=0;
  static constexpr int CL=1<<13; float ch[CL]; int cw=0; double cph=0;
  static constexpr int RL=1<<14; float rv[4][RL]; int rw=0; float rlp[4]={};
  float limG=1;

  Engine(){ for(int i=0;i<NP;i++) p[i]=sm[i]=defs[i].def; prepare(48000); }
  void prepare(float s){ sr=s; for(int i=0;i<NP;i++) sm[i]=p[i]; reset(); }
  void reset(){ memset(dl,0,sizeof dl); memset(ch,0,sizeof ch); memset(rv,0,sizeof rv); f1.reset();f2.reset();f3.reset(); half=Half(); ef=Env();ea=Env(); running=false; nHeld=0; lastIdx=-999999; curStep=-1; stepActive=false; gateOn=false; slideOut=false; dcX=dcY=shelf=hpS=0; memset(rlp,0,sizeof rlp); dlp[0]=dlp[1]=0; limG=1; lfoPh=0; }
  int I(int i) const { return (int)floorf(p[i]+0.5f); }

  // ---- notes -------------------------------------------------------------
  void trigger(float note,bool acc,float v,bool legato,int wob){
    target=note; wobNow=wob; accNow=acc; vel=acc?0.72f+0.28f+0.35f*p[ACCENT]:v;
    if(!legato||!gateOn){ if(ea.st==0||!legato) { if(!legato) pitch=target; } ea.on(); ef.on(); if(I(L_RETRIG)){ lfoPh=0; shIdx=-1; } }
    gateOn=true; }
  void release(){ if(gateOn){ ea.off(); ef.off(); gateOn=false; } }
  bool seqWanted(const Transport& t) const { int m=I(MODE); if(m==2) return false; if(m==1) return nHeld>0; return t.hostPlaying||I(PLAY); }
  void noteOn(int n,float v){
    for(int i=0;i<nHeld;i++) if(held[i]==n){ for(int j=i;j<nHeld-1;j++)held[j]=held[j+1]; nHeld--; break; }
    if(nHeld==32){ for(int j=0;j<31;j++)held[j]=held[j+1]; nHeld--; }
    bool leg=nHeld>0; held[nHeld++]=n;
    if(I(MODE)==2 || (I(MODE)==0&&!running)) trigger((float)n-12+12*p[OCT],v>0.86f,0.55f+0.35f*v,leg,0);
    else if(I(MODE)==1&&!leg){ pos=0; lastIdx=-999999; } }
  void noteOff(int n){ for(int i=0;i<nHeld;i++) if(held[i]==n){ for(int j=i;j<nHeld-1;j++)held[j]=held[j+1]; nHeld--; break; }
    if(!running){ if(nHeld) trigger((float)held[nHeld-1]-12+12*p[OCT],false,vel,true,0); else release(); } }
  void allOff(){ nHeld=0; release(); }

  // ---- sequencer ---------------------------------------------------------
  int mapStep(long idx) const { int L=I(LENGTH); if(L<1)L=1; int m=(int)(((idx%L)+L)%L);
    switch(I(DIR)){ case 1: return L-1-m; case 2: { int c=L>1?2*L-2:1; int k=(int)(((idx%c)+c)%c); return k<L?k:c-k; }
      case 3: return (hash((unsigned)idx*7919U+3)&3)==0 ? (int)(hash((unsigned)idx)%L) : m; default: return m; } }
  void seqTick(){
    double pr=floor(pos/2); double fr=pos-2*pr; double b=1+0.6*p[SWING]; long idx; float local;
    if(fr<b){ idx=(long)(2*pr); local=(float)(fr/b);} else { idx=(long)(2*pr)+1; local=(float)((fr-b)/(2-b)); }
    int si=mapStep(idx); Step s=unpack(steps[si]); int sub=(int)(local*s.ratchet); if(sub>=s.ratchet) sub=s.ratchet-1; float sl=local*s.ratchet-sub;
    if(idx!=lastIdx||sub!=lastSub){
      if(idx!=lastIdx){ curStep=si; stepActive=s.on && (s.chance>=10 || (int)(rng.f()*10)<s.chance); }
      lastIdx=idx; lastSub=sub;
      if(stepActive){ int n=rootMidi(I(ROOT))+snap(s.semi,I(SCALE))+12*I(OCT); if(I(MODE)==1&&nHeld) n+=held[nHeld-1]-48; else if(I(MODE)==0&&nHeld) n+=held[nHeld-1]-60;
        bool leg=slideOut&&sub==0; trigger((float)n,s.accent,0.72f,leg,s.wob); slideOut=s.slide; }
      else { slideOut=false; release(); } }
    if(stepActive && gateOn && !(s.slide&&sub==s.ratchet-1) && sl>p[GATE] && p[GATE]<0.995f) release();
  }

  static float lfoShape(int sh,double ph,float hold){ float t=(float)ph; switch(sh){
      case 0: return 0.5f-0.5f*cosf(2*PI_F*t); case 1: return t<0.5f?2*t:2-2*t; case 2: return 1-t; case 3: return t; case 4: return t<0.5f?1.f:0.f; case 5: return hold;
      default:{ float a=0.5f-0.5f*cosf(2*PI_F*t); float b=0.5f-0.5f*cosf(6*PI_F*t); return clampf(a*(0.45f+0.55f*b)*1.15f,0,1);} } }

  void process(float* L,float* R,int n,const Transport& tr){
    double bpm=tr.hasHost?tr.bpm:p[TEMPO]; if(bpm<20)bpm=20; if(bpm>400)bpm=400; double beatInc=bpm/60/sr;
    bool want=seqWanted(tr); double sb=rateBeats[I(RATE)];
    if(want&&!running){ running=true; lastIdx=-999999; slideOut=false; if(!tr.hostPlaying||I(MODE)==1) pos=0; }
    else if(!want&&running){ running=false; curStep=-1; slideOut=false; release(); if(I(MODE)==0) nHeld=0; }
    bool follow=running&&tr.hostPlaying&&I(MODE)==0; if(follow) pos=tr.ppq/sb+1e-7;
    double pInc=beatInc/sb; float osr=sr*2; float k=1-expf(-16.f/(0.012f*sr));
    float gl=1-expf(-3/(p[GLIDE]*0.001f*sr)); float pk=0;
    for(int i=0;i<n;i++){
      if(ctl==0){ for(int j=0;j<SOUND_END;j++) sm[j]+= (defs[j].kind>=CHOICE) ? p[j]-sm[j] : (p[j]-sm[j])*k;
        ef.set(p[F_A],p[F_D],p[F_S],p[F_R],sr); ea.set(p[V_A],p[V_D],p[V_S],p[V_R],sr); }
      ctl=(ctl+1)&15;
      if(running){ seqTick(); pos+=pInc; }
      pitch+=(target-pitch)*gl; velS+=(vel-velS)*0.01f;
      float e=ea.run(), fe=ef.run();
      // wobble
      int dv=wobNow?wobNow-1:I(L_DIV); lfoPh+=beatInc/divBeats[dv]; if(lfoPh>=1) lfoPh-=floor(lfoPh);
      int st=(int)(lfoPh*4); if(st!=shIdx){ shIdx=st; shVal=rng.f(); }
      float lt=lfoShape(I(L_SHAPE),lfoPh,shVal); lfoS+=(lt-lfoS)*clampf(260.f/sr*2*PI_F*0.6f,0,1); float lf=lfoS;
      float acc=accNow?p[ACCENT]:0;
      double hz=440*pow(2.0,(pitch+bend+(lf*2-1)*sm[L_PITCH]*sm[L_PITCH]*12-69)/12); double inc=hz/osr; if(inc>0.24)inc=0.24;
      // filter coefficients
      int ft=I(F_TYPE); if((i&3)==0){
        float oct=sm[ENVAMT]*6*fe*(1+0.35f*acc) - (1-lf)*sm[L_CUT]*6.5f + (pitch-33)/12*sm[KEYTRK] + acc*0.4f;
        float fc=clampf(sm[CUT]*powf(2,oct),25,clampf(osr*0.22f,25,19000)); cutNow=fc; gF=tanf(PI_F*fc/osr); }
      float res=clampf(sm[RES]+acc*0.12f,0,1); float kq=2-1.93f*sqrtf(res); // 2 .. 0.07
      float fmA=clampf(sm[FM]+sm[L_FM]*lf,0,1.5f); fmA*=fmA*0.55f; float dr=1+sm[DRIVE]*sm[DRIVE]*14; float drG=1/powf(dr,0.62f);
      float spr=sm[SPREAD]; double det=1+0.012*spr*spr+0.004*spr; double incB=inc*pow(2.0,(sm[B_SEMI]+sm[B_FINE]*0.01)/12); if(incB>0.24)incB=0.24;
      int wA=I(A_WAVE),wB=I(B_WAVE); float y=0,subv=0; float pwm=clampf(sm[A_PW]+(lf-0.5f)*sm[L_FM]*0.35f,0.05f,0.95f);
      for(int o=0;o<2;o++){
        float b=oB.run(wB,incB,0.5f,0); float a=oA.run(wA,inc,pwm,b*fmA);
        if(spr>0.001f){ a=a*(1-0.45f*spr)+0.55f*spr*(oA2.run(wA,inc*det,pwm,b*fmA)+oA3.run(wA,inc/det,pwm,b*fmA)); }
        float s=oS.run(3,inc,0.5f,0); subv+=0.5f*s;
        float x=a*sm[A_LVL]+b*sm[B_LVL]+(rng.f()*2-1)*sm[NOISE]*0.7f; x=sat(x*0.7f*dr)*drG*1.4f;
        float o1; switch(ft){
          case 0: f1.run(x,gF,1.6f); f2.run(sat(f1.lp*0.8f)*1.25f,gF,kq); o1=f2.lp; break;
          case 1: f1.run(x,gF,kq); o1=f1.lp; break;
          case 2: f1.run(x,gF,0.25f+kq*0.6f); o1=f1.bp*(0.9f+0.3f*kq); break;
          case 3: f1.run(x,gF,kq); o1=f1.hp; break;
          case 4: f1.run(x,gF,0.3f+kq); o1=f1.lp+f1.hp; break;
          default:{ float m=clampf(log2f(cutNow/90)/7,0,1)*4; int q=(int)m; if(q>3)q=3; float fr=m-q;
            static const float F[5][3]={{300,870,2240},{400,800,2600},{700,1150,2440},{530,1840,2480},{280,2250,2900}};
            float kk=0.32f-0.24f*res; float gg[3]; for(int z=0;z<3;z++) gg[z]=PI_F*(F[q][z]+(F[q+1][z]-F[q][z])*fr)/osr;
            f1.run(x,gg[0]*(1+gg[0]*gg[0]/3),kk); f2.run(x,gg[1]*(1+gg[1]*gg[1]/3),kk); f3.run(x,gg[2]*(1+gg[2]*gg[2]/3),kk);
            o1=(f1.bp+f2.bp*0.7f+f3.bp*0.4f)*(kk*2.2f+0.25f)+x*0.06f; } }
        o1=sat(o1*0.75f)*1.333f; o1*=e*velS;
        float da=sm[D_AMT]; if(da>0.001f){ float w; float g=1+da*da*24; switch(I(D_TYPE)){
            case 0: w=sat(o1*g)*(1.05f/(1+0.5f*da)); break; case 1: w=clampf(o1*g,-0.7f,0.7f); break;
            case 2: w=sinf(o1*(1+da*7))*0.8f; break;
            default: cr+=1/(1+da*da*46); if(cr>=1){cr-=1; float q=powf(2,1+7*(1-da)); crHold=floorf(o1*q+0.5f)/q;} w=crHold; }
          o1+=(w-o1)*sm[D_MIX]*clampf(da*8,0,1); }
        y=half.push(o1);
      }
      subv*=sm[SUB]*0.85f*e*velS; float m=y+subv; m*=1-sm[L_AMP]*(1-lf);
      // dc blocker, low shelf
      float dy=m-dcX+0.9995f*dcY; dcX=m; dcY=dy; m=dy; shelf+=(m-shelf)*clampf(2*PI_F*95/sr,0,1); m+=shelf*(powf(10,sm[BOTTOM]*0.05f)-1);
      // stereo fx, fed without the low end so the bass stays mono
      hpS+=(m-hpS)*clampf(2*PI_F*180/sr,0,1); float hi=m-hpS; float l=m,r=m;
      ch[cw]=hi; cph+=0.35/sr; if(cph>=1)cph-=1; float w=sm[WIDTH]; if(w>0.001f){ float a=rd(ch,CL,cw,sr*(0.009f+0.0035f*sinf(2*PI_F*(float)cph))), b=rd(ch,CL,cw,sr*(0.0135f+0.0035f*sinf(2*PI_F*(float)cph+1.9f))); l+=(a-b*0.5f)*w*0.75f; r+=(b-a*0.5f)*w*0.75f; } cw=(cw+1)&(CL-1);
      float want_dt=clampf((float)(divBeats[I(E_DIV)]*60/bpm*sr),32,DL-8); dt+=(want_dt-dt)*0.0004f; float d0=rd(dl[0],DL,dw,dt),d1=rd(dl[1],DL,dw,dt); float lc=clampf(2*PI_F*3800/sr,0,1); dlp[0]+=(d0-dlp[0])*lc; dlp[1]+=(d1-dlp[1])*lc;
      dl[0][dw]=hi+sat(dlp[1]*sm[E_FB]); dl[1][dw]=sat(dlp[0]*sm[E_FB]); dw=(dw+1)&(DL-1); l+=(dlp[0]+dlp[1]*0.25f)*sm[E_MIX]*0.8f; r+=(dlp[1]*1.1f+dlp[0]*0.1f)*sm[E_MIX]*0.8f;
      { static const float T[4]={0.0297f,0.0371f,0.0411f,0.0437f}; float z[4],sum=0; float sc=0.45f+sm[R_SIZE]*0.95f, fb=0.55f+0.4f*sm[R_SIZE]; float c=clampf(2*PI_F*4500/sr,0,1);
        for(int q=0;q<4;q++){ rlp[q]+=(rd(rv[q],RL,rw,clampf(T[q]*sc*sr,8,RL-8))-rlp[q])*c; z[q]=rlp[q]; sum+=z[q]; } float in=hi*0.5f+1e-18f; for(int q=0;q<4;q++) rv[q][rw]=(z[q]-0.5f*sum)*fb+((q&1)?in:-in); rw=(rw+1)&(RL-1); l+=(z[0]+z[2])*sm[R_MIX]*0.8f; r+=(z[1]-z[3])*sm[R_MIX]*0.8f; }
      float g=powf(10,sm[LEVEL]*0.05f)*0.6f; l*=g; r*=g;
      float mx=fabsf(l)>fabsf(r)?fabsf(l):fabsf(r); float tg=mx>0.94f?0.94f/mx:1; limG=tg<limG?tg:limG+(1-limG)*(4.f/sr); L[i]=l*limG; R[i]=r*limG; mx*=limG; if(mx>pk)pk=mx; lfoNow=lf; envNow=fe;
    }
    peak=pk; }
  static float rd(const float* b,int N,int w,float d){ int k=(int)d; float f=d-k; int a=(w-k+N)&(N-1), c=(a-1+N)&(N-1); return b[a]+(b[c]-b[a])*f; }
};
}
#include "generate.h"
