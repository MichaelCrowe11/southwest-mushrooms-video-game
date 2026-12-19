#include "../Source/SporeRun/CopperWash.h"
#include <cassert>
#include <cstdio>
int main(){
 for(int hz:{15,30,60,90,120}){
  const float dt=1.f/hz;
  Spore::CopperWash duel,idle,evade;
  for(int i=0;i<hz*15;i++)idle.tick(dt,0,false,false,false);
  assert(idle.hearts==3&&!idle.awake);
  for(int i=0;i<hz*15;i++){
   idle.tick(dt,0,false,i==0,false);
   bool tap=duel.hp>5?(i%(hz/4)==0):duel.counter()&&duel.phase<=133&&duel.strike.move==0;
   duel.tick(dt,0,tap,false,false);
   evade.tick(dt,0,false,i==0||(evade.phase>=132&&evade.phase<140),false);
  }
  assert(idle.lost()&&!idle.won());
  assert(duel.won()&&duel.counters>=1&&duel.hearts==3);
  assert(evade.hearts==3);
  Spore::CopperWash shell;
  shell.hp=5;
  for(int i=0;i<hz/2;++i)shell.tick(dt,0,i==0,false,false);
  assert(shell.hp==5&&shell.blocked);
  printf("%d Hz prologue passed: guard, counter, dodge, defeat and whistle\n",hz);
 }
}
