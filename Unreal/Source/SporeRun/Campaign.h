#pragma once
#include "RunRules.h"
#include "Strike.h"

namespace Spore {
// Only durable milestones are serialized. No actors or partial collisions.
struct Campaign {
 Run run;
 Strike strike;
 float clock=0;
 bool queuedTap=false,queuedDash=false;
 int stage=0, endings=0, row=0, harvest=0;
 float distance=0,boostCooldown=0,smashFlash=0;
 int streak=0;
 // Keep moving to the tapped lane after release. Analog input takes over immediately.
 int targetLane=0;
 bool steering=false;
 void steer(int index){targetLane=std::clamp(index,-1,1);steering=true;}
 static float markerX(int index,float travel){
  return index*300.f-300.f-std::fmod(travel,300.f);
 }
 bool waiting=true, failed=false;
 static constexpr int Rows=18;
 static constexpr float Gap=725;
 bool arcade() const {return stage==0||(stage>=3&&stage<=6);}
 int route() const {return stage==0?0:stage-2;}
 bool hurdle(int i) const {return i%3==2;}
 float lane(int i) const {
  constexpr int pattern[]={0,1,0,-1,0,0,1,0,0,-1,0,0,-1,0,0,1,0,0};
  return 210.f*pattern[(i+3*route())%Rows]*(route()%2?-1:1);
 }
 float speed() const {return 540.f+route()*63.f;}
 int quota() const {return 5+route();}
 void load(int index,int paths){
  strike=Strike{};clock=0;queuedTap=queuedDash=false;
  stage=std::clamp(index,0,8);endings=paths&3;
  steering=false;targetLane=0;
  row=harvest=streak=0;distance=boostCooldown=smashFlash=0;waiting=true;failed=false;run=Run{};
  if(stage==2){run.pos=Run::lake;run.begin(Act::Choice);}
  if(stage==7){run.crew=true;run.begin(Act::Gate);}
 }
 void tick(float dt,Point stick,bool jump,bool dash,bool glide,bool pulse,bool attack=false){
  if(waiting){
   if(pulse||jump){
    if(stage==8)load(0,endings);
    waiting=failed=false;
   }
   return;
  }
  if(arcade()){
   boostCooldown=std::max(0.f,boostCooldown-dt);
   smashFlash=std::max(0.f,smashFlash-dt);
   dash=dash&&boostCooldown<=0;
   if(dash){run.dash=.22f;boostCooldown=1.25f;}
  }
  queuedTap|=attack;queuedDash|=dash&&(arcade()||run.energy>=.5f);
  clock+=dt*60;
  bool landed=false;
  while(clock>=1){
   clock-=1;
   landed|=strike.tick(queuedTap,run.height>24||jump||run.vz>100,queuedDash);
   queuedTap=queuedDash=false;
  }
  if(strike.stop>0){if(jump)run.jumpBuffer=.12f;return;}
  const int m=strike.move;
  if(m==5&&strike.age<=Strike::contact[m]){run.vz=-1500;jump=glide=false;}
  if(arcade()){
   run.time+=dt;
   run.jumpInput(dt,jump);
   run.vz-=1550*dt;
   run.height=std::max(0.f,run.height+run.vz*dt);
   if(run.height==0)run.vz=0;
   if(std::abs(stick.y)>.15f)steering=false;
   if(steering){
    const float step=1100.f*dt;
    run.pos.y+=std::clamp(210.f*targetLane-run.pos.y,-step,step);
   }else run.pos.y=std::clamp(run.pos.y+std::clamp(stick.y,-1.f,1.f)*620*dt,-250.f,250.f);
   const float boost=std::min(dt,run.dash);
   float before=distance;
   distance+=speed()*dt+boost*600;
   run.dash-=boost;
   if(distance>=(row+1)*Gap){
    if(hurdle(row)){
     const bool breakThrough=boost>0&&before+boost*(speed()+600)>=(row+1)*Gap;
     const bool hit=m&&strike.age>=Strike::contact[m]-3&&strike.age<=Strike::contact[m]+6;
     if(hit||breakThrough){
      if(hit)strike.impact();
      ++streak;smashFlash=.48f;boostCooldown=0;
      if(streak%3==0&&run.hp<3)++run.hp;
     }else if(run.height<56){--run.hp;streak=0;}
    }
    else if(std::abs(run.pos.y-lane(row))<84)++harvest;
    ++row;
    if(!run.hp||(row==Rows&&harvest<quota())){load(stage,endings);failed=true;}
    else if(row==Rows)load(stage+1,endings);
   }
   return;
  }
  if(run.battle()&&m){
   float d=distanceTo(run.pos,Run::boss);
   if(d>1){
    run.dir={(Run::boss.x-run.pos.x)/d,-run.pos.y/d};
    if(strike.age<Strike::contact[m]){
     float step=std::min(std::max(0.f,d-235.f),dt*(m==4?1900:390));
     run.pos.x+=run.dir.x*step;run.pos.y+=run.dir.y*step;
    }
   }
   if(landed&&run.open()&&d<=std::min(520,Strike::reach[m]+130)){
    run.action();strike.impact();pulse=false;
   }
  }
  if(pulse||(dash&&run.act==Act::Choice)){run.action(!pulse);dash=false;}
  run.tick(dt,stick,jump,dash,glide);
  if(stage==1&&run.act==Act::Choice)load(2,endings);
  else if(run.act==Act::Ending)load(stage+1,stage==2?endings|(run.crew?1:2):endings);
 }
};
}
