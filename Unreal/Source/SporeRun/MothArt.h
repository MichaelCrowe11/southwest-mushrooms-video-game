#pragma once
#include "BasinSculpt.h"
namespace BasinArt {
struct MoonMoth : Model {
 void thorax(){
  for(int i=0;i<7;i++)oval({0,0,-16.-15*i},{29.-3*i,30.-3*i,22},i%2?0xfbb351:0x302354,Shell,.45);
  oval({0,0,17},{35,40,50},0xffdfa1,Ivory,.32);
  oval({-16,0,59},{34,42,32},0x382457,Shell,.24);
  for(double d:{-1.,1.}){
   oval({-42,21*d,62},{12,14,18},0x91ffff,Plain,1);
   oval({-52,21*d,63},{4,6,11},0x180c32);
   pipe({{-12,17*d,74},{-20,32*d,113},{0,78*d,156},{14,126*d,169}},4,1,0xffd47a,Plain,.92);
   for(int i=0;i<10;i++)pipe({{-20.+2*i,(32+4.6*i)*d,113+4.3*i},{-14.+2*i,(27+5.*i)*d,139+4.*i}},2,.3,0xffdd84,Plain,.85,5);
   for(int i=0;i<3;i++)pipe({{-15,20*d,18.-13*i},{-54,(45.+12*i)*d,14.-20*i},{-71,(75.+14*i)*d,-19.-26*i}},5,1,0xffd382,Brass,.45);
  }
 }
 void wing(double d){
  for(int top:{0,1}){
   auto point=[=](double u,double v){
    double w=sin(u*3.14159),h=(top?99:65)*sqrt(w+.002)*(1+.06*sin(31*u));
    return V{36*u-17*w+9*cos(v*6.28)+(top?0:27),d*(12+(top?323:218)*u),
     (top?16+215*u*u:-20-126*u*u)+h*(2*v-1)};
   };
   grid(52,16,Leaf,top?0x59efff:0xcc83ff,[&](double u,double v,double& s,double&,double& l){
    s=u*u;l=.43+.48*sin(v*3.14)+.12*cos(41*u);return point(u,v);
   },.57,false);
   for(double v:{0.,.24,.5,.76,1.})for(int i=0;i<16;i++){
    V offset{-3,0,0};
    pipe({point(i/16.,v)+offset,point((i+.5)/16.,v)+offset,point((i+1)/16.,v)+offset},2,2,0xffda88,Plain,.95,5);
   }
   V eye=point(.64,.5)+V{-16,0,0};
   double r=top?52:32;
   for(unsigned c:{0x241841u,0xffd070u,0x45305bu,0x53ffffu,0x110731u}){
    oval(eye,{5,r,r},c,Plain,.85);eye.x-=3;r*=.74;
   }
   oval(eye+V{-4,5,6},{5,6,6},0xffffff,Plain,1);
  }
  for(int j=0;j<3;j++)pipe({{50,212*d,-134},{65,(217.+18*j)*d,-169},{66,(180.+20*j)*d,-222},{91,(210.+23*j)*d,-254}},6,1,0x90ffff,Plain,.96);
 }
 void wave(){
  for(int i=0;i<80;i++){
   auto p=[](int k){return V{100*cos(Tau*k/80),100*sin(Tau*k/80),0};};
   pipe({p(i),p(i+1)},1.6,1.6,0xff6b39,Plain,1,6);
  }
 }
};
}
