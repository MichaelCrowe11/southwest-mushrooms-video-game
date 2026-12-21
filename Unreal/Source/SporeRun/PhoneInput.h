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
