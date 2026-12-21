#include "BasinMode.h"
#include "BasinStage.h"
#include "WhisperArt.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace {
using Route=Spore::Whisperfall;
using Reel=Spore::Whisperfall::Scene;
const FLinearColor Ink(.005f,.014f,.032f,.94f),Pearl(.89f,.97f,1),Cyan(.18f,1,.86f),Honey(1,.66f,.2f);
FString PlaceName(int Index){return FString(UTF8_TO_TCHAR(Route::names[Index]));}
}
void ABasinHUD::PrepareValley(UMaterialInterface* Material){
 using namespace BasinStage;
 StudioLogo=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Studio/Crowe.png"));
 StudioTime=StudioLogo?2.65f:0;
 Valley=joint(GetWorld(),nullptr,FVector::ZeroVector);
 {BasinArt::Landscape Land;Land.basin();attach(Valley,Land,Material);}
 {Art Water;Water.lake();Lagoon=attach(Valley,Water,Material,false);}
 {Art Horizon;Horizon.sky();attach(Valley,Horizon,Material,false);}
 {BasinArt::Landscape Flow;Flow.flow(0);Curtain=attach(Valley,Flow,Material,false);}
 Trader=joint(GetWorld(),nullptr,{-1160,-480,58});
 {Art Noa;Noa.face(false);Noa.cap({0,0,93},113,70,BasinArt::Ember,.035);
  Noa.oval({0,0,12},{61,60,15},0xe59033,BasinArt::Weave);attach(Trader,Noa,Material);}
 Trader->SetActorScale3D(FVector(.86));Trader->SetActorHiddenInGame(true);
 Guide=joint(GetWorld(),nullptr,FVector::ZeroVector);
 {Art Pin;Pin.beacon();attach(Guide,Pin,Material,false);}
 Guide->SetActorHiddenInGame(true);
 Warden=joint(GetWorld(),nullptr,{2460,0,165});
 {Art Sentinel;Sentinel.guardian();
  for(int I=0;I<6;I++){
   double A=BasinArt::Tau*I/6;
   Sentinel.oval({0,176*cos(A),176*sin(A)},{15,22,22},0x67f8ff,BasinArt::Plain,1);
  }
  attach(Warden,Sentinel,Material);}
 Warden->SetActorHiddenInGame(true);
 Shock=joint(GetWorld(),nullptr,{2460,0,13});
 {Art Band;
  for(int I=0;I<46;I++){
   double A=BasinArt::Tau*I/46;
   Band.oval({100*cos(A),100*sin(A),0},{5,5,14},I%2?0xff8443:0xffda9b,BasinArt::Plain,1,0,1,6);
  }
  attach(Shock,Band,Material,false);}
 Shock->SetActorHiddenInGame(true);
 BurstRing=joint(GetWorld(),nullptr,FVector::ZeroVector);
 {Art Ring;
  for(int I=0;I<40;I++){
   double Angle=BasinArt::Tau*I/40;
   Ring.oval({100*cos(Angle),100*sin(Angle),0},{6,6,13},0x55fff2,BasinArt::Plain,1,0,1,6);
  }
  attach(BurstRing,Ring,Material,false);}
 BurstRing->SetActorHiddenInGame(true);
}
void ABasinHUD::UpdateValley(double Now,float Dt){
 const bool InCave=Exploring&&Expedition.inside;
 if(InCave!=Underground){
  Underground=InCave;
  if(!Vault){
   auto* Mat=Curtain->GetMaterial(0);
   Vault=BasinStage::joint(GetWorld(),nullptr,FVector::ZeroVector);
   BasinArt::Landscape Cave;Cave.grotto();BasinStage::attach(Vault,Cave,Mat,false);
   BasinArt::Landscape Sparks;Sparks.drift(0);Dust=BasinStage::attach(Vault,Sparks,Mat,false);
  }
  Valley->SetActorHiddenInGame(InCave);Vault->SetActorHiddenInGame(!InCave);
  KeyLight->SetLightColor(InCave?FLinearColor(.32,.59,1):FLinearColor(1,.74,.48));
  KeyLight->SetIntensity(InCave?3.25f:6.1f);
  FogLayer->SetFogInscatteringColor(InCave?FLinearColor(.045,.059,.18):FLinearColor(.84,.45,.28));
  FogLayer->SetFogDensity(InCave?.089f:.032f);
  FogLayer->SetStartDistance(InCave?425.f:780.f);
 }
 SurfaceTime+=Dt;
 const bool Refresh=SurfaceTime>=.05f;
 UpdateNetwork(Now,Dt,Refresh);
 if(Refresh){
  SurfaceTime=0;
  BasinArt::Landscape Vfx;
  if(InCave&&!Atlas.deep()){Vfx.drift(Now);BasinStage::upload(Dust,Vfx,true);}
  else if(!InCave){
   if(Journey.run.pos.x>2750){Vfx.flow(Now);BasinStage::upload(Curtain,Vfx,true);}
   if(Journey.run.pos.x>150&&Journey.run.pos.x<3820){
    BasinStage::Art Surface;Surface.lake(Now);BasinStage::upload(Lagoon,Surface,true);
   }
  }
 }
 const auto& Boss=Expedition.boss;
 Trader->SetActorHiddenInGame(!Exploring||InCave);
 Warden->SetActorHiddenInGame(!InCave||Expedition.defeated);
 Shock->SetActorHiddenInGame(!InCave||!Boss.active||Boss.beat<.85f||Boss.radius()<5);
 BurstRing->SetActorHiddenInGame(!InCave||!Boss.active||Boss.burst<=0);
 if(InCave){
  const auto Pos=Journey.run.pos;
  if(Boss.burst>0){
   double Scale=.3+16*(.5-Boss.burst);
   BurstRing->SetActorLocation(FVector(Pos.x,Pos.y,87+Boss.burst*90));
   BurstRing->SetActorScale3D(FVector(Scale,Scale,1));
  }
  auto Face=FVector(2460-Pos.x,-Pos.y,0).Rotation();
  Face.Roll=Boss.second()?float(Now*138):float(Now*29);
  Warden->SetActorLocationAndRotation(FVector(2460,0,184+21*sin(Now*3)),Face);
  Warden->SetActorScale3D(FVector(1.+Boss.flare+(Boss.active&&Boss.beat<.85f?.21:0.)));
  Shock->SetActorScale3D(FVector(Boss.radius()*.01,Boss.radius()*.01,1.45));
 }
 const int Pin=Expedition.tracking;
 Guide->SetActorHiddenInGame(!Exploring||Atlas.deep()||Pin<0||Boss.active||Expedition.scene!=Reel::None);
 if(Pin>=0&&!Atlas.deep()){
  auto Site=Route::sites[Pin];
  Guide->SetActorLocationAndRotation(FVector(Site.x,Site.y,255+17*sin(Now*3)),FRotator(0,Now*70,0));
 }
}
void ABasinHUD::UpdateScore(bool Moving){
 if(!ScoreStream){
  ScoreStream=NewObject<USoundWaveProcedural>(this);
  ScoreStream->SetSampleRate(Spore::Score::rate);ScoreStream->NumChannels=1;
  ScoreStream->Duration=INDEFINITELY_LOOPING_DURATION;
 }
 if(Moving&&Journey.run.height<=0&&FootTime<=0){Music.feet();FootTime=.29f;}
 bool Fight=ChoirState.active||Expedition.boss.active||Journey.run.battle()||(Prologue&&Duel.awake);
 double Falls=Expedition.inside?0:std::clamp(1.-Spore::distanceTo(Journey.run.pos,Route::sites[Route::Falls])/1450.,0.,1.);
 if(ScoreStream->GetAvailableAudioByteCount()<6000){
  int16 Samples[2400];
  for(int16& Sample:Samples)Sample=Music.sample(Expedition.inside,Fight,Falls);
  ScoreStream->QueueAudio(reinterpret_cast<const uint8*>(Samples),sizeof(Samples));
 }
 if(!IsValid(ScoreVoice.Get())||!ScoreVoice->IsPlaying())
  ScoreVoice=UGameplayStatics::SpawnSound2D(this,ScoreStream.Get(),.84f);
}
void ABasinHUD::HandleVisit(Route::Event Event){
 using E=Route::Event;
 if(Event==E::None)return;
 switch(Event){
 case E::Discovered:Subtitle=TEXT("New landmark   +1 amber");break;
 case E::Welcome:if(Expedition.inside){Music.chime();SaveProgress();return;}Subtitle=TEXT("Noa: Find two landmarks and I'll stitch a second jump into your boots.");break;
 case E::Poor:Subtitle=TEXT("Noa: Come back with two amber. Try the lake.");break;
 case E::Boots:Subtitle=TEXT("Cloud boots equipped. Jump again in midair.");break;
 case E::Owned:Subtitle=TEXT("Noa: Follow the falling water. Don't stop at the shore.");break;
 case E::Enter:Yaw=0;Subtitle=TEXT("Lantern Grotto   /   Follow the glowing roots");break;
 case E::Leave:Yaw=PI;Subtitle=TEXT("Pip: I can hear the market from here.");break;
 case E::Challenge:Subtitle=TEXT("Jump or dash through the ring. Attack quickly to counter.");break;
 case E::Roots:Subtitle=TEXT("Roots restored. Dash recharges faster.");break;
 case E::Homes:Subtitle=TEXT("Lanterns restored. An extra heart against guardians.");break;
 default:return;
 }
 CaptionLeft=4;Music.chime();SaveProgress();
}
void ABasinHUD::Shot(double Seconds){
 const auto S=Expedition.scene;
 float T=FMath::SmoothStep(0.f,5.8f,Expedition.reel);
 FVector Focus,View;
 if(S==Reel::Arrival){
  Focus=FVector(1740+780*T,0,236+136*T);
  View=FVector(352+1043*T,-247+429*T,156+151*T);
 }else{
  Focus=FVector(3290,0,149);
  View=FVector(2780+151*T,-273+352*T,199-67*T);
  if(S==Reel::Choice)View=FVector(2760,-91+38*sin(Seconds),177);
  if(S==Reel::After)View=FVector(2900-668*T,94+90*T,168+372*T);
 }
 Lens->SetActorLocationAndRotation(View,(Focus-View).Rotation());
 Lens->GetCameraComponent()->SetFieldOfView(S==Reel::Arrival?74:59);
}
void ABasinHUD::MapLabel(const FString& Text,float U,float V,float W,float H,FLinearColor Color){
 float TW=0,TH=0;
 GetTextSize(Text,TW,TH,nullptr,1);
 float Scale=FMath::Min(float(Screen.X)*W/FMath::Max(1.f,TW),float(Screen.Y)*H/FMath::Max(1.f,TH));
 DrawText(Text,Color,Screen.X*U-TW*Scale*.5,Screen.Y*V-TH*Scale*.5,nullptr,Scale);
}
void ABasinHUD::ShowMap(){
 float W=Screen.X,H=Screen.Y;
 DrawRect(Ink,0,0,W,H);
 MapLabel(Expedition.inside?TEXT("LANTERN GROTTO"):TEXT("SILENT BASIN"),.30,.103,.40,.074,Pearl);
 MapLabel(FString::Printf(TEXT("%d / 7 discovered     %d amber"),Expedition.found(),Expedition.amber()),.79,.104,.31,.057,Honey);
 DrawRect(FLinearColor(.018,.075,.103),W*.054,H*.166,W*.534,H*.599);
 for(int I=0;I<7;I++){
  float Y=H*(.216f+.08f*I);
  DrawLine(.055*W,Y,.587*W,Y,FLinearColor(.05,.13,.15),1);
 }
 auto Plot=[&](Spore::Point P){return Route::plot(P,Expedition.inside);};
 for(int I=Expedition.first();I<Expedition.end();I++){
  auto UV=Plot(Route::sites[I]);auto Row=Route::row(I);
  bool Seen=Expedition.seen&(1<<I);
  FLinearColor Tint=I==Expedition.tracking?Honey:Seen?Cyan:Pearl;
  if(I>Expedition.first()){
   auto Prev=Plot(Route::sites[I-1]);
   DrawLine(W*Prev.x,H*Prev.y,W*UV.x,H*UV.y,FLinearColor(.22,.36,.39),H*.005);
  }
  DrawRect(Tint,W*UV.x-H*.027,H*(UV.y-.027),H*.054,H*.054);
  MapLabel(FString::FromInt(I+1),UV.x,UV.y,.036,.048,Ink);
  DrawRect(I==MapIndex?FLinearColor(.11,.19,.22):FLinearColor(.04,.07,.10),W*(Row.x-Row.w/2),H*(Row.y-Row.h/2),W*Row.w,H*Row.h);
  MapLabel(FString::Printf(TEXT("%d   %s"),I+1,*PlaceName(I)),Row.x,Row.y,.284,.061,Tint);
 }
 auto Here=Plot(Journey.run.pos);
 DrawRect(Honey,W*Here.x-H*.012,H*(Here.y-.012),H*.024,H*.024);
 DrawLine(W*Here.x,H*Here.y,W*Here.x+H*.048*cos(Yaw)*.62,H*Here.y+H*.048*sin(Yaw),Honey,3);
 MapLabel(TEXT("Gold marks your position. Tap a place to track it."),.346,.836,.586,.052,Pearl);
 MapLabel(TEXT("CLOSE"),.79,.853,.22,.068,Honey);
}
void ABasinHUD::RoamHUD(){
 const auto& B=Expedition.boss;
 auto S=Expedition.scene;
 if(S==Reel::Arrival){
  TitleShot(Expedition.reel<2.8?TEXT("Pip: I used to count the lights on my way home."):TEXT("Pip: There were two of us counting."));return;
 }
 if(S==Reel::Memory){
  TitleShot(Expedition.reel<2.8?TEXT("Pip: Ines buried that seed the night the well ran dry."):TEXT("Pip: She said the roots would remember our voices."));return;
 }
 if(S==Reel::After){
  TitleShot(Expedition.choice==1?TEXT("Pip: The roots are singing. That's her half of the song."):TEXT("Pip: Look, the lamps are on. She'll know the way back."));return;
 }
 if(S==Reel::Choice){
  FramedText(TEXT("One seed. Where should its light go?"),.12,.09,Honey);
  FramedText(TEXT("Pulse   /   Feed the roots for faster dash recovery"),.27,.073,Cyan);
  FramedText(TEXT("Dash   /   Light the homes for an extra guardian heart"),.36,.073,Pearl);
  DrawPad(false);return;
 }
 if(Expedition.chart){ShowMap();return;}
 const auto K=Route::mapKey;
 DrawRect(Ink,(K.x-K.w/2)*Screen.X,(K.y-K.h/2)*Screen.Y,K.w*Screen.X,K.h*Screen.Y);
 MapLabel(TEXT("MAP"),K.x,K.y,.13,.062,Cyan);
 const auto& R=Journey.run;
 const int NearSite=Expedition.locate(R.pos);
 int TargetIndex=Expedition.tracking;
 FString Task;
 if(!B.active){
  const auto J=Spore::MemoryRoad::journal;
  DrawRect(Ink,(J.x-J.w/2)*Screen.X,(J.y-J.h/2)*Screen.Y,J.w*Screen.X,J.h*Screen.Y);
  MapLabel(FString::Printf(TEXT("SKILLS  %d"),Atlas.points(Expedition)),J.x,J.y,.135,.052,Honey);
 }
 if(B.active){
  Task=FString::Printf(TEXT("ECHO WARDEN    %d / 36     Hearts %d     Pulse %d / 3"),B.life,R.hp,B.charge);
  FramedText(Task,.037,.073,Honey);
  FramedText(B.charge==3?TEXT("Pulse to unleash a spore burst"):B.combo.echo?TEXT("Attack now for an echo strike"):
   B.imploding()?TEXT("Closing ring   /   Dash out or jump"):TEXT("Expanding ring   /   Dash in or jump"),.119,.062,Cyan);
 }else{
  Task=FString::Printf(TEXT("%s     %d amber     %d / 7"),Expedition.inside?TEXT("Lantern Grotto"):TEXT("Silent Basin"),Expedition.amber(),Expedition.found());
  FramedText(Task,.03,.061,Pearl);
  if(TargetIndex>=0){
   auto Site=Route::sites[TargetIndex];float D=Spore::distanceTo(R.pos,Site);
   float Rel=FMath::Atan2(Site.y-R.pos.y,Site.x-R.pos.x)-Yaw;
   Task=FString::Printf(TEXT("%s   %.1f m   %s"),*PlaceName(TargetIndex),D/100,cos(Rel)<-.56?TEXT("Behind"):sin(Rel)>.19?TEXT("Right"):sin(Rel)<-.19?TEXT("Left"):TEXT("Ahead"));
  }else Task=Expedition.inside?Expedition.choice?TEXT("Find the Heartseed to enter the Depths"):TEXT("Follow the glowing roots"):TEXT("Open Map to track a destination");
  if(!Expedition.inside&&Village.accepted&&!Village.finished&&TargetIndex<0){
   auto Next=Village.next(R.pos);
   float Rel=FMath::Atan2(Next.y-R.pos.y,Next.x-R.pos.x)-Yaw;
   Task=FString::Printf(TEXT("Bells %d / 3    %.1f m   %s"),Village.count(),Spore::distanceTo(R.pos,Next)/100,cos(Rel)<-.5?TEXT("Behind"):sin(Rel)>.22?TEXT("Right"):sin(Rel)<-.22?TEXT("Left"):TEXT("Ahead"));
  }
  if(NearSite==Route::Crossing)Task=Expedition.boots?TEXT("Noa   /   Pulse to talk"):TEXT("Noa   /   Pulse to buy cloud boots for 2 amber");
  if(NearSite==Route::RefugeGate)Task=Village.finished?TEXT("Pulse to change equipment"):TEXT("Pulse to talk to Luna");
  if(NearSite==Route::Falls)Task=TEXT("Pulse to step through the waterfall");
  if(Expedition.inside&&Expedition.choice&&NearSite==Route::Seed)Task=TEXT("Pulse to enter the Mycelial Depths");
  if(NearSite==Route::Door)Task=TEXT("Pulse to return to the valley");
  FramedText(Task,.101,.067,Cyan);
 }
 if(CaptionLeft>0||SaveError)FramedText(SaveError?TEXT("Progress could not be saved"):Subtitle,.183,.071,Honey);
 DrawRect(Cyan,.066*Screen.X,.91*Screen.Y,.19*Screen.X*R.energy,.011*Screen.Y);
 DrawPad(false);
}
