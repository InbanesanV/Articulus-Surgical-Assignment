#include "CircleFit.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <random>
#include <algorithm>
using LD=long double;
int main(){
  std::mt19937_64 g(99);
  long total=0, errs=0, bad=0, colErr=0, colOk=0; double worst=0; double maxRms=0;
  auto test=[&](int a,int b,int c){
    Point2D p[3]={{(double)(a%20),(double)(a/20)},{(double)(b%20),(double)(b/20)},{(double)(c%20),(double)(c/20)}};
    long cr=(long)((p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[1].y-p[0].y)*(p[2].x-p[0].x));
    auto out=fitCircle({p[0],p[1],p[2]}); ++total;
    const auto*r=std::get_if<FittingResult>(&out);
    if(cr==0){ if(r) ++colOk; else ++colErr; return; }
    if(!r){ ++errs; if(errs<=5) printf("ERR triple (%g,%g)(%g,%g)(%g,%g) cross=%ld err=%d\n",p[0].x,p[0].y,p[1].x,p[1].y,p[2].x,p[2].y,cr,(int)std::get<FitError>(out)); return; }
    LD ax=p[0].x,ay=p[0].y,bx=p[1].x,by=p[1].y,cx=p[2].x,cy=p[2].y;
    LD d=2*(ax*(by-cy)+bx*(cy-ay)+cx*(ay-by));
    LD ux=((ax*ax+ay*ay)*(by-cy)+(bx*bx+by*by)*(cy-ay)+(cx*cx+cy*cy)*(ay-by))/d;
    LD uy=((ax*ax+ay*ay)*(cx-bx)+(bx*bx+by*by)*(ax-cx)+(cx*cx+cy*cy)*(bx-ax))/d;
    LD R=sqrtl((ax-ux)*(ax-ux)+(ay-uy)*(ay-uy));
    double e=(double)std::max({fabsl(r->circle.center.x-ux),fabsl(r->circle.center.y-uy),fabsl(r->circle.radius-R)})/(double)R;
    worst=std::max(worst,e); maxRms=std::max(maxRms,r->radialRms/(double)R); if(e>1e-9) ++bad;
  };
  // smallest |cross| non-collinear triples + random
  struct T{long c;int a,b,cc;}; std::vector<T> v;
  for(int k=0;k<4000000;++k){ int a=g()%400,b=g()%400,c=g()%400; if(a==b||b==c||a==c) continue; long cr=labs((long)(((b%20)-(a%20))*((c/20)-(a/20))-((b/20)-(a/20))*((c%20)-(a%20)))); if(cr==0){ if(v.size()<100000||k%50==0) test(a,b,c); continue;} if(cr<=2) v.push_back({cr,a,b,c}); else if(k%40==0) test(a,b,c); }
  for(auto&t:v) test(t.a,t.b,t.cc);
  printf("triples=%ld noncollinear errors=%ld relErr>1e-9: %ld worstRel=%.3g maxRms/R=%.3g | collinear: rejected=%ld accepted=%ld (nearly-collinear |cross|<=2 tested=%zu)\n",total,errs,bad,worst,maxRms,colErr,colOk,v.size());
}
