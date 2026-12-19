#pragma once
#include <cmath>
#include <cstdint>

namespace Spore {
// Short, peak-limited one-shots at 24 kHz. The whistle remains a separate motif.
enum class Cue { Windup, Hit, Guard, Dodge, Break, Hurt };
inline int16_t duelSample(Cue cue,int i){
 const double t=i/24000., end=.32;
 if(t<0||t>=end)return 0;
 unsigned n=static_cast<unsigned>(i)*2654435761u;
 n=(n^(n>>16))*2246822519u;
 const double grit=(n&65535)/32768.-1;
 const auto note=[t](double f){return std::sin(6.28318530718*t*f);};
 double v=0;
 switch(cue){
 case Cue::Windup: v=.42*note(198+480*t)+.19*note(396+960*t);break;
 case Cue::Guard: v=.55*note(641)+.32*note(977);break;
 case Cue::Dodge: v=.51*note(587)+.31*note(880)+.16*note(1174);break;
 case Cue::Hurt: v=.59*note(135-160*t)+.28*grit;break;
 case Cue::Hit: v=.68*note(63+144*std::exp(-48*t))+.31*grit*std::exp(-31*t);break;
 case Cue::Break: v=.53*note(46+190*std::exp(-38*t))+.28*grit*std::exp(-16*t)+.18*note(1174);break;
 }
 const double envelope=(1-std::exp(-1150*t))*(1-t/end)*std::exp(-(cue==Cue::Hit?19:5)*t);
 return static_cast<int16_t>(21000*v*envelope);
}
}
