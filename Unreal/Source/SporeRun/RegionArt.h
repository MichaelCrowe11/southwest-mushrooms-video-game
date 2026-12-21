#pragma once
#include "WhisperArt.h"

namespace BasinArt {
// Visual mesh only. Keep the inner rectangle level and a camera's length of
// clearance around it. All distances in centimetres.
struct RegionArt : Landscape {
 struct Palette {unsigned horizon,zenith,ground,accent,spark;};
 static constexpr Palette colors[]={
  {0x237489,0x090e32,0x6897b5,0x43ffdc,0xd69cff},
  {0xffe1a2,0x2487ca,0xc08247,0x90cd52,0xffca58},
  {0xff642d,0x320f33,0x925968,0xff490d,0xffb938},
  {0x883389,0x130b40,0x9782c9,0xffbd58,0xff8feb}
 };
 void skyBowl(Palette c){
  auto first=verts.size();
  grid(64,32,Plain,0xffffff,[](double u,double v,double&,double&,double&){
   double a=-Tau*u,b=(v-.5)*3.14;
   return V{1750,0,0}+V{cos(a)*cos(b),sin(a)*cos(b),sin(b)}*12400;
  },.87);
  for(auto i=first;i<verts.size();i++){
   V p=verts[i].p;
   verts[i].color=mix(hex(c.horizon),hex(c.zenith),smooth(std::abs(p.z)/9650));
  }
 }
 void trail(int region,Palette c){
  // Use the actual plane for the planks too, so seams never cause z-fighting.
  int n=region==4?48:12;
  for(int i=0;i<n;i++){
   double x=4200./n;
   grid(8,28,region==4?Hide:Ivory,c.ground,[&](double u,double v,double& s,double& t,double& l){
    s=v;t=u;
    double y=v*1360-680;
    l=(.87+.13*hash2(i,9))*(1-.43*pow(std::abs(y)/680,3));
    if(region==4)l*=.57+.43*smooth(10*std::min(u,1-u));
    else l*=.78+.22*cos(y*.006+sin((i+u)*.75));
    return V{-300+x*(i+u),y,0};
   },.1,false);
   if(region==4)for(double d:{-1.,1.})
    oval({-300+x*(i+.5),d*594,0},{7,7,3},0xffcc87,Brass,.1,0,1,6);
  }
  for(double d:{-1.,1.})for(int i=0;i<14;i++){
   V p{-300.+300*i,d*638,0};
   if(region==4){
    pipe({p+V{0,0,-55},p+V{0,0,124}},17,14,0x90522d,Hide);
    pipe({p+V{0,0,99},p+V{150,0,72},p+V{300,0,99}},7,7,0xe8b475,Weave);
    oval(p+V{0,0,121},{17,17,9},0xffc861,Brass,.3,0,.4,10);
   }else{
    for(int k=0;k<5;k++){
     double r=28+hash2(i,k)*40;
     oval(p+V{k*60.,d*6*sin(k+i),-8},{r,r,r*.82},c.ground,Hide,0,.25,.54,10);
    }
   }
  }
  if(region!=4)grid(20,20,region==5?Ember:Water,c.accent,[](double u,double v,double&,double&,double&){
   return V{18000*u-7200,18000*v-9000,-98};
  },.61,false);
 }
 void prism(V p,double h,double r,double lean,unsigned col){
  // Separate facets preserve the specular breaks at the quartz edges.
  for(int i=0;i<6;i++){
   auto at=[&](double u,double z,double radius){
    double a=Tau*(i+u)/6;
    return p+V{radius*r*cos(a)+z*lean,radius*r*sin(a),h*z};
   };
   grid(1,3,Plain,col,[&](double u,double v,double&,double&,double& l){
    l=(.73+.26*cos(i*2.5))*(.31+v);
    return v<.2?at(u,0,.86):v<.5?at(u,.53,1):v<.8?at(u,.8,.89):at(u,1,.003);
   },.66,false);
  }
 }
 void depths(int q){
  // The broken dial behind Teo's seed.
  for(int i=0;i<96;i++){
   double a=Tau*i/96;
   auto dial=[](double t,double r){return V{3760,r*cos(t),312+r*sin(t)};};
   for(double r:{502.,525.,649.})if(i%12!=0)
    pipe({dial(a,r),dial(a+Tau/96,r)},4,4,0xffb969,Plain,.92,6);
   pipe({dial(a,545),dial(a,i%4?565:629)},5,1,0xffde88,Plain,.92,6);
  }
  // Ribbed limestone tunnel with suspended luminescent filaments.
  grid(56,48,Hide,0x30436b,[](double u,double v,double&,double&,double& l){
   double a=Tau*u,r=1960+190*cos(14*a+v*9)+142*cos(v*47+a*5);
   l=.77+.25*sin(12*a+27*v);
   return V{-3300+v*9900,r*cos(a),r*sin(a)};
  },.09);
  for(int i=0;i<52;i++){
   double x=-750+hash2(i,65)*5500,y=(i%2?1:-1)*(1250+hash2(i,57)*410);
   V p{x,y,-115};
   double h=280+760*hash2(i,91);
   oval(p,{225,249,h*.7},0x354d76,Hide,0,.09,.43,12);
   for(int k=0;k<3+q;k++)
    prism(p+V{90.*k-183,-y*.152,0},h*(.6+hash2(i,k)),67,230*sin(k+i),k%3?0x44f9ff:0xc585ff);
  }
  for(int j=0;j<8;j++){
   double x=500.*j;
   pipe({{x,-1680,350},{x+150,-1180,1270},{x-85,-320,1580},{x,700,1490},{x+160,1750,550}},130,92,0x314273,Hide);
   for(int k=0;k<8+5*q;k++){
    double y=1860*hash2(k,j)-930,z=640+hash2(j,k)*630;
    V tip{x+sin(k)*72,y,z};
    pipe({{x,y,2310},{x+66,y,1480},tip},7,2,0x67fdea,Plain,.64,5);
    oval(tip,{15,15,32},k%3?0x78ffde:0xffa8ea,Plain,1.55,0,1,8);
   }
  }
  for(int j=-5;j<=5;j++)prism({4880.+162*cos(j),192.*j,-110},1750-182*std::abs(j),133,-275,0x7f9cff);
  mushroom({4250,0,-109},690,Azure,-.09);
  mushroom({-1120,0,-109},880,Rose,.12);
 }
 void canopy(int q){
  // Distant tree line and homes built in the branches of old-growth trees.
  for(int i=0;i<36;i++){
   double a=Tau*i/36,r=3850+hash2(i,18)*2010,z=hash2(i,86)*1520-560;
   V p{1750+r*cos(a),r*sin(a),z};
   pipe({p+V{0,0,-5200},p+V{136,0,-460},p},300,180,0x61434a,Hide);
   oval(p,{952,880,520},i%2?0x499777:0x3e8277,Leaf,.15,.1,.74,12);
  }
  for(int i=0;i<10;i++){
   double a=Tau*i/10;
   V p{1750+3210*cos(a),2350*sin(a),250+350*cos(i*4.)};
   pipe({p+V{0,0,-3300},p+V{130,98,-350},p,p+V{-100,0,1520}},351,144,0x834126,Hide);
   for(int k=0;k<5+q;k++){
    V b=p+V{575*cos(k*2.4),595*sin(k*2.4),1020+350*cos(k+i)};
    pipe({p,p+V{0,0,507},b},142,59,0x663532,Hide);
    oval(b,{550,520,350},k%2?0x81c751:0xaacc39,Leaf,.13,.15,.83,16);
    if(k%2==0){
     V bob=b+V{0,0,-740};
     pipe({b,bob},6,3,0x776544,Weave);
     oval(bob,{40,40,68},0xff9b29,Plain,1.2,0,.66,10);
    }
   }
   V ledge=p+V{-415*cos(a),-433*sin(a),-29};
   oval(ledge,{524,505,92},0xb56231,Hide,.08,0,.44,16);
   if(i%2==0)house(ledge+V{0,0,69},365,i);
   else mushroom(ledge+V{0,0,68},420,Rose,.19);
  }
 }
 void kingdom(int q){
  // A broken caldera and incandescent lava descending its flanks.
  auto slope=[](double a,double v){
   double radius=550+2100*pow(1-v,1.52)+103*sin(9*a+v*4)+41*sin(33*a-v*7);
   return V{7280+radius*cos(a),radius*sin(a),-181+v*(2470+108*sin(7*a))};
  };
  grid(120,24,Cliff,0x90647b,[&](double u,double v,double&,double&,double& l){
   l=.52+.6*v;return slope(Tau*u,v);
  },.16);
  for(int i=0;i<13;i++)grid(5,36,Plain,i%2?0xff570b:0xffae36,[&](double u,double v,double&,double&,double& l){
   double a=Tau*i/13+.13*sin(7*v+i)+.083*u;
   l=.57+.44*sin(3.14*u);
   return slope(a,v)+V{47*cos(a),47*sin(a),68};
  },1.57,false);
  for(int i=0;i<14;i++)
   oval({7250+238*sin(i),i*94.,2335.+i*170},{571.+28*i,496.+32*i,330},i<2?0xff490d:0x4f2542,Hide,i<2?.85:.11,0,1,12);
  for(int i=0;i<104+q*25;i++){
   double x=-2000+hash2(i,942)*8100,y=(i%2?-1:1)*(1460+hash2(i,874)*2050);
   double h=144+1460*hash2(i,965),r=150+hash2(i,865)*170;
   V p{x,y,h};
   pipe({{x,y,-132},p},r*1.12,r,0x482e49,Hide,.11,6);
   oval(p,{r,r,45},0x762838,Ember,.5,0,.61,6);
  }
  // Twin watchtowers with torch-lit battlements.
  for(double d:{-1.,1.})for(double x:{-930.,4510.}){
   V top{x,780*d,870};
   pipe({{x,780*d,-136},top},312,200,0x522e48,Hide,.13,12);
   oval(top,{278,278,92},0x6c3955,Hide,.13,0,.45,12);
   for(int k=0;k<10;k++){
    double a=Tau*k/10;
    oval(top+V{227*cos(a),227*sin(a),86},{48,48,94},0x6c3955,Hide,.08,0,.23,8);
    prism(top,250+127*cos(a*3),76,130*sin(a),k%2?0xff360a:0xffaf23);
   }
  }
 }
 void network(int q){
  // Twin helices of roots grow into a radiant crown.
  V heart{5020,0,920};
  for(int i=0;i<24;i++){
   double a=Tau*i/24;
   V b=heart+V{1030*cos(a),1630*sin(a),590+224*cos(5*a)};
   V root{5080+1010*cos(a),1610*sin(a),-103};
   V t{5040+230*cos(a+2),305*sin(a+2),406};
   pipe({root,t,heart,b},127,26,0xa45672,Hide,.16,10);
   pipe({root+V{-97,0,0},t+V{-89,0,0},heart+V{-59,0,0},b},32,7,0xffc754,Plain,.91);
   for(int j=0;j<3+q;j++){
    V tip=b+V{368*cos(j+i),457*sin(i+j),183+360*hash2(i,j)};
    pipe({b,tip},26,3,0xffc866,Plain,.72,6);
    oval(tip,{173,196,141},j%2?0xf464ba:0xffb374,Leaf,.63,.1,.88,10);
   }
  }
  oval(heart+V{-396,0,0},{266,266,266},0xffe6a7,Plain,1.66,0,1,32);
  for(int i=0;i<4;i++){
   V origin=i==3?V{-1550,0,611}:heart+V{-425,0,0};
   double r=400+125*i;
   grid(96,6,Plain,0xffbe61,[&](double u,double v,double&,double&,double&){
    double a=Tau*u,b=Tau*v;
    return origin+V{13*cos(b),cos(a)*(r+13*sin(b)),sin(a)*(r+13*sin(b))};
   },1.2);
  }
  for(double d:{-1.,1.})for(int i=0;i<16;i++){
   double x=-760+325*i,y=d*(1490+920*hash2(i,32));
   V p{x,y,360+929*hash2(i,91)};
   pipe({{x,y,-130},p},34,4,0xffaf65,Plain,.91,6);
   oval(p,{60,60,60},0xffadff,Plain,1.5,0,1,10);
   for(int j=1;j<=3;j++){
    V b=p+V{350.*j,0,290*sin(i+j)};
    pipe({p,b},6,2,0xffbb75,Plain,.82,5);
    oval(b,{22,22,22},0xffd692,Plain,1.4,0,1,8);
   }
  }
 }
 void biome(int region,int quality){
  verts.clear();faces.clear();
  if(region<3||region>6)return;
  int q=std::clamp(quality,0,2);
  Palette c=colors[region-3];
  skyBowl(c);trail(region,c);
  switch(region){
   case 3:depths(q);break;
   case 4:canopy(q);break;
   case 5:kingdom(q);break;
   case 6:network(q);break;
  }
  for(int i=0;i<54+38*q;i++){
   double x=-200+4000*hash2(i,83),y=(i%2?1:-1)*(636+hash2(i,42)*38);
   V p{x,y,-6};
   if(region==5)prism(p,42+81*hash2(i,1),25,26*sin(i),i%3?0x561d34:c.accent);
   else if(i%4==0)blossom(p,57,i,region!=4);
   else fern(p,53,i,region!=4);
  }
  for(int i=0;i<140+110*q;i++){
   double x=-520+5290*hash2(i,31),y=(i%2?1:-1)*(709+1500*hash2(i,377)),z=1360*hash2(i,529);
   double r=1.4+4.6*hash2(i,36);
   oval({x,y,z},{r,r,region==5?4*r:r},i%2?c.spark:c.accent,Plain,1.35,.23,1,4);
  }
 }
};
}
