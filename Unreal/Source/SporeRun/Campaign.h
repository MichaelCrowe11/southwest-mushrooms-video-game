#pragma once
#include "RunRules.h"

namespace Spore {
// Only durable milestones are serialized. No actors or partial collisions.
struct Campaign {
 Run run;
 int stage=0, endings=0, row=0, harvest=0;
 float distance=0;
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
  stage=std::clamp(index,0,8);endings=paths&3;
  row=harvest=0;distance=0;waiting=true;failed=false;run=Run{};
  if(stage==2){run.pos=Run::lake;run.begin(Act::Choice);}
  if(stage==7){run.crew=true;run.begin(Act::Gate);}
 }
 void tick(float dt,Point stick,bool jump,bool dash,bool glide,bool pulse){
  if(waiting){
   if(pulse||jump){
    if(stage==8)load(0,endings);
    waiting=failed=false;
   }
   return;
  }
  if(arcade()){
   run.time+=dt;
   if(jump&&run.height==0)run.vz=660;
   run.vz-=1550*dt;
   run.height=std::max(0.f,run.height+run.vz*dt);
   if(run.height==0)run.vz=0;
   run.pos.y=std::clamp(run.pos.y+std::clamp(stick.y,-1.f,1.f)*620*dt,-250.f,250.f);
   distance+=speed()*dt;
   if(distance>=(row+1)*Gap){
    if(hurdle(row)){if(run.height<56)--run.hp;}
    else if(std::abs(run.pos.y-lane(row))<84)++harvest;
    ++row;
    if(!run.hp||(row==Rows&&harvest<quota())){load(stage,endings);failed=true;}
    else if(row==Rows)load(stage+1,endings);
   }
   return;
  }
  if(pulse||(dash&&run.act==Act::Choice)){run.action(!pulse);dash=false;}
  run.tick(dt,stick,jump,dash,glide);
  if(stage==1&&run.act==Act::Choice)load(2,endings);
  else if(run.act==Act::Ending)load(stage+1,stage==2?endings|(run.crew?1:2):endings);
 }
};
}
