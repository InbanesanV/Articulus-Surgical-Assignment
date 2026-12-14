// Phase 9B: tests the conic -> ellipse conversion written in ELLIPSE_FITTING_DESIGN.md. No ellipse code exists in the
// repository, so this probe implements ONLY the documented formulas and checks them on exact ellipses. Not production code.
#include <cstdio>
#include <cmath>
#include <random>
#include <algorithm>
struct Conic{ double A,B,C,D,E,F; };
struct Ell{ bool ok; double cx,cy,a,b,theta; };
static Conic make(double cx,double cy,double a,double b,double th){ // (x'/a)^2+(y'/b)^2=1 expanded, x' = R(-th)(p-c)
  double c=std::cos(th),s=std::sin(th); double ia=1/(a*a), ib=1/(b*b);
  double A=c*c*ia+s*s*ib, C=s*s*ia+c*c*ib, B=2*c*s*(ia-ib);
  double D=-2*A*cx-B*cy, E=-2*C*cy-B*cx, F=A*cx*cx+B*cx*cy+C*cy*cy-1; return {A,B,C,D,E,F}; }
// documented conversion: Q=[[A,B/2],[B/2,C]], l=(D,E); 2Qh=-l; rho=h'Qh-F; semi-axes sqrt(rho/lambda); major axis = eigenvector of lambda_min
static Ell convert(Conic k){
  double det=k.A*k.C-k.B*k.B/4; if(!(det>0)) return {false}; if(k.A<0){ k.A=-k.A;k.B=-k.B;k.C=-k.C;k.D=-k.D;k.E=-k.E;k.F=-k.F; }
  double hx=(-k.D*k.C+k.E*k.B/2)/(2*det), hy=(-k.E*k.A+k.D*k.B/2)/(2*det);   // h = -1/2 Q^-1 l
  double rho=hx*(k.A*hx+k.B/2*hy)+hy*(k.B/2*hx+k.C*hy)-k.F;
  double tr=k.A+k.C, dd=std::hypot(k.A-k.C,k.B); double l1=(tr-dd)/2, l2=(tr+dd)/2; // l1<=l2 ; l1 = lambda_min
  if(!(rho>0)||!(l1>0)) return {false};
  double th=0.5*std::atan2(k.B,k.A-k.C)+1.5707963267948966; // eigenvector of lambda_min is perpendicular to that of lambda_max
  return {true,hx,hy,std::sqrt(rho/l1),std::sqrt(rho/l2),th}; }
static double angDiffPi(double a,double b){ double d=std::fmod(a-b,3.141592653589793); if(d<0)d+=3.141592653589793; return std::min(d,3.141592653589793-d); }
int main(){
  int fails=0;
  printf("E1 round trip on exact ellipses, unnormalized conic (center at origin): error vs axis ratio b/a\n");
  for(double ratio: {1.0,0.5,1e-2,1e-4,1e-6}){ std::mt19937_64 g(1); std::uniform_real_distribution<double> u(0,3.14159); double worstA=0,worstB=0,worstT=0; int bad=0;
    for(int t=0;t<2000;++t){ double th=u(g); Conic k=make(0.3,-0.2,1.0,ratio,th); Ell e=convert(k); if(!e.ok){ ++bad; continue; }
      worstA=std::max(worstA,std::fabs(e.a-1)); worstB=std::max(worstB,std::fabs(e.b-ratio)/ratio); if(ratio<1) worstT=std::max(worstT,angDiffPi(e.theta,th)); }
    printf("  b/a=%-6g  failures %d  major err %.3g  minor rel err %.3g  angle err %.3g\n",ratio,bad,worstA,worstB,worstT); }
  printf("E2 large common offset T: conversion without normalization (documented formulas as given) vs after subtracting the center estimate\n");
  for(double T: {1e2,1e4,1e6,1e7,1e8}){ double th=0.7; Conic k=make(T,T,1.0,0.5,th); Ell e=convert(k); Conic k2=make(0,0,1.0,0.5,th); Ell e2=convert(k2);
    if(e.ok) printf("  T=%-6g direct: center err %.3g a %.9g (want 1) b %.9g (want 0.5) angle err %.3g\n",T,std::hypot(e.cx-T,e.cy-T),e.a,e.b,angDiffPi(e.theta,th)); else printf("  T=%-6g direct conversion REJECTED (rho<=0 or not elliptic)\n",T);
    (void)e2; }
  printf("E3 near-circular: angle is indeterminate, axes must still be ordered a>=b and finite\n");
  for(double d: {1e-3,1e-9,1e-15,0.0}){ Conic k=make(0,0,1.0,1.0-d,0.3); Ell e=convert(k); printf("  b=1-%-6g -> %s a=%.17g b=%.17g theta=%.6g  (a>=b: %s)\n",d,e.ok?"ok":"REJECTED",e.a,e.b,e.theta,e.ok&&e.a>=e.b?"yes":"NO"); if(e.ok&&!(e.a>=e.b)) ++fails; if(!e.ok) ++fails; }
  printf("E4 Fitzgibbon constraint 4ac-b^2=1: for any admissible conic the quadratic form is positive definite (ellipse) by construction -> hyperbola is unrepresentable\n");
  { Conic hyp{1,0,-1,0,0,-1}; printf("  x^2-y^2=1 has 4AC-B^2=%g -> constraint cannot be met (needs +1): fit would choose the best ELLIPSE, not reject\n",4*hyp.A*hyp.C-hyp.B*hyp.B); }
  printf("\nellipse_formula: %d unexpected\n",fails); return fails?1:0; }
