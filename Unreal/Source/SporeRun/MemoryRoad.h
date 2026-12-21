#pragma once
#include "Whisperfall.h"
#include "MemoryStory.h"

namespace Spore {
// The first two stops share the basin. The grotto and the four seed
// chambers swap terrain at portals, without reloading the campaign.
struct MemoryRoad {
 static constexpr const char* places[]={"Dawn Refuge","Whisperfall","Lantern Grotto","Mycelial Depths","Sporewood Canopy","Ashen Kingdom","Mother Network"};
 static constexpr const char* endings[]={"","Hearth choir","Wind choir","Borrowed song","Last whistle"};
 static constexpr Point sites[]={{1050,-240},{1920,280},{2800,0},{320,0}};
 static constexpr Pad journal{.136f,.479f,.156f,.11f};
 static Pad button(int i){
  if(i<7)return {.185f,.187f+i*.106f,.278f,.094f};
  if(i<10)return {.663f,.209f+(i-7)*.148f,.577f,.126f};
  if(i<12)return {.516f+(i-10)*.297f,.686f,.277f,.126f};
  return {.663f,.86f,.577f,.115f};
 }
 static int hit(float u,float v){
  for(int i=0;i<13;i++)if(button(i).contains(u,v))return i;
  return -1;
 }
 MemoryStory story;
 int region=0,shards=0,visited=0,level[3]={},species=0,quality=1;
 float regen=0;
 bool deep()const{return region>=3;}
 bool reached(int i,const Whisperfall& w)const{
  if(i==0)return true;
  if(i==1)return w.seen&(1<<Whisperfall::Falls);
  if(i==2)return w.defeated;
  return i>=3&&i<=6&&(visited&(1<<(i-3)));
 }
 int mask()const{return deep()?(shards>>((region-3)*2))&3:0;}
 // Shorten the boom in the same direction before it leaves the clear
 // walkway. Lift it overhead at the edge so it never enters the courier.
 struct View {float x,y,lift;};
 static View follow(Point p,float yaw){
  const float dx=-575*std::cos(yaw),dy=-575*std::sin(yaw);
  auto fraction=[](float pos,float step,float lo,float hi){
   if(step>0)return std::min(1.f,(hi-pos)/step);
   if(step<0)return std::min(1.f,(lo-pos)/step);
   return 1.f;
  };
  float k=std::min(fraction(p.x,dx,-280,3580),fraction(p.y,dy,-594,594));
  return {p.x+dx*k,p.y+dy*k,207+216*(1-k)};
 }
 int nearNode(Point p)const{
  if(deep())for(int i=0;i<4;i++)
   if((i>=2||!(mask()&(1<<i)))&&distanceTo(p,sites[i])<200)return i;
  return -1;
 }
 int goal()const{return !(mask()&1)?0:!(mask()&2)?1:2;}
 void claim(int i){
  if(deep()&&i>=0&&i<2)shards|=1<<((region-3)*2+i);
 }
 int earned(const Whisperfall& w)const{
  int n=w.found();
  for(int i=0;i<8;i++)n+=(shards>>i)&1;
  return n;
 }
 int points(const Whisperfall& w)const{return earned(w)-level[0]-level[1]-level[2];}
 bool train(int i,const Whisperfall& w){
  if(i<0||i>2||level[i]>=3||points(w)<=0)return false;
  ++level[i];return true;
 }
 int worldBits()const{return shards|(visited<<8);}
 int skills()const{return level[0]|(level[1]<<2)|(level[2]<<4)|(species<<6)|((quality+1)<<8);}
 void restore(int world,int upgrades,int answers,const Whisperfall& w){
  *this=MemoryRoad{};
  if(w.choice&&world>=0&&world<4096){
   int accepted=0;
   for(int i=0;i<4;i++){
    if(!(world&(256<<i)))break;
    visited|=1<<i;
    shards|=world&(3<<(2*i));
    if(((shards>>(2*i))&3)!=3||answers<0||answers>255)break;
    int a=(answers>>(2*i))&3;
    if(a!=1&&a!=2)break;
    accepted|=a<<(2*i);
   }
   story.restore(accepted);
  }
  if(upgrades<0||upgrades>1023)return;
  int tier=(upgrades>>8)&3;
  quality=tier?tier-1:1;
  species=std::min(2,(upgrades>>6)&3);
  for(int i=0;i<3;i++)level[i]=std::min(points(w),(upgrades>>(i*2))&3);
 }
 bool travel(int to,Whisperfall& w,Run& r,bool back=false){
  if(story.playing||w.boss.active||w.scene!=Whisperfall::Scene::None||!reached(to,w))return false;
  region=to;w.inside=to>=2;w.chart=w.airUsed=false;w.tracking=-1;
  r.act=Act::Rescue;r.height=r.vz=r.dash=0;r.dir={back?-1.f:1.f,0};
  r.pos=to==0?Point{150,820}:to==1?Point{4610,-550}:to==2?Point{3100,0}:
    back?Point{2660,0}:Point{560,0};
  return true;
 }
 bool portal(Whisperfall& w,Run& r){
  if(!w.inside||!w.choice||story.playing||w.scene!=Whisperfall::Scene::None||w.boss.active)return false;
  int node=nearNode(r.pos);
  if(node==3)return travel(region-1,w,r,true);
  if(!deep()){
   if(w.locate(r.pos)!=Whisperfall::Seed)return false;
  }else{
   if(node!=2||mask()!=3)return false;
   if(!story.complete(region))return story.start(region,w.choice);
   if(region==6)return travel(0,w,r);
  }
  int next=deep()?region+1:3;
  visited|=1<<(next-3);
  return travel(next,w,r);
 }
 // Three lineages. Chestnut starts with the standard courier kit.
 // Blue oyster floats longer. Lion's mane protects one extra heart.
 int hearts()const{return (species==2)+(level[0]>=1);}
 float reach()const{return level[1]*110.f;}
 int pulsePower()const{return level[1]>=3?3:level[1]>=2?1:0;}
 float pace()const{return 1.f+.075f*level[2];}
 void sustain(Run& r,const Whisperfall& w,float dt,bool glide,bool jump,int cap){
  if(!w.boss.active||level[0]<2||r.hp>=cap)regen=0;
  else if((regen+=dt)>=(level[0]==3?5:9)){++r.hp;regen=0;}
  float bonus=level[2]>=2?.18f:0.f;
  if((story.pack()&3)==1)bonus+=.11f;
  if((story.pack()&3)==2&&glide&&r.vz<0)bonus+=.35f;
  if(glide&&r.height>0&&r.vz<0)bonus+=(species==1?.20f:0)+(level[2]==3?.25f:0);
  r.energy=std::min(1.f,r.energy+dt*bonus);
  if(jump&&r.height==0&&level[2]==3)r.energy=std::min(1.f,r.energy+.09f);
 }
};
}
