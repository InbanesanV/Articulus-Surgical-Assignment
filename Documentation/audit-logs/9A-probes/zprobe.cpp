#include "CircleFit.h"
#include <cstdio>
#include <cmath>
#include <vector>
static void run(const char*name,std::vector<Point2D> p){
  auto o=fitCircle(p);
  if(auto*r=std::get_if<FittingResult>(&o)) printf("%-34s OK  c=(%.6g,%.6g) R=%.6g rms=%.6g\n",name,r->circle.center.x,r->circle.center.y,r->circle.radius,r->radialRms);
  else printf("%-34s ERR %d\n",name,(int)std::get<FitError>(o));
}
int main(){
  run("zigzag 6 pts",{{0,0},{1,1},{2,0},{3,1},{4,0},{5,1}});
  run("row0 x0..19 + (10,1)",[]{std::vector<Point2D>v;for(int i=0;i<20;++i)v.push_back({(double)i,0});v.push_back({10,1});return v;}());
  run("row0 x0..19 + (19,1)",[]{std::vector<Point2D>v;for(int i=0;i<20;++i)v.push_back({(double)i,0});v.push_back({19,1});return v;}());
  run("row0 x0..18 + (0,1)+(19,1)",[]{std::vector<Point2D>v;for(int i=0;i<19;++i)v.push_back({(double)i,0});v.push_back({0,1});v.push_back({19,1});return v;}());
  run("parabola y=x^2/40 rounded",[]{std::vector<Point2D>v;for(int i=0;i<20;++i)v.push_back({(double)i,std::round(i*i/40.0)});return v;}());
  run("2 rows (0..19,0),(0..19,1)",[]{std::vector<Point2D>v;for(int i=0;i<20;++i){v.push_back({(double)i,0});v.push_back({(double)i,1});}return v;}());
  run("2 cols x=0,x=19 all rows",[]{std::vector<Point2D>v;for(int i=0;i<20;++i){v.push_back({0,(double)i});v.push_back({19,(double)i});}return v;}());
  run("all 400",[]{std::vector<Point2D>v;for(int i=0;i<400;++i)v.push_back({(double)(i%20),(double)(i/20)});return v;}());
  run("4 corners",{{0,0},{19,0},{0,19},{19,19}});
  run("square ring boundary 76 pts",[]{std::vector<Point2D>v;for(int i=0;i<400;++i){int c=i%20,r=i/20;if(c==0||c==19||r==0||r==19)v.push_back({(double)c,(double)r});}return v;}());
  run("antidiag line",{{0,19},{1,18},{2,17}});
  run("2 distinct + dups",{{1,1},{1,1},{2,2},{2,2}});
  run("3 pts incl dup",{{1,1},{1,1},{2,3},{5,1}});
  run("empty",{});
  run("NaN",{{NAN,1},{1,1},{2,3}});
}
