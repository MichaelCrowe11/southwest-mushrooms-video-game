#pragma once
#include "RunRules.h"
namespace Spore {
// A call and response. Catch the note by crossing the wave safely,
// then return it while the guardian bows. Retreat costs no campaign HP.
struct Choir {
 enum Event { Quiet, Call, Miss, Answer, Retry, Heard };
 bool active=false,crossed=false,safe=false;
 int notes=0,hearts=3;
 float clock=0,previous=0;
 float radius()const{return std::clamp((clock-1.15f)*(595+notes*95),0.f,1100.f);}
 bool open()const{return safe&&clock>=2.45f;}
 Event tick(const Run& r,float dt,bool pulse,bool strike){
  float d=distanceTo(r.pos,{2800,0});
  if(d>1060){*this=Choir{};return Quiet;}
  if(!active){
   if(d>820)return Quiet;
   active=true;previous=d;return Call;
  }
  float before=radius();
  clock+=dt;
  if(!crossed&&clock>=1.15f&&before<=previous&&radius()>=d){
   crossed=true;safe=r.dash>0||r.height>25;
   if(!safe){
    if(--hearts==0){*this=Choir{};return Retry;}
    return Miss;
   }
  }
  previous=d;
  if(open()&&((pulse&&d<650)||(strike&&d<315))){
   if(++notes==3){*this=Choir{};return Heard;}
   safe=crossed=false;clock=0;return Answer;
  }
  if(clock>=4.45f){clock=0;safe=crossed=false;return Call;}
  return Quiet;
 }
 const char* hint()const{
  if(open())return "Move close and Pulse back";
  if(crossed)return safe?"Caught it! Wait for the bow":"Listen for the next call";
  return "Jump or dash through the ring";
 }
};
}
