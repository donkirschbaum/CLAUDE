#pragma once
// FERNWEH - Klangerzeugung (reines C++17, ohne JUCE)
#include "Params.h"
#include <cmath>
#include <array>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <atomic>
namespace fw {
constexpr float PI=3.14159265f, TAU=6.2831853f;
constexpr int CTL=16;            // Kontrollrate in Samples
inline float clamp01(float x){ return x<0?0:x>1?1:x; }
inline float lerp(float a,float b,float t){ return a+(b-a)*t; }
struct Rng { uint32_t s=0x1234567; uint32_t u(){ s^=s<<13; s^=s>>17; s^=s<<5; return s; } float bi(){ return (int32_t)u()*4.6566e-10f; } float uni(){ return (u()>>8)*5.9604645e-8f; } };
inline float timeOf(float x){ return .001f*std::pow(10.f,4*x); }
inline float blep(float t,float dt){ if(t<dt){ t/=dt; return t+t-t*t-1; } if(t>1-dt){ t=(t-1)/dt; return t*t+t+t+1; } return 0; }
inline float saw(float p,float dt){ return 2*p-1-blep(p,dt); }
inline float pulse(float p,float dt,float w){ float q=p+1-w; if(q>=1) q-=1; return (p<w?1.f:-1.f)+blep(p,dt)-blep(q,dt); }
inline float adv(float& p,float dt){ float r=p; p+=dt; if(p>=1) p-=std::floor(p); return r; }
inline float sat(float x){ x=std::max(-3.f,std::min(3.f,x)); return x*(27+x*x)/(27+9*x*x); }
struct Sine { float t[4097]; Sine(){ for(int i=0;i<=4096;++i) t[i]=std::sin(TAU*i/4096.f); } float operator()(float p) const { p-=std::floor(p); float x=p*4096; int i=(int)x; if(i>4095) i=4095; return t[i]+(x-i)*(t[i+1]-t[i]); } };
inline const Sine& sine(){ static const Sine s; return s; }

struct Svf { float a=0,b=0,g=.1f,k=1,h=1; 
  void set(float f,float q,float sr){ g=std::tan(PI*std::min(f,.45f*sr)/sr); k=1/q; h=1/(1+g*(g+k)); }
  void run(float x,float& lp,float& bp,float& hp){ hp=(x-(g+k)*a-b)*h; bp=g*hp+a; a=g*hp+bp; lp=g*bp+b; b=g*bp+lp; }
  float lp(float x){ float l,b_,h_; run(x,l,b_,h_); return l; } float bp(float x){ float l,b_,h_; run(x,l,b_,h_); return b_*k; }
  void clear(){ a=b=0; } };

struct Tables { static constexpr int F=8,M=10,N=2048; std::vector<float> d; 
  Tables():d((size_t)F*M*(N+1)){ const auto& s=sine();
    for(int f=0;f<F;++f) for(int m=0;m<M;++m){ float* w=at(f,m); int H=std::max(1,1024>>(m+1)); float pk=0;
      for(int h=1;h<=std::min(H,256);++h){ float a=0,H1=(float)h;
        switch(f){ case 0:a=h==1;break; case 1:a=(h&1)?1/(H1*H1)*((h/2)&1?-1.f:1.f):0;break; case 2:a=(h==1?1.f:h==3?.7f:h==5?.45f:h==8?.35f:0);break; case 3:a=1/H1;break;
          case 4:a=(h&1)?1/H1:0;break; case 5:a=std::exp(-(H1-6)*(H1-6)/8)+.3f/H1;break; case 6:a=std::abs(std::sin(H1*.9f))/std::sqrt(H1)*.7f;break; case 7:a=(h==1||(h&(h-1))==0)?.8f/std::sqrt(H1):.12f/H1; }
        if(a!=0) for(int i=0;i<N;++i) w[i]+=a*s((float)((h*i)&(N-1))/N); }
      for(int i=0;i<N;++i) pk=std::max(pk,std::abs(w[i])); for(int i=0;i<N;++i) w[i]/=pk; w[N]=w[0]; } }
  float* at(int f,int m){ return &d[(size_t)(f*M+m)*(N+1)]; } const float* at(int f,int m) const { return &d[(size_t)(f*M+m)*(N+1)]; }
  float read(float pos,float p,float dt) const { int m=std::max(0,std::min(M-1,(int)std::ceil(std::log2(std::max(1e-6f,dt*1024))))); 
    float x=clamp01(pos)*(F-1.001f); int f=(int)x; x-=f; float y=p*N; int i=std::min(N-1,(int)y); y-=i; const float*a=at(f,m),*b=at(f+1,m); return lerp(a[i]+y*(a[i+1]-a[i]),b[i]+y*(b[i+1]-b[i]),x); } };
inline const Tables& tables(){ static const Tables t; return t; }

struct SampleData { std::vector<float> d; double sr=44100; std::string name; };
inline std::shared_ptr<SampleData> builtinSample(){ // eigenes, berechnetes Material: gestrichenes Glas
  auto s=std::make_shared<SampleData>(); s->name="Glass (built in)"; int n=44100*3; s->d.resize((size_t)n); Rng r; const float hz=261.6256f; float rat[6]={1,2.003f,3.01f,4.17f,5.43f,6.8f};
  for(int k=0;k<6;++k){ float ph=r.uni(),wob=.5f+r.uni()*2; for(int i=0;i<n;++i){ float t=i/44100.f; ph+=hz*rat[k]/44100; if(ph>=1) ph-=1; s->d[(size_t)i]+=sine()(ph)*.35f/(k+1)*(1+.4f*sine()(t*wob))*std::min(1.f,t*20)*std::min(1.f,(3-t)*4); } }
  return s; }

struct Ctl { float m[4], cut,res,fen; int fty; float pitch,level,pan,wid; };  // modulierte Werte je Kontrollblock

struct Voice {
  bool on=false,held=false,pedal=false; int note=60; float vel=1; uint64_t age=0; float sr=44100;
  float cur=60,target=60,glide=0,detune=0,panOff=0;
  int stage=0; float env=0,fenv=0,menv=0,tailL=0,tailR=0,lastL=0,lastR=0; double t=0;
  float ph[8]{},mem[8]{},amp[8]{}; Svf f[4],fl[4]; Rng rng; std::vector<float> ks; int kw=0; float klp=0,kdc=0,kx=0; int drum=0; float dtune=1; double spos=0;
  void prepare(float s){ sr=s; ks.assign((size_t)(s/12)+16,0.f); on=false; }
  void start(int n,float v,bool retrig,float from,const float* p){ bool was=on; note=n; vel=v; held=true; pedal=false; target=(float)n; glide=p[GLI]>.001f?std::exp(-CTL/(sr*(.005f+p[GLI]*p[GLI]*.8f))):0; cur=(p[GLI]>.001f&&from>0)?from:target;
    if(!retrig&&was) return; if(was){ tailL=lastL; tailR=lastR; } else { env=0; tailL=tailR=0; }
    on=true; stage=0; fenv=menv=1; t=0; int e=(int)p[ENG]; rng.s^=(uint32_t)(n*7919+1); if(!rng.s) rng.s=77;
    if(e!=E_::Twin) for(auto& x:ph) x=0; if(e==5||e==0) for(auto& x:ph) x=rng.uni(); for(auto& x:mem) x=0; if(!was||e==11) for(int i=0;i<4;++i){ f[i].clear(); fl[i].clear(); }
    if(e==2){ std::fill(ks.begin(),ks.end(),0.f); klp=kdc=kx=0; kw=0; float hz=freq(cur); int len=std::min((int)ks.size()-2,(int)(sr/hz)); float lp=0,b=.15f+.8f*p[M1]; float mean=0; std::vector<float>& k=ks;
      for(int i=0;i<len;++i){ lp+=b*(rng.bi()-lp); k[(size_t)i]=lp; } int pp=std::max(1,(int)(len*(.05f+.45f*p[M3]))); for(int i=len-1;i>=pp;--i) k[(size_t)i]-=k[(size_t)(i-pp)]; for(int i=0;i<len;++i) mean+=k[(size_t)i]; mean/=len; float pk=1e-6f; for(int i=0;i<len;++i){ k[(size_t)i]-=mean; pk=std::max(pk,std::abs(k[(size_t)i])); } for(int i=0;i<len;++i) k[(size_t)i]*=.8f/pk; kw=len; }
    if(e==9) for(int i=0;i<6;++i) amp[i]=1.f/(1+i*(1.6f-1.5f*p[M3])); if(e==11){ drum=((n%12)+12)%12; dtune=std::pow(2.f,(n/12-3)*.5f+(p[M1]-.5f)*2); for(auto& a:amp) a=1; } if(e==12) spos=0; }
  struct E_ { enum { Twin=0 }; };
  static float freq(float n){ return 440*std::pow(2.f,(n-69)/12); }
  void release(){ held=false; }
  float drumOut(const float* m){ const auto& S=sine(); float T=(float)t, dk=.35f+1.9f*m[1], nz=rng.bi(), o=0; auto ex=[&](float tau){ return std::exp(-T/(tau*dk)); }; float ns=.3f+1.4f*m[3];
    auto osc=[&](int i,float hz){ return S(adv(ph[i],std::min(.45f,hz*dtune/sr))); };
    switch(drum){
      case 0: o=osc(0,48+190*std::exp(-T*42)+60*std::exp(-T*9))*ex(.24f)*1.3f+nz*std::exp(-T*420)*ns*.5f; break;
      case 1: o=(osc(0,820)+osc(1,1230)*.7f)*ex(.018f)+nz*ex(.006f)*ns*.5f; break;
      case 2: f[0].set(1900*std::sqrt(dtune),.7f,sr); o=(osc(0,185+90*std::exp(-T*60))+.5f*osc(1,331))*ex(.09f)*.8f+f[0].bp(nz)*ex(.13f)*ns*1.5f; break;
      case 3: { f[0].set(1250*std::sqrt(dtune),1.6f,sr); float g=0; for(int k=0;k<3;++k){ float q=T-k*.011f; if(q>=0) g=std::max(g,std::exp(-q*260)); } if(T>.03f) g=std::max(g,.8f*std::exp(-(T-.03f)/(.09f*dk))); o=f[0].bp(nz)*g*2.4f*(.6f+.4f*ns); } break;
      case 4: { float l,b,h; f[0].set(3200,.8f,sr); f[0].run(nz,l,b,h); o=osc(0,240+140*std::exp(-T*80))*ex(.05f)+h*ex(.07f)*ns*.8f; } break;
      case 5: case 7: case 9: { float hz=drum==5?82.f:drum==7?118.f:165.f; o=osc(0,hz*(1+.6f*std::exp(-T*18)))*ex(.22f)*1.1f+nz*ex(.012f)*ns*.25f; } break;
      case 6: case 8: case 10: case 11: { static const float r[6]={205.3f,304.4f,369.6f,522.7f,800.f,540.f}; float s=0; for(int i=0;i<6;++i) s+=adv(ph[i],std::min(.45f,r[i]*dtune*4/sr))<.5f?1.f:-1.f; float l,b,h; f[0].set(drum==11?5200.f:7800.f,.9f,sr); f[0].run(s*.13f+nz*.45f*ns,l,b,h);
        o=h*ex(drum==6?.028f:drum==8?.05f:drum==10?.2f:.65f)*1.1f; } }
    float d=1+8*m[2]*m[2]; return sat(o*d)/(.6f+.4f*std::sqrt(d))*.9f; }
  // liefert Stereo
  void render(float* L,float* R,int n,const float* p,const Ctl& c,const SampleData* smp){
    int e=(int)p[ENG]; cur=glide>0?target+(cur-target)*glide:target; float nt=cur+c.pitch+detune+12*p[OCT]; float hz=std::min(freq(nt),.4f*sr), dt=hz/sr; const float* m=c.m; const auto& S=sine();
    float a=1-std::exp(-1/(sr*timeOf(p[ATK])*.35f)), d=std::exp(-1/(sr*timeOf(p[DEC])*.4f)), r=std::exp(-1/(sr*timeOf(p[REL])*.3f)), fd=std::exp(-1/(sr*timeOf(p[FDC])*.4f)), su=p[SUS]*p[SUS]; bool kit=e==11;
    float cu=20*std::pow(2.f,10*clamp01(c.cut+c.fen*fenv*(.5f+.5f*vel)+(nt-60)/12*.03f)); float q=.6f*std::pow(22.f,c.res); bool open=c.cut>.995f&&c.fty<2&&c.fen>=0; for(int i=0;i<2;++i){ fl[i].set(cu,c.fty==1?std::max(.54f,q*.7f):q,sr); fl[i+2].set(cu,.75f,sr); }
    float md=std::exp(-1/(sr*(.02f+1.4f*(1-m[3])*(1-m[3])))); float rc=1/std::sqrt(1+.6f*q*(c.fty<2?1:0)); float pn=std::max(-1.f,std::min(1.f,c.pan+panOff)); float gl=std::sqrt(.5f*(1-pn))*1.4142f, gr=std::sqrt(.5f*(1+pn))*1.4142f; float vg=(.25f+.75f*vel)*c.level;
    float w1=0,w2=0; if(e==4){ static const float V[5][3]={{730,1090,2440},{530,1840,2480},{270,2290,3010},{570,840,2410},{300,870,2240}}; float x=clamp01(m[0])*3.999f; int i=(int)x; x-=i; float sz=std::pow(2.f,(m[1]-.5f)*1.1f); for(int k=0;k<3;++k) f[k].set(lerp(V[i][k],V[i+1][k],x)*sz,k==0?7.f:11.f,sr); }
    if(e==10){ f[0].set(hz,3+90*m[0]*m[0],sr); f[1].set(std::min(hz*(1+std::floor(m[3]*6)),.42f*sr),3+70*m[0]*m[0],sr); }
    static const float RT[12]={.5f,1,1.5f,2,3,3.5f,4,5,7,1.414f,2.76f,11}; static const float DB[8]={.5f,1.5f,1,2,3,4,6,8};
    for(int i=0;i<n;++i){ float x=0,y=0; bool st=false; float ti=(float)t;
      switch(e){
        case 0:{ float D=std::pow(2.f,m[1]*m[1]*.05f); float pw=.5f-.45f*m[3]; auto O=[&](float& q_,float w){ float P_=adv(q_,w); return lerp(saw(P_,w),pulse(P_,w,pw),m[0]); }; float A=O(ph[0],dt*D),B=O(ph[1],dt/D); float s=pulse(adv(ph[2],dt*.5f),dt*.5f,.5f)*m[2]*.7f; x=(A*(.5f+.3f*c.wid)+B*(.5f-.3f*c.wid)+s)*.6f; y=(B*(.5f+.3f*c.wid)+A*(.5f-.3f*c.wid)+s)*.6f; st=true; } break;
        case 1:{ float rt=RT[std::min(11,(int)(m[0]*12))]; float I=m[1]*m[1]*1.6f*(.15f+.85f*menv)*(.4f+.6f*vel)*std::min(1.f,1200/(hz*rt)+.25f); float mo=S(adv(ph[0],dt*rt)+mem[0]*m[2]*.35f); mem[0]=.5f*(mem[0]+mo); float m2=S(adv(ph[2],dt*rt*1.003f)); x=S(adv(ph[1],dt)+mo*I)*.8f; y=S(adv(ph[3],dt*1.0007f)+(mo*.4f+m2*.6f)*I)*.8f; st=true; } break;
        case 2:{ float b=.12f+.86f*m[0], w=TAU*dt; float pd=std::atan2((1-b)*std::sin(w),1-(1-b)*std::cos(w))/w; float D=std::max(2.f,1/dt-pd); int N=(int)ks.size(); float rp=kw-D; while(rp<0) rp+=N; int a0=(int)rp; float fr=rp-a0; if(a0>=N) a0-=N; int b0=a0+1>=N?0:a0+1; float v=ks[(size_t)a0]*(1-fr)+ks[(size_t)b0]*fr; 
            float g=std::pow(.001f,1/(hz*(.15f+9*m[1]*m[1]))); if(!held) g*=std::pow(.001f,1/(hz*(.05f+timeOf(p[REL])))); klp+=b*(v-klp); float in=0; if(m[3]>.02f&&held){ float bw=m[3]*std::min(1.f,ti*6); in=(rng.bi()*.05f+.04f*(S(adv(ph[0],dt)))) *bw; } float nx=klp*g+in; kdc+=.0008f*(nx-kdc); nx=sat((nx-kdc)*.8f)/.8f; ks[(size_t)kw]=nx; if(++kw>=N) kw=0; x=v*1.1f; } break;
        case 3:{ auto& W=tables(); float ps=clamp01(m[0]+(m[2]-.0f)*fenv*.9f); auto bd=[&](float P_){ float k=.5f-.42f*m[3]; return P_<k?P_*.5f/k:.5f+(P_-k)*.5f/(1-k); }; float D=std::pow(2.f,m[1]*m[1]*.04f); x=W.read(ps,bd(adv(ph[0],dt*D)),dt*(1+2*m[3]))*.75f; y=W.read(ps,bd(adv(ph[1],dt/D)),dt*(1+2*m[3]))*.75f; if(m[1]<.01f) y=x; st=true; } break;
        case 4:{ float vb=S(adv(ph[7],5.3f/sr))*.004f*std::min(1.f,ti*1.5f); float s=0; int k=1+(int)(m[3]*3.99f); for(int j=0;j<k;++j){ float w=dt*(1+vb)*(1+(j-(k-1)*.5f)*.006f); s+=saw(adv(ph[j],w),w); } s/=std::sqrt((float)k); float src=s*(1-.7f*m[2])+rng.bi()*m[2]*.7f; float o=f[0].bp(src)+f[1].bp(src)*.75f+f[2].bp(src)*.45f; x=o*1.3f+s*.06f; } break;
        case 5:{ static const float of[7]={0,-.11f,.11f,-.63f,.62f,-1,.97f}; float dA=m[0]*m[0]*.055f; for(int j=0;j<7;++j){ if((i&15)==0) mem[j]+=.02f*(rng.bi()*m[3]*.01f-mem[j]); float w=dt*(1+of[j]*dA+mem[j]); float P_=adv(ph[j],w); float o=lerp(saw(P_,w),pulse(P_,w,.5f)*.8f,m[2])*(j?m[1]*.55f:.55f); float pp=j?of[j]*(j&1?1.f:-1.f)*c.wid:0; if(j>=3) pp=(j&1?1.f:-1.f)*c.wid*.9f; x+=o*(1-pp)*.5f; y+=o*(1+pp)*.5f; } st=true; } break;
        case 6:{ float rot=S(adv(ph[6],(m[2]>.5f?6.4f:.9f)/sr)); float vw=dt*(1+rot*m[2]*.0035f); float P_=adv(mem[7],vw*.5f); (void)P_; mem[6]+=vw*.5f; if(mem[6]>=64) mem[6]-=64; float s=0; for(int j=0;j<8;++j){ if(dt*DB[j]>.45f) continue; float cen=m[0]*7, g=std::exp(-(j-cen)*(j-cen)*.07f)+(j==2?.4f:0)+(j<(int)(cen+1.5f)?.25f:0); s+=g*S(mem[6]*2*DB[j]); } s*=.22f; s+=S(mem[6]*6)*m[1]*.6f*std::exp(-ti*9)+rng.bi()*m[1]*.25f*std::exp(-ti*350); float dr=1+5*m[3]; s=sat(s*dr)/std::sqrt(dr); x=s*(1+.35f*m[2]*rot); y=s*(1-.35f*m[2]*rot); st=true; } break;
        case 7:{ float R_=1+11*clamp01(m[0]*m[0]+m[1]*fenv*.8f); mem[0]+=.01f*(R_-mem[0]); if(ti<.0005f) mem[0]=R_; float P_=adv(ph[0],dt); float win=(1-P_); win=lerp(win,win*win*(3-2*win),m[3]<.5f?1.f:0.f); float ed=std::min(1.f,P_/std::max(.002f,3*dt)); float s=S(P_*std::min(mem[0],.42f/dt)); s=lerp(s,sat(s*4),m[3]); float P2=adv(ph[1],dt*1.002f); x=s*win*ed*.95f+pulse(P2,dt,.5f)*m[2]*.35f; } break;
        case 8:{ float w=dt*std::pow(2.f,6*(1-m[1])); mem[1]+=1; float hold=1+std::pow(m[1],2.f)*sr/2500; float P_=adv(ph[0],dt); (void)w; float P2=adv(ph[1],dt*(1+std::floor(m[3]*7)*.5f)); if(mem[1]>=hold){ mem[1]-=hold; float s=S(P_); float g=1+5*m[2]; s=S(s*g*.25f); if(m[3]>.02f) s*=S(P2); float lv=std::pow(2.f,1.2f+7*(1-m[0])); mem[0]=std::round(s*lv)/lv; } x=mem[0]*.8f; } break;
        case 9:{ static const float A[6]={1,2,3,4.2f,5.4f,6.8f},B[6]={1,2.76f,5.4f,8.93f,13.3f,18.6f},C[6]={1,1.52f,1.98f,2.44f,3.05f,3.9f}; float u=m[0]*2; if((i&15)==0) for(int j=0;j<6;++j){ float rr=u<1?lerp(A[j],B[j],u):lerp(B[j],C[j],u-1); mem[j]=dt*rr; float tm=(.06f+5*m[1]*m[1])/(1+j*(.55f+.5f*(1-m[2]))); if(!held) tm=std::min(tm,timeOf(p[REL])*.8f+.02f); amp[j]*=std::exp(-16/(sr*tm*.5f)); }
            for(int j=0;j<6;++j) if(mem[j]<.45f){ x+=S(adv(ph[j],mem[j]))*amp[j]; } if(m[3]>.01f){ float s=S(adv(ph[6],mem[0]*1.004f))*amp[0]+S(adv(ph[7],std::min(.45f,mem[1]*.997f)))*amp[1]; y=x+s*m[3]; x=x-s*m[3]*.4f+S(ph[6]+.25f)*amp[0]*m[3]*.5f; } else y=x; x=x*.45f+rng.bi()*std::exp(-ti*700)*m[2]*.4f; y*=.45f; st=true; } break;
        case 10:{ float nz=rng.bi(); float g=3.2f*std::sqrt(m[0]+.05f); x=(f[0].bp(nz)*g*1.5f+f[1].bp(nz)*g*.9f)+nz*m[1]*m[1]*.35f+nz*m[2]*std::exp(-ti*28)*.8f; x+=S(adv(ph[0],dt))*.28f*m[0]; x*=.9f; } break;
        case 11: x=drumOut(m); break;
        case 12: if(smp&&smp->d.size()>8){ double N=(double)smp->d.size(), s0=m[0]*.95*N, ln=std::max(256.0,(double)(.01f+.99f*m[1]*m[1])*(N-s0)); double inc=std::pow(2.0,(nt-60)/12)*smp->sr/sr; double q0=spos; bool lp=m[2]>.5f; float fade=1; double fz=std::min(ln*.25,smp->sr*.02);
              if(m[3]>.02f){ double gs=smp->sr*(.02+.12*m[3]); /* zwei Koerner */ float o=0; for(int k=0;k<2;++k){ double gp=std::fmod(spos+k*gs*.5,gs); double base=std::fmod((double)ti*smp->sr*(1-m[3]*.8)+mem[k]*gs,ln); if(gp<inc) mem[k]=rng.uni()*m[3]*2; double q_=std::fmod(s0+base+gp,N-2); size_t z=(size_t)q_; float fr=(float)(q_-z); float wv=S((float)(gp/gs)*.5f); o+=(smp->d[z]*(1-fr)+smp->d[z+1]*fr)*wv*wv; } x=o; if(!lp&&(double)ti*smp->sr*(1-m[3]*.8)>ln) stage=3; }
              else { if(q0>=ln){ if(lp){ spos-=ln; q0=spos; } else { stage=3; q0=ln-1; } } if(q0<fz) fade=(float)(q0/fz)*(lp?1.f:0.f)+(lp?0.f:1.f); if(q0>ln-fz) fade=std::min(fade,(float)((ln-q0)/fz)); double q_=std::min(N-2,s0+q0); size_t z=(size_t)q_; float fr=(float)(q_-z); x=(smp->d[z]*(1-fr)+smp->d[z+1]*fr)*fade; } spos+=inc; } break; }
      if(!st) y=x;
      // Huellkurven
      if(kit){ env=1; float mx=.35f+1.9f*m[1]; if(ti>mx*(drum==11?4.5f:1.7f)) stage=3; if(stage==3){ env=0; } }
      else if(stage==3||!(held||pedal)){ env*=r; } else if(stage==0){ env+=a*(1.25f-env); if(env>=1){ env=1; stage=1; } } else env=su+(env-su)*d;
      fenv*=fd; menv*=md; t+=1.0/sr;
      if(!(open||(kit&&c.cut>.98f))) { float l,b,h; auto F=[&](float in,int k){ in*=rc; fl[k].run(in,l,b,h); return c.fty==0?l:c.fty==1?fl[k+2].lp(l):c.fty==2?b*fl[k].k*1.6f:h; }; x=F(x,0); y=st?F(y,1):x; }
      float g=env*vg; lastL=x*g*gl; lastR=y*g*gr; L[i]+=lastL+tailL; R[i]+=lastR+tailR; tailL*=.985f; tailR*=.985f; (void)w1;(void)w2;
    }
    if(((stage==3||!(held||pedal))||kit)&&env<.0002f&&std::abs(tailL)<1e-4f) on=false; if((e==2||e==9)&&t>.5&&std::abs(lastL)<1e-7f&&!held) on=false; if(!std::isfinite(lastL+lastR)){ on=false; for(int i=0;i<4;++i){ f[i].clear(); fl[i].clear(); } lastL=lastR=tailL=tailR=0; }
  }
};

struct Line { std::vector<float> b; int w=0; void size(int n){ b.assign((size_t)std::max(8,n),0.f); w=0; } void clear(){ std::fill(b.begin(),b.end(),0.f); } void push(float x){ b[(size_t)w]=x; if(++w>=(int)b.size()) w=0; }
  float at(float d) const { float r=w-d; int N=(int)b.size(); while(r<0) r+=N; int i=(int)r; float f=r-i; if(i>=N) i-=N; int j=i+1>=N?0:i+1; return b[(size_t)i]+f*(b[(size_t)j]-b[(size_t)i]); } };
static const float divs[10]={4,2,1.5f,1,.75f,2/3.f,.5f,1/3.f,.25f,.125f};
struct Fx { float sr=44100; int type=0; Line e[2],h[8],c[2],k[2]; float fb[2]{},lp[8]{},ph=0,ap[2][6]{},hold[2]{},cnt=0,gs=0,tm=0,wl[2]{},mixS=0,phb=0; Rng rng; double beat=0;
  void prepare(float s){ sr=s; for(auto& x:e) x.size((int)(s*4.1f)); static const float L[8]={.0297f,.0371f,.0411f,.0437f,.0533f,.0617f,.0709f,.0797f}; for(int i=0;i<8;++i) h[i].size((int)(s*L[i]*2.2f)+8); for(auto& x:c) x.size((int)(s*.06f)); for(auto& x:k) x.size((int)(s*.06f)); type=-1; }
  void reset(){ for(auto& x:e) x.clear(); for(auto& x:h) x.clear(); for(auto& x:c) x.clear(); for(auto& x:k) x.clear(); for(auto& x:lp) x=0; for(auto& a:ap) for(auto& x:a) x=0; fb[0]=fb[1]=0; tm=0; mixS=0; }
  void run(float* L,float* R,int n,int ty,float A,float B,float mix,float bpm,double bt){
    if(ty!=type){ reset(); type=ty; } if(!ty) return; const auto& S=sine(); float inc=bpm/60/sr; 
    static const float base[8]={.0297f,.0371f,.0411f,.0437f,.0533f,.0617f,.0709f,.0797f};
    for(int i=0;i<n;++i){ mixS+=.002f*(mix-mixS); float x=L[i],y=R[i],u=0,v=0; bool ins=false;
      switch(ty){
        case 1:{ float T=std::min(4.f,divs[1+(int)(clamp01(A)*8.99f)]*60/bpm)*sr; T=std::min(T,(float)e[0].b.size()-4); if(tm==0) tm=T; tm+=.0004f*(T-tm); u=e[0].at(tm); v=e[1].at(tm); lp[0]+=.35f*(u-lp[0]); lp[1]+=.35f*(v-lp[1]); lp[2]+=.01f*(lp[0]-lp[2]); lp[3]+=.01f*(lp[1]-lp[3]); float g=B*.95f; e[0].push(sat((x+y)*.5f+(lp[1]-lp[3])*g)); e[1].push(sat((lp[0]-lp[2])*std::max(g,.35f))); } break;
        case 2:{ float sz=.45f+1.6f*A, g=std::pow(.001f,.055f*sz/(.35f+9*A*A)), dm=.12f+.8f*B; float o[8],s=0; for(int j=0;j<8;++j){ float d=base[j]*sz*sr+3*S(ph+j*.13f)+3; float q=h[j].at(std::min(d,(float)h[j].b.size()-3)); lp[j]+=dm*(q-lp[j]); o[j]=lp[j]*g; s+=o[j]; } if((ph+=.35f/sr)>=1) ph-=1; s*=.25f; for(int j=0;j<8;++j) h[j].push((j&1?y:x)*.5f+o[j]-s+1e-18f); u=(o[0]+o[2]-o[4]+o[6])*.75f; v=(o[1]+o[3]-o[5]+o[7])*.75f; } break;
        case 3:{ if((ph+=(.08f+3*A*A)/sr)>=1) ph-=1; c[0].push(x); c[1].push(y); float d=sr*(.004f+.009f*B); u=c[0].at(sr*.007f+d*(1+S(ph))*.5f); v=c[1].at(sr*.0075f+d*(1+S(ph+.27f))*.5f); } break;
        case 4:{ if((ph+=(.03f+4*A*A)/sr)>=1) ph-=1; for(int q=0;q<2;++q){ float fz=250*std::pow(2.f,2.2f*(1+S(ph+q*.2f))*(.2f+.8f*B)); float t_=PI*std::min(.4f,fz/sr); float a=(t_-1)/(t_+1); float s=(q?y:x)+fb[q]*.55f; for(int j=0;j<6;++j){ float o=a*s+ap[q][j]; ap[q][j]=s-a*o; s=o; } fb[q]=s; (q?v:u)=s; } ins=true; u=.6f*(x+u); v=.6f*(y+v); } break;
        case 5:{ cnt+=1; float hd=1+B*B*sr/1800; if(cnt>=hd){ cnt-=hd; float lv=std::pow(2.f,2+10*(1-A)); hold[0]=std::round(x*lv)/lv; hold[1]=std::round(y*lv)/lv; } u=hold[0]; v=hold[1]; ins=true; } break;
        case 6:{ if((ph+=.62f/sr)>=1) ph-=1; if((phb+=7.1f/sr)>=1) phb-=1; c[0].push(x); c[1].push(y); float d=sr*(.008f+.0045f*A*S(ph)+.00022f*A*S(phb)+.0008f*A*S(ph*2+.3f)); u=c[0].at(d); v=c[1].at(d); float g=1+3*B; u=sat(u*g)/std::sqrt(g); v=sat(v*g)/std::sqrt(g); float cf=1-.75f*B; wl[0]+=cf*(u-wl[0]); wl[1]+=cf*(v-wl[1]); float ns=rng.bi()*.0006f*B; u=wl[0]+ns*(gs=.9998f*gs+.0002f*std::min(1.f,std::abs(x)*20)); v=wl[1]; ins=true; } break;
        case 7:{ float f0=55*std::pow(2.f,std::round(A*36)/12), g=.5f+.485f*B; for(int q=0;q<2;++q){ float o=k[q].at(std::max(2.f,sr/(f0*(q?1.003f:1.f))-.7f)); lp[q]+=.6f*(o-lp[q]); k[q].push((q?y:x)*(1.05f-g)+lp[q]*g); (q?v:u)=o*1.6f; } } break;
        case 8:{ static const uint16_t pt[8]={0x5555,0x7777,0x6DB6,0xDADA,0x9249,0xB6B6,0xF0F0,0xEEBA}; int st=((int)std::floor((bt+i*inc)*4))&15; float g=(pt[(int)(A*7.99f)]>>(15-st))&1; float q=1-std::exp(-1/(sr*(.0008f+.04f*B*B))); gs+=q*(g-gs); u=x*gs; v=y*gs; ins=true; } break; }
      if(ins){ L[i]=lerp(x,u,mixS); R[i]=lerp(y,v,mixS); } else { float dr=1-mixS*.45f; L[i]=x*dr+u*mixS; R[i]=y*dr+v*mixS; } } }
};

struct Lfo { float ph=0,val=0,sh=0,tgt=0; Rng r; 
  float tick(int shape,float hz,float dt){ ph+=hz*dt; bool w=ph>=1; if(w) ph-=std::floor(ph); if(w){ sh=r.bi(); tgt=r.bi(); } switch(shape){ case 0:return sine()(ph); case 1:return ph<.5f?4*ph-1:3-4*ph; case 2:return 1-2*ph; case 3:return ph<.5f?1.f:-1.f; case 4:return sh; default: val+=(tgt-val)*std::min(1.f,hz*dt*3); return val; } } };

struct Tape { static constexpr int TR=4; std::vector<float> d[TR]; int len=0; double pos=0; bool used[TR]{}; std::atomic<bool> play{false},rec{false},wantClear[TR]{}; std::atomic<int> arm{0}; std::atomic<int> version{0}; float rg=0; int cap=0; int lastIdx=-1; std::atomic<float> shown{0}; std::atomic<bool> filled[TR]{}; float pg=0;
  void allocate(int capacity){ cap=capacity; for(auto& x:d) x.assign((size_t)capacity*2,0.f); len=0; pos=0; for(int i=0;i<TR;++i){ used[i]=false; filled[i]=false; } }
  bool empty() const { return !(used[0]||used[1]||used[2]||used[3]); } };

struct Pattern { std::array<std::atomic<uint32_t>,128> n; std::atomic<int> c{0}; Pattern(){ for(auto& x:n) x=0; }
  void set(const uint32_t* d,int k){ k=std::max(0,std::min(128,k)); for(int i=0;i<k;++i) n[(size_t)i]=d[i]; c=k; } };

struct Engine {
  static constexpr int NV=16; float sr=44100; float p[NP]; Voice v[NV]; Fx fx[2]; Lfo lfo[2]; std::array<Pattern,8> pats;
  // Bedienung des Sequencers (von der Oberflaeche gesetzt)
  std::atomic<bool> run{false},restart{false},waitHost{false},rec{false}; std::atomic<int> want{0},chain{0},curPat{0};
  std::array<std::atomic<uint32_t>,64> ring; std::atomic<int> ringW{0},ringR{0};   // eingespielte Noten fuer die Oberflaeche
  struct Gate { int note; double off; }; struct Hit { int note; float vel; double at,off; }; std::array<Gate,32> gates{}; int gc=0; std::array<Hit,64> hits{}; int hc=0; double lastPos=-1e9; std::array<bool,128> direct{}; std::array<double,128> recAt{}; Tape tape;
  std::shared_ptr<SampleData> sample=builtinSample(); float bpm=120; bool hostPlay=false; double beat=0; uint64_t clock=0; float bend=0,wheel=0; bool pedal=false; float last=0;
  std::vector<int> held,order; std::vector<float> hvel; std::array<float,128> kv{}; std::vector<int> mono; long lastStep=-1; long count=0; Rng rng; int walk=0; float eq[4]{},hpL=0,hpR=0; std::atomic<int> curStep{-1}; float volS=.5f; float lim=1; std::atomic<int> active{0}; bool freeRun=true;
  Engine(){ for(int i=0;i<NP;++i) p[i]=defs[i].def; for(auto& x:ring) x=0; held.reserve(128); order.reserve(512); mono.reserve(128); }
  void prepare(float s){ sr=s; sine(); tables(); for(int i=0;i<NV;++i){ v[i].prepare(s); v[i].rng.s=1000+(uint32_t)i*7717; } for(auto& f:fx) f.prepare(s); lfo[0].r.s=99; lfo[1].r.s=4242; panic(); }
  void panic(){ for(auto& x:v){ x.on=false; x.held=x.pedal=false; } held.clear(); mono.clear(); direct.fill(false); gc=hc=0; lastPos=IDLE; pedal=false; for(auto& f:fx) f.reset(); lastStep=-1; }
  void voiceOn(int n,float vel){ int m=(int)p[VOI]; if(p[ENG]==11) m=0; ++clock; 
    if(m==0){ Voice* b=nullptr; for(auto& x:v) if(x.on&&x.note==n) { b=&x; break; } if(!b) for(auto& x:v) if(!x.on){ b=&x; break; } if(!b){ for(auto& x:v) if(!x.held&&(!b||x.age<b->age)) b=&x; if(!b) for(auto& x:v) if(!b||x.age<b->age) b=&x; } b->detune=0; b->panOff=((n%5)-2)*.12f*p[WID]; b->age=clock; b->start(n,vel,true,last,p); if(p[ENG]==11&&(n%12==6||n%12==8)) for(auto& x:v) if(x.on && &x!=b&&x.drum==10) x.stage=3; }
    else { bool leg=m==2; int k=m==3?6:1; for(int i=0;i<NV;++i) if(i>=k&&v[i].on){ v[i].release(); v[i].pedal=false; } bool was=v[0].on&&v[0].held; for(int i=0;i<k;++i){ v[i].detune=k>1?(i-(k-1)*.5f)*.07f:0; v[i].panOff=k>1?(i-(k-1)*.5f)*.36f*p[WID]:0; v[i].age=clock; v[i].start(n,vel*(k>1?.55f:1.f),!(leg&&was),(m==2&&!was)?0:last,p); } }
    last=(float)n; }
  void voiceOff(int n){ for(auto& x:v) if(x.on&&x.held&&x.note==n){ x.held=false; if(pedal) x.pedal=true; } }
  std::array<bool,128> down{};
  static constexpr double IDLE=-1e9; bool playing() const { return run&&!waitHost; }
  double stepBeats() const { static const float R[7]={1,.5f,1/3.f,.25f,1/6.f,.125f,2}; return R[(int)p[SRT]]; }
  bool keysDirect() const { int m=(int)p[SEQ]; return !m||(m==2&&((int)p[SKM]==2||p[ENG]==11||rec)); }
  void noteOn(int n,float vel){ kv[(size_t)n]=vel;
    if(!keysDirect()){ if(p[SHO]>.5f&&std::none_of(held.begin(),held.end(),[&](int h){ return down[(size_t)h]; })) held.clear();
      if(held.empty()){ count=0; if(!playing()&&!hostPlay&&!tape.play){ beat=0; lastStep=-1; } } down[(size_t)n]=true; held.erase(std::remove(held.begin(),held.end(),n),held.end()); held.push_back(n); return; }
    down[(size_t)n]=direct[(size_t)n]=true; recAt[(size_t)n]=rec&&playing()&&lastPos>IDLE?beat/stepBeats():-1;
    if((int)p[VOI]&&p[ENG]!=11){ mono.erase(std::remove(mono.begin(),mono.end(),n),mono.end()); mono.push_back(n); } voiceOn(n,vel); }
  void noteOff(int n){ down[(size_t)n]=false; if(p[SHO]<.5f||!(int)p[SEQ]) held.erase(std::remove(held.begin(),held.end(),n),held.end()); if(!direct[(size_t)n]) return; direct[(size_t)n]=false;
    if(recAt[(size_t)n]>=0&&(int)p[SEQ]==2){ double a=recAt[(size_t)n]; int L=(int)p[SLN]; Note q; q.step=(int)((long)std::floor(a+.5)%L); q.len=std::max(1,std::min(L-q.step,(int)std::lround(beat/stepBeats()-a))); q.pitch=std::max(-60,std::min(60,n-60)); q.vel=std::max(1,(int)(kv[(size_t)n]*127)); int w=ringW; if(w-ringR<64){ ring[(size_t)(w&63)]=packNote(q); ringW=w+1; } } recAt[(size_t)n]=-1;
    if((int)p[VOI]&&p[ENG]!=11){ bool top=!mono.empty()&&mono.back()==n; mono.erase(std::remove(mono.begin(),mono.end(),n),mono.end()); if(top&&!mono.empty()){ voiceOn(mono.back(),kv[(size_t)mono.back()]); return; } if(!mono.empty()) return; } voiceOff(n); }
  void sustain(bool s){ pedal=s; if(!s) for(auto& x:v) x.pedal=false; }
  void allOff(){ held.clear(); mono.clear(); down.fill(false); direct.fill(false); pedal=false; for(auto& x:v) x.held=x.pedal=false; gc=hc=0; }
  static bool euclid(int i,int hits,int len){ return hits>0&&((i*hits)%len)<hits; }
  void seqOff(){ for(int i=0;i<gc;++i) voiceOff(gates[(size_t)i].note); gc=hc=0; }
  void dropGate(int i){ voiceOff(gates[(size_t)i].note); gates[(size_t)i]=gates[(size_t)--gc]; }
  void emit(int n,float vel,double off){ n=std::max(0,std::min(127,n)); for(int i=gc;--i>=0;) if(gates[(size_t)i].note==n) dropGate(i); if(gc==32) dropGate(0); gates[(size_t)gc++]={n,off}; voiceOn(n,vel); }
  void choosePattern(long cycle){ int m=chain&255; if(!m){ curPat=want&7; return; } int k=0; for(int i=0;i<8;++i) k+=(m>>i)&1; long q=((cycle%k)+k)%k; for(int i=0;i<8;++i) if((m>>i)&1){ if(!q--){ curPat=i; return; } } }
  void tickSeq(){ int m=(int)p[SEQ];
    if(restart.exchange(false)){ waitHost=false; seqOff(); if(!hostPlay&&!tape.play) beat=0; lastStep=-1; lastPos=IDLE; count=0; }
    if(!m||(held.empty()&&!playing())){ if(gc||hc) seqOff(); if(!m) held.clear(); curStep=-1; lastPos=IDLE; lastStep=-1; return; }
    double pos=beat/stepBeats(); bool first=lastPos<=IDLE; if(!first&&(pos<lastPos-.05||pos>lastPos+2)){ seqOff(); lastStep=-1; first=true; } lastPos=pos;
    for(int i=gc;--i>=0;) if(pos>=gates[(size_t)i].off) dropGate(i);
    for(int i=0;i<hc;) if(pos>=hits[(size_t)i].at){ Hit h=hits[(size_t)i]; hits[(size_t)i]=hits[(size_t)--hc]; emit(h.note,h.vel,h.off); } else ++i;
    long idx=(long)std::floor(pos+1e-7); double fr=pos-idx, sw=(idx&1)?p[SSW]*.66:0; if(idx==lastStep||fr<sw-1e-7) return; lastStep=idx;
    int L=(int)p[SLN]; long cyc=(long)std::floor((double)idx/L); int st=(int)(idx-cyc*L); double end=idx+sw+p[SGT]*(1-sw); 
    if(m==2){ if(st==0||first) choosePattern(cyc); int dir=(int)p[SDI]; if(dir==1) st=L-1-st; else if(dir==2){ int q=std::max(1,2*L-2); int k=(int)(((idx%q)+q)%q); st=k<L?k:q-k; } else if(dir==3) st=(int)(rng.u()%(uint32_t)L); curStep=st;
      const Pattern& P=pats[(size_t)curPat]; int c=P.c; bool kit=p[ENG]==11, chord=(int)p[SKM]==1&&!kit&&held.size()>1; size_t roots=chord?held.size():1;
      for(int i=0;i<c;++i){ Note n=unpackNote(P.n[(size_t)i]); if(n.step!=st||(n.chance<10&&rng.uni()*10>=n.chance)) continue; float v=n.vel/127.f; double len=(n.len-1)+(p[SGT]>=.995f?1.04:(double)p[SGT])*(n.len>1?1:(1-sw));
        for(size_t k=0;k<roots;++k){ int root=kit||held.empty()?60:chord?held[k]:held.back(); int note=root+n.pitch; if(n.rep<2){ emit(note,v,idx+sw+len); continue; }
          double sp=(n.len-sw)/n.rep; for(int j=0;j<n.rep;++j){ double at=idx+sw+j*sp, off=at+sp*std::min(.9,(double)p[SGT]); if(!j) emit(note,v,off); else if(hc<64) hits[(size_t)hc++]={note,v*(1-.08f*j),at,off}; } } }
      return; }
    curStep=st; order=held; if(order.empty()){ order.push_back(60); kv[60]=.8f; } float v0=kv[(size_t)order[0]]; if((int)p[SDR]!=3) std::sort(order.begin(),order.end()); size_t bn=order.size(); for(int o=1;o<(int)p[SOC];++o) for(size_t i=0;i<bn&&order.size()<500;++i) order.push_back(order[i]+12*o); int N=(int)order.size();
    auto pick=[&](){ long c=count++; switch((int)p[SDR]){ case 1:return order[(size_t)(N-1-c%N)]; case 2:{ int q=std::max(1,2*N-2); int k=(int)(c%q); return order[(size_t)(k<N?k:q-k)]; } case 4:return order[(size_t)(rng.u()%(uint32_t)N)]; default:return order[(size_t)(c%N)]; } };
    float acc=(st%4==0)?1.f:.78f;
    if(m==1){ seqOff(); emit(pick(),v0*acc,end); }
    else if(m==3){ int h=std::max(1,(int)std::round(p[SDN]*L)); if(!euclid(st,h,L)) return; seqOff(); emit(pick(),v0*acc,end); }
    else { if(rng.uni()>.25f+.75f*p[SDN]) return; seqOff(); static const int pen[5]={0,3,5,7,10}; walk+=(int)(rng.u()%5)-2; int hi=5*(int)p[SOC]; if(walk<0) walk=-walk; if(walk>hi) walk=2*hi-walk; walk=std::max(0,std::min(hi,walk)); emit(order[rng.u()%bn]+pen[walk%5]+12*(walk/5),.55f+.45f*rng.uni(),end); } }
  float lfoHz(int i){ int o=i?L2S-L1S:0; float r=p[L1R+o]; return p[L1Y+o]>.5f?bpm/60/divs[(int)(r*9.99f)]:.03f*std::pow(700.f,r); }
  void process(float* L,float* R,int n){ int done=0; while(done<n){ int k=std::min(CTL,n-done); block(L+done,R+done,k); done+=k; } }
  void block(float* L,float* R,int n){
    std::fill(L,L+n,0.f); std::fill(R,R+n,0.f); tickSeq();
    Ctl c; for(int i=0;i<4;++i) c.m[i]=p[M1+i]; c.cut=p[CUT]; c.res=p[RES]; c.fen=p[FEN]; c.fty=(int)p[FTY]; c.pitch=bend*2; c.level=1; c.pan=0; c.wid=p[WID];
    for(int i=0;i<2;++i){ int o=i?L2S-L1S:0; float x=lfo[i].tick((int)p[L1S+o],lfoHz(i),n/sr)*clamp01(p[L1D+o]+(i==0?wheel*.6f:0)); switch((int)p[L1T+o]){ case 1:c.pitch+=x*x*(x<0?-1:1)*12; break; case 2:c.cut+=x*.4f; break; case 3:case 4:case 5:case 6:{ float& q=c.m[(int)p[L1T+o]-3]; q=clamp01(q+x*.5f); } break; case 7:c.level*=1-std::abs(p[L1D+o])*.5f+x*.5f; break; case 8:c.pan+=x; } } c.cut=clamp01(c.cut);
    int a=0; for(auto& x:v) if(x.on){ x.render(L,R,n,p,c,sample.get()); ++a; } active=a;
    float dg=1+14*p[DRV]*p[DRV], dn=1/std::pow(dg,.6f); float lg=std::pow(10.f,p[LOW]/20)-1, hg=std::pow(10.f,p[HIG]/20)-1, kl=1-std::exp(-TAU*180/sr), kh=1-std::exp(-TAU*3800/sr);
    for(int i=0;i<n;++i){ float x=L[i]*.8f,y=R[i]*.8f; if(p[DRV]>.001f){ x=sat(x*dg)*dn; y=sat(y*dg)*dn; } eq[0]+=kl*(x-eq[0]); eq[1]+=kl*(y-eq[1]); eq[2]+=kh*(x-eq[2]); eq[3]+=kh*(y-eq[3]); L[i]=x+eq[0]*lg+(x-eq[2])*hg; R[i]=y+eq[1]*lg+(y-eq[3])*hg; }
    for(int i=0;i<2;++i){ int o=i?F2T-F1T:0; fx[i].run(L,R,n,(int)p[F1T+o],p[F1A+o],p[F1B+o],p[F1M+o],bpm,beat); }
    float tg=std::pow(10.f,p[VOL]/20); for(int i=0;i<n;++i){ volS+=.003f*(tg-volS); L[i]*=volS; R[i]*=volS; }
    runTape(L,R,n);
    for(int i=0;i<n;++i){ float x=L[i],y=R[i]; hpL+=.0006f*(x-hpL); hpR+=.0006f*(y-hpR); x-=hpL; y-=hpR; float pk=std::max(std::abs(x),std::abs(y)); float w=pk*lim>.93f?.93f/pk:1; if(w<lim) lim=w; else lim+=.00012f*(1-lim); L[i]=x*lim; R[i]=y*lim; if(!std::isfinite(L[i]+R[i])){ L[i]=R[i]=0; lim=1; hpL=hpR=0; for(auto& q:eq) q=0; for(auto& f:fx) f.reset(); panic(); } }
    beat+=n*bpm/60.0/sr; }
  int bars() const { static const int B[5]={1,2,4,8,16}; return B[(int)p[TLN]]; }
  void runTape(float* L,float* R,int n){ auto& t=tape; if(!t.cap) return; for(int i=0;i<4;++i) if(t.wantClear[i].exchange(false)){ std::fill(t.d[i].begin(),t.d[i].begin()+t.len*2,0.f); t.used[i]=false; t.filled[i]=false; ++t.version; }
    bool pl=t.play, rc=t.rec&&pl; if(t.empty()&&(rc||!t.len)) { int l=std::max(64,std::min(t.cap,(int)std::lround(bars()*4*60.0/bpm*sr))); if(l!=t.len&&t.rg<.0001f){ t.len=l; } }
    if(!pl&&t.pg<.0005f&&t.rg<.0005f){ t.lastIdx=-1; return; } if(!t.len) return;
    double lb=bars()*4.0; double rate=t.len/(lb*60.0/bpm*sr); float sp=p[TSP]; bool rv=p[TRV]>.5f; bool lock=std::abs(sp-1)<.005f&&!rv; double syn=std::fmod(beat,lb)/lb*t.len; if(syn<0) syn+=t.len; if(lock){ rate*=1; double df=std::abs(syn-t.pos); df=std::min(df,t.len-df); if(t.lastIdx<0||df>400) t.pos=syn; } else rate*=sp*(rv?-1:1);
    int tr=t.arm; if(rc&&!t.used[tr]){ t.used[tr]=true; t.filled[tr]=true; } float g[4],pa[4]; for(int i=0;i<4;++i){ g[i]=t.used[i]&&p[U1+i]<.5f?p[V1+i]*1.25f:0; pa[i]=p[B1+i]; }
    for(int i=0;i<n;++i){ t.rg+=.004f*((rc?1.f:0.f)-t.rg); t.pg+=.004f*((pl?1.f:0.f)-t.pg); if(t.pos>=t.len) t.pos-=t.len; if(t.pos<0) t.pos+=t.len; int a=(int)t.pos; if(a>=t.len) a=0; float f=(float)(t.pos-a); int b=a+1>=t.len?0:a+1; float x=0,y=0; for(int k=0;k<4;++k) if(g[k]>0){ const float* d=t.d[k].data(); float l=d[a*2]+f*(d[b*2]-d[a*2]), r=d[a*2+1]+f*(d[b*2+1]-d[a*2+1]); x+=l*g[k]*std::min(1.f,1-pa[k]); y+=r*g[k]*std::min(1.f,1+pa[k]); }
      if(t.rg>.001f&&t.used[tr]){ float* d=t.d[tr].data(); if(a!=t.lastIdx){ int w=a, c=0; do { d[w*2]+=L[i]*t.rg; d[w*2+1]+=R[i]*t.rg; w=rate>0?(w-1+t.len)%t.len:(w+1)%t.len; } while(w!=t.lastIdx&&t.lastIdx>=0&&++c<3); } }
      t.lastIdx=a; L[i]+=x*t.pg; R[i]+=y*t.pg; t.pos+=rate; }
    if(rc) ++t.version; t.shown=(float)(t.pos/t.len); if(!pl&&t.pg<.0005f) t.pg=0; if(!rc&&t.rg<.0005f) t.rg=0; }
};
}
