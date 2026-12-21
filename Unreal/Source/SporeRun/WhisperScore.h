#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace Spore {
// Original eight-bar cue in D minor. The same clock drives the outdoor, vault and fight arrangements.
struct Score {
 static constexpr int rate=24000;
 static constexpr double tau=6.283185307179586;
 unsigned state=13837;
 int frame=0;
 double air=0,water=0,thud=0,inside=0,tension=0,rush=0;
 double step=-1,hit=-1,shine=-1;
 double callAge=-1;
 void whistle(){callAge=0;}
 void feet(){step=0;}
 void impact(){hit=0;}
 void chime(){shine=0;}
 static double tone(double hz,double t){return sin(tau*hz*t);}
 int16_t sample(bool cave,bool fight,double falls){
  inside+=((cave?1.:0)-inside)*.00021;
  tension+=((fight?1.:0)-tension)*.00031;
  rush+=(falls-rush)*.00028;
  state=state*1664525u+1013904223u;
  double hiss=(state>>8)/8388608.-1;
  air+=.029*(hiss-air);water+=.31*(hiss-water);thud+=.017*(hiss-thud);
  constexpr int pulse=15000,bar=4*pulse;
  int measure=frame/bar,slot=(frame/pulse)%4;
  double t=double(frame)/rate,u=double(frame%bar)/rate,v=double(frame%pulse)/rate;
  static constexpr double cello[]={73.416,58.27,87.307,65.406,73.416,49,58.27,55};
  static constexpr double flute[]={293.665,440,523.25,440,349.23,293.665,233.08,0,261.63,349.23,440,523.25,392,329.63,261.63,0,
   293.665,440,587.33,659.25,587.33,392,349.23,0,349.23,466.16,587.33,523.25,440,329.63,277.18,0};
  double root=cello[measure],melody=flute[measure*4+slot];
  double bow=std::min(1.,u*4)*std::min(1.,(2.5-u)*3);
  double a=root*u*tau+.052*sin(31*t);
  double mix=.095*bow*(sin(a)+.62*sin(a*2.004)+.5*sin(a*3)+.37*sin(a*4.012)+.18*sin(6*a));
  double breath=sin(v*5.026548)*exp(-1.85*v);
  if(melody>0){
   double f=tau*melody*v+.08*sin(v*29);
   mix+=.14*breath*(1-.46*tension)*(sin(f)+.21*sin(2*f)+.095*sin(3*f));
   mix+=inside*.093*std::min(1.,v*220)*exp(-6*v)*(sin(2*f)+.55*sin(4.02*f));
  }
  double drum=fmod(v,.3125);
  mix+=tension*std::min(1.,drum*430)*exp(-13*drum)*(.18*tone(62,drum)+.17*tone(151,drum)+air*.26);
  mix+=(.085+.033*sin(t*1.88495))*air+(.09*rush+.017*inside)*water;
  if(step>=0){
   mix+=std::min(1.,step*580)*exp(-35*step)*(.28*water+.16*tone(115,step)+.44*thud);
   step=step>.18?-1:step+1./rate;
  }
  if(hit>=0){
   mix+=std::min(1.,hit*880)*exp(-13*hit)*(.24*tone(122/(1+hit*7),hit)+.34*water);
   hit=hit>.54?-1:hit+1./rate;
  }
  if(callAge>=0){
   for(int i=0;i<2;i++){
    double age=callAge-.39*i;
    if(age>=0&&age<.34){
     double env=sin(tau*.5*age/.34);
     mix+=.24*env*env*tone((i?873.:659.)+12*age,age);
    }
   }
   callAge=callAge>.74?-1:callAge+1./rate;
  }
  if(shine>=0){
   mix+=std::min(1.,shine*185)*exp(-4*shine)*(.18*tone(880,shine)+.11*tone(1320,shine));
   shine=shine>1.45?-1:shine+1./rate;
  }
  frame=(frame+1)%(8*bar);
  return int16_t(std::clamp(mix,-.98,.98)*24600);
 }
};
}
