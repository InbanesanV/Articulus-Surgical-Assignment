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
  while(step>1e-13L){ bool imp=false;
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
static void chk(const char*name,std::vector<std::pair<int,int>> v){
  std::vector<P> p; for(auto&a:v)p.push_back({(LD)a.first,(LD)a.second});
  LD mx=0,my=0; for(auto&q:p){mx+=q.x;my+=q.y;} mx/=p.size(); my/=p.size();
  LD sxx=0,sxy=0,syy=0; for(auto&q:p){sxx+=(q.x-mx)*(q.x-mx);sxy+=(q.x-mx)*(q.y-my);syy+=(q.y-my)*(q.y-my);}
  LD lam=((sxx+syy)-sqrtl((sxx-syy)*(sxx-syy)+4*sxy*sxy))/2; LD lineRms=sqrtl(lam/p.size());
  // large-radius probe: best center far above/below on the symmetry axis, scan
  LD best=1e30L,bx=0,by=0; for(int s=-1;s<=1;s+=2)for(LD R=2;R<1e6L;R*=1.15L){ LD c=my+s*R; LD d=refine(p,mx,c); if(d<best){best=d;by=c;} }
  printf("%-26s lineRms=%.9Lg  refBox=%.9Lg  best far-circle rms=%.9Lg (center y=%.5Lg)\n",name,lineRms,refRms(p),sqrtl(best),by);
}
int main_old(){
  chk("zigzag6",{{0,0},{1,1},{2,0},{3,1},{4,0},{5,1}});
  std::vector<std::pair<int,int>> two; for(int i=0;i<20;++i){two.push_back({i,0});two.push_back({i,1});}
  chk("2 rows",two);
}
int main(){
  chk("4pt (18,10)(16,13)(13,11)(4,15)",{{18,10},{16,13},{13,11},{4,15}});
  std::vector<Point2D> q={{18,10},{16,13},{13,11},{4,15}}; auto o=fitCircle(q);
  if(auto*r=std::get_if<FittingResult>(&o)) printf("fit OK c=(%g,%g) R=%g rms=%g\n",r->circle.center.x,r->circle.center.y,r->circle.radius,r->radialRms); else printf("fit ERR %d\n",(int)std::get<FitError>(o));
}
