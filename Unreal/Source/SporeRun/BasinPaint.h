#pragma once
// Artist palette and seamless surface studies, baked once by the editor.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace BasinArt {
constexpr double Tau = 6.283185307179586;
struct RGB {
 double r,g,b;
 RGB operator*(double k) const {return {r*k,g*k,b*k};}
 RGB operator+(RGB c) const {return {r+c.r,g+c.g,b+c.b};}
};
inline RGB hex(unsigned n){return {double(n>>16),double(n>>8&255),double(n&255)};}
inline double sat(double t){return std::clamp(t,0.,1.);}
inline double smooth(double x){x=sat(x);return x*x*(3-2*x);}
inline RGB mix(RGB a,RGB b,double t){return a*(1-t)+b*t;}
inline double hash2(int i,int j){
 uint32_t h=uint32_t(i)*374761393u+uint32_t(j)*668265263u;
 h=(h^(h>>13))*1274126177u;return (h^(h>>16))/4294967295.;
}
inline double noise(double x,double y,int w,int h){
 x*=w;y*=h;int a=int(std::floor(x)),b=int(std::floor(y));
 double u=smooth(x-a),v=smooth(y-b);
 auto at=[&](int i,int j){return hash2((a+i+w*5)%w,(b+j+h*5)%h);};
 return (at(0,0)*(1-u)+at(1,0)*u)*(1-v)+(at(0,1)*(1-u)+at(1,1)*u)*v;
}
enum Tile {Ivory,Chestnut,Azure,Rose,Sand,Cliff,Weave,Hide,Gills,Leaf,Shell,Brass,Water,Dusk,Ember,Plain};
constexpr int Size=2048, Cell=Size/4, Margin=6;
inline RGB pigment(Tile tile,double x,double y){
 double n=noise(x,y,8,8),grain=noise(x,y,361,380)-.5,mid=noise(x,y,75,68)-.5;
 double w=x+.016*n+.004*mid,v=y+.018*noise(x+.25,y,10,9)+.003*mid;
 double fil=noise(w,y,124,8)-.5;
 if(tile==Chestnut||tile==Azure||tile==Rose||tile==Shell||tile==Ember){
  // Uneven fissures with bright inner flesh and a toasted edge.
  double px=7*w+.22*sin(21*y)+.05*grain,py=7*v+.16*cos(32*x)+.034*grain;
  int ix=int(floor(px)),iy=int(floor(py));double nearD=9,nextD=9,key=0;
  for(int i=ix-1;i<=ix+1;++i)for(int j=iy-1;j<=iy+1;++j){
   double a=px-i-.14-.72*hash2(i,j),b=py-j-.14-.72*hash2(j+47,i);
   double d=a*a+b*b;
   if(d<nearD){nextD=nearD;nearD=d;key=hash2(i+7,j);}else nextD=std::min(nextD,d);
  }
  double d=sqrt(nextD)-sqrt(nearD),k=sat(.52*key+.55*n+.25*mid);
  RGB base=tile==Azure?mix(hex(0x123274),hex(0x379fe3),k):
    tile==Rose?mix(hex(0x8d1c56),hex(0xfa7884),k):
    tile==Shell?mix(hex(0x340f20),hex(0xbd3d12),k):
    tile==Ember?mix(hex(0x703115),hex(0xffac31),k):mix(hex(0x501719),hex(0xbb5124),k);
  RGB rim=tile==Azure?hex(0x89fff9):tile==Rose?hex(0xffcfad):tile==Shell?hex(0xf48322):hex(0xffe3a0);
  double line=tile==Azure?smooth((.081-nearD)*17):smooth(((tile==Shell?.04:.088)*(.45+n)-d)*22);
  return mix(base*(1+.24*mid+.18*grain+.22*fil)+rim*(.19*exp(-d*8)),rim,line);
 }
 if(tile==Cliff){
  double a=y+.053*noise(x,y,3,4)+.021*noise(x,y,12,8)+grain*.003;
  return mix(hex(0x7f3126),hex(0xeb934a),sat(.27+.49*n+.35*mid+.18*sin(52*a)+.12*sin(210*a)))*(1+.23*grain);
 }
 if(tile==Sand)return mix(hex(0xbb582d),hex(0xffbf66),sat(.28+.43*n+.32*mid+.055*sin(166*v+5*n)+.12*noise(x,y,24,19)+grain*.32));
 if(tile==Dusk)return mix(hex(0x23659b),hex(0xffc177),smooth((y-.14)*1.66))+
  hex(0xffdfb1)*(smooth((noise(x,y,11,20)+mid*.14-.55)*5)*.29);
 if(tile==Water)return mix(hex(0x125175),hex(0x42f7de),sat(.19+.25*n+.16*mid+.31*pow(.5+.5*cos(128*v+11*n+3*sin(29*w)),6)+.17*cos(51*w+6*n)));
 if(tile==Gills)return hex(0xffdb9c)*(.77+.16*cos(Tau*96*x+sin(14*y))+.07*cos(Tau*192*x)+.09*grain);
 if(tile==Leaf)return hex(0xf4ffe5)*(.62+.28*std::abs(2*x-1)+.17*cos(77*x)+.08*grain);
 if(tile==Weave)return hex(0xfff9e8)*(.78+.09*sin(350*x+2*cos(80*y))+.098*cos(172*y)+.115*grain);
 if(tile==Hide)return hex(0xffe0c0)*(.83+.14*n+.24*mid+.14*grain);
 if(tile==Brass)return hex(0xffbb43)*(.86+.24*n+.11*fil+.13*cos(32*y));
 if(tile==Ivory)return hex(0xffe9be)*(.93+.16*fil+.08*grain+.06*mid);
 return hex(0xffffff);
}
inline RGB pixel(int x,int y){
 auto f=[](int n){double t=(n%Cell-Margin+.5)/(Cell-2*Margin);return t-floor(t);};
 return pigment(Tile(x/Cell+4*(y/Cell)),f(x),f(y));
}
}
