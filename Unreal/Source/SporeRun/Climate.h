#pragma once
#include "BasinSculpt.h"

namespace Spore {
// UE coordinates in cm, component pitch in degrees. The courier's existing
// glove and shoe components can consume the pose without a skeletal asset.
struct CourierPose {
 float bootX,bootY,bootZ,bootPitch;
 float wristX,wristY,wristZ,wristPitch;
 float bob,lean;
};

struct Climate {
 int quality=1;
 float clock=0;
 float pitch=-24,yaw=151,intensity=6.1f,fogDensity=.032f,fogStart=780;
 float sunR=1,sunG=.74f,sunB=.48f,fogR=.84f,fogG=.45f,fogB=.28f;
 float wind=0,rain=0;
 int cascades=2;
 float shadowRange=2350;
 static constexpr float cycle=360;
 Climate(){tick(0,0);}

 void tick(float dt,int region){
  zone=region>=0 && region<7?region:0;
  quality=level();
  if(!std::isfinite(clock)||clock<0)clock=0;
  if(!std::isfinite(dt)||dt<0)dt=0;
  clock=float(std::fmod(double(clock)+dt,cycle));
  const Palette& p=palette[zone];
  const double angle=BasinArt::Tau*clock/cycle;
  const double altitude=std::sin(angle+.32);
  const double noon=BasinArt::smooth(altitude);
  const double day=BasinArt::smooth((altitude+.35)/.6);
  const double front=.5+.5*std::sin(3*angle+zone*.71-1.4);
  rain=float(p.rainMax*BasinArt::smooth((front-.47)*2));
  wind=float((p.cave?.19:1.)*(.31+.27*front+.14*std::sin(17*angle)+.27*rain));
  // Use a low cool fill after sunset to keep paths and combat silhouettes visible.
  pitch=p.cave?-38.f:float(-18-48*noon);
  yaw=p.cave?151.f:float(151+44*std::sin(angle));
  const double pulse=std::sin(13*angle+zone);
  intensity=float(p.power*(p.cave?1+.052*pulse:(.37+.63*day+.12*noon)*(1-.27*rain)));
  fogDensity=float(p.haze*(1+.44*rain+.11*front));
  fogStart=float(p.start*(1-.34*rain));
  using namespace BasinArt;
  RGB sky=hex(p.sun),mist=hex(p.fog);
  if(!p.cave){
   sky=mix(hex(0x81afff),mix(sky,hex(0xfff5e1),.68*noon),day);
   mist=mix(hex(0x17254d),mist,day);
   sky=mix(sky,hex(0xbaceea),.48*rain);
   mist=mix(mist,hex(0x52667a),.56*rain);
  }
  sunR=float(sky.r/255);sunG=float(sky.g/255);sunB=float(sky.b/255);
  fogR=float(mist.r/255);fogG=float(mist.g/255);fogB=float(mist.b/255);
  cascades=quality+1;
  shadowRange=quality==0?1450.f:quality==1?2350.f:3750.f;
 }

 const char* weather() const {
  if(rain>.64f)return "Monsoon";
  if(rain>.12f)return "Sunshower";
  return palette[zone].name;
 }

 // One reusable section, six vertices per particle. Only a quality change
 // changes topology. Use the player's XY at ground height as the origin.
 void particles(BasinArt::Model& mesh) const {
  using namespace BasinArt;
  const int count=level()==0?40:level()==1?88:152;
  mesh.verts.clear();mesh.faces.clear();
  mesh.verts.reserve(count*6);mesh.faces.reserve(count*24);
  const double time=double(clock)/cycle;
  const Palette& p=palette[zone];
  const bool ash=zone==5;
  constexpr V normals[]={{1,0,0},{0,1,0},{-1,0,0},{0,-1,0},{0,0,1},{0,0,-1}};
  auto fract=[](double x){return x-std::floor(x);};
  for(int i=0;i<count;i++){
   // Separate falling and floating tracks. Shrink the inactive track
   // instead of retiming particle trajectories when a weather front passes.
   const bool drop=p.rainMax>0 && i%3!=0;
   const double seed=hash2(i,11);
   const double orbit=Tau*(seed+time*(19+i%11));
   const double height=fract(hash2(i,27)+time*(drop?-410-i%95:ash?-32-i%8:12+i%9));
   const double x=(fract(hash2(i,5)+time*(5+i%7))-.5)*1800+35*std::sin(orbit);
   const double y=(hash2(i,8)-.5)*1660+22*std::cos(orbit);
   const double z=22+height*680;
   const double edge=smooth((900-std::abs(x))/130)*smooth(17*height*(1-height));
   const double clear=smooth((x*x+y*y-110*110)/(160*160));
   const double scale=.002+edge*clear*(drop?rain:1-.68*rain);
   const double r=(drop?.55:1.1+1.65*seed)*scale;
   const double h=drop?16*scale:ash?.55*r:r;
   const double skew=drop?-h*.24*wind:0;
   const RGB tint=hex(drop?0xb2d0f8:ash&&i%4?0x947874:p.mote);
   const double glow=drop?.12:ash&&i%4?.02:.42+.24*std::sin(orbit);
   const int base=int(mesh.verts.size());
   for(V n:normals){
    V pos{x+r*n.x+skew*n.z,y+r*n.y,z+h*n.z};
    mesh.verts.push_back({pos,n,.875,.875,tint,glow});
   }
   for(int j=0;j<4;j++){
    int a=base+j,b=base+(j+1)%4;
    mesh.faces.insert(mesh.faces.end(),{a,b,base+4,b,a,base+5});
   }
  }
 }

