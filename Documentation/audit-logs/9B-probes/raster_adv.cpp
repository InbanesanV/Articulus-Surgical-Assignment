// Phase 9B adversarial probe for rasterizeCircle. Not production code.
// Exact oracle: centers and radii are multiples of 2^-K, so every squared quantity is an exact int64.
#include "CircleRasterizer.h"
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>
#include <cstring>
#include <algorithm>
typedef long long i64;
static int fails=0;
#define CHECK(c,...) do{ if(!(c)){ ++fails; if(fails<=25){ printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } }while(0)

// scaled-integer description of a circle: value = n / 2^K
struct IC { i64 cx, cy, r; int K; };
static double dv(i64 n,int K){ return std::ldexp((double)n,-K); }
// cell (col,row): scale S=2^(K+1); edges at S*col +- 2^K
static void nearFar(const IC&c,int col,int row,i64&near2,i64&far2){
  const i64 half=(i64)1<<c.K, S=(i64)2<<c.K;           // unit = S, half-cell = half
  auto axis=[&](i64 v,int g,i64&n,i64&f){ i64 d=llabs(2*v-2*(i64)g*S/2*1); (void)d; };
  (void)axis;
  i64 dx=llabs(2*c.cx-2*col*half*1);                      // |cx - col| scaled by 2^(K) *2 ... (use common scale 2^(K+1))
  i64 dy=llabs(2*c.cy-2*row*half*1);
  // cx is n/2^K; col is col*2^K/2^K. In 2^(K+1) units: |cx-col| = |2cx-2col*2^K|/2^(K+1); half-cell = 2^K.
  i64 nx=std::max<i64>(0,dx-half), ny=std::max<i64>(0,dy-half);
  i64 fx=dx+half, fy=dy+half;
  near2=nx*nx+ny*ny; far2=fx*fx+fy*fy;
}
static bool expectIn(const IC&c,int col,int row){ i64 n2,f2; nearFar(c,col,row,n2,f2); i64 r=2*c.r; return n2<=r*r && r*r<=f2; }

