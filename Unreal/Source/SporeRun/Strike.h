#pragma once

namespace Spore {
// Shared fixed-step move controller. Durations in 60 Hz frames, reach in cm.
// Keep this integer-only subset in sync through Tools/export_strike.py.
struct Strike {
 int move=0,age=0,chain=0,window=0,queued=0,dashTime=0,stop=0;
 static constexpr int contact[]={0,5,7,12,7,10};
 static constexpr int length[]={0,17,20,33,27,34};
 static constexpr int power[]={0,1,1,3,2,3};
 static constexpr int reach[]={0,290,305,370,395,420};
 static constexpr int freeze[]={0,3,4,7,5,7};
 bool tick(bool tap,bool air,bool dash){
  if(tap)queued=14;
  if(dash)dashTime=16;
  if(stop>0){--stop;return false;}
  if(window>0)--window;
  if(move>0&&++age>=length[move]){move=0;age=0;}
  if(queued>0&&move==0){
   move=air?5:dashTime>0?4:window>0?chain+1:1;
   chain=move<3?move:0;
   window=chain>0?length[move]+21:0;
   queued=0;dashTime=0;
  }
  if(dashTime>0)--dashTime;
  if(queued>0)--queued;
  return move>0&&age==contact[move];
 }
 void impact(){stop=freeze[move];}
};
}
