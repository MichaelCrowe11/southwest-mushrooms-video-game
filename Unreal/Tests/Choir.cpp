#include "../Source/SporeRun/Choir.h"
#include "../Source/SporeRun/MemoryRoad.h"
#include "../Source/SporeRun/MothArt.h"
#include <cassert>
using namespace Spore;
int main(){
 Run r;r.pos={2300,0};
 Choir c;
 constexpr float dt=1.f/90;
 auto step=[&](bool pulse=false){return c.tick(r,dt,pulse,false);};
 assert(step()==Choir::Call);
 int losses=0;
 for(int i=0;i<1400;i++){
  auto e=step(true);
  if(e==Choir::Miss)losses++;
  if(e==Choir::Retry)break;
 }
 assert(losses==2&&!c.active&&r.hp==3);
 step();r.pos.x=1500;step();assert(!c.active);
 r.pos.x=2300;step();
 for(int k=0;k<3;k++){
  for(int i=0;i<250&&!c.open();i++){
   r.height=k==1?0:48;r.dash=k==1?.1f:0;
   assert(step()==Choir::Quiet);
  }
  assert(c.open());
  assert(step(true)==(k==2?Choir::Heard:Choir::Answer));
 }
 assert(!c.active);
 MemoryRoad road;Whisperfall route;
 r.energy=0;road.story.restore(1);road.sustain(r,route,1,false,false,3);
 assert(r.energy>.1f);
 r.energy=0;r.vz=-100;road.story.restore(2);road.sustain(r,route,1,true,false,3);
 assert(r.energy>.3f);
 BasinArt::MoonMoth m;m.thorax();m.wing(1);m.wing(-1);m.wave();
 assert(!m.faces.empty()&&m.faces.size()<90000);
 for(auto v:m.verts)assert(std::isfinite(v.p.x+v.p.y+v.p.z+v.n.x+v.n.y+v.n.z));
}
