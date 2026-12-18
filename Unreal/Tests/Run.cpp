#include "../Source/SporeRun/RunRules.h"
#include <cassert>
#include <cstdio>
using namespace Spore;
int main(){
 for(auto hz:{30,60,90,120})for(bool dive:{false,true}){
  Run r;
  float dt=1.f/hz;
  for(int i=0;i<hz*90&&r.act!=Act::Ending;i++){
   auto p=r.aim();
   Point d{p.x-r.pos.x,p.y-r.pos.y};
   bool jump=r.act==Act::Dawn&&r.rings==2&&distanceTo(p,r.pos)<240;
   if(r.act==Act::Choice)r.action(dive);
   if(r.battle()){
    d={0,0};
    jump=!r.touched&&r.phase>.9f&&std::abs(r.wave()-360)<135;
    if(r.open())r.action();
   }
   r.tick(dt,d,jump,false,false);
  }
  assert(r.act==Act::Ending&&r.perfect==(dive?3:6));
  r.action();assert(r.act==Act::Dawn);
  r.tick(dt,{1,0},false,true,false);assert(r.dash>0&&r.energy<1);
  r.begin(Act::Dive);r.tick(18.1f,{0,0},false,false,false);assert(r.time==0);
  r.begin(Act::Gate);
  for(int i=0;i<hz*11;i++)r.tick(dt,{0,0},false,false,false);
  assert(r.hp==3&&r.round==0);
  std::printf("%d Hz %s passed\n",hz,dive?"dive":"crew");
 }
}
