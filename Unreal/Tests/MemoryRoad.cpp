#include "../Source/SporeRun/MemoryRoad.h"
#include "../Source/SporeRun/MemoryTrial.h"
#include "../Source/SporeRun/Climate.h"
#include "../Source/SporeRun/RegionArt.h"
#include <cassert>
#include <cstdio>
using namespace Spore;

static void route(int fps,int choices){
 Whisperfall w;Run hero;Refuge refuge;MemoryRoad road;MemoryTrial puzzle;
 const float dt=1.f/fps;
 w.inside=w.defeated=true;w.choice=1+(choices&1);w.seen=127;
 hero.pos=w.sites[Whisperfall::Seed];
 auto frame=[&](Point move={},bool pulse=false,bool attack=false,bool jump=false,bool dash=false){
  float left=dt;
  while(left>.00001f){
   float sub=std::min(left,1.f/90);
   road.sustain(hero,w,sub,false,jump,3);
   w.locomotion(hero,sub,move,jump,dash,false,refuge,road.pace());
   left-=sub;jump=dash=false;
  }
  int node=road.nearNode(hero.pos);
  if(puzzle.step(road.region,node,hero,dt,pulse,attack))road.claim(node);
 };
 auto approach=[&](int i){
  Point p=road.sites[i];
  for(int n=0;n<fps*10&&distanceTo(hero.pos,p)>48;n++)frame({p.x-hero.pos.x,p.y-hero.pos.y});
  assert(distanceTo(hero.pos,p)<=48);
 };
 for(int i=3;i<=6;i++){
  assert(road.portal(w,hero)&&road.region==i);
  assert(!road.travel(i+1,w,hero));
  approach(2);assert(!road.portal(w,hero));
  for(int j=0;j<2;j++){
   approach(j);
   assert(road.nearNode(hero.pos)==j);
   if(i==3){
    for(int k=0;k<fps*2;k++)frame();
    frame({},true);
   }else if(i==4){
    frame({},false,false,true);
    for(int k=0;k<(j?fps*3/5:fps/6);k++)frame();
    frame({},false,true);
   }else if(i==5){
    frame({},true);frame({},false,false,false,true);
    for(int k=0;k<fps*2;k++)frame();
   }else{
    frame({},j==0,j==1);
    for(int k=0;k<fps;k++)frame();
    frame({},j==1,j==0);
   }
   assert(road.mask()==(j==0?1:3));
   int balance=road.points(w);
   road.claim(j);assert(road.points(w)==balance);
   MemoryRoad restored;
   restored.restore(road.worldBits(),road.skills(),road.story.pack(),w);
   assert(restored.travel(i,w,hero)&&restored.mask()==road.mask());
   road=restored;
  }
  approach(2);assert(road.portal(w,hero)&&road.story.playing);
  assert(!road.travel(0,w,hero));
  road.story.advance(0,true);road.story.decide(choices&(1<<(i-2)));
  assert(!road.story.complete(i));
  road.story.advance(0,true);assert(road.story.complete(i));
  if(i==3){
   approach(3);assert(road.portal(w,hero)&&road.region==2);
   assert(road.portal(w,hero)&&road.region==3);
   approach(2);
  }
 }
 assert(road.story.ending()&&road.portal(w,hero)&&!w.inside&&road.region==0);
 for(int i=0;i<3;i++){
  for(int k=0;k<3;k++)assert(road.train(i,w));
  assert(!road.train(i,w));
 }
 road.species=2;road.quality=0;
 MemoryRoad loaded;loaded.restore(road.worldBits(),road.skills(),road.story.pack(),w);
 assert(loaded.points(w)==6&&loaded.story.ending()==road.story.ending());
 assert(loaded.quality==0&&loaded.species==2&&loaded.hearts()==2&&loaded.pace()>1.2f);
 assert(loaded.travel(6,w,hero)&&loaded.mask()==3);
 w.boss.begin(hero,5);hero.hp=2;
 for(int i=0;i<fps*6;i++)loaded.sustain(hero,w,dt,false,false,5);
 assert(hero.hp==3&&!loaded.travel(0,w,hero));
 hero.pos={2030,0};w.boss.charge=3;
 assert(w.combat(hero,dt,false,false,true,loaded.reach(),loaded.pulsePower())==EchoWarden::Cue::Special);
 assert(w.boss.life==28);
}
int main(){
 for(int fps:{15,30,60,90,120})for(int routeBits=0;routeBits<32;routeBits++)route(fps,routeBits);
 MemoryRoad road; Whisperfall blank;Run hero;
 road.restore(0,0,0,blank);assert(road.quality==1&&!road.deep());
 road.restore(4095,1023,85,blank);
 assert(road.points(blank)==0&&road.worldBits()==0&&!road.story.ending());
 assert(!road.train(1,blank)&&!road.travel(3,blank,hero));
 for(float x:{303.f,1875.f,3250.f})for(float y:{-560.f,0.f,560.f})for(int i=0;i<360;i++){
  auto view=road.follow({x,y},float(i*BasinArt::Tau/360));
  assert(view.x>=-280.01f&&view.x<=3580.01f&&std::abs(view.y)<=594.01f);
  assert(std::hypot(view.x-x,view.y-y,view.lift)>=360.f);
 }
 for(int i=0;i<13;i++){
  auto b=road.button(i);
  assert(road.hit(b.x,b.y)==i&&b.x-b.w/2>0&&b.y+b.h/2<1);
  for(int j=0;j<i;j++){
   auto a=road.button(j);
   assert(std::abs(b.x-a.x)>(a.w+b.w)/2||std::abs(b.y-a.y)>(a.h+b.h)/2);
  }
 }
 for(auto pad:{blank.mapKey,PhoneInput::stick,PhoneInput::attack,PhoneInput::roam}){
  auto b=road.journal;
  assert(std::abs(b.x-pad.x)>(pad.w+b.w)/2||std::abs(b.y-pad.y)>(pad.h+b.h)/2);
 }
 for(int i=0;i<3;i++){
  BasinArt::Model skin;skin.face(i==1,i);
  assert(!skin.verts.empty());
  for(const auto& v:skin.verts)assert(std::isfinite(v.p.x+v.p.y+v.p.z));
 }
 puts("160 full Grotto-to-finale journeys passed with trials, checkpoints, travel, combat bonuses and phone controls.");
}
