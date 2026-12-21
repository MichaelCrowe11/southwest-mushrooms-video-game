#pragma once
#include "BasinPaint.h"
#include <vector>
#include <array>
namespace BasinArt {
struct V {
 double x,y,z;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(double k)const{return {x*k,y*k,z*k};}
 V cross(V a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
 V unit()const{double l=sqrt(x*x+y*y+z*z);return l>1e-8?*this*(1/l):V{0,0,1};}
};
struct Vertex {V p,n;double u,v;RGB color;double glow;};
struct Model {
 std::vector<Vertex> verts;
 std::vector<int> faces;
 template<class Shape> void grid(int slices,int rows,Tile paint,unsigned tint,Shape shape,double glow=0,bool seam=true){
  int base=int(verts.size()),stride=slices+1;
  for(int j=0;j<=rows;j++)for(int i=0;i<=slices;i++){
   double u=double(i)/slices,v=double(j)/rows;
   double s=u,t=v,l=1;
   V p=shape(u,v,s,t,l);
   auto coord=[](int cell,double value){return (cell*Cell+Margin+sat(value)*(Cell-2*Margin))/Size;};
   verts.push_back({p,{0,0,0},coord(paint%4,s),coord(paint/4,t),hex(tint)*l,glow});
   if(!i||!j)continue;
   int k=int(verts.size())-1;
   auto tri=[&](int a,int b,int c){
    V n=(verts[b].p-verts[a].p).cross(verts[c].p-verts[a].p);
    for(int f:{a,b,c}){verts[f].n=verts[f].n+n;faces.push_back(f);}
   };
   tri(k-stride-1,k-stride,k);tri(k-stride-1,k,k-1);
  }
  if(seam)for(int a=base;a<int(verts.size());a+=stride)verts[a].n=verts[a+slices].n=verts[a].n+verts[a+slices].n;
  for(int k=base;k<int(verts.size());k++)verts[k].n=verts[k].n.unit();
 }
 void oval(V center,V r,unsigned color,Tile tex=Plain,double gloss=0,double tilt=0,double box=1,int sides=20){
  grid(sides,sides/2,tex,color,[&](double u,double v,double&,double& t,double& light){
   double a=Tau*u,b=(v-.5)*3.135;
   auto q=[&](double k){return std::copysign(pow(std::abs(k),box),k);};
   double lat=q(cos(b)),x=r.x*lat*q(cos(a)),y=r.y*lat*q(sin(a)),z=r.z*q(sin(b));
   t=1-v;light=.70+.30*smooth(v*1.42);
   return center+V{x,y*cos(tilt)-z*sin(tilt),y*sin(tilt)+z*cos(tilt)};
  },gloss);
 }
 void pipe(std::initializer_list<V> path,double start,double end,unsigned color,Tile tex=Plain,double glow=0,int sides=9){
  std::vector<V> pts(path);
  int last=int(pts.size())-1;
  V seed=(pts.back()-pts.front()).unit();
  V axis=std::abs(seed.z)>.85?V{1,0,0}:V{0,0,1};
  grid(sides,last,tex,color,[&](double u,double v,double&,double&,double&){
   int j=int(v*last+.5);
   V tangent=(pts[std::min(j+1,last)]-pts[std::max(j-1,0)]).unit();
   V right=tangent.cross(axis).unit(),up=tangent.cross(right);
   return pts[j]+(right*cos(Tau*u)+up*sin(Tau*u))*(start+(end-start)*v);
  },glow);
 }
 void cap(V center,double w,double h,Tile tex,double skew=0,bool detailed=false){
  int n=detailed?96:40;
  auto warp=[&](double a,double r,double z){
   double rib=.019*sin(a*3+.4)+.014*sin(a*7)+.006*cos(a*12);
   double rad=w*r*(1+rib);
   return center+V{rad*cos(a),rad*sin(a),h*z+rad*(rib*1.65+skew*sin(a))};
  };
  grid(n,detailed?22:11,tex,0xffffff,[&](double u,double v,double& s,double& t,double& light){
   double a=Tau*u,b=v*1.565,r=.998*cos(b),k=sin(b);
   s=.5+cos(a)*r*.475;t=.5+sin(a)*r*.475;light=.82+.18*smooth(v*4);
   return warp(a,r,pow(k,.82));
  },tex==Azure?.24:tex==Rose?.13:0);
  grid(n,8,Gills,tex==Azure?0x75eaff:tex==Rose?0xffc2d4:0xffecda,[&](double u,double v,double&,double&,double& light){
   double r=.02+.978*v;light=.58+.4*sin(v*2.52);
   return warp(Tau*u,r,-.5*sqrt(1-v*v));
  },tex==Azure?.62:.11);
 }
 void face(bool blue,int lineage=0){
  oval({0,0,-4},{43,43,51},0xfce0bb,Ivory);
  oval({0,0,44},{53,54,48},0xfff1d1,Ivory);
  for(double d:{-1.,1.}){
   oval({48,d*18,44},{6,7.8,12},0x251020);
   oval({53,d*18-1.2,48},{1.9,2.55,3},0xfff8e8,Plain,.45);
   oval({42,d*29,34},{3,9,4.3},0xf38164);
  }
  oval({51,0,32},{2.8,9.1,4.7},0x391120);
  for(double s:{-1.,1.})pipe({{50,s*5,32},{50,s*8,33},{49,s*11,36}},2.7,.68,0x391120);
  oval({53,0,30},{1.5,5.8,2.3},0xef5360);
  cap({0,0,87},107,66,blue?Azure:Chestnut,blue?.16:-.038,true);
  if(blue)cap({-12,51,92},62,42,Rose,.34);
  if(lineage==2){
   for(int k=0;k<26;k++){
    double a=Tau*k/26;
    oval({82*cos(a),82*sin(a),91+6*sin(5*a)},{20,20,24+9*cos(3*a)},0xffedbf,Ivory,0,0,1,10);
   }
   cap({0,0,96},103,69,Ivory,-.04,true);
  }
  unsigned scarf=blue?0xdf275b:0x008f95;
  for(int j=0;j<3;j++)oval({0,0,10.+j*5},{56,59,10},scarf,Weave,0,.08-j*.063);
  oval({49,12,11},{12,14,11},scarf,Weave);
  for(double d:{-1.,1.}){
   pipe({{-42,d*23,-21},{-37,d*31,0},{-19,d*42,9},{14,d*42,9},{32,d*30,-8},{28,d*21,-31}},5,4,0x64331e,Hide);
   oval({36,d*30,-8},{5,6,5},0xffffff,Brass);
  }
  // Rolled blanket, travel satchel, saddle stitching and a sun clasp.
  oval({-48,0,-8},{17,35,29},0x9f4d25,Hide,0,0,.33,28);
  oval({-63,0,1},{6,35,16},0x75351f,Hide,0,0,.39,24);
  for(int i=-5;i<=5;++i)oval({-68.4,i*5.5,-9},{.9,1.85,.79},0xffc779,Plain,0,0,1,8);
  oval({-69,0,-7},{2,6,16},0x36151a,Hide,0,0,.31);
  oval({-72,0,-7},{2,7,6},0xffffff,Brass,.14,0,.36);
  oval({-74,0,-7},{1,3.5,2.5},0x432122);
  oval({-54,0,18},{10,43,10},0xd58742,Weave,0,0,.54);
  for(double d:{-1.,1.})oval({-54,d*23,18},{11,3.7,11},0x4c221b,Hide,0,0,.69);
 }
 void glove(double side){
  oval({0,0,6},{15,15,20},0xffe5bc,Ivory);
  oval({2,side*3,-4},{19,18,18},0x79391f,Hide);
  oval({14,side*2,1},{9,8,10},0x8c4222,Hide);
  oval({0,side*2,6},{19,18,5},0xc36829,Hide);
 }
 void shoe(){
  oval({3,0,-11},{28,19,9},0x341726,Hide,0,0,.56);
  oval({4,0,-2},{26,18,13},0x8f3c1c,Hide,0,0,.72);
  oval({-4,0,8},{18,18,10},0xb85b25,Hide);
  oval({-4,0,12},{20,19,4},0x5c261a,Hide);
  for(int j=0;j<3;j++)pipe({{9.+j*4,-10,8.-j},{10.+j*4,0,10.-j},{9.+j*4,10,8.-j}},1.15,1.15,0xffc485);
 }
 void ribbon(double time,double speed){
  grid(5,22,Weave,0x00989a,[&](double u,double v,double&,double&,double& light){
   double wave=sin(9*v-time*5);light=.82+.16*cos(u*8);
   return V{-28-v*(59+speed*55)+wave*5,-44-69*v+10*sin(v*5-time*3),15+v*(wave*11-22+speed*16)+(u-.5)*(18+7*v)+2*sin(8*u)};
  },0,false);
 }
 void beetle(){
  oval({0,0,-11},{67,77,46},0x311729,Hide);
  oval({0,53,2},{51,38,40},0x48152b,Shell);
  for(double d:{-1.,1.}){
   oval({32*d,-13,16},{39,78,48},0xffd4ac,Shell,0,-.13*d);
   oval({26*d,81,6},{16,8,9},0xffbe3e,Plain,1.7,.41*d);
   oval({26*d,88,6},{4,2,7},0x300e18);
   pipe({{d*41,54,-11},{d*62,77,1},{d*68,85,32},{d*50,94,58},{d*34,95,66}},15,.4,0xffd493,Brass,.07,14);
   for(double j:{-1.,0.,1.}){
    V knee={d*(88-9*j*j),j*56,-2},ankle={d*(110-14*j*j),j*69,-45};
    pipe({{d*44,j*34,-21},knee,ankle,{d*117,j*75,-76}},13,2,0x451423,Hide);
    oval(knee,{13,12,13},0xee6422,Shell);
   }
  }
  pipe({{0,71,26},{0,78,58},{0,70,87},{0,44,110}},18,.4,0xffdd8a,Brass);
  for(int i=0;i<6;i++)oval({0,-64+i*18.,51+12*sin(i*.58)},{4,8,6},0xffac20,Brass,.9);
 }
 void mushroom(V p,double h,Tile tex,double lean){
  grid(18,8,Ivory,0xffd59e,[&](double u,double v,double&,double&,double& light){
   double a=u*Tau,r=h*(.104+.38*pow(std::abs(v-.46),2))*(1+.045*sin(8*a+v*3));
   light=.47+.47*sin(v*3.14);
   return p+V{r*cos(a)+lean*h*v*v,r*sin(a),h*v};
  });
  cap(p+V{lean*h,0,h},h*.672,h*.271,tex,.072);
 }
 void mesa(V p,double r,double h,int key){
  constexpr double radii[]={1.24,1.06,1.04,.94,.96,.96,.87,.85,.93,.86,.81,.76,.79,.74,.72,.65,.63,.56,.014};
  grid(24,18,Cliff,0xffffff,[&](double u,double v,double&,double& t,double& light){
   double a=Tau*u;int k=int(v*18+.5);
   double s=r*radii[k]*(1+.13*sin(3*a+key)+.055*cos(7*a-key)+.048*sin(9*a+v*6));
   t=1-v;light=.66+.32*v-(k==7||k==3||k==11?.3:0);
   return p+V{cos(a)*s+v*r*.27,sin(a)*s,h*(v+.035*sin(a*3+key)+.022*cos(a*4-v)-.078)};
  });
 }
 void agave(V p,double height,double seed){
  for(int j=0;j<12;j++){
   double a=j*2.4+seed,f=.47+.53*j/11.;
   grid(2,4,Leaf,j%3?0x498372:0x85aa54,[&](double u,double v,double&,double&,double& light){
    double lat=(u-.5)*.31*(1-v*v),out=(1.4-f)*v+.06*(u==.5?0:1-v);
    light=.42+.58*v;
    return p+V{out*cos(a)-lat*sin(a),out*sin(a)+lat*cos(a),v*f*(1.43-v*.43)}*height;
   },0,false);
  }
 }
 void cactus(V p,double height){
  auto stalk=[&](V base,double h,double r){
   grid(32,9,Leaf,0x56964b,[&](double u,double v,double&,double&,double& light){
    double a=Tau*u,rib=cos(8*a),s=r*(1+rib*.09)*sqrt(1-pow(v,10));
    light=.79+.21*rib;
    return base+V{s*cos(a),s*sin(a),h*v};
   });
   for(int k=0;k<6;k++)oval(base+V{r*.49*cos(k*Tau/6),r*.49*sin(k*Tau/6),h},{r*.48,r*.47,r*.55},k%2?0xff5379:0xfc9a47,Plain,.1,0,1,8);
  };
  stalk(p,height,height*.098);
  for(double s:{1.,-1.}){
   V end=p+V{0,.24*s,.53+.077*s}*height;
   pipe({p+V{0,0,.31+.077*s}*height,end+V{0,-s*.02,-.14}*height,end},height*.076,height*.069,0x508843,Leaf);
   stalk(end,height*.26,height*.071);
  }
 }
 void house(V p,double h,int seed){
  grid(28,6,Cliff,0xffdeb1,[&](double u,double v,double&,double&,double& light){
   double a=Tau*u,r=h*(.43+.081*sin(v*3.14));light=.73+.23*sin(3.14*v);
   return p+V{r*cos(a),r*sin(a),h*v};
  });
  cap(p+V{0,0,h},h*.72,h*.46,seed%2?Chestnut:Azure,.04);
  oval(p+V{0,-.485,.26}*h,V{.176,.058,.31}*h,0x472332,Hide,0,0,.65);
  oval(p+V{0,-.5,.247}*h,V{.135,.055,.265}*h,0xff9c36,Plain,1.15,0,.76);
  for(double s:{-1.,1.}){
   oval(p+V{.32*s,-.366,.555}*h,V{.098,.088,.102}*h,0xffbb52,Plain,1.5);
   pipe({p+V{.32*s,-.449,.47}*h,p+V{.32*s,-.449,.65}*h},3,3,0x602d20);
  }
 }
 void world(){
  for(int i=-2;i<=5;++i)for(int j=-2;j<2;j++){
   grid(12,12,Sand,0xffeecc,[&](double u,double v,double&,double&,double& light){
    double x=(i+u)*1000,y=(j+v)*1000;
    double edge=smooth((std::abs(y+62*sin(x*.005))-255)/540);
    light=(.94-.37*edge)*(.95+.06*sin(.008*x+.005*y));
    return V{x,y,-1.8+edge*(4*sin(x*.008)*cos(y*.012)-4)};
   },0,false);
  }
  for(int i=0;i<37;i++){
   double a=i*Tau/37;V p={2020+5670*cos(a),3020*sin(a),-21};
   mesa(p,480+hash2(i,1)*452,(440+hash2(i,3)*1340)*(.24+.76*sat(2.5*std::abs(sin(a)))),i);
  }
  for(int i=0;i<56;i++){
   double x=-810+5100*hash2(i,5),y=(i%2?1:-1)*(1430+hash2(i,92)*340);
   if(y>0&&x<1720)continue;
   double h=176+hash2(i,8)*444;
   mushroom({x,y,-12},h,i%4==1?Rose:i%4==2?Azure:Chestnut,.24*hash2(i,2)-.12);
  }
  for(int i=0;i<182;i++){
   double x=-640+4710*hash2(i,73),y=(i%2?1:-1)*(540+hash2(i,39)*1060);
   if(y>300&&x<1700&&y<1150)continue;
   if(x>2080&&std::abs(y)<960)continue;
   V p={x,y,-6};
   if(i%13==1&&std::abs(y)>1060)cactus(p,215+hash2(i,4)*241);
   else if(i%4==0)mushroom(p,46+hash2(i,65)*110,i%3?Chestnut:Rose,.12);
   else agave(p,38+hash2(i,46)*80,i);
  }
  // Shoreline shelves leave a wide approach to the fourth signal.
  for(double sign:{-1.,1.})for(int j=0;j<11;j++){
   double a=sign*(.59+.196*j);
   V shore={2000+495*cos(a),475*sin(a),0};
   oval(shore,{35,47,15+hash2(j,2)*17},0xf7c997,Cliff,0,.1,.81,12);
   if(j%3==2)agave(shore,94.,j);
   if(j==4||j==7)mushroom(shore,88+30*sign,Azure,.08);
  }
  for(int i=0;i<132;i++){
   double x=-780+5040*hash2(i,68),y=(i%2?1:-1)*(348+210*hash2(i,55));
   if(x>1500&&x<2500)continue;
   oval({x,y,-5},{9+hash2(i,55)*23,12+hash2(i,8)*12,8+hash2(i,71)*15},0xe6b282,Cliff,0,.2,1,8);
  }
  for(int i=0;i<3;i++)house({-340.+i*670,1565.,-10},i==1?318:230,i);
  for(int i=0;i<25;i++){
   V p={-400.+i*68,1260,230-57*std::abs(sin(Tau*i/24))};
   if(i%12==0)pipe({{p.x,p.y,0},p},9,6,0x643314,Hide);
   if(i<24)pipe({p,{p.x+68,1260,230-57*std::abs(sin(Tau*(i+1)/24))}},2,2,0x71311b);
   if(i%2)oval(p+V{0,0,-19},{12,12,18},0xffc051,Plain,1.8,0,.8,10);
  }
  for(double d:{-1.,1.}){
   V p={470,d*743,-9};
   cactus(p,264);agave(p+V{-63,-52*d,0},118,2);
   mushroom(p+V{-130,0,0},138,Chestnut,.13);
   mushroom(p+V{-146,-70*d,0},77,Rose,.08);
   mushroom({913,d*1075,-8},505,d<0?Chestnut:Azure,.17);
   agave({194,d*511,-7},94,1);
  }
 }
 void sky(){
  grid(64,24,Dusk,0xffffff,[&](double u,double v,double&,double& t,double&){
   double a=Tau*u,b=(.5-v)*3.14;t=sat(.714-1.46*sin(b));
   return V{1500,0,0}+V{cos(a)*cos(b),sin(a)*cos(b),sin(b)}*11500;
  },.92);
  oval({10100,-2170,2370},{410,410,410},0xffebaf,Plain,4);
 }
 void lake(double seconds=0){
  grid(64,18,Water,0xc3f5fb,[&](double u,double v,double& s,double& t,double& light){
   double x=cos(u*Tau)*v,y=-sin(u*Tau)*v;
   double ripple=sin(19*x+7*y+seconds*2.3)+.5*sin(25*y-9*x-seconds*2.7);
   double crest=pow(sat(.5+.5*cos(v*34-seconds*3.1+.6*ripple)),7);
   s=.5+x*.475+.009*ripple;t=.5+y*.475+.005*ripple;
   light=.63+.36*v+.15*crest+.26*smooth((v-.85)*6)*crest;
   return V{2000+495*x,470*y,2.5+1.32*ripple+.6*crest};
  },.19);
 }
 void guardian(){
  oval({0,0,0},{93,120,113},0xffdae6,Shell);
  for(int i=0;i<16;i++){
   double a=Tau*i/16;V b={0,cos(a),sin(a)};
   pipe({b*78,b*130+V{-32,0,0},b*155+V{-55,0,0}},25,1,i%2?0xed913a:0x892446,Brass,.06);
  }
  oval({-83,0,0},{35,85,53},0xffac26,Plain,1.25);
  oval({-112,0,0},{14,22,51},0x260f2a);
  oval({-126,-9,17},{4,7,11},0xffe89d,Plain,2);
 }
 void beacon(){
  for(int j=0;j<2;j++)grid(28,6,j?Brass:Azure,0xffffff,[&](double u,double v,double&,double&,double&){
   double a=Tau*u,r=(j?30:24)+3*cos(Tau*v);
   return V{r*cos(a),sin(Tau*v)*3.1,r*sin(a)};
  },.72);
  oval({0,0,0},{10,11,18},0xffab30,Brass,1.1);
 }
};
}
