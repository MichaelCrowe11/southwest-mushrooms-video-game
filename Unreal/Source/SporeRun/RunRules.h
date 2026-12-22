#pragma once
#include <cmath>
#include <algorithm>

namespace Spore {
struct Point {float x,y;};
inline float distanceTo(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
enum class Act { Dawn, Rescue, Lake, Choice, Gate, Heart, Dive, Ending };
struct Run {
 Act act=Act::Dawn;
 Point pos{0,0},dir{1,0};
 float height=0,vz=0,energy=1,time=0,dash=0,flash=0,phase=0;
 int rings=0,hp=3,hits=0,perfect=0,round=0;
 bool crew=false,touched=false,evaded=false,struck=false;
 float since=0,jumpBuffer=0;
 void jumpInput(float dt,bool pressed){
  jumpBuffer=pressed?.12f:std::max(0.f,jumpBuffer-dt);
  if(height<=0&&jumpBuffer>0){vz=660;jumpBuffer=0;}
 }
 static constexpr Point trail[]={{420,0},{760,-220},{1120,170},{1470,0}};
 static constexpr Point air[]={{2900,300},{3200,510},{3550,140},{3410,-300},{3020,-570},{2630,-260}};
 static constexpr Point lake{2000,0},boss{3000,0};
 bool battle() const{return act==Act::Gate||act==Act::Heart;}
 bool inward() const{return act==Act::Heart&&round%2==0;}
 bool open() const{return touched&&!struck&&since>=.09f;}
 Point aim() const{return act==Act::Dive?air[rings]:act==Act::Dawn?trail[rings]:battle()?boss:lake;}
 float wave()const{
  float travel=std::max(0.f,phase-.88f)*(act==Act::Heart?440.f:380.f);
  return inward()?std::max(0.f,900-travel):travel;
 }
 void begin(Act a){
  act=a;time=phase=since=0;touched=evaded=struck=false;round=hits=0;
  height=vz=dash=jumpBuffer=0;
  if(a==Act::Dive){rings=0;pos={2640,0};}
  if(battle()){pos={2640,0};hp=3;dir={1,0};}
 }
 void action(bool alternate=false){
  if(act==Act::Choice){crew=!alternate;begin(Act::Gate);return;}
  if(act==Act::Ending){*this=Run{};return;}
  if(battle()&&open()&&distanceTo(pos,boss)<=520){
   struck=true;flash=.38f;
   if(evaded&&since<=.77f){++perfect;hp=hp<3?hp+1:hp;}
   if(++hits==3)begin(act==Act::Gate?(crew?Act::Heart:Act::Dive):Act::Ending);
  }
 }
 void tick(float dt,Point stick,bool jump,bool burst,bool glide,bool roam=false,float pace=1.f){
  time+=dt;flash=std::max(0.f,flash-dt);
  if(act==Act::Lake){if(time>=7)begin(Act::Choice);return;}
  if(act==Act::Choice||act==Act::Ending)return;
  float mag=std::hypot(stick.x,stick.y);
  if(mag>.1f)dir={stick.x/mag,stick.y/mag};
  jumpInput(dt,jump);
  if(burst&&energy>=.5f&&dash<=0){dash=.17f;energy-=.5f;}
  energy=std::min(1.f,energy+dt*.29f);
  vz-=dt*1550;
  if(glide&&act!=Act::Dawn&&vz< -120&&energy>0){vz=-120;energy=std::max(0.f,energy-dt*.66f);}
  height=std::max(0.f,height+vz*dt);
  if(height==0)vz=0;
  float speed=dash>0?1450.f:mag>.1f?std::min(1.f,mag)*(battle()?435:575)*pace:0;
  dash=std::max(0.f,dash-dt);
  pos.x=std::clamp(pos.x+dir.x*speed*dt,roam?-1590.f:-650.f,roam?5060.f:3900.f);
  pos.y=std::clamp(pos.y+dir.y*speed*dt,-1300.f,1300.f);
  if(act==Act::Dawn&&distanceTo(pos,aim())<100&&(rings!=2||height>32)){
   flash=.32f;if(++rings==4)begin(Act::Rescue);
  }
  if(!roam&&act==Act::Rescue&&distanceTo(pos,lake)<120)begin(Act::Lake);
  if(act==Act::Dive){if(time>=18)begin(Act::Dive);else if(distanceTo(pos,aim())<110&&++rings==6)begin(Act::Ending);}
  if(!battle())return;
  float d=distanceTo(pos,boss);
  if(d>790){pos={boss.x+(pos.x-boss.x)*790/d,pos.y*790/d};d=790;}
  phase+=dt;
  if(phase>=4.25f){phase-=4.25f;++round;touched=evaded=struck=false;}
  if(touched)since+=dt;
  if(!touched&&phase>=.88f&&(inward()?wave()<=d+18:wave()>=d-18)){
   touched=true;since=0;evaded=height>29||dash>0;
   if(!evaded&&--hp==0){perfect=0;begin(act);}
  }
 }
};
}
