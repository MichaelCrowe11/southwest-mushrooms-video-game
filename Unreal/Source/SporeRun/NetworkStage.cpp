#include "BasinMode.h"
#include "BasinStage.h"
#include "RegionArt.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

void ABasinHUD::UpdateNetwork(double Seconds,float Delta,bool Refresh){
 using namespace BasinStage;
 const bool Deep=Exploring&&Atlas.deep();
 const int Zone=Deep?Atlas.region:Underground?2:Exploring&&Journey.run.pos.x>3900?1:0;
 auto* Material=Curtain->GetMaterial(0);
 const auto Pos=Journey.run.pos;
 const bool Changed=Zone!=LoadedRegion||Atlas.quality!=LoadedTier;
 const int Chosen=Exploring?Atlas.species:0;
 if(WornSpecies!=Chosen){
  WornSpecies=Chosen;
  Art Body;Body.face(Chosen==1,Chosen);upload(CourierBody,Body);
 }
 if(Changed){
  if(District){District->Destroy();District=nullptr;}
  if(Vault)Vault->SetActorHiddenInGame(!Underground||Deep);
  Valley->SetActorHiddenInGame(Underground||Deep);
  if(Deep){
   District=joint(GetWorld(),nullptr,FVector::ZeroVector);
   BasinArt::RegionArt Terrain;Terrain.biome(Zone,Atlas.quality);
   attach(District,Terrain,Material,false);
   if(!Relics[0]){
    for(int I=0;I<4;I++){
     Relics[I]=joint(GetWorld(),nullptr,FVector::ZeroVector);
     Art Gem;
     if(I==3){
      for(int J=0;J<25;J++){
       double A=BasinArt::Tau*J/25;
       Gem.oval({0,137*cos(A),137*sin(A)},{13,16,16},J%5?0x4abba9:0xffd88f,BasinArt::Brass,.7,0,1,8);
      }
     }else{
      Gem.oval({0,0,0},{25,25,46},I==2?0xffcb54:0x5affed,BasinArt::Shell,1);
      for(int J=0;J<15;J++){
       double A=BasinArt::Tau*J/15;
       Gem.oval({48*cos(A),48*sin(A),19*sin(A*2)},{4,4,6},0xffe9be,BasinArt::Plain,1,0,1,6);
      }
     }
     attach(Relics[I],Gem,Material,false);
    }
   }
  }
 }
 if(Relics[0])for(int I=0;I<4;I++){
  const bool Visible=Deep&&(I>=2||!(Atlas.mask()&(1<<I)));
  Relics[I]->SetActorHiddenInGame(!Visible);
  if(Visible){
   auto Site=Atlas.sites[I];
   Relics[I]->SetActorLocationAndRotation(FVector(Site.x,Site.y,I==3?140:135+18*sin(Seconds*3+I)),FRotator(0,I==3?0:Seconds*58,0));
   Relics[I]->SetActorScale3D(FVector(I==2?(Atlas.mask()==3?1.6:.65):1.));
  }
 }
 ClimateState.quality=Atlas.quality;
 ClimateState.tick(Delta,Zone);
 if(Changed||Refresh){
  const auto& C=ClimateState;
  KeyLight->SetWorldRotation(FRotator(C.pitch,C.yaw,0));
  KeyLight->SetLightColor(FLinearColor(C.sunR,C.sunG,C.sunB));
  KeyLight->SetIntensity(C.intensity);
  FogLayer->SetFogInscatteringColor(FLinearColor(C.fogR,C.fogG,C.fogB));
  FogLayer->SetFogDensity(C.fogDensity);
  FogLayer->SetStartDistance(C.fogStart);
  if(Changed){
   KeyLight->SetDynamicShadowDistanceMovableLight(C.shadowRange);
   KeyLight->SetDynamicShadowCascades(C.cascades);
  }
  Art Particles;C.particles(Particles);
  if(!Motes){
   Motes=joint(GetWorld(),nullptr,FVector::ZeroVector);
   SkyFX=attach(Motes,Particles,Material,false);
  }else upload(SkyFX,Particles,LoadedTier==Atlas.quality);
  LoadedTier=Atlas.quality;LoadedRegion=Zone;
 }
 if(Motes)Motes->SetActorLocation(FVector(Pos.x,Pos.y,0));
}
void ABasinHUD::MemoryShot(){
 auto& Film=Atlas.story;
 FVector Focus(2800,0,Film.focusZ);
 FVector View(2800+Film.camX,Film.camY,Film.camZ);
 Lens->SetActorLocationAndRotation(View,(Focus-View).Rotation());
 Lens->GetCameraComponent()->SetFieldOfView(Film.fov);
}
void ABasinHUD::SelectEntry(int Index){
 JournalIndex=Index;
 if(Index<7){
  if(!Atlas.travel(Index,Expedition,Journey.run))return;
  Yaw=0;Trial=Spore::MemoryTrial{};CaptionLeft=0;JournalOpen=false;
 }else if(Index<10){
  if(!Atlas.train(Index-7,Expedition))return;
 }else if(Index==10)Atlas.species=(Atlas.species+1)%3;
 else if(Index==11)Atlas.quality=(Atlas.quality+1)%3;
 else{JournalOpen=false;return;}
 Music.chime();SaveProgress();
}
void ABasinHUD::NetworkHUD(){
 const FLinearColor Night(.005,.012,.027,.96),Gold(1,.71,.27),Mist(.81,.91,.95),Mint(.25,1,.81);
 auto Tile=[&](Spore::Pad Area,bool Selected){
  DrawRect(Selected?FLinearColor(.069,.206,.233):FLinearColor(.014,.051,.076),
   (Area.x-Area.w/2)*Screen.X,(Area.y-Area.h/2)*Screen.Y,Area.w*Screen.X,Area.h*Screen.Y);
 };
 auto Word=[](const char* S){return FString(UTF8_TO_TCHAR(S));};
 auto& Film=Atlas.story;
 if(Film.playing){
  if(!Film.choosing){TitleShot(Word(Film.line()));return;}
  FramedText(Word(Film.line()),.12,.084,Gold);
  FramedText(FString(TEXT("Pulse   /   "))+Word(Film.option(true)),.25,.073,Mint);
  FramedText(FString(TEXT("Dash   /   "))+Word(Film.option(false)),.35,.073,Mist);
  DrawPad(false);return;
 }
 if(JournalOpen){
  DrawRect(Night,0,0,Screen.X,Screen.Y);
  MapLabel(TEXT("TRAVEL"),.185,.079,.254,.056,Gold);
  MapLabel(FString::Printf(TEXT("SKILLS     /     %d points"),Atlas.points(Expedition)),.663,.079,.5,.056,Gold);
  const TCHAR* Trees[]={TEXT("Mycelium"),TEXT("Spore"),TEXT("Fruiting Body")};
  const TCHAR* Traits[]={TEXT("Warden hearts and healing"),TEXT("Attack reach and burst damage"),TEXT("Run speed and glide endurance")};
  const TCHAR* Forms[]={TEXT("Chestnut"),TEXT("Blue Oyster"),TEXT("Lion's Mane")};
  const TCHAR* Benefits[]={TEXT("Courier"),TEXT("Longer glide"),TEXT("Extra heart")};
  const TCHAR* Tiers[]={TEXT("Performance"),TEXT("Standard"),TEXT("High")};
  for(int I=0;I<13;I++){
   auto Area=Atlas.button(I);Tile(Area,JournalIndex==I);
   float U=Area.x,V=Area.y;
   if(I<7){
    const bool Open=Atlas.reached(I,Expedition);
    FString Name=Word(Atlas.places[I]);
    if(!Open)Name=FString(TEXT("-  "))+Name;
    MapLabel(Name,U,V,.247,.047,Open?(Film.complete(I)?Gold:Mint):FLinearColor(.4,.5,.6));
   }else if(I<10){
    MapLabel(FString::Printf(TEXT("%s     %d / 3"),Trees[I-7],Atlas.level[I-7]),U,V-.023,.48,.05,Mint);
    MapLabel(Traits[I-7],U,V+.03,.494,.038,Mist);
   }else if(I==10){
    MapLabel(Forms[Atlas.species],U,V-.023,.24,.049,Gold);
    MapLabel(Benefits[Atlas.species],U,V+.03,.24,.038,Mist);
   }else if(I==11){
    MapLabel(Tiers[Atlas.quality],U,V-.023,.24,.049,Gold);
    MapLabel(TEXT("Graphics"),U,V+.03,.24,.038,Mist);
   }else MapLabel(TEXT("CLOSE"),U,V,.42,.053,Mist);
  }
  return;
 }
 Tile(Atlas.journal,false);Tile(Expedition.mapKey,false);
 MapLabel(TEXT("TRAVEL"),.136,.335,.133,.051,Mint);
 MapLabel(FString::Printf(TEXT("SKILLS  %d"),Atlas.points(Expedition)),.136,.479,.136,.051,Gold);
 const auto& R=Journey.run;
 int Near=Atlas.nearNode(R.pos);
 int Goal=Atlas.goal();
 auto Site=Atlas.sites[Goal];
 float Rel=FMath::Atan2(Site.y-R.pos.y,Site.x-R.pos.x)-Yaw;
 FString Header=Word(Atlas.places[Atlas.region])+TEXT("    /    ")+Word(ClimateState.weather());
 if(Film.complete(Atlas.region))Header+=Atlas.region==6?FString(TEXT("    /    "))+Word(Atlas.endings[Film.ending()]):FString(TEXT("    /    Restored"));
 FramedText(Header,.03,.061,Mist);
 FString Task=FString::Printf(TEXT("%s    %.1f m    %s"),Goal==2?TEXT("Memory seed"):TEXT("Shard"),Spore::distanceTo(R.pos,Site)/100,
  cos(Rel)<-.55?TEXT("Behind"):sin(Rel)>.2?TEXT("Right"):sin(Rel)<-.2?TEXT("Left"):TEXT("Ahead"));
 if(Near==0||Near==1)Task=Word(Trial.hint());
 if(Near==2&&Goal==2)Task=!Film.complete(Atlas.region)?TEXT("Pulse to hear the memory"):Atlas.region==6?TEXT("Pulse to return to Dawn Refuge"):TEXT("Pulse to cross to the next region");
 if(Near==3)Task=TEXT("Pulse to return through the arch");
 FramedText(Task,.105,.067,Mint);
 if(CaptionLeft>0||SaveError)FramedText(SaveError?TEXT("Progress could not be saved"):Subtitle,.183,.071,Gold);
 DrawRect(Mint,.066*Screen.X,.91*Screen.Y,.19*Screen.X*R.energy,.011*Screen.Y);
 DrawPad(false);
}
