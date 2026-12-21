#include "../Source/SporeRun/MemoryStory.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <set>

using Spore::MemoryStory;

static void checkShot(const MemoryStory& s){
 assert(s.playing&&s.line()[0]&&std::strlen(s.line())<=50);
 assert(s.camX>=-615&&s.camX<=-350&&std::abs(s.camY)<300);
 assert(s.camZ>=150&&s.camZ<=420&&s.focusZ>=110&&s.focusZ<=180);
 assert(s.fov>=50&&s.fov<70);
}
static std::string run(int path,int seed,int fps,bool skip,int& finale){
 MemoryStory s;
 std::string log;
 for(int i=3;i<=6;i++){
  int last=s.pack();
  assert(!s.start(i+1,seed));
  assert(s.start(i,seed)&&!s.choosing&&!s.start(i,seed));
  s.decide(true);
  s.advance(-1,false);s.advance(NAN,false);
  assert(!s.choosing&&s.playing&&s.ending()==0);
  std::set<std::string> lines;
  for(int n=0;n<fps*12&&!s.choosing;n++){
   checkShot(s);
   if(lines.insert(s.line()).second)log+=s.line();
   s.advance(1.f/fps,skip);
  }
  assert(lines.size()==(skip?1u:3u));
  checkShot(s);
  assert(s.choosing&&s.option(true)[0]&&s.option(false)[0]);
  assert(std::strlen(s.option(true))<=24&&std::strlen(s.option(false))<=24);
  float x=s.camX,y=s.camY;
  s.advance(30,true);assert(s.playing&&s.choosing&&x==s.camX&&y==s.camY);
  bool decision=(path&(1<<(i-3)))!=0;
  s.decide(decision);s.decide(!decision);
  assert(!s.choosing&&s.camX==x&&s.camY==y&&s.pack()==last);
  MemoryStory interrupted;interrupted.restore(s.pack());
  assert(interrupted.start(i,seed));
  lines.clear();
  for(int n=0;n<fps*12&&s.playing;n++){
   checkShot(s);
   if(lines.insert(s.line()).second)log+=s.line();
   s.advance(1.f/fps,skip);
  }
  assert(lines.size()==(skip?1u:i==6?3u:2u));
  assert(!s.playing&&!s.choosing&&s.complete(i)&&!s.line()[0]);
  assert(((s.pack()>>((i-3)*2))&3)==(decision?1:2));
  int save=s.pack();
  s.restore(save);
  assert(s.pack()==save&&s.complete(i)&&!s.start(i,seed));
 }
 finale=s.ending();
 assert(finale==((path&4)?1:3)+((path&8)?0:1));
 return log;
}
int main(){
 std::set<std::string> records;
 std::set<int> endings;
 for(int seed:{1,2})for(int path=0;path<16;path++){
  int ending=0;
  std::string standard=run(path,seed,60,false,ending);
  assert(records.insert(standard).second);
  endings.insert(ending);
  for(int fps:{15,30,90,120}){
   int other=0;
   assert(standard==run(path,seed,fps,false,other));
   run(path,seed,fps,true,other);
   assert(ending==other);
  }
 }
 assert(endings.size()==4);
 MemoryStory s;
 for(int bits:{-1,255,256,0x54,0x28,0x13}){
  s.restore(bits);
  assert(s.pack()==0&&!s.playing&&!s.complete(-1)&&!s.complete(99));
 }
 s.restore(0x79);assert(s.complete(3)&&s.complete(4)&&!s.complete(5)&&!s.complete(6));
 assert(s.pack()==9&&s.ending()==0);
 std::puts("MemoryStory passed 32 narrative paths, four endings, skip, interruption, save and camera checks");
}
