#include "CircleRasterizer.h"
#include "CircleFit.h"
#include <chrono>
#include <cstdio>
#include <random>
int main(){
  std::mt19937_64 g(1); std::uniform_real_distribution<double> u(0,20);
  auto t0=std::chrono::steady_clock::now(); long hl=0; const int N=20000;
  for(int i=0;i<N;++i){ Circle c{{u(g),u(g)},u(g)}; auto r=rasterizeCircle(c); hl+=r->highlighted.count(); }
  double dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
  printf("rasterizeCircle: %.1f us/call (avg highlighted %.1f)\n",1e6*dt/N,(double)hl/N);
  std::vector<Point2D> all; for(int i=0;i<400;++i) all.push_back({(double)(i%20),(double)(i/20)});
  t0=std::chrono::steady_clock::now(); for(int i=0;i<200;++i) fitCircle(all);
  dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); printf("fitCircle(400 pts): %.1f us/call\n",1e6*dt/200);
  std::vector<Point2D> few={{3,4},{10,2},{15,9},{12,17},{4,14}};
  t0=std::chrono::steady_clock::now(); for(int i=0;i<2000;++i) fitCircle(few);
  dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); printf("fitCircle(5 pts): %.1f us/call\n",1e6*dt/2000);
}
