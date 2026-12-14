// Phase 9B: exact (to double rounding) circles with a large common coordinate offset T. Not production code.
#include "CircleFit.h"
#include <cstdio>
#include <cmath>
#include <random>
#include <vector>
static const char* en(FitError e){ static const char*n[]={"InsufficientDistinctPoints","NonFiniteInput","DegenerateGeometry","NumericalRange","NoConvergence","BestFitIsLine"}; return n[(int)e]; }
int main(){
  printf("Points on a circle of radius 1 about (T+1/3, T+1/7); noise sigma as listed. ok/err and max(center err, |R-1|)\n");
  for(double sigma: {0.0,1e-9,1e-6,1e-3}){
    printf("sigma=%g\n   n   ",sigma); for(int e=0;e<=11;e+=1) printf("T=1e%-2d            ",e); puts("");
    for(int n: {3,4,8,24}){ printf("  %2d  ",n);
      for(int e=0;e<=11;++e){ double T=std::pow(10.0,e); std::mt19937_64 g(n*100+e); std::normal_distribution<double> nd(0,1);
        std::vector<Point2D> p; double cx=T+1.0/3, cy=T+1.0/7; for(int i=0;i<n;++i){ double a=0.4+5.5*i/n; p.push_back({cx+std::cos(a)+sigma*nd(g),cy+std::sin(a)+sigma*nd(g)}); }
        auto o=fitCircle(p); if(auto*f=std::get_if<FittingResult>(&o)){ double err=std::max({std::fabs(f->circle.center.x-cx),std::fabs(f->circle.center.y-cy),std::fabs(f->circle.radius-1)}); printf("ok %-9.2e      ",err); }
        else { const char*s=en(std::get<FitError>(o)); printf("%-18.18s",s); } }
      puts(""); } }
  return 0; }
