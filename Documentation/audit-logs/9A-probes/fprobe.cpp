// Independent reference for fitCircle (review probe, not production code).
#include "CircleFit.h"
#include <cstdio>
#include <cmath>
#include <random>
#include <vector>
#include <algorithm>
#include <chrono>
using LD=long double;
struct P{LD x,y;};
static LD cost(const std::vector<P>&p, LD cx, LD cy){
  LD s=0; std::vector<LD> d(p.size()); for(size_t i=0;i<p.size();++i){d[i]=sqrtl((p[i].x-cx)*(p[i].x-cx)+(p[i].y-cy)*(p[i].y-cy)); s+=d[i];}
  s/=p.size(); LD v=0; for(LD x:d) v+=(x-s)*(x-s); return v/p.size();
}
static LD refine(const std::vector<P>&p, LD cx, LD cy){
  LD step=0.5L; LD c=cost(p,cx,cy);
  int it=0; while(step>1e-13L && it++<4000){ bool imp=false;
    for(int k=0;k<8;++k){ LD a=k*0.785398163397448309L; LD nx=cx+step*cosl(a), ny=cy+step*sinl(a); LD nc=cost(p,nx,ny); if(nc<c){c=nc;cx=nx;cy=ny;imp=true;} }
    if(!imp) step*=0.5L; }
  return c;
}
static LD refRms(const std::vector<P>&p){
  struct C{LD c,x,y;}; std::vector<C> g;
  const int N=140; const LD lo=-60, hi=80; 
  std::vector<LD> grid((N+1)*(N+1));
  for(int i=0;i<=N;++i)for(int j=0;j<=N;++j){ grid[i*(N+1)+j]=cost(p,lo+(hi-lo)*i/N,lo+(hi-lo)*j/N); }
  for(int i=1;i<N;++i)for(int j=1;j<N;++j){ LD v=grid[i*(N+1)+j]; bool m=true; for(int a=-1;a<=1&&m;++a)for(int b=-1;b<=1;++b){ if((a||b)&&grid[(i+a)*(N+1)+j+b]<v){m=false;break;} } if(m) g.push_back({v,lo+(hi-lo)*i/N,lo+(hi-lo)*j/N}); }
  std::sort(g.begin(),g.end(),[](const C&a,const C&b){return a.c<b.c;});
  LD best=1e30L; for(size_t k=0;k<g.size()&&k<12;++k) best=std::min(best,refine(p,g[k].x,g[k].y));
  return sqrtl(best);
}
int main(int argc,char**argv){
  setvbuf(stdout,nullptr,_IONBF,0); int trials = argc>1? atoi(argv[1]):2000;
  std::mt19937_64 g(777);
  long worse=0, errs=0, errsNonCollinear=0, n=0; double worstRel=0; double tFit=0;
  for(int t=0;t<trials;++t){
    std::vector<Point2D> pts; std::vector<P> ref;
    int mode=t%3; int size=3+g()%20;
    std::vector<int> idx;
    if(mode==0){ while((int)idx.size()<size){int i=g()%400; if(std::find(idx.begin(),idx.end(),i)==idx.end()) idx.push_back(i);} }
    else { // points near a random circle (arcs, shallow arcs)
      std::uniform_real_distribution<double> u(0,1);
      double R = mode==1? 2+u(g)*8 : 10+u(g)*60; double a0=u(g)*6.28, span= mode==1? 6.28 : 0.3+u(g)*1.5; double ccx=9.5+(u(g)-.5)*10, ccy=9.5+(u(g)-.5)*10;
      int tries=0; while((int)idx.size()<size && tries++<5000){ double a=a0+span*u(g); int c=(int)std::lround(ccx+R*cos(a)), r=(int)std::lround(ccy+R*sin(a)); if(c<0||c>19||r<0||r>19) continue; int i=r*20+c; if(std::find(idx.begin(),idx.end(),i)==idx.end()) idx.push_back(i);} 
      if(idx.size()<3) continue; }
    for(int i:idx){ pts.push_back({(double)(i%20),(double)(i/20)}); ref.push_back({(LD)(i%20),(LD)(i/20)}); }
    // collinear?
    bool col=true; for(size_t k=2;k<pts.size();++k){ double cr=(pts[1].x-pts[0].x)*(pts[k].y-pts[0].y)-(pts[1].y-pts[0].y)*(pts[k].x-pts[0].x); if(cr!=0){col=false;break;} }
    auto t0=std::chrono::steady_clock::now();
    auto out=fitCircle(pts);
    tFit+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    ++n;
    const auto* r=std::get_if<FittingResult>(&out);
    if(!r){ ++errs; if(!col){++errsNonCollinear; if(errsNonCollinear<=8){printf("ERR(noncollinear) t=%d n=%zu err=%d pts:",t,pts.size(),(int)std::get<FitError>(out)); for(auto&q:pts)printf(" (%g,%g)",q.x,q.y); puts("");}} continue; }
    LD rr=refRms(ref);
    if(r->radialRms > rr*(1+1e-6L)+1e-9L){ ++worse; double rel=(double)((r->radialRms-rr)/std::max(rr,(LD)1e-9L)); worstRel=std::max(worstRel,rel); if(worse<=8){printf("WORSE t=%d n=%zu fit=%.9g ref=%.9Lg pts:",t,pts.size(),r->radialRms,rr); for(auto&q:pts)printf(" (%g,%g)",q.x,q.y); puts("");} }
  }
  printf("sets=%ld fitWorseThanRef=%ld worstRel=%g errors=%ld (noncollinear=%ld) avgFit=%.1f us\n",n,worse,worstRel,errs,errsNonCollinear,1e6*tFit/n);
}
