#include "../Source/SporeRun/CopperWash.h"
#include "../Source/SporeRun/DuelAudio.h"
#include <cassert>
#include <cstdio>
using namespace Spore;
int main(){
 for(auto cue:{Cue::Windup,Cue::Hit,Cue::Guard,Cue::Dodge,Cue::Break,Cue::Hurt}){
  int peak=0;
  for(int i=0;i<7680;++i)peak=std::max(peak,std::abs(int(duelSample(cue,i))));
  assert(peak>2200&&peak<22000&&duelSample(cue,0)==0&&duelSample(cue,7680)==0);
 }
 Strike combo;
 int hits=0;
 for(int i=0;i<100;++i)if(combo.tick(i==0||i==3||i==6,false,false)){
  ++hits;assert(combo.move==hits);combo.impact();
 }
 assert(hits==3);
 for(int hz:{15,30,60,90,120}){
  const float dt=1.f/hz;
  for(int start:{140,142,151,156}){
   CopperWash d;d.phase=start;d.hp=5;d.mark=d.x;
   d.tick(dt,1,false,false,true);
   for(int i=0;i<hz&&d.phase<157;i++)d.tick(dt,1,false,false,false);
   assert(d.hearts==3);
   if(start<142){assert(d.strike.echo==0);continue;}
   assert(d.strike.echo>0);
   auto expire=d;
   for(int i=0;i<hz*2;i++)expire.tick(dt,0,false,false,false);
   assert(!expire.strike.echo&&expire.hp==5);
   for(int i=0;i<hz;i++)d.tick(dt,0,i==0,false,false);
   assert(d.hp==1&&d.strike.echo==0&&d.x<300);
  }
  CopperWash outside;outside.phase=146;outside.mark=100;
  for(int i=0;i<hz/2;i++)outside.tick(dt,0,false,false,i==0);
  assert(!outside.strike.echo);
 }
 puts("Rapid taps, dodge timing, range, expiry, Echo Break, and six PCM cues passed.");
}