 CourierPose gait(float runTimeSeconds,float speed01,float jumpHeightCm,float side) const {
  using namespace BasinArt;
  const double sign=side<0?-1:1;
  const double speed=std::isfinite(speed01)?sat(speed01):0;
  const double air=std::isfinite(jumpHeightCm)?smooth(jumpHeightCm/40):0;
  const double t=std::isfinite(runTimeSeconds)?double(runTimeSeconds)*2.5:0;
  const double phase=t+(sign<0?.5:0)-std::floor(t+(sign<0?.5:0));
  const double run=speed*(1-air);
  const double u=sat((phase-.25)/.75);
  // 575 cm/s at full stride. The first quarter cycle holds the foot
  // fixed in world space. The swing returns with matching end velocities.
  const double foot=phase<.25?230*(.125-phase):
   28.75*(2*smooth(u)-1)-172.5*u*(1-u)*(1-2*u);
  const double lift=.5-.5*std::cos(Tau*u);
  const double bob=run*2*(1-std::cos(2*Tau*(t-.125)));
  const double lean=-5*run-3*air;
  const double x=run*foot+air*sign*13;
  const double z=-49+run*22*lift+air*(13+5*sign)-bob;
  const double s=std::sin(lean*Tau/360),c=std::cos(lean*Tau/360);
  const double pitchFoot=run*lift*(-26*std::sin(Tau*u))-lean+air*sign*12;
  const double swing=Tau*(phase-.125);
  const double shoulder=run*.92*std::sin(swing)+air*.58;
  const double elbow=level()==0?0:.42*run*(.5+.5*std::sin(swing-.51));
  const double follow=level()==2?.085*run*std::sin(2*swing-.3):0;
  const double forearm=shoulder+elbow;
  // Inverse body pitch keeps planted boots flush. The two arm links
  // rotate about a shoulder 19 cm above the courier origin.
  return {float(c*x+s*z),float(sign*21),float(-s*x+c*z),float(pitchFoot),
    float(15*std::sin(shoulder)+14*std::sin(forearm)),float(sign*(52+air*13)),
    float(19-15*std::cos(shoulder)-14*std::cos(forearm)),float((forearm+follow)*360/Tau),
    float(bob),float(lean)};
 }

private:
 int zone=0;
 int level() const {return std::clamp(quality,0,2);}
 struct Palette {
  unsigned sun,fog,mote;
  double power,haze,start,rainMax;
  bool cave;
  const char* name;
 };
 static constexpr Palette palette[]={
  {0xffbd7a,0xd67347,0xffcc70,6.1,.032,780,0,false,"Desert pollen"},
  {0xffdca0,0x779a9b,0xffe396,5.6,.042,680,1,false,"Falls mist"},
  {0xffb36d,0x492a39,0xffbe59,3.8,.069,475,0,true,"Lantern spores"},
  {0x5296ff,0x0b0f2e,0x66ecff,3.25,.089,425,0,true,"Deep bloom"},
  {0xffeb9a,0x4d826a,0xd3ff75,5.4,.049,610,.86,false,"Canopy pollen"},
  {0xff8043,0x6b382d,0xff6a34,5,.062,500,0,false,"Ashfall"},
  {0xab8aff,0x211543,0xff95f3,3.7,.081,480,0,true,"Network bloom"}
 };
};
} // namespace Spore
