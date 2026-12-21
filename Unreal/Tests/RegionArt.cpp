#include "../Source/SporeRun/RegionArt.h"
#include <cassert>
#include <cstdio>

int main(){
 using namespace BasinArt;
 RegionArt mesh;
 for(int r=3;r<=6;r++){
  size_t previous=0;
  for(int q=0;q<=2;q++){
   mesh.biome(r,q);
   size_t count=mesh.faces.size()/3;
   std::printf("Region %d tier %d: %zu triangles\n",r,q,count);
   assert(count>previous && mesh.faces.size()%3==0);
   if(q==1)assert(count<140000);
   previous=count;
   for(auto k:mesh.faces)assert(k>=0 && size_t(k)<mesh.verts.size());
   for(auto v:mesh.verts){
    V p=v.p;
    assert(std::isfinite(p.x+p.y+p.z+v.n.x+v.n.y+v.n.z+v.color.r+v.color.g+v.color.b+v.glow));
    assert(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1);
    assert(!(p.x>=300 && p.x<=3250 && std::abs(p.y)<=560 && p.z>0 && p.z<530));
   }
   for(V point:{V{320,0,0},V{1050,-240,0},V{1920,280,0},V{2800,0,0},V{3250,560,0}}){
    bool supported=false;
    for(size_t i=0;i<mesh.faces.size();i+=3){
     V a=mesh.verts[mesh.faces[i]].p,b=mesh.verts[mesh.faces[i+1]].p,c=mesh.verts[mesh.faces[i+2]].p;
     if(a.z!=0||b.z!=0||c.z!=0)continue;
     if((b-a).cross(point-a).z>=0 && (c-b).cross(point-b).z>=0 && (a-c).cross(point-c).z>=0){
      supported=true;break;
     }
    }
    assert(supported);
   }
  }
 }
}
