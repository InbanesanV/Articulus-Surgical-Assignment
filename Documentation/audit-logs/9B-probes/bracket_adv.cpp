// Phase 9B: does [inner, outer] always bracket the user radius? Not production code.
#include "CircleRasterizer.h"
#include <cstdio>
#include <random>
#include <cmath>
int main(){ std::mt19937_64 g(8); std::uniform_real_distribution<double> c(-2,22), r(0,1);
  for(double rmax: {0.5,1.0,2.0,5.0,15.0}){ long n=0,out=0; double worst=0; Circle ex{}; bool have=false;
    for(int t=0;t<200000;++t){ Circle k{{c(g),c(g)},r(g)*rmax}; auto res=rasterizeCircle(k); if(!res->bounds) continue; ++n; double lo=res->bounds->inner, hi=res->bounds->outer;
      if(k.radius<lo||k.radius>hi){ ++out; double gap=std::max(lo-k.radius,k.radius-hi); if(gap>worst){worst=gap;ex=k;have=true;} } }
    printf("radius<=%-5g: %6ld circles with highlights, %6ld (%.2f%%) have r outside [inner,outer]; largest gap %.4f",rmax,n,out,100.0*out/std::max(1L,n),worst);
    if(have) printf("  e.g. center (%.6f,%.6f) r=%.6f",ex.center.x,ex.center.y,ex.radius); puts(""); }
  Circle k{{10.3,10.2},0.1}; auto res=rasterizeCircle(k); printf("r=0.1 at (10.3,10.2): cells=%zu inner=%.9f outer=%.9f\n",res->highlighted.count(),res->bounds->inner,res->bounds->outer);
  return 0; }
