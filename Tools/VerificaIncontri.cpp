#include "../Source/EyeInTheSky/Terra/EyeRoadRules.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace EyeRoadRules;
int main(){
 for(int hz:{30,60,120,240}){
  float t=0;
  for(int i=0;i<hz;i++) t=Lock(t,1.f/hz,true,true);
  assert(t<Warning && Lock(t,.05f,false,true)==0 && Lock(t,.05f,true,false)==0);
  int frames=0;t=0;
  while(t<Warning && frames<3*hz){t=Lock(t,1.f/hz,true,true);++frames;}
  assert(float(frames)/hz>=Warning-.0001f && float(frames)/hz<=Warning+1.01f/hz);
  printf("Aim %d Hz: %.3f s OK\n",hz,float(frames)/hz);
 }
 for(int n=1;n<=3;n++){
   assert(Reward(n)==18*n);
   assert(Escort(n,n,500,0,500,1150)==Outcome::Complete);
   assert(Escort(n,n-1,500,0,500,1150)==Outcome::Travel);
   assert(Escort(n,n,500,0,1600,1150)==Outcome::Travel);
   assert(Escort(n,0,3000,0,500,1150)==Outcome::Regroup);
   assert(Escort(n,0,15000,25,500,1150)==Outcome::Lost);
 }
 assert(Escort(0,0,0,0,0,1150)==Outcome::Lost);
 assert(!Eligible(true,true,0,false) && Eligible(true,false,0,false));
 assert(!Eligible(false,true,4,false) && !Eligible(false,false,1,true));
 puts("Rescue, rewards, safe planets and population limits OK");
}
