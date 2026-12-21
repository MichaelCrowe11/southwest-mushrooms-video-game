// Audition the runtime mixer without Unreal. Output is mono signed 16-bit PCM at 24 kHz.
#include "../Source/SporeRun/WhisperScore.h"
#include <cstdio>
int main(){
 Spore::Score song;
 for(int i=0;i<20*song.rate;i++){
  double t=double(i)/song.rate;
  if(t>.8&&t<6&&i%6820==0)song.feet();
  if(i==7*song.rate||i==18*song.rate)song.chime();
  if(i==15*song.rate||i==16*song.rate)song.impact();
  auto v=song.sample(t>7,t>13&&t<18,std::clamp(1.-std::abs(t-6.)/3,0.,1.));
  std::fwrite(&v,2,1,stdout);
 }
}
