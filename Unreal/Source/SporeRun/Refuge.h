#pragma once
#include "RunRules.h"
namespace Spore {
// All rewards are idempotent and stored in the existing save slot.
// The third bell is above the ledge. A dash recharges as the silver pin is equipped.
struct Refuge {
 enum class Event { None, Invitation, Find, Cross, Finish, Lantern, Pin, Incomplete };
 static constexpr Point keeper{282,948};
 static constexpr Point bells[]={{-362,826},{758,655},{1290,961}};
 int found=0;
 bool accepted=false,finished=false,pin=false;
 int count()const{return (found&1)+((found>>1)&1)+((found>>2)&1);}
 int rank()const{return finished?3:count()>0?2:1;}
 int pack()const{return found|(accepted?8:0)|(finished?16:0)|(pin?32:0);}
 void restore(int bits){
  accepted=(bits&8)!=0;found=accepted?bits&7:0;
  finished=found==7&&(bits&16);pin=finished&&(bits&32);
 }
 bool near(Point p)const{return distanceTo(p,keeper)<199;}
 Event speak(){
  if(!accepted){accepted=true;return Event::Invitation;}
  if(finished){pin=!pin;return pin?Event::Pin:Event::Lantern;}
  if(found!=7)return Event::Incomplete;
  finished=true;return Event::Finish;
 }
 bool visible(int i)const{return accepted&&!finished&&!(found&(1<<i));}
 Point next(Point pos)const{
  Point q=keeper;float d=1e6f;
  for(int i=0;i<3;i++)if(visible(i)&&distanceTo(pos,bells[i])<d){q=bells[i];d=distanceTo(pos,q);}
  return q;
 }
 Event collect(Point p,float height){
  for(int i=0;i<3;i++)if(visible(i)&&distanceTo(p,bells[i])<104){
   if(i==2&&height<35)return Event::Cross;
   found|=1<<i;return Event::Find;
  }
  return Event::None;
 }
 void explore(Run& run,float dt,Point move,bool jump,bool dash,bool glide,float pace=1.f)const{
  run.act=Act::Rescue;
  run.tick(dt,move,jump,dash,glide,true,pace);
 }
 void train(Run& run,float dt)const{
  if(count()>=1)run.energy=std::min(1.f,run.energy+dt*(pin?.42f:.08f));
  if(finished&&!pin&&run.battle()&&!run.evaded&&!run.touched&&run.round==0&&run.phase==0)
   run.hp=4;
 }
};
}
