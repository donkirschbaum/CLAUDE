// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
using namespace fw; static Engine E; static float A[2048],B[2048],M[16]; static std::shared_ptr<SampleData> S;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr){ E.prepare(sr); }
X(params) float* params(){ return E.p; }
X(outl) float* outl(){ return A; }
X(outr) float* outr(){ return B; }
X(run) void run(int n){ E.process(A,B,n); }
X(bpm) void bpm(float b){ E.bpm=b; }
X(pset) void pset(int i,int k,int v){ E.pats[(size_t)(i&7)].n[(size_t)(k&127)]=(uint32_t)v; }
X(pcount) void pcount(int i,int c){ E.pats[(size_t)(i&7)].c=std::max(0,std::min(128,c)); }
X(ctl) void ctl(int run,int rec,int sel,int chain){ if(run&&!E.run) E.restart=true; E.run=run!=0; E.rec=rec!=0; E.want=sel&7; E.chain=chain&255; }
X(recn) int recn(){ return E.ringW-E.ringR; }
X(recpop) int recpop(){ int r=E.ringR; int v=(int)(uint32_t)E.ring[(size_t)(r&63)]; E.ringR=r+1; return v; }
X(note) void note(int n,float v){ if(v>0) E.noteOn(n&127,v); else E.noteOff(n&127); }
X(bend) void bend(float b){ E.bend=b; }
X(wheel) void wheel(float w){ E.wheel=w; }
X(pedal) void pedal(int on){ E.sustain(on!=0); }
X(panic) void panic(){ E.run=false; E.rec=false; E.allOff(); E.panic(); }
X(tape) void tape(int play,int rec,int arm){ if(!E.tape.cap&&(play||rec)) E.tape.allocate((int)(E.sr*64)); if(play&&!E.tape.play&&E.held.empty()) E.beat=0; E.tape.arm=arm&3; E.tape.play=play!=0; E.tape.rec=rec!=0; }
X(tclear) void tclear(int i){ E.tape.wantClear[i&3]=true; }
X(tlen) int tlen(){ return E.tape.empty()?0:E.tape.len; }
X(tdata) float* tdata(int i){ return E.tape.d[i&3].data(); }
X(sbuf) float* sbuf(int n,float sr){ S=std::make_shared<SampleData>(); S->sr=sr; S->d.assign((size_t)n,0.f); return S->d.data(); }
X(sset) void sset(){ E.panic(); E.sample=S?S:builtinSample(); S=nullptr; }
X(meters) float* meters(){ M[0]=(float)E.curStep; M[1]=(float)E.active; M[2]=E.tape.shown; M[3]=E.tape.play; M[4]=E.tape.rec; M[5]=(float)E.tape.arm; int f=0; for(int i=0;i<4;++i) if(E.tape.filled[i]) f|=1<<i; M[6]=(float)f; M[7]=E.bpm; M[8]=(float)E.curPat; M[10]=E.run; M[11]=E.waitHost; M[9]=(float)std::fmod(E.beat,64.0); return M; }
