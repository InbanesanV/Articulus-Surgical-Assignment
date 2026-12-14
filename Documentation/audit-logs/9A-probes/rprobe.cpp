// Independent long-double oracle for rasterizeCircle (review probe, not production code).
#include "CircleRasterizer.h"
#include <cstdio>
#include <cmath>
#include <random>
using LD=long double;
int main(){
  std::mt19937_64 g(12345);
  std::uniform_real_distribution<double> cx(-3,23), rr(0,30);
  long mism=0, ties=0, total=0, boundsBad=0; double maxBoundErr=0;
  for(int n=0;n<300000;++n){
    Circle c{{cx(g),cx(g)}, rr(g)};
    if(n%3==0){ c.center={std::round(c.center.x*2)/2,std::round(c.center.y*2)/2}; c.radius=std::round(c.radius*2)/2; } // tie-heavy
    auto res=rasterizeCircle(c); if(!res){puts("null");return 1;}
    LD mn=1e30L,mx=-1; bool any=false;
    for(int i=0;i<400;++i){
      int col=i%20,row=i/20;
      LD dx0 = std::fabs((LD)c.center.x-col)-0.5L, dy0=std::fabs((LD)c.center.y-row)-0.5L;
      LD nx = dx0>0?dx0:0, ny=dy0>0?dy0:0;
      LD fx = std::fabs((LD)c.center.x-col)+0.5L, fy=std::fabs((LD)c.center.y-row)+0.5L;
      LD near=sqrtl(nx*nx+ny*ny), far=sqrtl(fx*fx+fy*fy);
      bool exp = near<=c.radius && c.radius<=far;
      bool amb = fabsl(near-c.radius)<1e-12L || fabsl(far-c.radius)<1e-12L;
      bool got=res->highlighted[i];
      ++total;
      if(exp!=got){ if(amb) ++ties; else {++mism; if(mism<5) printf("MISMATCH n=%d cell %d c=(%.17g,%.17g) r=%.17g near=%Lg far=%Lg got=%d\n",n,i,c.center.x,c.center.y,c.radius,near,far,got);} }
      if(got){ LD d=sqrtl(((LD)c.center.x-col)*((LD)c.center.x-col)+((LD)c.center.y-row)*((LD)c.center.y-row)); any=true; if(d<mn)mn=d; if(d>mx)mx=d; }
    }
    if(res->bounds!=std::nullopt){ if(!any) ++boundsBad; else { maxBoundErr=std::max(maxBoundErr,(double)fabsl(res->bounds->inner-mn)); maxBoundErr=std::max(maxBoundErr,(double)fabsl(res->bounds->outer-mx)); } }
    else if(any) ++boundsBad;
  }
  printf("cells=%ld mismatches=%ld ambiguous(|near-r|<1e-12)=%ld boundsBad=%ld maxBoundErr=%g\n",total,mism,ties,boundsBad,maxBoundErr);
}
