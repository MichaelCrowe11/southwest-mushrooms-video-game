#include "../Source/SporeRun/PhoneInput.h"
#include "../Source/SporeRun/Campaign.h"
#include "../Source/SporeRun/CopperWash.h"
#include <cassert>
#include <cstdio>
using namespace Spore;
int main(){
 using R=ThumbControls::Role;
 for(float aspect:{1.33f,1.78f,2.16f,2.33f}){
  ThumbControls t;
  assert(t.begin(0,.34f,.71f,true)==R::Walk);
  t.drag(0,.34f,.71f,aspect,false);
  assert(!t.side&&!t.forward);
  t.drag(0,.34f,.70f,aspect,false);assert(!t.forward);
  t.drag(0,.34f+.11f/aspect,.60f,aspect,false);
  assert(std::abs(t.side-t.forward)<.001f&&std::abs(std::hypot(t.side,t.forward)-1)<.001f);
  assert(t.begin(1,.56f,.45f,true)==R::Look);
  assert(t.begin(2,.56f,.77f,true)==R::Leap);
  assert(t.begin(3,.71f,.77f,true)==R::Dodge);
  assert(t.begin(4,.84f,.52f,true)==R::Hit);
  t.drag(1,.61f,.45f,aspect,false);assert(t.rotation>.2f);
  t.startFrame();t.drag(1,.61f,.45f,aspect,false);assert(!t.rotation);
  t.drag(0,.84f,.52f,aspect,false);assert(t.side>.8f&&t.role[0]==R::Walk);
  t.drag(0,.84f-.16f/aspect,.52f,aspect,false);assert(t.side<0);
  t.drag(2,.1f,.7f,aspect,false);assert(t.role[2]==R::Leap);
  t.cancel();assert(!t.owns(R::Leap)&&!t.owns(R::Walk)&&!t.rotation);
 }
 for(int fps:{15,30,60,90,120}){
  const float dt=1.f/fps;
  CopperWash duel;
  duel.holdCombo(true);
  for(int i=0;i<2*fps;i++)duel.tick(dt,0,i==0,false,false);
  assert(duel.hp==5&&!duel.strike.move);
  CopperWash early;early.jump=4;early.dodge=4;
  for(int i=0;i<fps/3;i++)early.tick(dt,0,false,i==0,i==0);
  assert(early.jump>20&&early.dodge>25);
  Run r;r.height=8;r.vz=-300;
  for(int i=0;i<fps/4;i++)r.tick(dt,{0,0},i==0,false,false);
  assert(r.height>42);
  Campaign paused;paused.waiting=false;paused.strike.stop=3;
  paused.tick(.01f,{0,0},true,false,false,false);
  for(int i=0;i<10;i++)paused.tick(.01f,{0,0},false,false,false,false);
  assert(paused.run.height>0);
  Campaign c;c.waiting=false;c.run.hp=2;
  auto advance=[&](bool dash){
   float left=dt;
   while(left>.00001f){
    float step=std::min(left,1.f/90);
    c.tick(step,{0,0},false,dash,false,false);
    dash=false;left-=step;
   }
  };
  advance(true);assert(c.distance>c.speed()*dt&&c.boostCooldown>0);
  float remaining=c.boostCooldown;advance(true);assert(c.boostCooldown<remaining);
  for(int k=0;k<3;k++){
   c.row=2+3*k;c.distance=(c.row+1)*Campaign::Gap-150;c.boostCooldown=0;
   for(int i=0;i<fps/2;i++)advance(i==0);
   assert(c.streak==k+1&&c.boostCooldown==0);
  }
  assert(c.run.hp==3);
  c.row=11;c.distance=12*Campaign::Gap-1;advance(false);
  assert(c.run.hp==2&&c.streak==0);
 }
 std::puts("Phone controls, duel, jump buffer and arcade passed");
}
