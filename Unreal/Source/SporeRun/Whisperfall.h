#pragma once
#include "Refuge.h"
#include "Strike.h"
#include "PhoneInput.h"
namespace Spore {
struct EchoWarden {
 static constexpr Point heart{2460,0};
 int life=36,cycle=0,charge=0;
 float clock=0,beat=0,flare=0,burst=0;
 bool active=false,resolved=false,warned=false,tap=false,dodge=false;
 Strike combo;
 enum class Cue{None,Warn,Impact,Hurt,Parry,Special,Victory,Retry};
 bool second()const{return life<=18;}
 bool imploding()const{return cycle%2!=0;}
 float radius()const{
  float r=std::clamp((beat-.85f)*(second()?615.f:455.f),0.f,940.f);
  return imploding()?940-r:r;
 }
 void begin(Run& r,int hearts){
  *this=EchoWarden{};active=true;r.hp=hearts;
 }
 Cue step(Run& r,float dt,bool attack,bool dash,bool pulse,float reach=0,int bonus=0){
  if(!active)return Cue::None;
  const bool stageTwo=second();
  beat+=dt;burst=std::max(0.f,burst-dt);flare=std::max(0.f,flare-dt);
  float distance=distanceTo(heart,r.pos);
  tap|=attack;dodge|=dash;
  float period=second()?2.62f:3.55f;
  if(beat>=period){beat-=period;++cycle;resolved=warned=false;}
  bool hit=false;
  clock+=60*dt;
  while(clock>=1){
   clock-=1;hit|=combo.tick(tap,r.height>28,dodge);tap=dodge=false;
  }
  if(beat>=.85f&&!resolved&&(imploding()?radius()<=distance+20:radius()>=distance-20)){
   resolved=true;
   if(r.height>=33||r.dash>0){
    combo.prime();charge=std::min(3,charge+1);return Cue::Parry;
   }
   if(--r.hp<=0){
    *this=EchoWarden{};r.pos={1090,0};r.hp=3;r.height=r.vz=r.dash=0;r.energy=1;
    return Cue::Retry;
   }
   return Cue::Hurt;
  }
  Cue result=Cue::None;
  if(pulse&&charge==3){
   charge=0;life-=5+bonus;burst=.5f;flare=.45f;result=Cue::Special;
  }else if(hit&&distance<Strike::reach[combo.move]+72+reach){
   life-=Strike::power[combo.move];combo.impact();flare=.16f;charge=std::min(3,charge+1);result=Cue::Impact;
  }
  if(!stageTwo&&second()){beat=0;cycle=1;resolved=warned=false;}
  if(life<=0){life=0;active=false;return Cue::Victory;}
  if(result==Cue::None&&!warned){warned=true;return Cue::Warn;}
  return result;
 }
};
struct Whisperfall {
 enum Stop{Crossing,RefugeGate,Pool,Falls,Door,Warden,Seed,Count};
 enum class Event{None,Discovered,Welcome,Poor,Boots,Owned,Enter,Leave,Challenge,Roots,Homes};
 enum class Scene{None,Arrival,Memory,Choice,After};
 static constexpr Point sites[]={{-1160,-480},{282,948},{2000,0},{4920,-550},{410,0},{2460,0},{3200,0}};
 static constexpr const char* names[]={"Saffron Crossing","Dawn Refuge","Mirror Lake","Whisperfall","Return arch","Echo Warden","Heartseed"};
 static constexpr Pad mapKey{.136f,.335f,.156f,.11f};
 // A map list alongside the diagram preserves a generous touch target at phone sizes.
 static Pad row(int index){return {.79f,.26f+.145f*(index%4),.324f,.13f};}
 static Point plot(Point p,bool inside){
  return {.075f+.488f*(inside?(p.x-120)/3460:(p.x+1700)/6890),.471f+.234f*p.y/1400};
 }
 static Pad marker(int i){
  auto uv=plot(sites[i],i>=Door);
  return {uv.x,uv.y,.067f,.114f};
 }
 int seen=0,choice=0,tracking=-1;
 bool boots=false,defeated=false,inside=false,chart=false,airUsed=false;
 float reel=0;
 Scene scene=Scene::None;
 EchoWarden boss;
 int pack()const{return seen|(boots?128:0)|(defeated?256:0)|(choice<<9);}
 int found()const{int n=0;for(int i=0;i<Count;i++)n+=(seen>>i)&1;return n;}
 int amber()const{return found()-(boots?2:0);}
 void restore(int bits){
  *this=Whisperfall{};
  seen=bits&127;boots=(bits&128)&&found()>=2;defeated=(bits&256)!=0;
  int path=(bits>>9)&3;choice=defeated&&path<=2?path:0;
 }
 int first()const{return inside?Door:Crossing;}
 int end()const{return inside?Count:Door;}
 int locate(Point p)const{
  for(int i=first();i<end();i++)if(distanceTo(p,sites[i])<(i==Falls?222:i==Warden?292:200))return i;
  return -1;
 }
 bool pin(int i){
  if(i<first()||i>=end())return false;
  tracking=i;chart=false;return true;
 }
 bool select(float u,float v){
  for(int i=first();i<end();i++)if(row(i).contains(u,v)||marker(i).contains(u,v))return pin(i);
  return false;
 }
 void play(Scene s){scene=s;reel=0;chart=false;}
 void advance(float dt,bool skip){
  if(scene==Scene::None||scene==Scene::Choice)return;
  reel+=dt;
  if(skip||reel>=5.8f)play(scene==Scene::Memory?Scene::Choice:Scene::None);
 }
 Event decide(bool saveRoots){
  if(scene!=Scene::Choice||!defeated||choice)return Event::None;
  choice=saveRoots?1:2;play(Scene::After);tracking=Seed;
  return saveRoots?Event::Roots:Event::Homes;
 }
 Event visit(Run& r,bool pulse,bool extraHeart){
  int i=locate(r.pos);
  if(inside&&!defeated&&!boss.active&&r.pos.x>=1640){
   boss.begin(r,extraHeart?4:3);tracking=Warden;return Event::Challenge;
  }
  if(i<0)return Event::None;
  bool fresh=!(seen&(1<<i));seen|=1<<i;
  if(tracking==i)tracking=-1;
  if(pulse&&i==Crossing){
   if(boots)return Event::Owned;
   if(amber()<2)return Event::Poor;
   boots=true;return Event::Boots;
  }
  if(pulse&&(i==Falls||i==Door)){
   inside=i==Falls;r.pos=inside?Point{535,0}:Point{4560,-550};
   r.height=r.vz=r.dash=0;r.dir={inside?1.f:-1.f,0};
   tracking=inside?(defeated?Seed:Warden):Crossing;
   if(inside&&!(seen&(1<<Door)))play(Scene::Arrival);
   return inside?Event::Enter:Event::Leave;
  }
  if(i==Seed&&defeated&&!choice){play(Scene::Memory);return Event::Welcome;}
  if(!fresh)return Event::None;
  return i==Crossing?Event::Welcome:Event::Discovered;
 }
 void locomotion(Run& r,float dt,Point move,bool jump,bool dash,bool glide,const Refuge& village,float pace=1.f){
  if(r.height<=0)airUsed=false;
  if(boots&&jump&&!airUsed&&r.height>0){r.vz=594;airUsed=true;jump=false;r.jumpBuffer=0;}
  if(choice==1)r.energy=std::min(1.f,r.energy+dt*.28f);
  village.explore(r,dt,move,jump,dash,glide,pace);
  if(inside){
   r.pos.x=std::clamp(r.pos.x,303.f,3430.f);
   float width=r.pos.x>1590&&r.pos.x<3200?774.f:435.f;
   r.pos.y=std::clamp(r.pos.y,-width,width);
   if(boss.active){
    float d=distanceTo(r.pos,EchoWarden::heart);
    float a=d<1?3.14159f:std::atan2(r.pos.y,r.pos.x-2460);
    d=std::clamp(d,196.f,826.f);
    r.pos={2460+std::cos(a)*d,std::sin(a)*d};
   }
  }else if(r.pos.y>-704&&r.pos.y< -260)r.pos.x=std::max(-1230.f,r.pos.x);
 }
 EchoWarden::Cue combat(Run& r,float dt,bool attack,bool dash,bool pulse,float reach=0,int bonus=0){
  auto result=boss.step(r,dt,attack,dash,pulse,reach,bonus);
  if(result==EchoWarden::Cue::Victory){defeated=true;tracking=Seed;seen|=1<<Warden;}
  return result;
 }
 void leave(){inside=chart=airUsed=false;tracking=-1;boss=EchoWarden{};play(Scene::None);}
};
}
