#include "../Source/SporeRun/Whisperfall.h"
#include "../Source/SporeRun/WhisperArt.h"
#include "../Source/SporeRun/WhisperScore.h"
#include <cassert>
#include <cstdio>
using Route=Spore::Whisperfall;
using Event=Route::Event;
using Scene=Route::Scene;
using Cue=Spore::EchoWarden::Cue;
static void journey(int rate,bool roots){
 Route trip;
 Spore::Refuge v;
 Spore::Run r;
 float dt=1.f/rate;
 auto move=[&](float x,float y,bool leap=false){trip.locomotion(r,dt,{x,y},leap,false,false,v);};
 auto walk=[&](int k){
  auto site=Route::sites[k];
  for(int j=0;j<rate*22&&Spore::distanceTo(r.pos,site)>85;++j){
   move(site.x-r.pos.x,site.y-r.pos.y);
  }
  assert(Spore::distanceTo(r.pos,site)<85);
 };
 for(int n=0;n<2;n++){
  trip.inside=n;
  for(int i=trip.first();i<trip.end();i++){
   auto p=Route::marker(i);
   assert(trip.select(p.x,p.y)&&trip.tracking==i);
   auto b=Route::row(i);
   assert(trip.select(b.x,b.y)&&trip.tracking==i);
  }
 }
 trip.inside=false;
 assert(!trip.pin(Route::Seed));
 walk(Route::Crossing);assert(trip.visit(r,true,false)==Event::Poor);
 walk(Route::RefugeGate);trip.visit(r,false,false);
 walk(Route::Crossing);assert(trip.visit(r,true,false)==Event::Boots);
 assert(trip.amber()==0&&trip.visit(r,true,false)==Event::Owned);
 move(1,0,true);for(int i=0;i<rate/3;i++)move(1,0);
 move(1,0,true);assert(trip.airUsed);
 float jump=r.vz;move(1,0,true);assert(r.vz<jump);
 walk(Route::Pool);trip.visit(r,false,false);walk(Route::Falls);
 assert(trip.visit(r,true,false)==Event::Enter&&trip.inside&&trip.scene==Scene::Arrival);
 trip.advance(6,false);trip.visit(r,false,false);assert(trip.scene==Scene::None);
 for(int j=0;j<rate*3&&!trip.boss.active;j++){move(1,0);trip.visit(r,false,true);}
 assert(trip.boss.active&&r.hp==4);
 int damaged=0,evades=0,phase=0,special=0;
 for(int j=0;j<rate*42&&!trip.defeated;j++){
  auto& b=trip.boss;
  if(b.second())phase=1;
  bool leap=!b.resolved&&b.beat>=(b.imploding()?1.74f:1.0f);
  move(1,0,leap);
  auto e=trip.combat(r,dt,j%std::max(1,rate/5)==0,false,b.charge==3);
  assert(e!=Cue::Retry);
  evades+=e==Cue::Parry;special+=e==Cue::Special;damaged+=e==Cue::Hurt;
 }
 assert(trip.defeated&&special&&phase&&evades>=2);
 walk(Route::Seed);trip.visit(r,false,false);assert(trip.scene==Scene::Memory);
 trip.advance(0,true);assert(trip.scene==Scene::Choice);
 assert(trip.decide(roots)==(roots?Event::Roots:Event::Homes));assert(trip.decide(!roots)==Event::None);
 trip.advance(6,false);walk(Route::Door);assert(trip.visit(r,true,false)==Event::Leave);
 assert(!trip.inside&&trip.found()==7);
 Route saved;saved.restore(trip.pack());assert(saved.pack()==trip.pack()&&saved.choice==(roots?1:2));
 std::printf("%d Hz, route %d, %d evasions, %d hits taken, %d bursts, all landmarks and save passed\n",rate,saved.choice,evades,damaged,special);
}
int main(){
 for(int fps:{15,30,60,90,120})for(bool roots:{false,true})journey(fps,roots);
 Route trip;Spore::Run r;
 trip.inside=true;r.pos={2180,0};trip.visit(r,false,false);
 bool retry=false;
 for(int i=0;i<1400&&!retry;i++)retry=trip.combat(r,1.f/90,false,false,false)==Cue::Retry;
 assert(retry&&!trip.boss.active&&r.hp==3&&r.pos.x<1640);
 trip.restore(128);assert(!trip.boots);
 trip.restore(1536);assert(!trip.choice);
 Spore::Score music;
 for(int scene=0;scene<3;scene++){
  double sum=0;
  for(int j=0;j<music.rate*3;j++){
   if(j==900)music.impact();
   auto sample=music.sample(scene>0,scene==2,scene==0?1:0);
   sum+=double(sample)*sample;assert(std::abs(int(sample))<24500);
  }
  assert(std::sqrt(sum/(3*music.rate))>220);
 }
 for(int kind=0;kind<5;kind++){
  BasinArt::Landscape a,b;
  if(kind==0)a.basin();
  if(kind==1)a.grotto();
  if(kind==2){a.flow(0);b.flow(1.2);}
  if(kind==4){a.lake(0);b.lake(1.5);assert(a.verts[190].n.z>.5);}
  if(kind==3){a.drift(0);b.drift(5);}
  if(kind>=2)assert(a.faces==b.faces&&a.verts.size()==b.verts.size());
  assert(!a.faces.empty()&&a.faces.size()<(kind<2?1200000:26000));
  for(int index:a.faces)assert(index>=0&&size_t(index)<a.verts.size());
  for(auto v:a.verts)assert(std::isfinite(v.p.z+v.n.y+v.u+v.v+v.color.r)&&v.u>=0&&v.v<=1);
  std::printf("mesh %d, %zu triangles\n",kind,a.faces.size()/3);
 }
}
