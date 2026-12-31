// Builds Web/presets.json from Tools/presets.txt: every hand-written archetype is varied inside
// its ranges, then each preset is rendered, checked and level matched.
#include "../Engine/knurr.h"
#include <cstdio>
#include <string>
#include <vector>
#include <set>
#include <fstream>
#include <sstream>
#include <cmath>
using namespace knurr; using S=std::string; using VS=std::vector<S>;
static VS split(const S& s,char c){ VS v; std::stringstream q(s); S t; while(std::getline(q,t,c)) v.push_back(t); return v; }
static int idx(const S& id){ for(int i=0;i<NP;i++) if(id==defs[i].id) return i; fprintf(stderr,"unknown %s\n",id.c_str()); exit(1); }
static float pick(int k,const S& v,Rng& r){ if(v.find('/')!=S::npos){ VS o=split(v,'/'); return std::stof(o[r.n((int)o.size())]); }
  size_t d=v.find('-',1); if(d==S::npos) return std::stof(v); float a=std::stof(v.substr(0,d)),b=std::stof(v.substr(d+1)); return defs[k].kind==LOG? a*powf(b/a,r.f()) : r.r(a,b); }
struct Arch{ VS styles,par; }; struct Cat{ S name; float b0,b1; VS sc,a,n; std::vector<Arch> ar; };
struct M{ float rms,peak,loud,bright; bool bad; };
static Engine* E; static std::vector<float> L,R;
static M render(const float* p,const unsigned* st){ const int sr=32000; Engine& e=*E; for(int i=0;i<NP;i++)e.p[i]=p[i]; e.p[PLAY]=1; e.p[MODE]=0; memcpy(e.steps,st,sizeof e.steps); e.prepare(sr); e.rng.s=1; Transport t; int n=(int)(60/p[TEMPO]*8*sr); L.assign(n,0);R.assign(n,0); for(int i=0;i<n;i+=256) e.process(&L[i],&R[i],n-i<256?n-i:256,t);
  M m{0,0,0,0,false}; double s=0,h=0,g=0; float lp=0,l2=0; std::vector<double> w; double acc=0; int c=0; for(int i=0;i<n;i++){ float x=0.5f*(L[i]+R[i]); if(!std::isfinite(x))m.bad=true; float a=fmaxf(fabsf(L[i]),fabsf(R[i])); if(a>m.peak)m.peak=a; s+=x*x; lp+=(x-lp)*0.05f; float hp=x-lp; h+=hp*hp; l2+=(x-l2)*0.012f; float z=x-l2; double q=0.35*x*x+z*z; acc+=q; g+=q; if(++c==3200){ w.push_back(acc/c); acc=0;c=0; } }
  m.rms=(float)sqrt(s/n); double mx=0; for(double v:w) if(v>mx)mx=v; double sm=0;int k=0; for(double v:w) if(v>mx*0.05){sm+=v;k++;} m.loud=(float)(10*log10(sm/(k?k:1)+1e-12)); m.bright=(float)(h/(s+1e-12)); return m; }
int main(int c,char** v){ if(c<3) return 1; E=new Engine(); std::ifstream f(v[1]); S line; std::vector<Cat> cats;
  while(std::getline(f,line)){ if(line.empty()||line[0]=='#')continue; if(line[0]=='@'){ VS q=split(line.substr(1),'|'); VS b=split(q[1],'-'); cats.push_back({q[0],std::stof(b[0]),std::stof(b[1]),split(q[2],'/'),split(q[3],','),split(q[4],','),{}}); } else { size_t k=line.find(':'); cats.back().ar.push_back({split(line.substr(0,k),'/'),split(line.substr(k+1),',')}); } }
  FILE* o=fopen(v[2],"w"); fprintf(o,"{\"app\":\"KNURR\",\"version\":1,\"presets\":[\n"); std::set<S> names; int total=0,rer=0; float lo=99,hi=-99,pk=0; unsigned seed=20261;
  for(auto& C:cats) for(int k=0;k<64;k++){ S name=C.a[(k+k/8)%8]+" "+C.n[k/8]; while(!names.insert(name).second) name+=" II";
    auto& A=C.ar[k%C.ar.size()]; float p[NP]; unsigned st[32]; M m; int tries=0;
    for(;;tries++){ Rng r; r.s=hash(++seed); for(int i=0;i<NP;i++)p[i]=defs[i].def; for(auto& q:A.par){ size_t sp=q.find(' '); int i=idx(q.substr(0,sp)); p[i]=pick(i,q.substr(sp+1),r); }
      p[TEMPO]=roundf(r.r(C.b0,C.b1)); p[SCALE]=std::stof(C.sc[r.n((int)C.sc.size())]); p[ROOT]=(float)r.n(12); int style=std::stoi(A.styles[r.n((int)A.styles.size())]); p[LENGTH]=r.chance(0.55f)?32:16; if(style==1&&r.chance(.2f))p[LENGTH]=r.chance(.5f)?12:15;
      if(style==7&&C.name=="Dub") p[GLIDE]=r.r(50,120); generatePattern(seed*31,style,(int)p[SCALE],r.r(.25f,.85f),(int)p[LENGTH],st);
      m=render(p,st); int on=0; for(int i=0;i<(int)p[LENGTH];i++) on+=st[i]&1; bool ok=!m.bad&&m.rms>0.02f&&on>=(int)p[LENGTH]/8; if(ok||tries>30) break; rer++; }
    for(int i=0;i<3;i++){ float want=-17.f-m.loud; p[LEVEL]=clampf(p[LEVEL]+want,-24,12); m=render(p,st); if(m.peak>0.93f&&want>0){ p[LEVEL]-=1.5f; m=render(p,st); } }
    if(m.loud<lo)lo=m.loud; if(m.loud>hi)hi=m.loud; if(m.peak>pk)pk=m.peak; if(m.loud<-20||m.bad) fprintf(stderr,"check %s / %s loud %.1f peak %.2f\n",C.name.c_str(),name.c_str(),m.loud,m.peak);
    fprintf(o,"%s{\"n\":\"%s\",\"c\":\"%s\",\"p\":[",total?",\n":"",name.c_str(),C.name.c_str()); for(int i=0;i<=TEMPO;i++) fprintf(o,i?",%.4g":"%.4g",p[i]); fprintf(o,"],\"s\":["); for(int i=0;i<32;i++) fprintf(o,i?",%u":"%u",st[i]); fprintf(o,"]}"); total++; }
  fprintf(o,"\n]}\n"); fclose(o); printf("%d presets, %d unique names, rerolled %d, loudness %.1f..%.1f dB, max peak %.3f\n",total,(int)names.size(),rer,lo,hi,pk); }
