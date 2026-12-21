#include "../Source/SporeRun/MemoryTrial.h"
#include <cassert>
#include <cstring>
#include <cstdio>

namespace {
using namespace Spore;
struct Test {
 Run run;
 MemoryTrial trial;
 int area,slot,fps;
 float dt;
 Point centre;
 Test(int region,int node,int rate):area(region),slot(node),fps(rate),dt(1.f/rate),
  centre(node?Point{1920,280}:Point{1050,-240}){
  run.begin(Act::Rescue);
  run.pos=centre;
 }
 bool step(bool pulse=false,bool attack=false,bool jump=false,bool dash=false){
  run.tick(dt,{0,0},jump,dash,false,true);
  bool result=trial.step(area,slot,run,dt,pulse,attack);
  const char* text=trial.hint();
  assert(*text&&std::strlen(text)<=44);
  for(;*text;++text)assert(*text>=32&&*text<=126);
  return result;
 }
 void wait(int frames){
  for(int i=0;i<frames;i++)assert(!step());
 }
 void leave(){
  assert(!trial.step(area,-1,run,dt,true,true));
  assert(!trial.hint()[0]);
 }
 void recovered(){
  assert(!step(true,true));
  assert(std::strstr(trial.hint(),"recovered"));
 }
};

void depths(int node,int fps){
 Test t(3,node,fps);
 assert(!t.step(true));
 t.wait(fps);
 t.run.pos.y+=10;
 assert(!t.step(true));
 t.wait(fps*2);
 assert(!t.step(false,true));
 assert(!t.step(true));
 t.wait(fps*2);
 t.leave();
 assert(!t.step(true));
 t.wait(fps*2);
 assert(t.step(true));
 t.recovered();
}

void canopy(int node,int fps){
 Test t(4,node,fps);
 assert(!t.step(false,true));
 assert(!t.step(false,false,true));
 t.wait(fps/5);
 assert(t.step(false,true)==(node==0));
 if(node){
  t.wait(fps/4);
  assert(t.step(false,true));
 }
 t.recovered();
}

void kingdom(int node,int fps){
 Test t(5,node,fps);
 t.run.pos.x-=185;
 assert(!t.step(false,false,false,true));
 t.wait(fps);
 t.run.pos=t.centre;
 assert(!t.step(true));
 t.wait(3*fps+1);
 assert(!t.step(false,false,false,true));
 t.wait(fps*2);
 t.run.pos=t.centre;
 t.run.pos.x-=185;
 assert(!t.step(true));
 t.wait(fps/2);
 bool earned=false;
 for(int i=0;i<fps/5&&!earned;i++)earned=t.step(false,false,false,i==0);
 assert(earned);
 t.recovered();
}

void network(int node,int fps){
 Test t(6,node,fps);
 auto call=[&](){assert(!t.step(!node,node));};
 auto answer=[&](){return t.step(node,!node);};
 assert(!t.step(true,true));
 assert(!answer());
 call();
 t.wait(fps/3);
 assert(!answer());
 call();
 t.wait(fps*3);
 assert(!answer());
 call();
 t.wait(fps);
 t.leave();
 assert(!answer());
 call();
 t.wait(fps);
 assert(answer());
 t.recovered();
}
}

int main(){
 for(int fps:{15,30,60,90,120})for(int node:{0,1}){
  depths(node,fps);
  canopy(node,fps);
  kingdom(node,fps);
  network(node,fps);
 }
 Test t(3,0,60);
 t.wait(120);
 t.slot=1;
 assert(!t.step(true));
 t.wait(120);
 t.area=6;
 assert(!t.step(true));
 for(int region:{-1,0,1,2,7}){
  assert(!t.trial.step(region,0,t.run,0,true,true));
  assert(!t.trial.hint()[0]);
 }
 for(int slot:{-1,2,3}){
  assert(!t.trial.step(6,slot,t.run,0,true,true));
  assert(!t.trial.hint()[0]);
 }
 std::puts("MemoryTrial passed all eight shards at 15/30/60/90/120 Hz including misses, retries and resets");
}
