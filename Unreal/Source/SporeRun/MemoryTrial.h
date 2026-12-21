#pragma once
#include "RunRules.h"

namespace Spore {

// One transient challenge at a time. The campaign owns shard persistence.
// Inputs are tap edges, sampled after movement. Leaving cancels the attempt.
struct MemoryTrial {
 const char* hint()const{return cue;}
 bool step(int region,int node,const Run& run,float dt,bool pulse,bool attack){
  if(region<3||region>6||node<0||node>1){
   *this=MemoryTrial{};
   return false;
  }
  if(region!=area||node!=slot){
   *this=MemoryTrial{};
   area=region;slot=node;anchor=run.pos;
  }
  if(done)return false;
  if(!std::isfinite(dt)||dt<0)dt=0;
  switch(area){
   case 3:done=listen(run,dt,pulse,attack);break;
   case 4:done=bell(run,attack);break;
   case 5:done=kiln(run,dt,pulse);break;
   case 6:done=echo(dt,pulse,attack);break;
  }
  if(done)cue="Memory shard recovered";
  return done;
 }

private:
 int area=0,slot=-1;
 Point anchor{};
 float clock=0;
 bool armed=false,done=false;
 const char* cue="";

 // Measure displacement from the listening spot, not the previous frame.
 bool listen(const Run& run,float dt,bool pulse,bool attack){
  if(run.height>0||run.dash>0||attack||distanceTo(anchor,run.pos)>6.f){
   clock=0;anchor=run.pos;
   cue="Stay still to hear the well";
   return false;
  }
  clock+=dt;
  if(clock<.4f)cue="Hold still  /  Listening...";
  else if(clock<.8f)cue="Hold still  /  One whistle";
  else if(clock<1.2f)cue="Hold still  /  Two whistles";
  else{
   cue=slot?"Pulse to catch the reply":"Pulse to catch the call";
   return pulse;
  }
  return false;
 }

 bool bell(const Run& run,bool attack){
  const bool rightWay=slot?run.vz<=0:run.vz>=0;
  if(run.height>=35.f&&rightWay){
   cue="Attack now to ring the bell!";
   return attack;
  }
  cue=slot?"Jump, then Attack on the way down":"Jump, then Attack on the way up";
  return false;
 }

 // Prime the cold seam, then cross its centre while the flame is out.
 bool kiln(const Run& run,float dt,bool pulse){
  if(pulse){
   armed=true;clock=0;
  }else if(armed)clock+=dt;
  if(!armed||clock>=3.f){
   cue=armed?"Flame relit  /  Pulse to cool the ash":"Pulse to cool the ash, then Dash through";
   return false;
  }
  const Point centre=slot?Point{1920,280}:Point{1050,-240};
  if(run.dash>0&&distanceTo(run.pos,centre)<=115.f)return true;
  cue=clock<1.f?"Dash through the shard  /  3s":
      clock<2.f?"Dash through the shard  /  2s":"Dash through the shard  /  1s";
  return false;
 }

 // The second root reverses the call and answer. A chord cannot play both.
 bool echo(float dt,bool pulse,bool attack){
  const bool call=slot?attack:pulse;
  const bool reply=slot?pulse:attack;
  if(!armed){
   if(!call||reply){
    if(clock<0){clock+=dt;return false;}
    cue=slot?"Attack to call the root":"Pulse to call the root";
    return false;
   }
   armed=true;clock=0;
  }else{
   clock+=dt;
   if(clock>=2.5f||call||(reply&&clock<.9f)){
    armed=false;
    cue=clock>=2.5f?"Echo faded  /  Try again":"Missed beat  /  Try again";
    clock=-.7f;
    return false;
   }
   if(reply)return true;
  }
  cue=clock<.45f?"Wait for the echo  /  1":
      clock<.9f?"Wait for the echo  /  2":slot?"Pulse now!":"Attack now!";
  return false;
 }
};
}
