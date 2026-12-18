#include "../Source/SporeRun/Campaign.h"
#include <cassert>
#include <cstdio>
using namespace Spore;
int main(){
 for(int hz:{30,60,90,120})for(bool dive:{false,true}){
  Campaign c;
  for(int stage=0;stage<8;++stage){
   Campaign restored;
   restored.load(c.stage,c.endings);c=restored;
   assert(c.stage==stage&&c.waiting);
   c.tick(0,{},false,false,false,true);
   for(int i=0;i<hz*120&&c.stage==stage;++i){
    assert(!c.failed);
    auto &r=c.run;
    Point d{};bool jump=false,pulse=false,burst=false;
    if(c.arcade()){
     float target=c.lane(c.row);
     d.y=std::clamp((target-r.pos.y)/25,-1.f,1.f);
     jump=c.hurdle(c.row)&&((c.row+1)*c.Gap-c.distance)<c.speed()*.43f;
    }else if(r.act==Act::Choice){pulse=!dive;burst=dive;}
    else if(r.battle()){
     jump=!r.touched&&r.phase>.9f&&std::abs(r.wave()-360)<135;
     pulse=r.open();
    }else{
     auto p=r.aim();d={p.x-r.pos.x,p.y-r.pos.y};
     jump=r.act==Act::Dawn&&r.rings==2&&distanceTo(p,r.pos)<240;
    }
    c.tick(1.f/hz,d,jump,burst,false,pulse);
   }
   assert(c.stage==stage+1&&c.waiting);
  }
  assert(c.endings==(dive?2:1));
  c.tick(0,{},true,false,false,false);assert(c.stage==0&&!c.waiting);
  for(int i=0;i<hz*20&&!c.failed;i++)c.tick(1.f/hz,{},false,false,false,false);
  assert(c.failed&&c.stage==0&&c.waiting);
  std::printf("%d Hz %s: eight stages, checkpoint restores, replay and failure passed\n",hz,dive?"dive":"crew");
 }
}
