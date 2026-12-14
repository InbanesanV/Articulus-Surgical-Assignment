// Phase 9B probe for the linear solver and helper arithmetic. Includes CircleFit.cpp so the anonymous-namespace
// functions (solveLeastSquares, Sum) are exercised exactly as production compiles them. Not production code.
#include "../../../Assignment/Shared/CircleFit.cpp"
#include <cstdio>
#include <random>
static int fails=0;
#define CHECK(c,...) do{ if(!(c)){ ++fails; if(fails<=40){ printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } }while(0)
typedef std::vector<LeastSquaresRow> Rows;

int main(){
  const double eps=std::numeric_limits<double>::epsilon();
  // S1: solution accuracy vs conditioning. Columns c1=(1,2,3,...), c2=c1+2^-k*w ; b=A*x exact (x small ints, dyadic data).
  printf("S1 near-parallel columns: accepted? relative solution error vs cond*eps\n");
  printf("   k   cond~2^k  accepted  rel.err      cond*eps   verdict\n");
  for(int k=4;k<=44;k+=4){ Rows rows; std::mt19937_64 g(k); const int n=40; double x0=3, x1=-2; // exact dyadics
    for(int i=0;i<n;++i){ double c1=(double)(1+g()%64), w=(double)((int)(g()%33)-16); double c2=c1+std::ldexp(w,-k); rows.push_back({c1,c2,x0*c1+x1*c2}); }
    // true condition number from the exact normal-equation 2x2 (computed with long arithmetic in double on exact dyadics is fine for display)
    double s11=0,s12=0,s22=0; for(auto&r:rows){ s11+=r[0]*r[0]; s12+=r[0]*r[1]; s22+=r[1]*r[1]; } double tr=s11+s22, det=s11*s22-s12*s12; double lmax=(tr+std::sqrt(tr*tr-4*det))/2; double cond=std::sqrt(lmax*lmax/ (det>0?det:1e-300) );
    cond=std::ldexp(1.0,k); // use the nominal 2^k
    LinearFit f=solveLeastSquares(rows,1.4901161193847656e-8);
    if(f.solution){ double e=std::max(std::fabs(f.solution->x-x0)/3,std::fabs(f.solution->y-x1)/2); bool ok=e<=64*cond*eps*4; printf("  %3d  %9.2g   yes     %10.3g  %10.3g   %s\n",k,cond,e,cond*eps,ok?"ok":"*** ERROR EXCEEDS 256*cond*eps"); CHECK(ok,"solver error beyond bound k=%d err=%g",k,e); }
    else printf("  %3d  %9.2g   no      (smallest/largest = %.3g)\n",k,cond,f.smallest/std::max(f.largest,1e-300)); }
  // S2: tolerance scale dependence: a perfectly conditioned matrix scaled by 2^-s
  printf("S2 uniform scaling of a well-conditioned system (cond=1): is acceptance scale-invariant?\n");
  for(int s: {0,10,20,24,26,27,28,30,40,60}){ Rows rows; for(int i=0;i<20;++i){ double a=(i%2)?1:0, b=(i%2)?0:1; double x0=0.5,x1=0.25; double sc=std::ldexp(1.0,-s); rows.push_back({a*sc,b*sc,(x0*a+x1*b)*sc}); }
    LinearFit f=solveLeastSquares(rows,1.4901161193847656e-8); printf("  scale 2^-%-3d largest=%.3g smallest=%.3g  -> %s\n",s,f.largest,f.smallest,f.solution?"accepted":"REJECTED as rank deficient");
    /* Phase 9D: the absolute floor is deliberate (a minimum of curvature information), so this is informational, not a failure. */ }
  // S3: degenerate inputs
  printf("S3 degenerate/non-finite rows\n");
  auto run=[&](const char*n,Rows r){ LinearFit f=solveLeastSquares(r,1.4901161193847656e-8); printf("  %-28s solution=%s largest=%g smallest=%g\n",n,f.solution?"yes":"no",f.largest,f.smallest); return f; };
  { LinearFit f=run("zero matrix",Rows(5,{0,0,0})); CHECK(!f.solution,"zero matrix solved"); }
  { LinearFit f=run("one zero column",Rows{{1,0,1},{2,0,2},{3,0,3}}); CHECK(!f.solution,"zero column solved"); }
  { LinearFit f=run("identical columns",Rows{{1,1,2},{2,2,4},{3,3,6}}); CHECK(!f.solution,"identical columns solved"); }
  { LinearFit f=run("NaN entry",Rows{{1,0,1},{NAN,1,2},{0,1,1}}); CHECK(!f.solution,"NaN row produced a solution"); }
  { LinearFit f=run("inf entry",Rows{{1,0,1},{INFINITY,1,2},{0,1,1}}); CHECK(!f.solution,"inf row produced a solution"); }
  { LinearFit f=run("1e300 entries (overflow)",Rows{{1e300,0,1e300},{0,1e300,1e300},{1e300,1e300,2e300}}); printf("      (informational) solution=%s\n",f.solution?"yes":"no"); }
  { LinearFit f=run("1e-300 entries (underflow)",Rows{{1e-300,0,1e-300},{0,1e-300,1e-300},{1e-300,1e-300,2e-300}}); printf("      (informational) solution=%s\n",f.solution?"yes":"no"); }
  // S4: singular values of 2x2 integer matrices, exact reference via sigma1^2 = (F + sqrt(F^2-4det^2))/2, sigma2=|det|/sigma1
  printf("S4 singular values vs exact integer-matrix reference (rows A, no RHS influence)\n");
  { std::mt19937_64 g(9); double worstMax=0,worstMin=0; double worstMinCond=0; for(int t=0;t<20000;++t){ long long m=1+(g()%6==0? (1LL<<(g()%22)) : 20); long long a=(long long)(g()%(2*m+1))-m,b=(long long)(g()%(2*m+1))-m,c=(long long)(g()%(2*m+1))-m,d=(long long)(g()%(2*m+1))-m; long long det=a*d-b*c; if(det==0) continue;
      Rows rows={{(double)a,(double)b,0},{(double)c,(double)d,0}}; LinearFit f=solveLeastSquares(rows,0);
      long long F=a*a+b*b+c*c+d*d; double disc=(double)F*(double)F-4.0*(double)det*(double)det; (void)disc; // F^2 up to 2^88 would overflow int64; use long double-free formula below
      double Fd=(double)F, dd=std::fabs((double)det); double s1=std::sqrt((Fd+std::sqrt((Fd-2*dd)*(Fd+2*dd)))/2), s2=dd/s1; // (F-2|det|) and (F+2|det|) are exact ints when < 2^53
      double em=std::fabs(f.largest-s1)/s1, en=std::fabs(f.smallest-s2)/s2; double cond=s1/s2; worstMax=std::max(worstMax,em); if(en>worstMin){worstMin=en;worstMinCond=cond;} CHECK(em<1e-13,"largest sv a=%lld b=%lld c=%lld d=%lld got %.17g want %.17g",a,b,c,d,f.largest,s1);
      CHECK(en<=1e-14*cond*cond+1e-13,"smallest sv a=%lld b=%lld c=%lld d=%lld got %.17g want %.17g cond %.3g",a,b,c,d,f.smallest,s2,cond); }
    printf("  20000 matrices: worst relative error sigma_max %.3g, sigma_min %.3g (at cond %.3g; eps*cond=%.3g)\n",worstMax,worstMin,worstMinCond,worstMinCond*eps); }
  // S5: principal-axis angle used for the line-normal starts (CircleFit.cpp:498-501 transcribed). normal must minimize n'Sn.
  printf("S5 principal axis from atan2: normal=(-sin t, cos t) minimizes n'Sn\n");
  { std::mt19937_64 g(21); std::uniform_real_distribution<double> u(-1,1); int bad=0; double worst=0; for(int t=0;t<200000;++t){ double sxx=std::pow(10.0,4*u(g)),syy=std::pow(10.0,4*u(g)),sxy=0; int mode=t%5; if(mode==0) syy=sxx; if(mode==4) sxx=syy; double lim=std::sqrt(sxx*syy); if(mode==2||mode==4){ sxy=lim*u(g); } else if(mode==3){ sxy=lim*(1-1e-12)*(u(g)>0?1:-1); }
      double diff=sxx-syy; double ang=diff==0&&sxy==0?0.0:0.5*std::atan2(2*sxy,diff); double nx=-std::sin(ang),ny=std::cos(ang);
      double q=sxx*nx*nx+2*sxy*nx*ny+syy*ny*ny; double tr=sxx+syy, det=sxx*syy-sxy*sxy; double lmax=(tr+std::sqrt(std::max(0.0,tr*tr-4*det)))/2; double lmin=det/lmax; // stable
      double gap=(q-lmin)/std::max(lmin,1e-300); worst=std::max(worst,gap); if(gap>1e-6&&q-lmin>1e-12*tr){ ++bad; if(bad<=5) printf("  mode %d Sxx=%.6g Sxy=%.6g Syy=%.6g normal Rayleigh %.9g vs lambda_min %.9g\n",mode,sxx,sxy,syy,q,lmin); } }
    printf("  200000 scatter matrices: %d with normal not on the minor axis; worst relative excess %.3g\n",bad,worst); CHECK(bad==0,"principal axis"); }
  // S6: Sum is Kahan compensation: only valid when |term| <= |running sum|. Show failure on a sequence outside the fit's range.
  printf("S6 compensated sum (Kahan, not Neumaier)\n");
  { Sum s; for(double t: {1.0,1e16,1.0,-1e16}) s.add(t); printf("  Sum{1,1e16,1,-1e16} = %.17g (exact 2)\n",s.total()); CHECK(s.total()==2.0,"compensated sum of {1,1e16,1,-1e16} is %.17g, not 2",s.total());
    Sum s2; for(int i=0;i<1000000;++i) s2.add(0.1); printf("  Sum of 1e6 x 0.1 = %.17g (naive %.17g, exact 100000.00000000000555)\n",s2.total(),[]{double a=0;for(int i=0;i<1000000;++i)a+=0.1;return a;}()); }
  // S7: tolerance inventory
  printf("S7 rank tolerance: max(sqrt(eps), 64*n*eps)\n");
  for(int n: {3,20,400,1000000,100000000}) printf("  n=%-10d sqrt(eps)=%.3g  64*n*eps=%.3g  -> used %.3g\n",n,std::sqrt(eps),64.0*n*eps,std::max(std::sqrt(eps),64.0*n*eps));
  printf("\nsolver_adv: %d failures\n",fails); return fails?1:0;
}

