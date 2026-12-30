// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
using namespace hw; static Engine E; static float A[2048],B[2048],S[12][4096],Mt[64]; static std::shared_ptr<Sample> U; static float LB[MaxLocks*3];
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr){ E.prepare(sr); }
X(params) float* params(){ return E.p; }
X(outl) float* outl(){ return A; }
X(outr) float* outr(){ return B; }
X(stems) void stems(int on){ for(int i=0;i<12;++i) E.aux[i]=on?S[i]:nullptr; }
X(stem) float* stem(int i){ return S[i]; }
X(run) void run(int n){ E.process(A,B,n); }
X(steps) uint32_t* steps(int i){ return &E.pat[(size_t)(i&15)].st[0][0]; }
X(lens) uint8_t* lens(int i){ return E.pat[(size_t)(i&15)].len; }
X(spds) uint8_t* spds(int i){ return E.pat[(size_t)(i&15)].spd; }
X(lockbuf) float* lockbuf(){ return LB; }
X(pend) void pend(int i,int mlen,int n){ auto& P=E.pat[(size_t)(i&15)]; P.mlen=mlen; P.nl=std::min(n,MaxLocks); for(int k=0;k<P.nl;++k){ P.lk[k].loc=(uint16_t)LB[k*3]; P.lk[k].par=(uint16_t)LB[k*3+1]; P.lk[k].val=LB[k*3+2]; } }
X(plen) int plen(int i){ return E.pat[(size_t)(i&15)].length(); }
X(macro) void macro(int perf,int i,int k,int par,float val){ auto& s=perf?E.perf.perf[i%12][k%24]:E.perf.scene[i%12][k%24]; s.par=par; s.val=val; }
X(ctl) void ctl(int run,int rec,int sel,int solo){ if(run&&!E.run){ E.beat=0; E.restart=true; } E.run=run!=0; E.rec=rec!=0; E.want=sel&15; E.solo=solo; }
X(chain) void chain(int n){ E.chainN=std::min(32,n); if(E.run) E.restart=true; }
X(chainset) void chainset(int i,int v){ E.chain[i&31]=(uint8_t)v; }
X(play) void play(int t,float v,float n){ E.play(t,v,n); }
X(panic) void panic(){ E.panic(); }
X(recn) int recn(){ return E.ringW-E.ringR; }
X(recpop) int recpop(){ int r=E.ringR; int v=(int)(uint32_t)E.ring[(size_t)(r&63)]; E.ringR=r+1; return v; }
X(sbuf) float* sbuf(int n,float sr){ U=std::make_shared<Sample>(); U->sr=sr; U->d.assign((size_t)n,0.f); return U->d.data(); }
X(sset) void sset(int t){ E.v[t%12].on=false; E.v[t%12].cur=nullptr; E.v[t%12].user=U; U=nullptr; }
X(bankptr) const float* bankptr(int i){ return i<2?nullptr:bank().s[(size_t)i]->d.data(); }
X(banklen) int banklen(int i){ return i<2?0:(int)bank().s[(size_t)i]->d.size(); }
X(meters) float* meters(){ for(int i=0;i<13;++i) Mt[i]=(float)E.curStep[i]; for(int i=0;i<12;++i){ Mt[13+i]=E.level[i]; Mt[25+i]=(float)(E.hits[i]&0xffff); } Mt[37]=(float)E.curPat; Mt[38]=E.gr; Mt[39]=E.peak; Mt[40]=(float)E.bpm; Mt[41]=E.run; Mt[42]=(float)std::fmod(E.beat,64.0); Mt[43]=(float)E.chainAt; int a=0; for(auto& v:E.v) a+=v.on; Mt[44]=(float)a; return Mt; }
