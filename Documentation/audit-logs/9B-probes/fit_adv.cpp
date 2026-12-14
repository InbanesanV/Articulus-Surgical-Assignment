// Phase 9B adversarial probe for fitCircle. Not production code. Public API only.
#include "CircleFit.h"
#include <cstdio>
#include <cmath>
#include <random>
#include <vector>
#include <algorithm>
#include <cstring>
typedef std::vector<Point2D> V;
static int fails=0;
#define CHECK(c,...) do{ if(!(c)){ ++fails; if(fails<=60){ printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } }while(0)
static const char* en(FitError e){ static const char*n[]={"InsufficientDistinctPoints","NonFiniteInput","DegenerateGeometry","NumericalRange","NoConvergence","BestFitIsLine"}; return n[(int)e]; }
struct R{ bool ok; Circle c; double rms; FitError err; };
static R fit(const V&p){ auto o=fitCircle(p); R r{}; if(auto*f=std::get_if<FittingResult>(&o)){ r.ok=true; r.c=f->circle; r.rms=f->radialRms; } else { r.ok=false; r.err=std::get<FitError>(o);} return r; }
// two-pass radial rms about a center, radius = mean distance (independent of the fitter)
static double rmsAt(const V&p, Point2D c, double* meanR=nullptr){ double m=0; std::vector<double> d(p.size()); for(size_t i=0;i<p.size();++i){ d[i]=std::hypot(p[i].x-c.x,p[i].y-c.y); m+=d[i]; } m/=p.size(); double s=0; for(double x:d) s+=(x-m)*(x-m); if(meanR)*meanR=m; return std::sqrt(s/p.size()); }
static double localMin(const V&p, Point2D c, double step, int cap=3000){ double f=rmsAt(p,c); for(int it=0;it<cap&&step>1e-12;++it){ bool imp=false; for(int k=0;k<8;++k){ double a=k*0.7853981633974483; Point2D n{c.x+step*std::cos(a),c.y+step*std::sin(a)}; double g=rmsAt(p,n); if(g<f){f=g;c=n;imp=true;} } if(!imp) step*=0.5; } return f; }
static V grid(std::initializer_list<int> idx){ V v; for(int i:idx) v.push_back({(double)(i%20),(double)(i/20)}); return v; }
static V base17(){ return V{{10,1},{4,3},{9,4},{16,5},{12,7},{19,7},{14,8},{16,8},{9,9},{3,10},{19,10},{6,11},{12,11},{1,13},{11,13},{1,16},{9,16}}; }
static V base13(){ V v=base17(); v.resize(13); return v; }
static V base5(){ return V{{16,0},{7,5},{7,9},{12,11},{2,15}}; }
static double relerr(double a,double b){ return std::fabs(a-b)/std::max(1e-300,std::fabs(b)); }

