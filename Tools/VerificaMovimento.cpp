#include "../Source/EyeInTheSky/Terra/EyeMotion.h"
#include "../Source/EyeInTheSky/Terra/EyeHull.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
 using namespace EyeMotion;
 assert(Attack(.22f).Hit>.999f && Attack(0).Hit==0 && Attack(0).Finish==0);
 for(int hz:{30,60,120,240}){
  State s; float dt=1.f/hz;
  for(int i=0;i<hz;i++) s.Update(dt,0,false,false,true);
  assert(s.Run>.99f);
  for(int i=0;i<hz;i++)s.Update(dt,650-1500*i*dt,true,false,false);
  assert(s.Air>.99f && s.Rise<.1f);
  s.Update(dt,0,false,false,false);assert(s.Landing>.6f);
  for(int i=0;i<hz;i++) s.Update(dt,350,true,true,false);
  assert(s.Wall>.999f && s.Air<.001f && s.Landing<.001f);
  for(int i=0;i<hz;i++) s.Update(dt,0,false,false,false);
  assert(s.Wall<.001f);
  for(int i=0;i<hz*10;++i){
   const float phase=i*dt*CycleRate(680,1);
   const Leg l=Step(phase,1,1,3,44);
   assert(std::isfinite(l.Hip)&&l.Knee>=-180&&l.Knee<=0);
   const Leg r=Step(phase+6.2831853f,1,1,3,44);
   assert(std::abs(l.Hip-r.Hip)<.2f);
  }
  printf("%d Hz OK\n",hz);
 }
 for(int f=0;f<3;++f){
  for(int x=42;x<120;x+=4)for(int y=-38;y<40;y+=4){
   auto span=EyeHull::Section(f,x,y);
   assert(span.bottom<-15 && span.top>0);
  }
  printf("Hull %d, 400 hangar columns OK\n",f);
 }
}
