#include "../Source/SporeRun/Campaign.h"
#include <cassert>
#include <cstdio>
using namespace Spore;
int main(){
 for(int hz:{30,60,90,120}){
  Campaign c;c.waiting=false;
  const float dt=1.f/hz;
  int last=0,next=1;
  for(int i=0;i<hz*2;i++){
   c.tick(dt,{},false,false,false,false,i==0||i==hz/5||i==hz/2);
   if(c.strike.move&&c.strike.move!=last){
    last=c.strike.move;
    assert(last==next++);
   }
  }
  assert(next==4);
  c.load(7,0);c.waiting=false;c.run.touched=true;c.run.since=.11f;
  for(int i=0;i<hz/2;i++)c.tick(dt,{},false,false,false,false,i==0);
  assert(c.run.hits==1);
  c.load(0,0);c.waiting=false;
  c.row=2;c.distance=3*c.Gap-.12f*c.speed();
  for(int i=0;i<hz/4;i++)c.tick(dt,{},false,false,false,false,i==0);
  assert(c.row==3&&c.run.hp==3);
  c.load(1,0);c.waiting=false;
  for(int i=0;i<hz/10;i++)c.tick(dt,{},false,i==0,false,false,i==0);
  assert(c.strike.move==4);
  c.load(1,0);c.waiting=false;c.run.height=130;
  for(int i=0;i<hz/6;i++)c.tick(dt,{},false,false,false,false,i==0);
  assert(c.strike.move==5&&c.run.height==0);
 }
 puts("Attack chains, boss damage, barrier breaks, dash hooks and slams passed.");
}
