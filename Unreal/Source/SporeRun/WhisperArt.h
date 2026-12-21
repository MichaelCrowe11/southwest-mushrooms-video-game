#pragma once
#include "BasinSculpt.h"

namespace BasinArt {
// Coordinates in cm. Each biome has one static mesh and one small moving surface.
struct Landscape : Model {
 void blossom(V p,double h,int seed,bool night){
  double a=seed*2.4;
  V top=p+V{.32*cos(a),.32*sin(a),1}*h;
  pipe({p,p+V{0,0,.62*h},top},2.4,1.2,night?0x4784a2:0x4a7361,Leaf,.04,5);
  unsigned color=night?(seed%2?0x60fff3:0xfd8ccc):(seed%3?0xffb132:0xff5366);
  for(int i=0;i<5;i++){
   double b=a+Tau*i/5;
   V tip=top+V{cos(b)*7,sin(b)*7,3};
   oval(tip,{5,5,6},color,Plain,night?1.1:.18,0,1,6);
  }
  oval(top+V{0,0,5},{4,4,5},0xffeca0,Plain,1.,0,1,6);
 }
 void fern(V p,double h,int seed,bool night){
  for(int j=0;j<9;j++){
   double a=2.4*j+seed,b=h*(.7+.55*hash2(seed,j));
   grid(2,5,Leaf,night?(j%2?0x4abfd4:0x528ac3):(j%2?0x95c750:0x388065),
    [&](double u,double v,double&,double&,double& light){
     double spread=b*v*(.3+.09*j),width=(u-.5)*b*.24*sin(v*3.14);
     light=.37+.68*v;
     return p+V{spread*cos(a)-width*sin(a),spread*sin(a)+width*cos(a),
                b*v*(1.68-v*(.69+.105*j))-.33*std::abs(width)};
    },night?.29:0,false);
  }
 }
 void meadow(V center,double r,int seed,bool night){
  for(int j=0;j<13;j++){
   double a=j*2.4+seed;
   V p=center+V{r*cos(a),r*sin(a),0}*sqrt(hash2(seed,j));
   if(j%3==0)blossom(p,38+hash2(j,seed)*41,seed+j,night);
   else fern(p,34+hash2(j,seed)*44,seed+j,night);
  }
 }
 void basin(){
  world();
  // Ribbon of flowering plants and alluvial gravel along the old trail.
  for(int i=0;i<32;i++){
   double x=-1260+6100*hash2(i,62),side=i%2?1:-1;
   double y=side*(365+320*hash2(i,33));
   if((x>1440&&x<2550)||(x<1690&&y>0))continue;
   meadow({x,y,-6},92,i,false);
  }
  for(int i=0;i<160;i++){
   double x=-1670+hash2(i,854)*6600,y=(i%2?1:-1)*(248+hash2(i,91)*180);
   if(x>1450&&x<2530)continue;
   double r=2+hash2(i,37)*9;
   oval({x,y,-1},{r,r*.83,r*.57},i%2?0xe0b194:0xb28051,Cliff,0,0,.64,6);
  }
  // Saffron Crossing. Covered trading stall between the two western homes.
  for(int j=0;j<2;j++)house({-1670.,-1040.+j*1220,-8},314-j*40,1+j);
  for(double side:{-1.,1.})for(double d:{-1.,1.})
   pipe({{-1440+side*98,-480+d*174,0},{-1440+side*98,-480+d*174,259}},7,6,0x784633,Hide);
  for(int i=0;i<8;i++){
   grid(8,2,Weave,i%2?0xf3b54a:0xae3445,[&](double u,double v,double&,double&,double&){
    return V{-1570+270*u,-680+(i+v)*50,250+68*sin(3.14*u)-21*std::abs(v-.5)};
   },.16,false);
   oval({-1303.,-655.+50*i,241},{9,8,16},0xffbe4f,Plain,1.,0,.7,8);
  }
  oval({-1310,-480,31},{32,169,36},0x8f4125,Hide,0,0,.22);
  for(int j=0;j<9;j++)oval({-1308.,-625.+36*j,73},{13,16,14},j%2?0xffce52:0xea4938,Plain,.25,0,1,10);
  // Overlook and waterfall. Keep the central curtain free of rock.
  for(int j=-4;j<=4;j++){
   double x=5530-135*std::abs(j)+39*sin(5*j),y=-550+368*j;
   mesa({x,y,-35},j==0?191:250,892+210*cos(j*2),j+51);
   for(int k=0;k<3;k++)oval({x-181,y+87*k,69.+k*97},{150,148,113},0xb79e9b,Cliff,0,.11*k,.48,12);
  }
  for(double d:{-1.,1.}){
   for(int k=0;k<5;k++){
    V shore{4890.+64*k,-550+d*(395+55*cos(k*3)),2};
    oval(shore,{89,79,69},0x819081,Cliff,0,.2,.64,14);
    fern(shore+V{0,0,46},138,k,false);
    meadow(shore+V{-95,0,-6},90,19+k,false);
   }
   for(int i=0;i<14;i++){
    double y=-550+d*(222+i*16),z=760+58*sin(i);
    pipe({{5220,y,z},{5150,y,z-67},{5160+18*sin(i),y,z-175-194*hash2(i,97)}},7,1,0x528047,Leaf,0,5);
   }
  }
  grid(60,12,Water,0x9ff6e3,[&](double u,double v,double& s,double& t,double& light){
   double a=-Tau*u;s=.5+.49*v*cos(a);t=.5+.49*v*sin(a);light=1.17-.56*v;
   return V{5150+v*(560+26*sin(7*a))*cos(a),-550+v*435*sin(a),2.};
  },.22);
 }
 void flow(double seconds){
  // Reconstruct a fixed topology at 20 Hz. Spray follows a ballistic arc.
  for(int k=-4;k<=4;k++){
   double phase=hash2(k,26)*12;
   grid(4,18,Plain,k%2?0x97e8f6:0x59bddc,[&](double u,double v,double&,double&,double& light){
    double width=(k+u-.5)*46,age=1-v;
    light=.78+.19*cos(u*11+phase)+.16*sin(age*35-seconds*14+phase);
    return V{5315-154*age+6*sin(phase+v*9+seconds*4),-550+width*(1+age*.13),13+801*(1-age*age)};
   },.52,false);
  }
  for(int i=0;i<68;i++){
   double t=seconds*1.13+hash2(i,77);t-=floor(t);
   double y=-550+424*(hash2(i,87)-.5);
   oval({5140.-t*(80+140*hash2(i,88)),y+64*t*sin(i),13+405*t*(1-t)},
        {4,4,8},0xe8ffff,Plain,.85,0,1,4);
   oval({5150.+48*cos(i),y,13+8*sin(seconds*6+i)},{41,23,18},0xe5ffff,Plain,.58,0,1,6);
  }
  for(int i=0;i<4;i++){
   double t=.25*i+seconds*.39;t-=floor(t);
   grid(48,1,Plain,0xc2ffff,[&](double u,double v,double&,double&,double& light){
    double a=-Tau*u,r=41+314*t+5*v+6*sin(a*7+seconds);light=1-.66*t;
    return V{5140+r*cos(a),-550+r*sin(a),5.};
   },.49);
  }
 }
 void lantern(V p,double h,int seed){
  double angle=seed*1.73,bend=h*.21;
  V top=p+V{bend*cos(angle),bend*sin(angle),h};
  pipe({p,p+V{0,0,.28*h},p+V{bend*.22*cos(angle),bend*.22*sin(angle),.57*h},top},
       .082*h,.041*h,0x7892ba,Ivory,.14,10);
  unsigned bright=seed%3==0?0xff7696:seed%3==1?0x56fff5:0xa288ff;
  grid(28,9,Plain,bright,[&](double u,double v,double&,double&,double& light){
   double a=Tau*u,r=h*.31*cos(v*1.57)*(1+.056*cos(a*7));
   light=.43+.58*pow(1-v,3)+.12*cos(a*14);
   return top+V{r*cos(a),r*sin(a),h*.17*sin(v*1.57)+.093*r*sin(3*a)};
  },.86);
  grid(28,3,Gills,bright,[&](double u,double v,double&,double&,double&){
   double a=Tau*u,r=h*.31*v*(1+.056*cos(a*7));
   return top+V{r*cos(a),r*sin(a),-.086*h*(1-v)+.093*r*sin(3*a)};
  },1.);
  for(int j=0;j<9;j++){
   double a=j*Tau/9;
   V start=top+V{cos(a)*.294,sin(a)*.294,.029*sin(3*a)}*h;
   V end=start+V{.035*cos(a),.035*sin(a),-.18*hash2(j,seed)-.024}*h;
   pipe({start,end},1.4,.4,bright,Plain,.72,4);
   oval(end,{3,3,6},bright,Plain,1.,0,1,4);
  }
 }
 void grotto(){
  // Indigo basalt vault. A cyan mycelial path grows from the entrance to the heart.
  grid(72,23,Cliff,0x495989,[&](double u,double v,double&,double&,double& light){
   double a=-Tau*u,b=v*1.555,s=cos(b)*(1+.045*sin(13*a+v*3)+.037*cos(29*a));
   light=.4+.37*pow(sin(6*a+3*b),2);
   return V{2050+3180*s*cos(a),2080*s*sin(a),1570*sin(b)-63+85*sin(7*a)*s};
  },.12);
  grid(84,54,Plain,0x39618b,[&](double u,double v,double&,double&,double& light){
   double x=-1200+6550*u,y=-2340+4680*v;
   light=.46+.66*exp(-pow((y-80*sin(.005*x))/355,2))+.19*sin(x*.02+y*.04);
   return V{x,y,-5+3*cos(44*u)*cos(34*v)};
  },.25,false);
  for(int i=0;i<42;i++){
   double a=Tau*i/42;V p{2030+2570*cos(a),1620*sin(a),-41};
   oval(p,{375,265,475+528*hash2(i,42)},0x334480,Cliff,0,.08,.48,12);
   pipe({p+V{0,0,1320},p+V{0,0,585+355*hash2(i,84)}},103,4,0x444887,Cliff,.09);
  }
  for(double d:{-1.,1.})for(int j=0;j<17;j++){
   double x=26+j*244,edge=650+414*hash2(j,int(d)+76);
   if(j>6&&j<14)edge+=248;
   V p{x,edge*d,-7};
   lantern(p,208+hash2(j,int(d)+58)*645,j+(d>0?2:0));
   meadow(p+V{0,-124*d,0},138,j+40,true);
   for(int k=0;k<3;k++){
    V q=p+V{120*cos(j+k),-231*d+77*k,2};
    lantern(q,68+83*hash2(k,j),j+k);
   }
  }
  for(int j=0;j<11;j++){
   V p{3750.,155.*(j-5),-12};
   lantern(p,320+hash2(j,1)*655,j);
  }
  for(int j=0;j<44;j++){
   V p{298.+j*72,86*sin(j*.46),.4};
   for(double s:{-1.,1.}){
    V end=p+V{101,124*s,0};
    pipe({p,p+V{59,32*s,0},end,end+V{124,96*s,0}},3,.45,0x59f4ff,Plain,1,4);
    if(j%2==0)pipe({end,end+V{-36,64*s,0},end+V{19,191*s,0}},1.7,.5,0xedac6c,Plain,.93,4);
   }
  }
  // The exit arch and the hollow where Pip hid the heartseed.
  for(double x:{194.,3340.}){
   for(double d:{-1.,1.}){
    pipe({{x,264*d,-6},{x-32,217*d,182},{x+12,195*d,382},{x,64*d,463},{x,0,508}},
         74,21,0x664371,Hide,.09);
    for(int k=0;k<7;k++)oval({x-45,204*d-11*d*k,78.+k*55},{8,10,14},0xffbe55,Plain,.96,0,1,6);
   }
  }
  oval({3340,0,159},{74,74,132},0xffb63f,Plain,1,0,.84,20);
 }
 void drift(double seconds){
  for(int i=0;i<152;i++){
   double t=hash2(i,91)+seconds*.071;t-=floor(t);
   double r=(1.1+3*hash2(i,117))*sin(t*3.14);
   oval({235+3400*hash2(i,212)+64*sin(t*Tau+i),1620*(hash2(i,432)-.5)+38*cos(t*9),24+644*t},
        {r,r,r*1.24},i%4?0x8dfff2:0xffcc60,Plain,1,0,1,4);
  }
 }
};
}
