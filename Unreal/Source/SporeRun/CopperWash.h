#pragma once
#include "Strike.h"
#include <algorithm>
#include <cmath>

namespace Spore {
// The prologue runs before the first trail. Units are cm and 1/60 second.
// One fixed step per sample keeps the warning, invulnerability and strike
// windows identical on a 30 Hz device and a high-refresh display.
struct CopperWash {
 Strike strike;
 int hp=10, hearts=3, phase=0, guard=0, dodge=0, jump=0, hurt=0, impact=0, counters=0;
 float x=280, z=0, mark=0, clock=0;
 bool timed=false;
 int earlyLeap=0,earlyDash=0;
 bool chainHeld=false;
 void holdCombo(bool held){
  // Extend just one grounded combo. A dodge or Echo needs a fresh press.
  chainHeld=held&&!strike.echo;
 }
 bool awake=false, blocked=false, tap=false, leap=false, burst=false;
 bool won()const{return hp==0;}
 bool lost()const{return hearts==0;}
 bool cue()const{return phase>=82&&phase<157;}
 bool counter()const{return phase>=127&&phase<157;}
 bool evadeNow()const{return phase>=142&&phase<157&&std::abs(mark-x)<126&&dodge==0;}
 bool armored()const{return hp<=5&&phase<127;}
 void frame(float axis){
  if(leap)earlyLeap=8;
  if(burst)earlyDash=8;
  leap=burst=false;
  const bool launch=earlyLeap&&jump==0;
  const bool roll=earlyDash&&dodge==0;
  const bool follow=chainHeld&&!strike.echo&&strike.queued==0&&
   (strike.move==1||strike.move==2)&&strike.age>=Strike::length[strike.move]-3;
  bool hit=strike.tick(tap||follow,jump>4||launch,roll);
  tap=false;
  if(strike.stop)return;
  if(launch){jump=46;earlyLeap=0;}
  if(roll){timed=evadeNow();dodge=52;earlyDash=0;}
  if(earlyLeap)--earlyLeap;
  if(earlyDash)--earlyDash;
  if(jump>0)--jump;
  z=132.f*std::sin(jump*3.14159265f/46);
  if(dodge>0)--dodge;
  if(hurt>0)--hurt;
  if(impact>0)--impact;
  if(guard>0)--guard;
  const int m=strike.move;
  if(m==5&&strike.age<=10){jump=std::max(0,jump-5);z=std::max(0.f,z-27);}
  x+=std::clamp(axis,-1.f,1.f)*(dodge>40?16.f:5.f);
  if(m&&strike.age<Strike::contact[m])x-=m==6?44.f:m==4?29.f:7.f;
  x=std::clamp(x,175.f,550.f);
  if(hit&&x<=Strike::reach[m]){
   blocked=armored()&&m!=6;
   if(blocked)guard=16;
   else{
    const bool parry=counter();
    const int old=hp;
    hp=std::max(0,hp-Strike::power[m]*(parry?2:1));
    impact=14;strike.impact();
    if(parry){++counters;phase=157;timed=false;}
    if(old>5&&hp<=5&&hp>0)phase=81;
   }
  }
  if(won())return;
  if(++phase==82){mark=x;timed=false;}
  if(phase==157&&timed){
   strike.prime();timed=false;
  }
  if(phase==157&&std::abs(mark-x)<126&&z<54&&dodge<=33){
   --hearts;hurt=28;x=std::min(490.f,x+64);
  }
  if(phase>=234)phase=0;
 }
 void tick(float dt,float axis,bool attack,bool jumping,bool dash){
  if(won()||lost())return;
  awake|=attack||jumping||dash||std::abs(axis)>.15f;
  if(!awake)return;
  tap|=attack;leap|=jumping;burst|=dash;
  clock+=std::clamp(dt,0.f,.15f)*60;
  while(clock>=1&&!won()&&!lost()){clock-=1;frame(axis);}
 }
};
}
