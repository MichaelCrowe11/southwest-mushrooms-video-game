#pragma once
#include <algorithm>
namespace Spore {
struct Pad {
 float x,y,w,h;
 bool contains(float u,float v)const{
  return u>=x-w/2&&u<x+w/2&&v>=y-h/2&&v<y+h/2;
 }
};
struct PhoneInput {
 inline static constexpr Pad skip{.867f,.145f,.15f,.108f};
 inline static constexpr Pad story{.326f,.736f,.31f,.158f};
 inline static constexpr Pad journey{.674f,.736f,.31f,.158f};
 inline static constexpr Pad roam{.856f,.334f,.169f,.112f};
 inline static constexpr Pad jump{.708f,.77f,.136f,.19f};
 inline static constexpr Pad dash{.856f,.77f,.136f,.19f};
 inline static constexpr Pad pulse{.708f,.521f,.136f,.19f};
 inline static constexpr Pad attack{.856f,.521f,.136f,.19f};
 inline static constexpr Pad stick{.176f,.735f,.168f,.324f};
 inline static constexpr Pad lanes{.234f,.77f,.324f,.19f};
 static Pad laneButton(int index){
  return {lanes.x+index*lanes.w/3,lanes.y,lanes.w/3-.006f,lanes.h};
 }
 static int laneAt(float u){
  return u<lanes.x-lanes.w/6?-1:u>lanes.x+lanes.w/6?1:0;
 }
 static float axis(float v){
  if(v>-.13f&&v<.13f)return 0;
  return std::clamp(v,-1.f,1.f);
 }
};
}

#include <cmath>
namespace Spore {
// Each contact keeps its role until release, even across a button boundary.
struct ThumbControls {
 enum class Role { Idle, UI, Walk, Lane, Look, Leap, Hit, Dodge, Interact };
 Role role[5]{};
 // Keep a down edge even when the OS reports release before the next HUD tick.
 struct PressPoint {float x=0,y=0;bool pending=false;};
 PressPoint taps[5]{};
 void press(int index,float x,float y){
  if(index>=0&&index<5)taps[index]={x,y,true};
 }
 bool sample(int index,bool held,float& x,float& y){
  auto& tap=taps[index];
  if(tap.pending){
   x=tap.x;y=tap.y;tap.pending=false;role[index]=Role::Idle;
   return true;
  }
  if(!held)role[index]=Role::Idle;
  return held;
 }
 float anchorX=PhoneInput::stick.x,anchorY=PhoneInput::stick.y;
 float lastX=0,side=0,forward=0,rotation=0;
 int selectedLane=0;
 bool owns(Role r)const{for(auto v:role)if(v==r)return true;return false;}
 void startFrame(){side=forward=rotation=0;}
 void cancel(){for(auto& r:role)if(r!=Role::Idle)r=Role::UI;startFrame();}
 Role begin(int i,float u,float v,bool canLook,bool road=false){
  using P=PhoneInput;
  auto& r=role[i];
  if(P::attack.contains(u,v))return r=Role::Hit;
  if(P::jump.contains(u,v))return r=Role::Leap;
  if(P::dash.contains(u,v))return r=Role::Dodge;
  if(road){
   if(u<.46f&&v>.39f&&!owns(Role::Lane)){
    selectedLane=P::laneAt(u);return r=Role::Lane;
   }
   return r=Role::UI;
  }
  if(P::pulse.contains(u,v))return r=Role::Interact;
  if(u<.44f&&v>.39f&&!owns(Role::Walk)){
   anchorX=u;anchorY=v;return r=Role::Walk;
  }
  if(canLook&&u>=.44f&&!owns(Role::Look)){
   lastX=u;return r=Role::Look;
  }
  return r=Role::UI;
 }
 void drag(int i,float u,float v,float aspect,bool linear){
  if(role[i]==Role::Lane)selectedLane=PhoneInput::laneAt(u);
  if(role[i]==Role::Look){
   rotation=std::clamp((u-lastX)*4.3f,-.55f,.55f);
   lastX=u;
  }
  if(role[i]!=Role::Walk)return;
  float dx=(u-anchorX)*aspect,dy=linear?0.f:anchorY-v;
  float d=std::hypot(dx,dy);
  constexpr float radius=.139f,dead=.014f;
  if(d<=dead)return;
  float speed=std::min(1.f,(d-dead)/(radius-dead));
  side=dx/d*speed;forward=dy/d*speed;
  // A long drag can reverse immediately without travelling back to touch-down.
  if(d>radius){anchorX=u-side*radius/aspect;anchorY=v+forward*radius;}
 }
};
}
