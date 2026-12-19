#include "../Source/SporeRun/PhoneInput.h"
#include <cassert>
#include <cstdio>
using F=Spore::PhoneInput;
int main(){
 for(int w:{667,844,932})for(int h:{375,390,430}){
  for(auto p:{F::jump,F::dash,F::pulse,F::attack,F::stick}){
   assert(p.contains(p.x,p.y)&&p.w*w>44&&p.h*h>44);
   assert((p.x+p.w*.5f)<.94f&&(p.y+p.h*.5f)<.92f);
  }
  for(int i=0;i<w;i++)for(int j=0;j<h;j++){
   float u=float(i)/w,v=float(j)/h;
   assert(F::jump.contains(u,v)+F::dash.contains(u,v)+F::pulse.contains(u,v)+F::attack.contains(u,v)+F::stick.contains(u,v)<=1);
  }
 }
 assert(F::axis(-2)==-1&&F::axis(3)==1&&F::axis(.04f)==0);
 puts("Phone controls passed size, separation, and dead-zone checks");
}
