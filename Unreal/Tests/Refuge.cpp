#include "../Source/SporeRun/Refuge.h"
#include "../Source/SporeRun/Campaign.h"
#include "../Source/SporeRun/BasinSculpt.h"
#include "../Source/SporeRun/PhoneInput.h"
#include <cassert>
#include <cstdio>
int main(){
 using R=Spore::Refuge;
 R q;
 for(int fps:{15,30,60,90,120}){
  Spore::Run field;field.pos=Spore::Run::lake;
  for(int i=0;i<fps*2;i++)q.explore(field,1.f/fps,{1,0},i==0,false,true);
  assert(field.act==Spore::Act::Rescue&&field.pos.x>2900);
  assert(field.rings==0);
 }
 using P=Spore::PhoneInput;
 for(auto pad:{P::dash,P::attack,P::jump,P::pulse,P::stick})
  assert(std::abs(P::roam.x-pad.x)>(P::roam.w+pad.w)*.5f||std::abs(P::roam.y-pad.y)>(P::roam.h+pad.h)*.5f);
 for(auto height:{320,375,390,430})assert(P::roam.h*height>35);

 assert(!q.near({0,0})&&q.near(R::keeper));
 assert(q.collect(R::bells[0],0)==R::Event::None);
 assert(q.speak()==R::Event::Invitation);
 assert(q.speak()==R::Event::Incomplete);
 assert(q.collect(R::bells[2],0)==R::Event::Cross);
 for(int i:{1,2,0}){
  assert(q.collect(R::bells[i],60)==R::Event::Find);
  assert(q.collect(R::bells[i],60)==R::Event::None);
  R saved;saved.restore(q.pack());assert(saved.pack()==q.pack());
 }
 assert(q.speak()==R::Event::Finish&&q.rank()==3);
 Spore::Run run;run.begin(Spore::Act::Gate);q.train(run,.01f);assert(run.hp==4);
 assert(q.speak()==R::Event::Pin);
 run.energy=0;q.train(run,1);assert(run.energy>.4f);
 R restored;restored.restore(q.pack());assert(restored.pin&&restored.finished);
 restored.restore(48);assert(!restored.finished&&!restored.pin);
 BasinArt::Model m;
 m.world();m.sky();m.lake();m.face(true);m.face(false);m.glove(1);m.shoe();m.beetle();m.guardian();m.beacon();m.ribbon(0,1);
 assert(m.faces.size()%3==0&&m.faces.size()<1100000);
 for(int i:m.faces)assert(i>=0&&size_t(i)<m.verts.size());
 for(auto& v:m.verts){
  assert(v.u>=0&&v.v>=0&&v.u<=1&&v.v<=1);
  assert(std::isfinite(v.p.x+v.p.y+v.p.z+v.n.x+v.n.y+v.n.z));
 }
 for(int y=0;y<BasinArt::Size;y+=11)for(int x=0;x<BasinArt::Size;x+=11){
  auto c=BasinArt::pixel(x,y);assert(std::isfinite(c.r+c.g+c.b));
 }
 std::printf("Refuge quest, gear, save and geometry checks passed (%zu test triangles)\n",m.faces.size()/3);
}
