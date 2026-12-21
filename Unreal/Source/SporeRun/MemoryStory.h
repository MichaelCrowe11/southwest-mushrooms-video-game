#pragma once
#include <algorithm>
#include <cmath>

namespace Spore {

// Four recordings at the memory seeds. Two bits per finished recording,
// in route order. 00 is unseen, 01 and 10 record the two answers.
// Never commit a half-played scene to the campaign checkpoint.
struct MemoryStory {
 bool playing=false,choosing=false;
 float camX=-560,camY=-195,camZ=270,focusZ=134,fov=60;

 int pack()const{return answers;}
 void restore(int bits){
  *this=MemoryStory{};
  if(bits<0||bits>255)return;
  for(int offset=0;offset<8;offset+=2){
   int code=(bits>>offset)&3;
   if(code!=1&&code!=2)break;
   answers|=code<<offset;
  }
 }
 bool complete(int region)const{
  return region>=3&&region<=6&&((answers>>((region-3)*2))&3)!=0;
 }
 // 1 Hearth choir, 2 Wind choir, 3 Borrowed song, 4 Last whistle.
 int ending()const{
  if(!complete(6))return 0;
  return (firstAt(5)?1:3)+(firstAt(6)?0:1);
 }
 bool start(int region,int seedChoice){
  if(playing||region<3||region>6||complete(region)||(region>3&&!complete(region-1)))return false;
  chapter=region;
  roots=seedChoice==1;
  playing=true;choosing=false;response=false;first=false;elapsed=0;
  compose();
  return true;
 }
 void advance(float dt,bool skip){
  if(!playing||choosing)return;
  if(std::isfinite(dt)&&dt>0)elapsed+=dt;
  if(skip||elapsed>=duration()){
   if(response){
    answers|=(first?1:2)<<((chapter-3)*2);
    playing=false;
    return;
   }
   elapsed=duration();
   choosing=true;
  }
  compose();
 }
 void decide(bool pickFirst){
  if(!playing||!choosing)return;
  first=pickFirst;response=true;choosing=false;elapsed=0;
  compose();
 }
 const char* option(bool pickFirst)const{
  if(!choosing)return "";
  switch(chapter){
   case 3:return pickFirst?"Whistle back":"Lower a second rope";
   case 4:return pickFirst?"Ring the bells now":"Let Luna tell them";
   case 5:return pickFirst?"Douse the kiln":"Offer Pip's song";
   default:return pickFirst?"Bring the voices home":"Set the voices free";
  }
 }
 const char* line()const{
  if(!playing)return "";
  if(choosing){
   switch(chapter){
    case 3:return "Two whistles. Pip told you never to answer.";
    case 4:return "Luna  /  Please. Let them hear it from me.";
    case 5:return "Pip  /  My song could buy one last warm night.";
    default:return "Ines  /  The roots can carry them one last time.";
   }
  }
  const int beat=int(elapsed/secondsPerLine);
  if(response)return reply(beat);
  switch(chapter){
   case 3:
    if(beat==0)return roots?"Pip  /  That rhythm. I hear it under my bed.":"Pip  /  Our lamp flashes like that every dawn.";
    if(beat==1)return "A child's voice  /  Pip? The rope's too short.";
    return "Pip  /  Teo? Luna said I never had a brother.";
   case 4:
    if(beat==0)return firstAt(3)?"Pip  /  The bells know Teo's crooked little tune.":"Pip  /  His knots are on every bell rope.";
    if(beat==1)return "Luna  /  After the fire, we ran out of wood.";
    return "Luna  /  I fed the kiln our memories of the lost.";
   case 5:
    if(beat==0)return firstAt(4)?"Ines  /  They heard. The whole valley came.":"Ines  /  Luna told us whose names kept us warm.";
    if(beat==1)return "Ines  /  Each flame erases another voice.";
    return "Pip  /  That's Teo's name on the next coal.";
   default:
    if(beat==0)return firstAt(5)?"Pip  /  Our breath froze on the blankets.":"Pip  /  I know this whistle. How do I play it?";
    if(beat==1)return firstAt(3)?"Teo  /  You answered. I thought you'd forgotten.":"Teo  /  I held on to your rope all winter.";
    return firstAt(4)?"The valley sings the names back, one by one.":"Luna takes the first watch, reading every name.";
  }
 }

 float beatTime()const{return elapsed/secondsPerLine;}
 bool answering()const{return response;}
 bool whistled()const{return first;}
private:
 int chapter=0,answers=0;
 bool roots=false,response=false,first=false;
 float elapsed=0;
 static constexpr float secondsPerLine=3.5f;
 float duration()const{return secondsPerLine*(response&&chapter!=6?2.f:3.f);}
 bool firstAt(int region)const{return ((answers>>((region-3)*2))&3)==1;}
 const char* reply(int beat)const{
  switch(chapter){
   case 3:
    if(beat==0)return first?"Pip  /  He still gets the last note wrong.":"Pip  /  Three knots. Our secret handshake.";
    return first?"Echo gained  /  Faster energy recovery.":"Lifeline gained  /  Longer glides.";
   case 4:
    if(beat==0)return first?"A hundred doors open under the bells.":"Luna  /  I remember him. He hated cold soup.";
    return "Ines  /  Hurry. They're lighting the kiln.";
   case 5:
    if(beat==0)return first?"The fire hisses. A hundred names rise in steam.":"Pip hums until the little flame turns gold.";
    return first?"Luna  /  Share your blankets. Stay together.":"Pip  /  Why am I holding a whistle?";
   default:
    if(beat==0)return first?"Every lamp fills with a familiar voice.":"The valley opens its windows to the wind.";
    if(beat==1)return firstAt(3)?"Two whistles. This time the last note is right.":"Three soft tugs on the rope. Then one more.";
    if(firstAt(5))return first?"Pip  /  Teo wants his chair back at breakfast.":"Pip  /  I'll sing his part when the wind rests.";
    return first?"Teo  /  Your turn, Pip. I'll teach you again.":"Pip  /  I forgot the song. I remember him.";
  }
 }
 // Absolute time along each shot avoids accumulated drift. Hold the
 // close-up throughout the decision. Keep the lens inside the clear path.
 void compose(){
  float t=std::clamp(elapsed/duration(),0.f,1.f);
  t=t*t*(3.f-2.f*t);
  const float side=(chapter%2)?1.f:-1.f;
  if(!response){
   camX=-613+259*t;
   camY=side*(-254+374*t);
   camZ=307-153*t+(chapter==4?103*(1-t):0);
   focusZ=152-39*t;
   fov=65-13*t;
  }else{
   const float pull=first?244.f:168.f;
   camX=-354-pull*t;
   camY=side*(120+(first?155:-330)*t);
   camZ=154+(first?97:229)*t;
   focusZ=113+(first?19:65)*t;
   fov=52+17*t;
  }
 }
};
}
