#include "../Source/SporeRun/Climate.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

static void atmosphere(){
 using namespace BasinArt;
 for(int quality=0;quality<=2;++quality){
  Spore::Climate c;c.quality=quality;
  std::vector<int> topology;
  Model mesh;
  for(int region=0;region<7;++region){
   float peak=0;
   for(int i=0;i<360;i++){
    c.tick(1,region);
    assert(c.cascades==quality+1 && c.shadowRange>1000);
    assert(c.pitch<0 && c.pitch>-90 && c.yaw>0 && c.yaw<360);
    assert(c.intensity>1 && c.intensity<10);
    assert(c.fogDensity>0 && c.fogDensity<.15f && c.fogStart>200);
    for(float k:{c.sunR,c.sunG,c.sunB,c.fogR,c.fogG,c.fogB,c.wind,c.rain})
     assert(k>=0 && k<=1);
    assert(std::string_view(c.weather()).size()>0);
    peak=std::max(peak,c.rain);
    if(i%37)continue;
    c.particles(mesh);
    if(topology.empty())topology=mesh.faces;
    assert(topology==mesh.faces);
    assert(mesh.verts.size()==6u*(quality==0?40u:quality==1?88u:152u));
    assert(mesh.faces.size()==mesh.verts.size()*4);
    for(int j:mesh.faces)assert(j>=0 && unsigned(j)<mesh.verts.size());
    for(const auto& vertex:mesh.verts){
     V pos=vertex.p;
     assert(std::abs(pos.x)<950 && std::abs(pos.y)<880 && pos.z>0 && pos.z<730);
     assert(vertex.glow>=0 && vertex.glow<=1);
    }
    for(unsigned j=0;j<mesh.faces.size();j+=3){
     V a=mesh.verts[mesh.faces[j]].p,b=mesh.verts[mesh.faces[j+1]].p,d=mesh.verts[mesh.faces[j+2]].p;
     V n=(b-a).cross(d-a);
     assert(n.x*n.x+n.y*n.y+n.z*n.z>0);
    }
   }
   assert(c.clock==0 && ((region==1||region==4)?peak>.8f:peak==0));
   c.particles(mesh);
   const auto before=mesh.verts;
   c.tick(.25f,region);c.particles(mesh);
   assert(before[0].p.z!=mesh.verts[0].p.z);
   c.tick(359.75f,region);c.particles(mesh);
   for(unsigned j=0;j<before.size();++j){
    V delta=before[j].p-mesh.verts[j].p;
    assert(delta.x==0 && delta.y==0 && delta.z==0);
   }
  }
 }
 Spore::Climate c;
 c.quality=99;c.tick(std::numeric_limits<float>::infinity(),33);
 assert(c.quality==2 && c.clock==0 && std::string_view(c.weather())=="Desert pollen");
 c.quality=-1;c.tick(-1,-1);assert(c.quality==0 && c.clock==0);
}

static void gait(){
 Spore::Climate c;
 for(int quality=0;quality<=2;++quality){
  c.quality=quality;
  for(float side:{-1.f,1.f}){
   const auto idle=c.gait(0,0,0,side);
   assert(idle.bootX==0 && idle.bootY==side*21 && idle.bootZ==-49);
   assert(idle.wristX==0 && idle.wristY==side*52 && idle.wristZ==-10);
   const auto jump=c.gait(0,1,60,side);
   assert(jump.bootZ>-43 && jump.lean<0 && std::abs(jump.wristY)>52);
   for(float speed:{.3f,.7f,1.f}){
    for(int i=0;i<=100;i++){
     float t=i*.001f;
     auto p=c.gait(t+(side<0?.2f:0),speed,0,side);
     double theta=p.lean*BasinArt::Tau/360;
     const double x=std::cos(theta)*p.bootX-std::sin(theta)*p.bootZ;
     const double z=std::sin(theta)*p.bootX+std::cos(theta)*p.bootZ+p.bob;
     assert(std::abs(x+575*speed*t-28.75*speed)<.0001);
     assert(std::abs(z+49)<.0001 && std::abs(p.bootPitch+p.lean)<.0001);
    }
   }
   auto prev=c.gait(0,1,0,side);
   for(int i=1;i<=800;i++){
    auto p=c.gait(i*.001f,1,0,side);
    auto other=c.gait(i*.001f,1,0,-side);
    assert(std::abs(p.bootX-prev.bootX)<1 && std::abs(p.bootZ-prev.bootZ)<1);
    assert(std::abs(p.wristX-prev.wristX)<1 && std::abs(p.wristZ-prev.wristZ)<1);
    assert(std::abs(p.wristPitch-prev.wristPitch)<1.5);
    assert(p.bob==other.bob && p.lean==other.lean);
    prev=p;
   }
  }
 }
}

int main(){
 atmosphere();gait();
 std::puts("Climate passed: 7 regions x 3 qualities, full cycle, mesh and courier stance");
}