int main(){
  // F1 translation by exact integer T: the true answer is the translated circle
  printf("F1 translation (integer shifts are exact; error = algorithm only)\n");
  for(auto& nb: std::vector<std::pair<const char*,V>>{{"17pt",base17()},{"13pt",base13()},{"5pt",base5()}}){
    R b=fit(nb.second); if(!b.ok){ printf("  base %s failed\n",nb.first); ++fails; continue; }
    for(double T: {1e3,1e6,1e9,1e12,1e15}){ V q=nb.second; for(auto&p:q){p.x+=T;p.y+=T;} R t=fit(q);
      if(!t.ok){ printf("  %s T=%g -> %s\n",nb.first,T,en(t.err)); continue; }
      double ec=std::max(std::fabs(t.c.center.x-T-b.c.center.x),std::fabs(t.c.center.y-T-b.c.center.y)), er=std::fabs(t.c.radius-b.c.radius);
      printf("  %-5s T=%-6g center err %.3g  radius err %.3g  rms err %.3g\n",nb.first,T,ec,er,std::fabs(t.rms-b.rms));
      if(T<=1e9) CHECK(ec<1e-5&&er<1e-5,"translation invariance %s T=%g ec=%g er=%g",nb.first,T,ec,er); } }
  // F2 scale invariance by exact powers of two
  printf("F2 scale by powers of two\n");
  for(auto& nb: std::vector<std::pair<const char*,V>>{{"17pt",base17()},{"5pt",base5()}}){ R b=fit(nb.second);
    for(int k: {-1000,-300,-40,40,300,1000}){ V q=nb.second; for(auto&p:q){p.x=std::ldexp(p.x,k);p.y=std::ldexp(p.y,k);} R t=fit(q);
      if(!t.ok){ printf("  %s 2^%d -> %s\n",nb.first,k,en(t.err)); CHECK(false,"scale %s 2^%d rejected (%s)",nb.first,k,en(t.err)); continue; }
      double ec=std::max(std::fabs(std::ldexp(t.c.center.x,-k)-b.c.center.x),std::fabs(std::ldexp(t.c.center.y,-k)-b.c.center.y)), er=std::fabs(std::ldexp(t.c.radius,-k)-b.c.radius);
      printf("  %-5s 2^%-5d center err %.3g radius err %.3g\n",nb.first,k,ec,er); CHECK(ec<1e-9&&er<1e-9,"scale invariance %s 2^%d",nb.first,k); } }
  // F3 exact 90-degree rotation, reflection, permutation, duplication
  printf("F3 rotation/reflection/permutation/duplication\n");
  { V s=base17(); R b=fit(s); V r=s; for(auto&p:r){ double x=p.x; p.x=-p.y; p.y=x; } R t=fit(r);
    CHECK(t.ok&&std::fabs(t.c.radius-b.c.radius)<1e-9&&std::fabs(t.c.center.x+b.c.center.y)<1e-9&&std::fabs(t.c.center.y-b.c.center.x)<1e-9,"rot90 invariance");
    V m=s; for(auto&p:m) p.x=-p.x; R u=fit(m); CHECK(u.ok&&std::fabs(u.c.radius-b.c.radius)<1e-9&&std::fabs(u.c.center.x+b.c.center.x)<1e-9,"reflection invariance");
    std::mt19937_64 g(3); double worst=0; for(int k=0;k<200;++k){ V pm=s; std::shuffle(pm.begin(),pm.end(),g); R w=fit(pm); if(!w.ok){CHECK(false,"permutation failed");continue;} worst=std::max({worst,std::fabs(w.c.radius-b.c.radius),std::fabs(w.c.center.x-b.c.center.x)}); }
    printf("  17pt: 200 permutations, worst deviation %.3g\n",worst); CHECK(worst<1e-9,"permutation invariance %g",worst);
    V d=s; d.insert(d.end(),s.begin(),s.end()); R e=fit(d); CHECK(e.ok&&std::fabs(e.c.radius-b.c.radius)<1e-9,"duplicating every point changes the fit"); }
  // F6 exact cocircular lattice points (all lattice points on x^2+y^2=N), offset
  printf("F6 exact cocircular lattice sets\n");
  for(int N: {25,65,325,5525,1105*13}){ for(double off: {0.0,1e3,1e6}){ V q; int Rr=(int)std::floor(std::sqrt((double)N)); for(int x=-Rr;x<=Rr;++x)for(int y=-Rr;y<=Rr;++y) if(x*x+y*y==N) q.push_back({x+off,y+off});
      if(q.size()<3) continue; R t=fit(q); double R0=std::sqrt((double)N);
      if(!t.ok){ printf("  N=%d off=%g pts=%zu -> %s\n",N,off,q.size(),en(t.err)); CHECK(false,"exact circle rejected N=%d off=%g",N,off); continue; }
      double ec=std::max(std::fabs(t.c.center.x-off),std::fabs(t.c.center.y-off)), er=std::fabs(t.c.radius-R0);
      printf("  N=%-7d off=%-8g pts=%-4zu center err %.3g radius err %.3g rms %.3g\n",N,off,q.size(),ec,er,t.rms);
      CHECK(ec<=1e-9*std::max(1.0,off)+1e-9&&er<1e-9*R0&&t.rms<1e-9*R0,"exact lattice circle N=%d off=%g",N,off); } }
  // F8 near-singular: (-1,0)(0,h)(1,0) exact circle R=(1+h^2)/(2h); accept/reject boundary and accuracy under transforms
  printf("F8 near-singular sagitta sweep (three points, exact answer known)\n");
  auto sweep=[&](const char*label,double T,double S,double ang){ double accept=0; double cs=std::cos(ang),sn=std::sin(ang); int firstReject=-1; double worstAcc=0; int nonmono=0; bool prevOk=true;
    for(int e=0;e<=16;++e){ double h=std::pow(10.0,-e/2.0*1.0); V q={{-1,0},{0,h},{1,0}}; for(auto&p:q){ double x=p.x*cs-p.y*sn, y=p.x*sn+p.y*cs; p.x=x*S+T; p.y=y*S+T; }
      R t=fit(q); double Rx=(1+h*h)/(2*h); if(t.ok){ double er=relerr(t.c.radius/S,Rx); worstAcc=std::max(worstAcc,er); if(!prevOk) ++nonmono; accept=h; if(er>1e-4) CHECK(false,"%s h=%g accepted with relative radius error %g",label,h,er); } else { if(firstReject<0) firstReject=e; prevOk=false; } }
    printf("  %-30s smallest accepted h=%-8.3g (first reject at exponent %d), worst accepted radius rel err %.3g, accept-after-reject events %d\n",label,accept,firstReject,worstAcc,nonmono); return accept; };
  double a0=sweep("axis-aligned",0,1,0), a1=sweep("translated 1e6",1e6,1,0), a2=sweep("scaled 1e-6",0,1e-6,0), a3=sweep("scaled 1e6",0,1e6,0), a4=sweep("rotated 37deg",0,1,0.6457718232379019), a5=sweep("T=1e6, S=1e3, rot",1e6,1e3,1.0);
  printf("  boundary spread across transforms: %.3g .. %.3g\n",std::min({a0,a1,a2,a3,a4,a5}),std::max({a0,a1,a2,a3,a4,a5}));
  // F13 collinear exact and one-ulp-off
  printf("F13 collinear / one-ulp-off-collinear\n");
  for(double T: {0.0,1e6,1e9}){ V q; for(int i=0;i<10;++i) q.push_back({T+i,T+2*i}); R t=fit(q); printf("  exact line T=%-6g -> %s\n",T,t.ok?"ACCEPTED":en(t.err)); CHECK(!t.ok,"collinear accepted T=%g",T);
    V u=q; u[5].y=std::nextafter(u[5].y,1e300); R w=fit(u); printf("  one-ulp bump  T=%-6g -> %s\n",T,w.ok?"accepted":en(w.err)); if(w.ok){ printf("      R=%g rms=%g\n",w.c.radius,w.rms); } }
  // F9 NaN / inf / overflow / denormal
  printf("F9 non-finite, overflow, denormal inputs\n");
  double nan=std::nan(""), inf=INFINITY; const double BIG=1.7976931348623157e308;
  struct Case{ const char*n; V p; } cs9[]={ {"NaN x",{{nan,0},{1,0},{0,1}}},{"+inf y",{{0,inf},{1,0},{0,1}}},{"-inf x",{{-inf,0},{1,0},{0,1}}},
    {"offset overflow (+-1e308)",{{-1e308,0},{1e308,0},{0,1e308}}},{"1e308 square",{{0,0},{1e308,0},{0,1e308}}},{"DBL_MAX corners",{{BIG,BIG},{-BIG,BIG},{0,-BIG}}},
    {"denormal triangle",{{0,0},{1e-320,0},{0,1e-320}}},{"denorm vs 1",{{0,0},{1,0},{0,1e-320}}},{"1e-300 right triangle",{{0,0},{1e-300,0},{0,1e-300}}},
    {"-0.0 coordinates",{{-0.0,0},{1,-0.0},{0,1}}}, {"all identical",{{1,1},{1,1},{1,1},{1,1}}}, {"empty",{}}, {"two points",{{0,0},{1,1}}} };
  for(auto&c:cs9){ R t=fit(c.p); if(t.ok){ bool fin=std::isfinite(t.c.center.x)&&std::isfinite(t.c.center.y)&&std::isfinite(t.c.radius)&&std::isfinite(t.rms)&&t.c.radius>0; printf("  %-28s OK c=(%.6g,%.6g) R=%.6g rms=%.3g %s\n",c.n,t.c.center.x,t.c.center.y,t.c.radius,t.rms,fin?"":"*** NONFINITE OUTPUT"); CHECK(fin,"non-finite output for %s",c.n); } else printf("  %-28s %s\n",c.n,en(t.err)); }
  // expected values for a few: 1e308 square circumcircle center (5e307,5e307) R=7.07e307; 1e-300 triangle center (5e-301,5e-301)
  { R t=fit(cs9[4].p); CHECK(t.ok&&relerr(t.c.radius,7.0710678118654755e307)<1e-9,"1e308 right triangle radius wrong"); R u=fit(cs9[8].p); CHECK(u.ok&&relerr(u.c.radius,7.0710678118654755e-301)<1e-9,"1e-300 right triangle radius wrong"); R w=fit(cs9[6].p); CHECK(w.ok&&relerr(w.c.radius,7.0710678118654755e-321)<1e-2,"denormal triangle radius wrong (denormals lose precision)"); }
  // F11/F12 random subsets: output invariants, stationarity, and multi-start local-search comparison
  printf("F11/F12 random inputs: invariants + local-search comparison\n");
  { std::mt19937_64 g(2026); std::uniform_real_distribution<double> u(-1,1); long n=0,errs=0,incons=0,nonstat=0,worse=0; double worstRel=0; int iters=0;
    for(int t=0;t<1500;++t){ V p; int sz=3+g()%10; int mode=t%3;
      if(mode==0){ std::vector<int> idx; while((int)idx.size()<sz){int i=g()%400; if(std::find(idx.begin(),idx.end(),i)==idx.end()) idx.push_back(i);} for(int i:idx) p.push_back({(double)(i%20),(double)(i/20)}); }
      else if(mode==1){ for(int i=0;i<sz;++i) p.push_back({100*u(g),100*u(g)}); }
      else { double R0=5+50*std::fabs(u(g)),a0=6.28*u(g),sp=0.2+2*std::fabs(u(g)),nz=0.05*R0*std::fabs(u(g)); for(int i=0;i<sz;++i){ double a=a0+sp*(u(g)+1)/2; p.push_back({R0*std::cos(a)+nz*u(g),R0*std::sin(a)+nz*u(g)}); } }
      R f=fit(p); ++n; if(!f.ok){ ++errs; continue; }
      double mr; double rr=rmsAt(p,f.c.center,&mr);
      if(!(std::isfinite(f.rms)&&f.c.radius>0&&std::fabs(rr-f.rms)<=1e-9*std::max(1.0,f.rms)&&std::fabs(mr-f.c.radius)<=1e-9*mr)){ ++incons; if(incons<=5) printf("  INCONSISTENT t=%d reported rms %.12g recomputed %.12g R %.12g meanDist %.12g\n",t,f.rms,rr,f.c.radius,mr); }
      double lm=localMin(p,f.c.center,0.01*std::max(1.0,f.c.radius)); iters++;
      if(lm<rr*(1-1e-7)-1e-12){ ++nonstat; if(nonstat<=5){ printf("  NOT STATIONARY t=%d mode=%d n=%zu fit rms %.12g, local search %.12g\n",t,mode,p.size(),rr,lm); } }
      if(t%5==0){ double best=rr; for(int s=0;s<10;++s){ Point2D c0{ (u(g))*150,(u(g))*150 }; if(mode==0){ c0.x+=10; c0.y+=10; } best=std::min(best,localMin(p,c0,5.0,600)); }
        if(best<rr*(1-1e-6)-1e-10){ ++worse; worstRel=std::max(worstRel,(rr-best)/std::max(rr,1e-12)); if(worse<=5){ printf("  BETTER LOCAL MINIMUM FOUND t=%d mode=%d n=%zu fit %.9g search %.9g\n",t,mode,p.size(),rr,best); for(auto&q:p)printf(" (%.17g,%.17g)",q.x,q.y); puts(""); } } } }
    printf("  %ld sets: %ld rejected, %ld output-inconsistent, %ld non-stationary, %ld beaten by random-start search (worst rel gap %.3g)\n",n,errs,incons,nonstat,worse,worstRel);
    CHECK(incons==0,"inconsistent outputs"); CHECK(nonstat==0,"non-stationary outputs"); CHECK(worse==0,"beaten by multistart search"); }
  printf("\nfit_adv: %d failures\n",fails); return fails?1:0;
}
