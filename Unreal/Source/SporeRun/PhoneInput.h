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
 inline static constexpr Pad roam{.856f,.334f,.169f,.112f};
 inline static constexpr Pad jump{.565f,.774f,.135f,.204f};
 inline static constexpr Pad dash{.710f,.774f,.135f,.204f};
 inline static constexpr Pad pulse{.855f,.774f,.135f,.204f};
 inline static constexpr Pad attack{.846f,.521f,.158f,.226f};
 inline static constexpr Pad stick{.176f,.735f,.168f,.324f};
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
 enum class Role { Idle, UI, Walk, Look, Leap, Hit, Dodge, Interact };
 Role role[5]{};
 float anchorX=PhoneInput::stick.x,anchorY=PhoneInput::stick.y;
 float lastX=0,side=0,forward=0,rotation=0;
 bool owns(Role r)const{for(auto v:role)if(v==r)return true;return false;}
 void startFrame(){side=forward=rotation=0;}
 void cancel(){for(auto& r:role)if(r!=Role::Idle)r=Role::UI;startFrame();}
 Role begin(int i,float u,float v,bool canLook){
  using P=PhoneInput;
  auto& r=role[i];
  if(P::attack.contains(u,v))return r=Role::Hit;
  if(P::jump.contains(u,v))return r=Role::Leap;
  if(P::dash.contains(u,v))return r=Role::Dodge;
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
