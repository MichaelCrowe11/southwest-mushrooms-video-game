#include "../Source/SporeRun/MothArt.h"
// Export the same vertices and surface atlas used by the native game.
#include "../Source/SporeRun/RegionArt.h"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace BasinArt;
int main(){
 std::ofstream image("Basin.ppm",std::ios::binary);image<<"P6\n"<<Size<<" "<<Size<<"\n255\n";
 for(int y=0;y<Size;y++)for(int x=0;x<Size;x++){
  auto p=pixel(x,y);for(double c:{p.r,p.g,p.b})image.put(char(std::clamp(c,0.,255.)));
 }
 auto dump=[](const char* name,Model& m){
  std::ofstream out(std::string(name)+".mesh",std::ios::binary);
  auto num=[&](int val){out.write(reinterpret_cast<char*>(&val),4);};
  num(int(m.verts.size()));num(int(m.faces.size()));
  for(auto& a:m.verts){
   for(double d:{a.p.x,a.p.y,a.p.z,a.u,a.v,a.color.r/255,a.color.g/255,a.color.b/255,a.glow}){
    float f=float(d);out.write(reinterpret_cast<char*>(&f),4);
   }
  }
  for(int i:m.faces)num(i);
  std::cout<<name<<" "<<m.verts.size()<<" vertices "<<m.faces.size()/3<<" triangles\n";
 };
 MoonMoth moth,lobe,mirror;moth.thorax();lobe.wing(1);mirror.wing(-1);
 dump("Moth",moth);dump("Lobe",lobe);dump("Mirror",mirror);
 Model sky;sky.sky();dump("Sky",sky);
 Landscape valley;valley.basin();valley.lake();valley.flow(1.35);dump("Basin",valley);
 Landscape cave;cave.grotto();cave.drift(1.35);dump("Grotto",cave);
 const char* regions[]={"Depths","Canopy","Kingdom","Network"};
 for(int r=3;r<=6;++r){
  RegionArt map;map.biome(r,1);dump(regions[r-3],map);
 }
 for(int j=0;j<2;j++){
  Model body;body.face(j==1);dump(j?"Pip":"Courier",body);
  Model hand;hand.glove(j?1:-1);dump(j?"Right":"Left",hand);
 }
 Model shoe;shoe.shoe();dump("Boot",shoe);
 Model tails;tails.ribbon(.28,.58);dump("Scarf",tails);
 Model beetle;beetle.beetle();dump("Cinderhorn",beetle);
}