int main(){
  // ---- A. exact tie sweep (K=0..6): all centers and radii on the dyadic lattice, vs integer oracle
  long cells=0, tieCells=0;
  for(int K=0;K<=6;++K){
    std::mt19937_64 g(100+K);
    for(int t=0;t<20000;++t){
      IC c{ (i64)(g()%(26<<K))-(3<<K), (i64)(g()%(26<<K))-(3<<K), (i64)(g()%(30<<K)), K };
      Circle C{{dv(c.cx,K),dv(c.cy,K)},dv(c.r,K)};
      auto res=rasterizeCircle(C); CHECK(res.has_value(),"null result K=%d",K); if(!res) continue;
      double minD=1e300,maxD=-1; bool any=false;
      for(int i=0;i<400;++i){
        int col=i%20,row=i/20; bool e=expectIn(c,col,row); bool got=res->highlighted[i]; ++cells;
        i64 n2,f2; nearFar(c,col,row,n2,f2); i64 r2=4*c.r*c.r; if(n2==r2||f2==r2) ++tieCells;
        CHECK(e==got,"tie sweep K=%d c=(%g,%g) r=%g cell %d expected %d got %d",K,C.center.x,C.center.y,C.radius,i,e,got);
        if(got){ double d=std::hypot(C.center.x-col,C.center.y-row); any=true; minD=std::min(minD,d); maxD=std::max(maxD,d);}        
      }
      if(any){ CHECK(res->bounds.has_value(),"bounds missing"); if(res->bounds){
          CHECK(res->bounds->inner==minD && res->bounds->outer==maxD || (std::fabs(res->bounds->inner-minD)<=1e-15*std::max(1.0,minD)&&std::fabs(res->bounds->outer-maxD)<=1e-15*std::max(1.0,maxD)),
                "bounds K=%d got [%.17g,%.17g] want [%.17g,%.17g]",K,res->bounds->inner,res->bounds->outer,minD,maxD);
          CHECK(res->bounds->inner<=res->bounds->outer,"inner>outer"); } }
      else CHECK(!res->bounds.has_value(),"bounds without points");
    }
  }
  printf("A exact-lattice sweep: %ld cell decisions, %ld exact ties\n",cells,tieCells);

  // ---- B. one-ulp perturbation around exact ties; centers and radii on the half-integer lattice
  long ulpChecks=0; int ulpBad=0;
  for(int cx2=-4;cx2<=44;++cx2)for(int cy2=-4;cy2<=44;++cy2){
    for(int r2=1;r2<=40;++r2){ Circle C{{cx2/2.0,cy2/2.0},r2/2.0};
      auto lo=rasterizeCircle({C.center,std::nextafter(C.radius,0.0)}), at=rasterizeCircle(C), hi=rasterizeCircle({C.center,std::nextafter(C.radius,1e300)});
      for(int i=0;i<400;++i){ int col=i%20,row=i/20; i64 dx=llabs((i64)cx2-2*col),dy=llabs((i64)cy2-2*row);
        i64 nx=std::max<i64>(0,dx-1), ny=std::max<i64>(0,dy-1), fx=dx+1, fy=dy+1;
        i64 n2=nx*nx+ny*ny, f2=fx*fx+fy*fy, rr=(i64)r2*r2;
        if(n2==rr){ ++ulpChecks; if(!(at->highlighted[i]&&!lo->highlighted[i])){ ++ulpBad; CHECK(false,"near-tie ulp c2=(%d,%d) r2=%d cell %d at=%d below=%d",cx2,cy2,r2,i,(int)at->highlighted[i],(int)lo->highlighted[i]); } }
        if(f2==rr){ ++ulpChecks; if(!(at->highlighted[i]&&!hi->highlighted[i])){ ++ulpBad; CHECK(false,"far-tie ulp c2=(%d,%d) r2=%d cell %d at=%d above=%d",cx2,cy2,r2,i,(int)at->highlighted[i],(int)hi->highlighted[i]); } }
      } } }
  printf("B ulp-around-tie: %ld exact ties checked, %d bad\n",ulpChecks,ulpBad);
  // ---- C. reflection/transposition symmetry on exact lattice (K=8): mirror about grid center must mirror mask
  long symBad=0,symN=0; { std::mt19937_64 g(5); for(int t=0;t<30000;++t){ double cx=(double)(i64)(g()%(26<<8)-(3<<8))/256, cy=(double)(i64)(g()%(26<<8)-(3<<8))/256, r=(double)(i64)(g()%(30<<8))/256;
      auto a=rasterizeCircle({{cx,cy},r}), m=rasterizeCircle({{19-cx,cy},r}), tr=rasterizeCircle({{cy,cx},r});
      for(int i=0;i<400;++i){ int col=i%20,row=i/20; ++symN; if(a->highlighted[i]!=m->highlighted[row*20+(19-col)]) ++symBad; if(a->highlighted[i]!=tr->highlighted[col*20+row]) ++symBad; }
      if(a->bounds&&m->bounds&&tr->bounds){ if(a->bounds->inner!=m->bounds->inner||a->bounds->outer!=m->bounds->outer||a->bounds->inner!=tr->bounds->inner) ++symBad; } } }
  printf("C mirror/transpose symmetry: %ld cell pairs, %ld mismatches\n",symN,symBad); CHECK(symBad==0,"symmetry");

  // ---- D. extreme magnitudes: must not crash, must be internally consistent
  struct E{const char*n;double x,y,r;} ex[]={ {"r=0 at cell corner",2.5,3.5,0},{"r=0 at -0.0",-0.0,-0.0,0},{"r=denorm",10,10,4.9e-324},{"r=DBL_MAX",10,10,1.7976931348623157e308},
    {"center 1e15",1e15,1e15,1e15},{"center -1e300 r 1e300",-1e300,5,1e300},{"center DBL_MAX r DBL_MAX",1.7976931348623157e308,0,1.7976931348623157e308},
    {"center denorm",5e-324,5e-324,3},{"r just below tangent to cell (9.5,10 r=.5-ulp)",10,10,std::nextafter(0.5,0.0)} ,{"enclose whole grid",9.5,9.5,20},{"circle outside grid",50,50,3},{"center on corner r=0.5",9.5,9.5,0.5}};
  for(auto&e:ex){ auto r=rasterizeCircle({{e.x,e.y},e.r}); if(!r){ printf("D %-48s -> nullopt\n",e.n); CHECK(false,"valid input rejected %s",e.n); continue; }
    bool okb = !r->bounds || (std::isfinite(r->bounds->inner)&&std::isfinite(r->bounds->outer)&&r->bounds->inner<=r->bounds->outer);
    printf("D %-48s -> %3zu cells bounds=%s%s\n",e.n,r->highlighted.count(), r->bounds?"yes":"none", okb?"":"  *** BAD BOUNDS"); CHECK(okb,"bad bounds %s",e.n);
    if(r->bounds&&r->highlighted.any()){ /* bounds must bracket the actual distances */ double lo=1e308,hi=0; for(int i=0;i<400;++i) if(r->highlighted[i]){ double d=std::hypot(e.x-(i%20),e.y-(i/20)); if(std::isfinite(d)){lo=std::min(lo,d);hi=std::max(hi,d);} }
      if(std::isfinite(lo)&&hi>0 && e.x<1e100) CHECK(std::fabs(r->bounds->inner-lo)<=1e-12*std::max(1.0,lo)&&std::fabs(r->bounds->outer-hi)<=1e-12*std::max(1.0,hi),"bounds mismatch %s [%g,%g] vs [%g,%g]",e.n,r->bounds->inner,r->bounds->outer,lo,hi); } }
  // invalid
  double nan=std::nan(""),inf=INFINITY;
  struct V{const char*n;Circle c;} bad[]={{"NaN x",{{nan,0},1}},{"inf y",{{0,inf},1}},{"NaN r",{{0,0},nan}},{"inf r",{{0,0},inf}},{"neg r",{{0,0},-1}},{"-0 r",{{1,1},-0.0}}};
  for(auto&b:bad){ auto r=rasterizeCircle(b.c); bool rej=!r; bool shouldRej=std::strcmp(b.n,"-0 r")!=0; printf("D invalid %-8s -> %s\n",b.n,rej?"rejected":"accepted"); CHECK(rej==shouldRej,"invalid-input handling %s",b.n); }

  printf("\nraster_adv: %d failures\n",fails); return fails?1:0;
}


