#pragma once

namespace Spore {
// Fixed 60 Hz ticks. Export the integer-only controller with export_strike.py.
struct Strike {
 int move=0,age=0,chain=0,window=0,queued=0,dashTime=0,stop=0,echo=0;
 static constexpr int contact[]={0,5,7,12,7,10,8};
 static constexpr int length[]={0,17,20,33,27,34,31};
 static constexpr int power[]={0,1,1,3,2,3,4};
 static constexpr int reach[]={0,290,305,370,395,420,520};
 static constexpr int freeze[]={0,3,4,7,5,7,8};
 bool tick(bool tap,bool air,bool dash){
  // A jab can bank the cross and spin. Never bank repeated combos.
  if(tap&&queued<(move==1?2:1))++queued;
  if(dash)dashTime=16;
  if(stop>0){--stop;return false;}
  if(window>0)--window;
  if(move>0&&++age>=length[move]){move=0;age=0;}
  if(queued>0&&move==0){
   move=echo>0?6:air?5:dashTime>0?4:window>0?chain+1:1;
   chain=move<3?move:0;
   window=chain>0?length[move]+21:0;
   --queued;
   if(move>=3)queued=0;
   dashTime=echo=0;
  }
  if(dashTime>0)--dashTime;
  if(echo>0)--echo;
  return move>0&&age==contact[move];
 }
 void prime(){
  // A new press is required. Cancel old buffered attacks on the dodge.
  move=age=window=queued=chain=dashTime=stop=0;
  echo=60;
 }
 void impact(){stop=freeze[move];}
};
}
