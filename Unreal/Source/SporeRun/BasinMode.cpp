#include "BasinMode.h"
#include "PhoneInput.h"
#include "BasinStage.h"
#include "DuelAudio.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Modules/ModuleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Components/InputComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "InputCoreTypes.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,SporeRun,"SporeRun");
using Spore::Act;
ABasinMode::ABasinMode(){DefaultPawnClass=nullptr;HUDClass=ABasinHUD::StaticClass();}
AStaticMeshActor* ABasinHUD::Shape(const TCHAR* Type,FVector P,FVector Scale,FLinearColor Color,AStaticMeshActor* Parent){
 auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
 auto* Mesh=A->GetStaticMeshComponent();
 Mesh->SetMobility(EComponentMobility::Movable);
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 const FString Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Type,Type);
 auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
 if(!Asset)UE_LOG(LogTemp,Fatal,TEXT("Missing cooked shape %s"),*Path);
 Mesh->SetStaticMesh(Asset);
 if(auto* M=Mesh->CreateDynamicMaterialInstance(0))M->SetVectorParameterValue(TEXT("Color"),Color);
 if(Parent)A->AttachToActor(Parent,FAttachmentTransformRules::KeepRelativeTransform);
 Mesh->SetRelativeLocation(P);Mesh->SetRelativeScale3D(Scale);
 return A;
}
ABasinHUD::ABasinHUD(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;}
static const TCHAR* SlotName=TEXT("SporeJourneyV1");
static const TCHAR* StageNames[]={
 TEXT("Sonoran Sunrise"),TEXT("The Silent Basin"),TEXT("Below the Pumps"),
 TEXT("The Grow Room"),TEXT("Moonlight Market"),TEXT("Glow Caverns"),
 TEXT("Dust Devil Gorge"),TEXT("The Two Guardians"),TEXT("Basin restored")
};
static void ShowTree(AStaticMeshActor* Root,bool Visible){
 Root->GetRootComponent()->SetHiddenInGame(!Visible,true);
}
void ABasinHUD::ToggleExploration(){
 JournalOpen=false;Atlas.region=0;Trial=Spore::MemoryTrial{};
 if(Exploring){
  Expedition.leave();Exploring=false;Journey=Suspended;Yaw=SavedYaw;Prologue=WasPrologue;
  if(Prologue){
   ShowTree(Pip,false);ShowTree(Target,false);ShowTree(Keeper,false);ShowTree(VillageSign,false);
   for(auto* Item:Bells)ShowTree(Item,false);
   ShowTree(Eye,false);ShowTree(Wave,false);
   for(auto* Item:Trail)ShowTree(Item,false);
  }
 }else{
  Suspended=Journey;WasPrologue=Prologue;SavedYaw=Yaw;
  Exploring=true;Prologue=false;IntroLeft=0;
  if(Horn){ShowTree(Horn,false);ShowTree(Warning,false);ShowTree(CounterRing,false);}
  ShowTree(Pip,true);ShowTree(Target,true);
  Journey.load(1,Suspended.endings);Journey.waiting=false;Yaw=.26f;
  Expedition.tracking=Expedition.choice?Spore::Whisperfall::Crossing:Spore::Whisperfall::Falls;
  Subtitle=TEXT("Left thumb to move. Swipe right side to look. Follow the falls.");CaptionLeft=4;

 }
 if(!Exploring)CaptionLeft=0;
}
void ABasinHUD::SaveProgress(){
 auto* Save=NewObject<USporeCheckpoint>();
 Save->RegionBits=Atlas.worldBits();Save->SkillBits=Atlas.skills();Save->StoryBits=Atlas.story.pack();
 Save->WhisperBits=Expedition.pack();Save->RefugeBits=Village.pack();const auto& Checkpoint=Exploring?Suspended:Journey;
 Save->Stage=Checkpoint.stage;Save->Endings=Checkpoint.endings;
 Save->NeedsDuel=Exploring&&WasPrologue;
 SaveError=!UGameplayStatics::SaveGameToSlot(Save,SlotName,0);
}
void ABasinHUD::BeginPlay(){
 Super::BeginPlay();
 if(UGameplayStatics::DoesSaveGameExist(SlotName,0)){
  if(auto* Save=Cast<USporeCheckpoint>(UGameplayStatics::LoadGameFromSlot(SlotName,0)))
   {Journey.load(Save->Stage,Save->Endings);Village.restore(Save->RefugeBits);Expedition.restore(Save->WhisperBits);Atlas.restore(Save->RegionBits,Save->SkillBits,Save->StoryBits,Expedition);Prologue=Save->NeedsDuel;}
 }
 PlayerOwner->bAutoManageActiveCameraTarget=false;
 // The HUD handles touches directly. Avoid a second virtual stick on mobile.
 PlayerOwner->ActivateTouchInterface(nullptr);
 EnableInput(PlayerOwner);
 if(InputComponent)InputComponent->BindTouch(IE_Pressed,this,&ABasinHUD::TouchDown).bConsumeInput=false;
 PlayerOwner->bShowMouseCursor=true;
 Lens=GetWorld()->SpawnActor<ACameraActor>();
 Lens->GetCameraComponent()->bConstrainAspectRatio=false;
 PlayerOwner->SetViewTarget(Lens);
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
 auto* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
 Light->SetMobility(EComponentMobility::Movable);
 Light->SetAtmosphereSunLight(true);
 KeyLight=Light;Sun->SetActorRotation(FRotator(-24,151,0));
 Light->SetLightColor(FLinearColor(1,.74,.48));Light->SetIntensity(6.1f);
 auto* Mist=GetWorld()->SpawnActor<AExponentialHeightFog>();
 auto* Haze=Mist->GetComponent();FogLayer=Haze;
 Haze->SetFogInscatteringColor(FLinearColor(.84f,.45f,.28f));
 Haze->SetFogDensity(.032f);
 Haze->SetStartDistance(780.f);
 Light->SetDynamicShadowDistanceMovableLight(2350.f);
 Light->SetDynamicShadowCascades(2);
 const FLinearColor Cream(1,.74,.4),Cap(.48,.105,.032),Blue(.05,.38,.94);
 const TCHAR* Ball=TEXT("Sphere");
 using namespace BasinStage;
 auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Basin/Trail.Trail"));
 if(!Surface)UE_LOG(LogTemp,Fatal,TEXT("Missing Basin surface. Run -run=BasinBake before cook."));
 PrepareValley(Surface);
 auto MakeRunner=[&](bool Courier){
  auto* Root=joint(GetWorld(),nullptr,FVector::ZeroVector);
  auto* Body=runner(GetWorld(),Surface,Root,Courier,Hands,Legs);
  if(Courier)CourierBody=Body;
  return Root;
 };
 Hero=MakeRunner(true);Pip=MakeRunner(false);Pip->SetActorScale3D(FVector(.68));
 Keeper=MakeRunner(false);
 Keeper->SetActorLocationAndRotation(FVector(Spore::Refuge::keeper.x,Spore::Refuge::keeper.y,58),FRotator(0,-90,0));
 Keeper->SetActorScale3D(FVector(.84));
 {Art Tail;Tail.ribbon(0,0);Ribbon=attach(Hero,Tail,Surface,false);}
 auto MakeBell=[&](){
  auto* Root=joint(GetWorld(),nullptr,FVector::ZeroVector);
  Art Bell;Bell.beacon();attach(Root,Bell,Surface,false);return Root;
 };
 Target=MakeBell();VillageSign=MakeBell();
 for(auto& Bell:Bells)Bell=MakeBell();
 Charm=MakeBell();Charm->AttachToActor(Hero,FAttachmentTransformRules::KeepRelativeTransform);
 Charm->SetActorRelativeLocation(FVector(-76,20,-15));
 Charm->SetActorRelativeRotation(FRotator(0,90,0));Charm->SetActorRelativeScale3D(FVector(.28));
 Charm->SetActorHiddenInGame(!Village.finished);
 Eye=joint(GetWorld(),nullptr,{3000,0,176});
 {Art Guardian;Guardian.guardian();attach(Eye,Guardian,Surface);}
 for(auto* Root:{Keeper,VillageSign,Bells[0],Bells[1],Bells[2]})Root->GetRootComponent()->SetHiddenInGame(true,true);
 for(int i=0;i<12;i++)Plates.Add(Shape(TEXT("Cone"),{0,0,0},{.65,.65,1.3},i%2?Cap:Blue,Eye));
 Wave=Shape(Ball,{3000,0,12},{1,1,1},Cap);Wave->GetStaticMeshComponent()->SetVisibility(false,false);
 for(int i=0;i<60;i++){
  float A=i*PI/30;
  Shape(Ball,{100*cos(A),100*sin(A),0},{.14,.14,.4},i%2?Cap:Cream,Wave);
 }
 for(int i=0;i<Spore::Campaign::Rows;++i){
  bool Block=Journey.hurdle(i);
  Trail.Add(Block?Shape(TEXT("Cube"),{0,0,0},{.44,6,.56},Cap):
    Shape(Ball,{0,0,0},{.82,.82,.75},FLinearColor(1,.63,.02)));
 }

 for(int i=0;i<20;++i){
  auto* Mark=Shape(TEXT("Cube"),{0,0,0},{.96,.065,.025},FLinearColor(1,.82,.42));
  Mark->GetStaticMeshComponent()->SetCastShadow(false);
  Mark->SetActorHiddenInGame(true);
  LaneMarks.Add(Mark);
 }
 StartWash();
 IntroLeft=Prologue?5.6f:0.f;
 if(FParse::Param(FCommandLine::Get(),TEXT("SporeSmoke"))){StudioTime=0;Opening=false;}
 else{
  for(auto* Item:Trail)ShowTree(Item,false);
  for(auto* Item:{Horn,Warning,CounterRing,Wave,Eye,Target,Charm})if(Item)ShowTree(Item,false);
  ShowTree(Pip,true);
 }
}
void ABasinHUD::TouchDown(ETouchIndex::Type Index,FVector Location){
 Thumbs.press(int(Index),float(Location.X),float(Location.Y));
}
// A call and response. Pip answers the fourth pickup with the same intervals.
static void PlayCall(UObject* Context,bool Reply){
 auto* Audio=NewObject<USoundWaveProcedural>(Context);
 constexpr int Rate=24000;
 Audio->SetSampleRate(Rate);Audio->NumChannels=1;Audio->Duration=1.6f;
 TArray<int16> Samples;
 Samples.SetNumZeroed(38400);
 const float Notes[4]={392,493.88f,587.33f,440};
 for(int i=0;i<4;i++){
  double F=Notes[Reply?3-i:i]*(Reply?2.:1.);
  for(int j=0;j<13920;j++){
   double T=j/double(Rate);
   double A=sin(PI*j/13920.)*exp(-3*T);
   double P=2*PI*F*T+.14*sin(34*T);
   Samples[i*6960+j]+=static_cast<int16>(A*(sin(P)*7900+sin(2*P)*1450));
  }
 }
 Audio->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
 auto* Voice=UGameplayStatics::SpawnSound2D(Context,Audio);
 if(Voice)Voice->FadeOut(1.65f,0);
}
static void PlayDuelCue(UObject* Context,Spore::Cue Kind){
 auto* Audio=NewObject<USoundWaveProcedural>(Context);
 Audio->SetSampleRate(24000);Audio->NumChannels=1;Audio->Duration=.32f;
 TArray<int16> Samples;
 Samples.SetNumUninitialized(7680);
 for(int i=0;i<Samples.Num();++i)Samples[i]=Spore::duelSample(Kind,i);
 Audio->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
 if(auto* Voice=UGameplayStatics::SpawnSound2D(Context,Audio))Voice->FadeOut(.36f,0);
}
void ABasinHUD::PlayVillageLine(Spore::Refuge::Event Event){
 using E=Spore::Refuge::Event;
 if(Event==E::None)return;
 if(Event==E::Cross){Subtitle=TEXT("Jump to strike the high bell.");CaptionLeft=.65f;return;}
 if(Event==E::Invitation)Subtitle=TEXT("Luna: Three bells once called the lost home. Ring them for Pip.");
 if(Event==E::Incomplete)Subtitle=TEXT("Luna: Follow the turquoise chimes, then bring me their song.");
 if(Event==E::Find)Subtitle=Village.count()==3?TEXT("The refuge answers. Return to Luna."):TEXT("Bell awakened. You recover dash energy faster.");
 if(Event==E::Finish)Subtitle=TEXT("Luna: Take my lantern. It gives you one more heart against guardians.");
 if(Event==E::Pin)Subtitle=TEXT("Silver pin equipped. Dash energy recovers much faster.");
 if(Event==E::Lantern)Subtitle=TEXT("Luna's lantern equipped. One extra guardian heart.");
 CaptionLeft=4.7f;
 if(Event!=E::Incomplete){SaveProgress();PlayCall(this,true);}
}
void ABasinHUD::Tick(float Dt){
 Super::Tick(Dt);
 if(!Lens)return;
 auto Down=[&](FKey K){return PlayerOwner->IsInputKeyDown(K);};
 auto Press=[&](FKey K){return PlayerOwner->WasInputKeyJustPressed(K);};
 float X=float(Down(EKeys::W))-Down(EKeys::S)+PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 float Y=float(Down(EKeys::D))-Down(EKeys::A)+PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 auto& Run=Journey.run;
 const int OldStage=Journey.stage;
 const int OldStreak=Journey.streak;
 const int OldHarvest=Journey.harvest;
 const auto Previous=Run.act;
 const int PreviousHits=Run.hits;
 bool Jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom);
 bool Glide=Down(EKeys::SpaceBar)||Down(EKeys::Gamepad_FaceButton_Bottom);
 bool Burst=Press(EKeys::LeftShift)||Press(EKeys::Gamepad_FaceButton_Right);
 bool Attack=Press(EKeys::J)||Press(EKeys::Gamepad_FaceButton_Top);
 bool Use=Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Left);
 using Route=Spore::Whisperfall;
 using Reel=Route::Scene;
 using Contact=Spore::EchoWarden::Cue;
 const bool CanExplore=(Exploring||Prologue||Journey.waiting||Journey.arcade())&&Expedition.scene==Reel::None;
 bool ToggleMap=Press(EKeys::M)||Press(EKeys::Gamepad_Special_Left);
 const bool HadMap=Expedition.chart;
 bool JournalKey=Press(EKeys::K)||Press(EKeys::Gamepad_LeftShoulder);
 int Selection=-1;
 bool SwitchWorld=Press(EKeys::F)||Press(EKeys::Gamepad_Special_Right);
 float Turn=float(Down(EKeys::Right))-Down(EKeys::Left)+PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
 using Role=Spore::ThumbControls::Role;
 using Pad=Spore::PhoneInput;
 const bool Modal=JournalOpen||HadMap||Atlas.story.playing||Expedition.scene!=Reel::None;
 const bool Linear=Prologue||Journey.arcade();
 int32 ViewWidth=0,ViewHeight=0;
 PlayerOwner->GetViewportSize(ViewWidth,ViewHeight);
 if(ViewWidth<=0||ViewHeight<=0){ViewWidth=int32(Screen.X);ViewHeight=int32(Screen.Y);}
 bool SkipOpening=Press(EKeys::Escape);
 bool ChooseStory=Use||Jump,ChooseJourney=Burst;
 Thumbs.startFrame();
 if(Modal)Thumbs.cancel();
 for(int i=0;i<5;i++){
  float U=0,V=0;bool Touch=false;
  PlayerOwner->GetInputTouchState(static_cast<ETouchIndex::Type>(i),U,V,Touch);
  auto& Finger=Thumbs.role[i];
  if(!Thumbs.sample(i,Touch,U,V))continue;
  U/=FMath::Max(1,ViewWidth);V/=FMath::Max(1,ViewHeight);
  if(Finger==Role::Idle){
   Finger=Role::UI;
   if(Opening&&StudioTime<=0){
    if(OpeningTime<10.f)SkipOpening|=Pad::skip.contains(U,V);
    else{ChooseStory|=Pad::story.contains(U,V);ChooseJourney|=Pad::journey.contains(U,V);}
    continue;
   }
   if(JournalOpen){Selection=Spore::MemoryRoad::hit(U,V);continue;}
   if(HadMap){if(!Expedition.select(U,V)&&V>.765f)Expedition.chart=false;continue;}
   if(!Modal&&Exploring&&!Expedition.boss.active&&Spore::MemoryRoad::journal.contains(U,V)){JournalKey=true;continue;}
   if(!Modal&&Exploring&&Route::mapKey.contains(U,V)){ToggleMap=true;continue;}
   if(!Modal&&CanExplore&&Pad::roam.contains(U,V)){SwitchWorld=true;continue;}
   if(!Modal&&!Prologue&&Journey.waiting){Use=true;continue;}
   Thumbs.begin(i,U,V,!Linear&&!Modal&&!Run.battle()&&!Expedition.boss.active,!Modal&&!Prologue&&Journey.arcade());
   Attack|=Finger==Role::Hit;
   Jump|=Finger==Role::Leap;
   Burst|=Finger==Role::Dodge;
   Use|=Finger==Role::Interact;
  }
  Glide|=Finger==Role::Leap;
  Thumbs.drag(i,U,V,float(ViewWidth)/FMath::Max(1,ViewHeight),Linear);
 }
 if(Thumbs.owns(Role::Lane)&&!Prologue&&Journey.arcade()&&!Journey.waiting){
  Journey.steer(Thumbs.selectedLane);X=Y=0;
 }
 if(Thumbs.owns(Role::Walk)){X=Thumbs.forward;Y=Thumbs.side;}
 FootTime=FMath::Max(0.f,FootTime-Dt);
 UpdateScore(!JournalOpen&&!Atlas.story.playing&&!HadMap&&Expedition.scene==Reel::None&&StudioTime<=0&&
  ((Journey.arcade()&&!Journey.waiting&&!Prologue)||FMath::Abs(X)+FMath::Abs(Y)>.18f));
 if(StudioTime>0){
  StudioTime=Attack||Use||Jump||SwitchWorld||Burst?0.f:FMath::Max(0.f,StudioTime-Dt);
  return;
 }
 if(Opening){
  Thumbs.cancel();
  const float Last=OpeningTime;
  OpeningTime=SkipOpening?10.f:FMath::Min(10.f,Last+Dt);
  if(Last==0&&!SkipOpening)PlayCall(this,false);
  if(Last<3.3f&&OpeningTime>=3.3f&&!SkipOpening)PlayCall(this,true);
  const float T=OpeningTime;
  UpdateValley(GetWorld()->GetTimeSeconds(),Dt);
  Hero->SetActorLocationAndRotation(FVector(0,0,69),FRotator(0,44,0));
  Pip->SetActorLocationAndRotation(FVector(85,124,54+5*sin(3*T)),FRotator(0,-132,0));
  FVector Focus,View;
  if(T<3.3f){
   Focus=FVector(2010,0,96);View=FVector(960+160*T,-406+110*T,525-92*T);
  }else if(T<6.7f){
   Focus=FVector(4920,-550,172);View=Focus+FVector(-620+55*(T-3.3f),154-90*(T-3.3f),106);
  }else{
   Focus=FVector(45,62,103);View=Focus+FVector(310-22*(T-6.7f),-245,78);
  }
  Lens->SetActorLocationAndRotation(View,(Focus-View).Rotation());
  Lens->GetCameraComponent()->SetFieldOfView(T<3.3f?68:54);
  if(Last>=10.f&&(ChooseStory||ChooseJourney)){
   Opening=false;
   for(auto* Item:{Wave,Eye,Target,Charm})ShowTree(Item,true);
   for(auto* Item:Trail)ShowTree(Item,true);
   if(ChooseStory){
    ToggleExploration();
    Yaw=Expedition.choice?FMath::Atan2(-480.f,-1160.f):FMath::Atan2(-550.f,4920.f);
    Subtitle=Expedition.choice?TEXT("Pip: Noa is waiting at Saffron Crossing."):TEXT("Find Ines. Move on the left. Swipe on the right to look.");
    CaptionLeft=6;
   }else if(Prologue){
    ShowTree(Pip,false);ShowTree(Target,false);ShowTree(Eye,false);ShowTree(Wave,false);
    for(auto* Item:Trail)ShowTree(Item,false);
   }
  }
  return;
 }
 if(Atlas.story.playing){
  if(Atlas.story.choosing){
   if(Use||Burst)Atlas.story.decide(Use);
  }else Atlas.story.advance(Dt,Use||Attack||Burst||Jump);
  if(Atlas.story.playing)MemoryShot();
  else{SaveProgress();Music.chime();}
  return;
 }
 if(JournalOpen){
  if(JournalKey||ToggleMap||SwitchWorld||Burst||Press(EKeys::Escape)){JournalOpen=false;return;}
  if(Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down))JournalIndex=(JournalIndex+1)%13;
  if(Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up))JournalIndex=(JournalIndex+12)%13;
  if(Use||Jump||Press(EKeys::Enter))Selection=JournalIndex;
  if(Selection>=0)SelectEntry(Selection);
  return;
 }
 if(Exploring&&!HadMap&&Expedition.scene==Reel::None&&!Expedition.boss.active&&(JournalKey||(ToggleMap&&Atlas.deep()))){
  JournalOpen=true;JournalIndex=Atlas.deep()?Atlas.region:7;return;
 }
 if(HadMap){
  if(ToggleMap||SwitchWorld||Press(EKeys::Escape))Expedition.chart=false;
  if(Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down))MapIndex=MapIndex+1>=Expedition.end()?Expedition.first():MapIndex+1;
  if(Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up))MapIndex=MapIndex<=Expedition.first()?Expedition.end()-1:MapIndex-1;
  if(Use||Jump||Press(EKeys::Enter))Expedition.pin(MapIndex);
  return;
 }
 if(Exploring&&ToggleMap&&Expedition.scene==Reel::None){
  Expedition.chart=true;MapIndex=Expedition.first();return;
 }
 if(Exploring&&Expedition.scene!=Reel::None){
  if(Expedition.scene==Reel::Choice){
   if(Use||Burst)HandleVisit(Expedition.decide(Use));
  }else Expedition.advance(Dt,Use||Attack||Jump||Burst);
  Shot(GetWorld()->GetTimeSeconds());return;
 }
 bool Switched=CanExplore&&SwitchWorld&&ReturnLeft<=0;
 if(Switched){
  ToggleExploration();Thumbs.cancel();Jump=Burst=Attack=Use=false;X=Y=Turn=0;
 }
 StickX=Y;StickY=X;
 const double Seconds=GetWorld()->GetTimeSeconds();
 if(Switched)UpdateValley(Seconds,0);
 CaptionLeft=FMath::Max(0.f,CaptionLeft-Dt);
 ClothClock+=Dt;
 if(ClothClock>=1.f/30.f){
  ClothClock=0;
  BasinStage::Art Tail;
  Tail.ribbon(Seconds,FMath::Clamp(float(FMath::Abs(X)+FMath::Abs(Y)),0.f,1.f));
  BasinStage::upload(Ribbon,Tail,true);
 }
 if(ReturnLeft>0){
  ReturnLeft=Jump||Attack||Use?0.f:FMath::Max(0.f,ReturnLeft-Dt);
  float T=1-ReturnLeft/6.f;
  FVector Focus(2000,0,114);
  FVector View=Focus+FVector(475-165*T,-275+392*T,182-132*T);
  Lens->SetActorLocationAndRotation(View,(Focus-View).Rotation());
  Lens->GetCameraComponent()->SetFieldOfView(54);
  return;
 }
 if(Prologue&&IntroLeft>0){
  if(Jump||Attack||Use||Burst)IntroLeft=0;
  else{
   IntroLeft=FMath::Max(0.f,IntroLeft-Dt);
   float T=1-IntroLeft/5.6f;
   UpdateWash(0,0,false,false,false,false);
   FVector Focus(0,FMath::Lerp(float(Duel.x-152),-152.f,FMath::SmoothStep(.34f,.71f,T)),105);
   FVector View=Focus+FVector(-385-65*cos(T*PI),-177+332*T,89-46*T);
   Lens->SetActorLocationAndRotation(View,(Focus-View).Rotation());
   Lens->GetCameraComponent()->SetFieldOfView(56);
   if(!FParse::Param(FCommandLine::Get(),TEXT("SporeSmoke")))return;
  }
 }
 if(Prologue){
  UpdateWash(Dt,Y,Attack,Jump,Burst,Use);
  if(FParse::Param(FCommandLine::Get(),TEXT("SporeSmoke"))){
   UE_LOG(LogTemp,Display,TEXT("SPORE_BASIN_READY"));
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(Exploring&&Use&&Atlas.portal(Expedition,Run)){
  Trial=Spore::MemoryTrial{};CaptionLeft=0;
  if(Atlas.story.playing){MemoryShot();return;}
  Yaw=Run.dir.x<0?PI:0;Use=Jump=Attack=Burst=false;X=Y=0;
  Music.chime();SaveProgress();
 }else if(Exploring&&!Atlas.deep()){
  auto Event=Expedition.visit(Run,Use,Expedition.choice==2||(Village.finished&&!Village.pin));
  if(Event==Route::Event::Challenge)Run.hp+=Atlas.hearts();
  HandleVisit(Event);
  if(Event==Route::Event::Enter||Event==Route::Event::Leave){Use=Jump=Attack=Burst=false;X=Y=0;}
 }
 UpdateValley(Seconds,Dt);
 const bool InRefuge=!Expedition.inside&&Journey.stage==1&&!Journey.waiting&&(Run.act==Act::Dawn||Run.act==Act::Rescue);
 ShowTree(Keeper,InRefuge);
 const bool Talking=InRefuge&&Village.near(Run.pos);
 if(Talking&&Use){PlayVillageLine(Village.speak());Use=false;}
 if(InRefuge&&!Talking)PlayVillageLine(Village.collect(Run.pos,Run.height));
 ShowTree(VillageSign,InRefuge&&(!Village.accepted||Village.count()==3)&&!Village.finished);
 VillageSign->SetActorLocationAndRotation(FVector(Spore::Refuge::keeper.x,Spore::Refuge::keeper.y,244+12*sin(Seconds*3)),FRotator(0,Seconds*65,0));
 for(int j=0;j<3;j++){
  const auto B=Spore::Refuge::bells[j];
  ShowTree(Bells[j],InRefuge&&Village.visible(j));
  Bells[j]->SetActorLocationAndRotation(FVector(B.x,B.y,(j==2?185:90)+12*sin(Seconds*3+j)),FRotator(0,Seconds*70,0));
 }
 Charm->SetActorHiddenInGame(!Village.finished);
 Charm->SetActorRelativeScale3D(FVector(.28,.28,Village.pin?.48:.28));
 if(Journey.waiting&&Attack)Use=true;
 if(Journey.arcade()||Journey.waiting)Yaw=0;
 else Yaw+=Turn*Dt*2+Thumbs.rotation;
 if(Run.battle())Yaw=FMath::Atan2(-Run.pos.y,3000.f-Run.pos.x);

 const Spore::Point Move{X*FMath::Cos(Yaw)-Y*FMath::Sin(Yaw),Y*FMath::Cos(Yaw)+X*FMath::Sin(Yaw)};
 const bool TrialUse=Use,TrialAttack=Attack;
 float Remaining=FMath::Min(Dt,.15f);
 while(Remaining>.00001f){
  float Step=FMath::Min(Remaining,1.f/90);
  if(!Journey.waiting&&!Journey.arcade())Village.train(Run,Step);
  if(Run.act==Act::Choice&&(Use||Burst))RescuedByCrew=Use;
  if(!Exploring&&Expedition.choice==2&&Run.battle()&&Run.phase==0&&Run.round==0)Run.hp=Village.finished&&!Village.pin?5:4;
  if(!Exploring&&Expedition.choice==1&&!Journey.arcade())Run.energy=FMath::Min(1.f,Run.energy+Step*.28f);
  if(Exploring){
   bool CanDash=Burst&&Run.dash<=0&&Run.energy>=.5f;
   Atlas.sustain(Run,Expedition,Step,Glide,Jump,3+Atlas.hearts()+int(Village.finished&&!Village.pin));
   Expedition.locomotion(Run,Step,Move,Jump,Burst,Glide,Village,Atlas.pace());
   if(Atlas.deep()){
    Run.pos.x=FMath::Min(Run.pos.x,3250.f);
    Run.pos.y=FMath::Clamp(Run.pos.y,-560.f,560.f);
   }
   auto Result=Expedition.combat(Run,Step,Attack,CanDash,Use,Atlas.reach(),Atlas.pulsePower());
   if(Result==Contact::Warn)PlayDuelCue(this,Spore::Cue::Windup);
   if(Result==Contact::Parry)PlayDuelCue(this,Spore::Cue::Dodge);
   if(Result==Contact::Impact||Result==Contact::Hurt||Result==Contact::Special)Music.impact();
   if(Result==Contact::Retry){Subtitle=TEXT("Pip: Watch the ring. Dash through it, then strike.");CaptionLeft=3;Yaw=0;}
   if(Result==Contact::Victory){
    Subtitle=TEXT("The Warden fell silent. Follow the roots to the heartseed.");CaptionLeft=3.5f;
    Music.chime();SaveProgress();Yaw=0;
   }
   Journey.strike=Expedition.boss.active?Expedition.boss.combo:Spore::Strike{};
   if(Expedition.boss.active){
    Yaw=FMath::Atan2(-Run.pos.y,2460.f-Run.pos.x);
    if(Journey.strike.move)Run.dir={FMath::Cos(Yaw),FMath::Sin(Yaw)};
   }
  }else Journey.tick(Step,Move,Jump,Burst,Glide,Use,Attack);
  Remaining-=Step;Jump=Burst=Use=Attack=false;
  if(Journey.waiting)break;
 }
 if(Atlas.deep()){
  int Node=Atlas.nearNode(Run.pos);
  if(Trial.step(Atlas.region,Node,Run,FMath::Min(Dt,.15f),TrialUse,TrialAttack)){
   Atlas.claim(Node);Music.chime();SaveProgress();
   Subtitle=TEXT("Memory recovered    /    +1 skill point");CaptionLeft=2.2f;
  }
 }
 if(!Switched&&OldStage!=Journey.stage){
  SaveProgress();Yaw=0;
  if(OldStage==2&&Journey.stage==3){ReturnLeft=6;PlayCall(this,true);}
 }

 const bool Road=Journey.arcade();
 for(int i=0;i<LaneMarks.Num();++i){
  LaneMarks[i]->SetActorHiddenInGame(!Road||Journey.waiting);
  if(Road&&!Journey.waiting)LaneMarks[i]->SetActorLocation(FVector(
    Spore::Campaign::markerX(i/2,Journey.distance),i%2?105:-105,3));
 }
 for(int i=0;i<Trail.Num();++i){
  float Ahead=(i+1)*Journey.Gap-Journey.distance;
  bool Visible=Road&&i>=Journey.row&&Ahead<3800;
  Trail[i]->SetActorHiddenInGame(!Visible);
  if(Visible)Trail[i]->SetActorLocation(FVector(Ahead,Journey.lane(i),Journey.hurdle(i)?28:85));
 }
 if(Journey.smashFlash>0&&Journey.streak!=OldStreak)Music.impact();
 if(OldHarvest!=Journey.harvest||OldStage!=Journey.stage||Run.act!=Previous||PreviousHits!=Run.hits)PlayCall(this,Run.act==Act::Lake||Run.act==Act::Ending);
 FVector P(Run.pos.x,Run.pos.y,69+Run.height);
 if(ReturnLeft>0)P=FVector(2000,-103,69);
 const auto& StrikeState=Journey.strike;
 const int M=StrikeState.move;
 const float U=M?float(StrikeState.age)/Spore::Strike::length[M]:0;
 const float Push=M?FMath::Max(0.f,1.f-FMath::Abs(float(StrikeState.age-Spore::Strike::contact[M]))/9.f):0;
 const float Sign=M==2?-1.f:1.f;
 FRotator Facing=FVector(Run.dir.x,Run.dir.y,0).Rotation();
 Facing.Yaw+=M==3?360*U:Sign*Push*33;
 Facing.Pitch-=Push*(M==5?41:13);
 const float Speed=Road?1.f:FMath::Min(1.f,FMath::Sqrt(X*X+Y*Y));
 const auto Pose=ClimateState.gait(Run.time,Speed,Run.height,1);
 P.Z+=Pose.bob;Facing.Pitch+=Pose.lean;
 if(ReturnLeft>0||Run.act==Act::Lake)Facing=FRotator(0,69,0);
 Hero->SetActorLocationAndRotation(P,Facing);
 for(int i=0;i<2;++i){
  float Side=i?1.f:-1.f;
  float Extension=Side==Sign||M==5?Push:-Push*.35f;
  auto Limb=ClimateState.gait(Run.time,Speed,Run.height,Side);
  auto Hand=M?FVector(Extension*88,Side*(52+(M==3?54*FMath::Sin(PI*U):0)),Extension*40-10):FVector(Limb.wristX,Limb.wristY,Limb.wristZ);
  Hands[i]->GetRootComponent()->SetRelativeLocationAndRotation(Hand,FRotator(M?0:Limb.wristPitch,0,0));
  Legs[i]->GetRootComponent()->SetRelativeLocationAndRotation(FVector(Limb.bootX,Limb.bootY,Limb.bootZ),FRotator(Limb.bootPitch,0,0));
 }
 const bool Scene=Run.act==Act::Lake||Run.act==Act::Choice;
 const float Progress=Scene?FMath::Clamp(Run.time/5,0.f,1.f):1;
 FVector Friend=P+FVector(-100,110+600*(1-Progress),-20);
 if(Road)Friend=FVector(65,-360,85+12*sin(Run.time*4));
 else if(Run.act==Act::Dawn)Friend=FVector(2000,0,49);
 else if(Exploring)Friend=P+FVector(-85,154,-21+7*sin(Seconds*3));
 else if(Run.act==Act::Rescue)Friend=FVector(2000,0,49+6*sin(Seconds*2));
 if(ReturnLeft>0)Friend=FVector(2010,102,47);
 Pip->SetActorLocationAndRotation(Friend,(P-Friend).Rotation());
 auto Goal=Exploring?Village.next(Run.pos):Run.aim();
 ShowTree(Target,!Exploring&&!Road&&!Journey.waiting&&!Run.battle()&&!Scene&&Run.act!=Act::Ending);
 Target->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(Yaw)+90,0));
 Target->SetActorLocation(FVector(Goal.x,Goal.y,90+20*FMath::Sin(Run.time*4)));
 ShowTree(Eye,Run.battle());
 for(const auto& Child:Eye->GetRootComponent()->GetAttachChildren())if(Child)Child->SetVisibility(Run.battle());
 Eye->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(Yaw),0));
 Eye->SetActorScale3D(FVector(Run.open()?1.22:1));
 for(int i=0;i<12;i++){
  float Angle=Run.time*(Run.inward()?-1:1)+i*PI/6;
  Plates[i]->GetRootComponent()->SetRelativeLocationAndRotation(FVector(0,133*sin(Angle),133*cos(Angle)),FRotator(0,0,FMath::RadiansToDegrees(Angle)));
 }
 ShowTree(Wave,Run.battle()&&Run.wave()>=5);
 for(const auto& Child:Wave->GetRootComponent()->GetAttachChildren())if(Child)Child->SetVisibility(Run.battle()&&Run.wave()>=5);
 Wave->SetActorScale3D(FVector(Run.wave()/100,Run.wave()/100,.55));
 FVector Aim=P+FVector(0,0,86);
 FVector Cam=Aim-FVector(cos(Yaw),sin(Yaw),0)*705+FVector(0,0,245);
 if(Road){
  // Track the road rather than cancelling lateral movement and jumps.
  Cam=FVector(-830,0,470);
  Aim=FVector(0,0,155+Run.height*.36f);
 }
 if(Exploring&&!Expedition.inside){
  // Keep the ground in view during jumps and let the courier rise in frame.
  Aim.Z-=Run.height*.60f;Cam.Z-=Run.height*.60f;
 }
 if(Run.battle()){
  Aim=(P+FVector(3000,0,176))*.5+FVector(0,0,62);
  Cam=P-FVector(cos(Yaw),sin(Yaw),0)*659+FVector(0,0,402);
 }
 if(Scene||Run.act==Act::Ending){
  float T=FMath::SmoothStep(0.f,7.f,Run.time)*1.45f-.69f;
  Aim=(P+Friend)*.5+FVector(0,0,32);
  Cam=Aim+FVector(cos(T),sin(T),.31)*(408+300*(1-Progress));
 }
 if(Exploring&&!Expedition.inside){
  // Pull the boom toward the player before it enters the trading stall or waterfall.
  if(Cam.X>5065&&Cam.Y<15&&Cam.Y>-1150){Cam.X=5065;Cam.Z+=142;}
  if(Cam.X< -1280&&Cam.Y< -125&&Cam.Y> -824){Cam.X=-1280;Cam.Z+=143;}
  if(Cam.Y>1280&&Cam.X<1450){Cam.Y=1280;Cam.Z+=150;}
 }
 if(Exploring&&Expedition.inside){
  Cam=Aim-FVector(cos(Yaw),sin(Yaw),0)*(Expedition.boss.active?513:575)+FVector(0,0,207);
  if(Atlas.deep()){
   const auto Boom=Atlas.follow(Run.pos,Yaw);
   Cam=FVector(Boom.x,Boom.y,Aim.Z+Boom.lift);
  }
  if(Expedition.boss.active){
   Aim=(P+FVector(2460,0,174))*.5+FVector(0,0,24);
   Cam.Z+=189;
  }
 }
 Lens->SetActorLocationAndRotation(Cam,(Aim-Cam).Rotation());
 if(Exploring&&Expedition.scene!=Reel::None){Shot(Seconds);return;}
 auto* FollowLens=Lens->GetCameraComponent();
 const float TargetFov=Scene?57.f:Journey.strike.stop>0?80.f:Run.dash>0?88.f:82.f;
 FollowLens->SetFieldOfView(Scene?TargetFov:FMath::FInterpTo(FollowLens->FieldOfView,TargetFov,Dt,12.f));
 if(FParse::Param(FCommandLine::Get(),TEXT("SporeSmoke"))){
  UE_LOG(LogTemp,Display,TEXT("SPORE_BASIN_READY"));
  FPlatformMisc::RequestExit(false);
 }
}
void ABasinHUD::DrawHUD(){
 Super::DrawHUD();
 if(!Canvas)return;
 Screen=FVector2D(Canvas->SizeX,Canvas->SizeY);
 if(StudioTime>0&&StudioLogo){
  DrawRect(FLinearColor(.0024,.0037,.007,1),0,0,Screen.X,Screen.Y);
  float W=FMath::Min(float(Screen.X*.68),float(Screen.Y*1.08));
  float H=W*894/1340;
  float Opacity=FMath::Min(FMath::SmoothStep(0.f,.42f,2.65f-StudioTime),FMath::SmoothStep(0.f,.42f,StudioTime));
  DrawTexture(StudioLogo.Get(),(Screen.X-W)*.5,(Screen.Y-H)*.5,W,H,0,0,1,1,FLinearColor(1,1,1,Opacity));
  return;
 }
 if(Opening){
  using MenuPad=Spore::PhoneInput;
  auto MenuButton=[&](Spore::Pad P,const TCHAR* Label,bool Bright){
   DrawRect(Bright?FLinearColor(1,.66,.19):FLinearColor(.01,.05,.06,.94),
    Screen.X*(P.x-P.w*.5),Screen.Y*(P.y-P.h*.5),Screen.X*P.w,Screen.Y*P.h);
   MapLabel(Label,P.x,P.y,P.w*.89f,P.h*.55f,Bright?FLinearColor::Black:FLinearColor::White);
  };
  if(OpeningTime<10.f){
   TitleShot(OpeningTime<3.3f?TEXT("Pip: Ines whistled four notes when it was safe to come home."):
    OpeningTime<6.7f?TEXT("Pip: She's been missing for six nights. Listen."):
    Expedition.choice?TEXT("Pip: Noa heard her at the crossing. Let's go."):TEXT("Pip: That's her reply. It's coming from behind the falls."));
   MenuButton(MenuPad::skip,TEXT("SKIP"),false);
  }else{
   FramedText(TEXT("SPORE RUN    /    THE MOTHER NETWORK"),.09f,.105f,FLinearColor(1,.83,.46));
   MenuButton(MenuPad::story,TEXT("STORY  /  FREE ROAM"),true);
   MenuButton(MenuPad::journey,Prologue?TEXT("COPPER WASH"):Journey.arcade()?TEXT("ARCADE"):TEXT("RESUME TRAIL"),false);
  }
  return;
 }
 if(Exploring&&(JournalOpen||Atlas.story.playing)){NetworkHUD();return;}
 if(Exploring&&(Expedition.scene!=Spore::Whisperfall::Scene::None||Expedition.chart)){RoamHUD();return;}
 if((Exploring||Prologue||Journey.waiting||Journey.arcade())&&ReturnLeft<=0){
  const auto P=Spore::PhoneInput::roam;
  float S=FMath::Clamp(float(Screen.Y/515.),.78f,2.8f);
  float W=0,H=0;
  FString Label=Exploring?TEXT("RETURN"):TEXT("FREE ROAM");
  GetTextSize(Label,W,H,nullptr,S);
  DrawRect(FLinearColor(.01,.055,.062,.94),Screen.X*(P.x-P.w*.5),Screen.Y*(P.y-P.h*.5),Screen.X*P.w,Screen.Y*P.h);
  DrawText(Label,FLinearColor(1,.82,.4),Screen.X*P.x-W*.5,Screen.Y*P.y-H*.5,nullptr,S);
 }
 if(Exploring){if(Atlas.deep())NetworkHUD();else RoamHUD();return;}
 if(IntroLeft>0){
  TitleShot(IntroLeft>3?TEXT("Pip: If you hear my whistle twice, don't answer."):TEXT("Copper Wash  /  Something stole the second note."));
  return;
 }
 if(ReturnLeft>0){
  TitleShot(ReturnLeft>3?TEXT("Pip: I heard her breathing before I saw the rope."):
   RescuedByCrew?TEXT("Ines: We sent one rope down. Who tied the other one?"):TEXT("Ines: Something under the water said your name."));
  return;
 }
 if(Prologue){
  const float Size=FMath::Clamp(float(Screen.Y/430.),.85f,3.f);
  DrawRect(FLinearColor(.015,.065,.068,.91),Screen.X*.06,Screen.Y*.045,Screen.X*.88,Screen.Y*.15);
  FString Message=Duel.won()?TEXT("Pip's whistle! Two notes here, one from the well. Tap Attack to follow."):
   Duel.lost()?TEXT("Cinderhorn got away. Tap Attack to retry."):
   !Duel.awake?TEXT("Hold Attack to spin. Drag left to close the gap."):
   Duel.strike.echo?TEXT("Perfect dodge! Attack now for Echo Break."):
   Duel.strike.move==6?TEXT("Echo Break"):
   Duel.evadeNow()?TEXT("Dash now for Echo Break!"):
   Duel.counter()?TEXT("Counter now, or dash just before impact."):
   Duel.cue()?TEXT("Jump clear or dash at the last flash."):
   Duel.guard?TEXT("Shell closed. Wait for the blast."):
   TEXT("Jump + Attack to slam. Dash + Attack to hook.");
  float TW=0,TH=0;
  GetTextSize(Message,TW,TH,nullptr,Size);
  const float TextScale=Size*FMath::Min(1.f,float(Screen.X*.8)/FMath::Max(1.f,TW));
  DrawText(Message,FLinearColor::White,Screen.X*.085,Screen.Y*.066,nullptr,TextScale);
  if((Duel.cue()||Duel.strike.echo)&&!Duel.lost()&&!Duel.won()){
   const float Left=Duel.strike.echo?Duel.strike.echo/60.f:(157-Duel.phase)/75.f;
   DrawRect(Duel.evadeNow()||Duel.strike.echo?FLinearColor(.12,1,.91):FLinearColor(1,.72,.19),
    Screen.X*.085,Screen.Y*.176,Screen.X*.55*Left,Screen.Y*.009);
  }
  DrawRect(FLinearColor(.07,.015,.01),Screen.X*.085,Screen.Y*.135,Screen.X*.55,Screen.Y*.027);
  DrawRect(Duel.counter()?FLinearColor(.06,1,.76):FLinearColor(1,.37,.08),Screen.X*.085,Screen.Y*.135,Screen.X*.055*Duel.hp,Screen.Y*.027);
  DrawText(FString::Printf(TEXT("HP %d / 3"),Duel.hearts),FLinearColor::Yellow,Screen.X*.71,Screen.Y*.12,nullptr,Size);
  DrawPad(true);return;
 }
 if(Journey.waiting){
  DrawRect(FLinearColor(.01,.05,.06,.92),0,Screen.Y*.40,Screen.X,Screen.Y*.37);
  FramedText(FString::Printf(TEXT("SPORE RUN   /   %s"),StageNames[Journey.stage]),.415f,.085f,FLinearColor(1,.82,.4));
  const TCHAR* Line=Journey.failed?TEXT("Trail lost. Tap to retry or choose Free Roam."):
    Journey.stage==8?TEXT("The valley answers Pip. Jump to play again."):
    Journey.arcade()&&Journey.stage!=3?TEXT("Tap a lane for gold. Jump or dash through barriers."):
    Journey.stage==2?TEXT("Choose your rescue. Pulse for the crew or dash to dive."):
    Journey.stage==3?TEXT("Ines is safe. Bring the harvest home before dusk."):
    Journey.stage==7?TEXT("Two guardians. Leap the wave, then pulse."):
    TEXT("Follow the lights. Find Pip at the dry well.");
  FramedText(Line,.52f,.074f,FLinearColor::White);
  FramedText(Journey.failed?TEXT("RETRY"):TEXT("Tap to continue"),.63f,.07f,FLinearColor::White);
  if(SaveError)DrawText(TEXT("Checkpoint save failed"),FLinearColor::Red,30,Screen.Y*.7);
  return;
 }
 const auto& Run=Journey.run;
 FString Hint;
 if(Journey.arcade()){
  Hint=FString::Printf(TEXT("%s   Gold %d/%d   HP %d   %d/%d"),StageNames[Journey.stage],Journey.harvest,Journey.quota(),Run.hp,Journey.row,Journey.Rows);
 }else
 switch(Run.act){
 case Act::Dawn: Hint=Run.rings==2?TEXT("Leap through the third light!"):TEXT("Follow the gold lights to find Pip");break;
 case Act::Rescue: Hint=TEXT("Pip is calling from the lake. Hold jump to glide.");break;
 case Act::Lake: Hint=Run.time<3?TEXT("Pip: You came back."):TEXT("Pip: I kept whistling so she would know we were still here.");break;
 case Act::Choice: Hint=TEXT("Save Ines   |   Pulse: signal the crew    Dash: dive alone");break;
 case Act::Dive: Hint=FString::Printf(TEXT("Air pockets %d/6   %.1fs"),Run.rings,18-Run.time);break;
 case Act::Ending: Hint=Run.crew?TEXT("Ines grabs the rope. A second rope rises by itself.  Pulse to replay"):TEXT("Ines takes your hand. The lake whispers your name.  Pulse to replay");break;
 default: Hint=FString::Printf(TEXT("%s   %d/3   HP %d   %s"),Run.act==Act::Gate?TEXT("Keeper"):TEXT("Heart"),Run.hits,Run.hp,Run.open()?TEXT("Attack or pulse now!"):Run.inward()?TEXT("Jump the closing ring"):TEXT("Jump the outward ring"));
 }

 if(Run.act==Act::Lake){TitleShot(Hint);return;}
 if(Journey.arcade())FramedText(Hint,.014f,.071f,FLinearColor::White);
 else{
  DrawRect(FLinearColor(0,.03,.04,.85),0,0,Screen.X,75);
  DrawText(Hint,FLinearColor::White,20,14,nullptr,1.22f);
 }
 if(Journey.arcade()){
  const float GapLeft=(Journey.row+1)*Journey.Gap-Journey.distance;
  const float Offset=Journey.lane(Journey.row)-Run.pos.y;
  const TCHAR* CueText=Journey.smashFlash>0?TEXT("SMASH   /   Dash ready"):
   Journey.hurdle(Journey.row)?(GapLeft<(Journey.speed()+600)*.22f&&Journey.boostCooldown<=0?
    TEXT("DASH NOW"):TEXT("Barrier   /   Jump or time your dash")):
   Offset>=84?TEXT("Gold   /   Right"):Offset<= -84?TEXT("Gold   /   Left"):TEXT("Gold   /   On target");
  FramedText(FString::Printf(TEXT("%s     %d/3 to heal"),CueText,Journey.streak%3),.095f,.064f,FLinearColor::Yellow);
  DrawRect(FLinearColor(.1,.88,.68),Screen.X*.788,Screen.Y*.873,Screen.X*.136*(1-Journey.boostCooldown/1.25f),Screen.Y*.01);
 }else DrawRect(FLinearColor(.1,.88,.68),20,55,160*Run.energy,6);
 auto G=Exploring?Village.next(Run.pos):Run.aim();
 float DX=G.x-Run.pos.x,DY=G.y-Run.pos.y;
 if(!Journey.arcade()&&!Run.battle()&&Run.act!=Act::Lake&&Run.act!=Act::Ending&&Run.act!=Act::Choice){
  float A=FMath::Atan2(DY,DX)-Yaw;
  DrawText(FString::Printf(TEXT("Goal %.1fm   %s"),std::hypot(DX,DY)/100,cos(A)<-.5?TEXT("Behind"):sin(A)>.22?TEXT("Right"):sin(A)<-.22?TEXT("Left"):TEXT("Ahead")),FLinearColor::Yellow,208,44);
 }
 if(Journey.stage==1){
  bool Nearby=Village.near(Run.pos);
  auto Next=Village.next(Run.pos);
  const float Rel=FMath::Atan2(Next.y-Run.pos.y,Next.x-Run.pos.x)-Yaw;
  const TCHAR* Dir=cos(Rel)<-.55?TEXT("behind"):sin(Rel)>.27?TEXT("right"):sin(Rel)<-.27?TEXT("left"):TEXT("ahead");
  FString Task=FString::Printf(TEXT("Rank %d    %s   %d/3    %s   %.0fm"),Village.rank(),
   Village.accepted?TEXT("Bells"):TEXT("Luna"),Village.count(),Dir,Spore::distanceTo(Run.pos,Next)/100);
  if(Village.finished)Task=Village.pin?TEXT("Rank 3    Silver pin    /    fast dash recharge"):TEXT("Rank 3    Lantern    /    extra heart");
  if(Nearby)Task=Village.finished?TEXT("Pulse to swap gear with Luna"):TEXT("Pulse to speak with Luna");
  if(CaptionLeft>0)Task=Subtitle;
  if(SaveError)Task=TEXT("Progress could not be saved");
  FramedText(Task,.211f,.066f,FLinearColor(1,.82,.4));
 }
 DrawPad(false);
}

void ABasinHUD::StartWash(){
 if(!Prologue)return;
 ShowTree(Pip,false);ShowTree(Target,false);ShowTree(Eye,false);ShowTree(Wave,false);
 for(auto* Item:Trail)ShowTree(Item,false);
 const FLinearColor Rust(.87,.115,.028);
 Horn=BasinStage::joint(GetWorld(),nullptr,{0,-152,77});
 BasinStage::Art Bug;Bug.beetle();
 BasinStage::attach(Horn,Bug,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Basin/Trail.Trail")));
 Warning=Shape(TEXT("Cylinder"),{0,0,3},{2.52,2.52,.04},Rust);
 CounterRing=Shape(TEXT("Cylinder"),{0,0,6},{2.49,2.49,.04},FLinearColor(.02,.99,.8));
}
void ABasinHUD::UpdateWash(float Dt,float Axis,bool Tap,bool Leap,bool Dash,bool Use){
 if((Tap||Use||Leap)&&Duel.won()){
  ShowTree(Horn,false);ShowTree(Warning,false);ShowTree(CounterRing,false);
  ShowTree(Pip,true);ShowTree(Target,true);ShowTree(Eye,true);ShowTree(Wave,true);
  for(auto* Item:Trail)ShowTree(Item,true);
  Prologue=false;SaveProgress();PlayCall(this,true);
  return;
 }
 if((Tap||Use||Leap)&&Duel.lost()){
  Duel=Spore::CopperWash{};Tap=Use=Leap=false;
 }
 const int Old=Duel.hp,OldHP=Duel.hearts,OldEcho=Duel.strike.echo,OldGuard=Duel.guard;
 const bool WasCue=Duel.cue();
 Duel.holdCombo(Thumbs.owns(Spore::ThumbControls::Role::Hit));
 Duel.tick(Dt,Axis,Tap||Use,Leap,Dash);
 using Spore::Cue;
 if(Duel.hp!=Old)PlayDuelCue(this,Duel.strike.move==6?Cue::Break:Cue::Hit);
 else if(Duel.hearts<OldHP)PlayDuelCue(this,Cue::Hurt);
 else if(!OldEcho&&Duel.strike.echo)PlayDuelCue(this,Cue::Dodge);
 else if(!WasCue&&Duel.cue())PlayDuelCue(this,Cue::Windup);
 else if(Duel.guard>OldGuard)PlayDuelCue(this,Cue::Guard);
 if(Duel.won()&&Old)PlayCall(this,false);
 const auto& Combo=Duel.strike;
 const int MoveId=Combo.move;
 const float Fraction=MoveId?float(Combo.age)/Spore::Strike::length[MoveId]:0;
 const float Reach=MoveId?FMath::Max(0.f,1.f-FMath::Abs(float(Combo.age-Spore::Strike::contact[MoveId]))/8.f):0;
 const float Hand=MoveId==2?-1.f:1.f;
 const float Recoil=Duel.hurt/28.f;
 const double Now=GetWorld()->GetTimeSeconds();
 Hero->SetActorLocationAndRotation(FVector(0,Duel.x-152+Recoil*15,69+Duel.z+3*sin(Now*3)),
  FRotator(-(MoveId==6?41:22)*Reach+18*Recoil,-90+(MoveId==3?360*Fraction:Hand*33*Reach),MoveId==6?360*Fraction:0));
 for(int i=0;i<2;i++){
  const float Side=i?1.f:-1.f;
  const float Punch=Side==Hand||MoveId==5||MoveId==6?Reach:-Reach*.35f;
  Hands[i]->GetRootComponent()->SetRelativeRotation(FRotator::ZeroRotator);
  Legs[i]->GetRootComponent()->SetRelativeRotation(FRotator::ZeroRotator);
  Hands[i]->GetRootComponent()->SetRelativeLocation(FVector(Punch*98,Side*(52+(MoveId==3?58*FMath::Sin(PI*Fraction):0)),Punch*48-10));
  Legs[i]->GetRootComponent()->SetRelativeLocation(FVector(Side*(26*Reach+FMath::Abs(Axis)*21*sin(Now*13)),Side*21,-49+Reach*11));
 }
 const float Force=Duel.impact/14.f;
 ShowTree(Horn,!Duel.won());
 Horn->SetActorLocationAndRotation(FVector(0,-152-Force*32,76+Force*25+4*sin(Now*6)),FRotator(0,0,Duel.cue()?17:-Force*26));
 ShowTree(Warning,Duel.cue()&&!Duel.won());
 ShowTree(CounterRing,(Duel.counter()||Combo.echo||MoveId==6)&&!Duel.won());
 const float Radius=Combo.echo?1.6f:MoveId==6?1+5*Fraction:Duel.evadeNow()?2.49f:.75f+1.7f*(Duel.phase-127)/30.f;
 CounterRing->SetActorScale3D(FVector(FMath::Max(.01f,Radius),FMath::Max(.01f,Radius),.04));
 if(Duel.cue()){
  Warning->SetActorLocation(FVector(0,Duel.mark-152,3));
  CounterRing->SetActorLocation(FVector(0,Duel.mark-152,6));
 }else if(Combo.echo||MoveId==6){
  CounterRing->SetActorLocation(FVector(0,Duel.x-152,6));
 }
 const FVector Focus(0,Duel.x*.5-152,109+Duel.z*.24);
 const FVector View=Focus+FVector(-524-Duel.x*.6,42,154+18*Force);
 Lens->SetActorLocationAndRotation(View,(Focus-View).Rotation());
 Lens->GetCameraComponent()->SetFieldOfView(72-Force*4);
}
void ABasinHUD::FramedText(const FString& Message,float Y,float Height,FLinearColor Tint){
 float W=0,H=0;GetTextSize(Message,W,H,nullptr,1);
 float S=FMath::Min(float(Screen.X*.84)/FMath::Max(W,1.f),float(Screen.Y*Height*.69)/FMath::Max(H,1.f));
 DrawRect(FLinearColor(.01,.025,.042,.87),Screen.X*.5-W*S*.5-12,Y*Screen.Y,W*S+24,Height*Screen.Y);
 DrawText(Message,Tint,Screen.X*.5-W*S*.5,Y*Screen.Y+(Height*Screen.Y-H*S)*.5,nullptr,S);
}
void ABasinHUD::TitleShot(const FString& Message){
 DrawRect(FLinearColor::Black,0,0,Screen.X,Screen.Y*.085);
 DrawRect(FLinearColor::Black,0,Screen.Y*.885,Screen.X,Screen.Y*.115);
 FramedText(Message,.894f,.09f,FLinearColor(1,.9,.72));
}
void ABasinHUD::DrawPad(bool Fighting){
 using Input=Spore::PhoneInput;
 const float W=Screen.X,H=Screen.Y;
 auto Button=[&](Spore::Pad P,const TCHAR* Caption,bool Gold=false){
  const float Width=W*P.w,Height=H*P.h;
  const float Scale=FMath::Clamp(H/318.f,.9f,4.f);
  float TW=0,TH=0;
  GetTextSize(Caption,TW,TH,nullptr,Scale);
  DrawRect(Gold?FLinearColor(1,.56,.095,.95):FLinearColor(.015,.08,.079,.77),
    W*P.x-Width/2,H*P.y-Height/2,Width,Height);
  DrawText(Caption,Gold?FLinearColor::Black:FLinearColor::White,W*P.x-TW/2,H*P.y-TH/2,nullptr,Scale);
 };
 if(!Fighting&&Journey.arcade()){
  using TouchRole=Spore::ThumbControls::Role;
  const int Selected=Journey.steering?Journey.targetLane:Journey.run.pos.y>105?1:Journey.run.pos.y< -105?-1:0;
  for(int i=-1;i<=1;++i)
   Button(Input::laneButton(i),i<0?TEXT("LEFT"):i>0?TEXT("RIGHT"):TEXT("MID"),Selected==i);
  Button(Input::jump,TEXT("JUMP"),Journey.run.height>0||Thumbs.owns(TouchRole::Leap));
  Button(Input::dash,Journey.boostCooldown>0?TEXT("WAIT"):TEXT("DASH"),Journey.run.dash>0);
  Button(Input::attack,TEXT("ATTACK"),Journey.strike.move!=0);
  return;
 }
 Button(Input::jump,TEXT("JUMP"),Journey.run.height>0||Thumbs.owns(Spore::ThumbControls::Role::Leap));
 const bool Cooling=(Atlas.story.playing||Expedition.scene!=Spore::Whisperfall::Scene::None)?false:Fighting?Duel.dodge>0:Journey.arcade()?Journey.boostCooldown>0:
  Journey.run.act!=Act::Choice&&(Journey.run.dash>0||Journey.run.energy<.5f);
 Button(Input::dash,Cooling?TEXT("WAIT"):TEXT("DASH"),Fighting&&Duel.evadeNow());
 if(!Fighting&&!Journey.arcade())Button(Input::pulse,!Expedition.inside&&Journey.stage==1&&Village.near(Journey.run.pos)?Village.finished?TEXT("GEAR"):TEXT("TALK"):TEXT("PULSE"));
 if(!Exploring||Expedition.boss.active||Atlas.deep())Button(Input::attack,Expedition.boss.combo.echo&&Expedition.boss.active?TEXT("ECHO"):Fighting&&Duel.won()?TEXT("FOLLOW"):Fighting&&Duel.lost()?TEXT("RETRY"):Fighting&&Duel.strike.echo?TEXT("ECHO"):TEXT("ATTACK"),true);
 using Role=Spore::ThumbControls::Role;
 const bool Moving=Thumbs.owns(Role::Walk);
 float CX=Moving?Thumbs.anchorX*W:Input::stick.x*W;
 float CY=Moving?Thumbs.anchorY*H:Input::stick.y*H;
 float R=H*.139f;
 bool Linear=Fighting||Journey.arcade();
 float Half=Linear?H*.053f:R;
 DrawRect(FLinearColor(.01,.09,.08,.48),CX-R,CY-Half,2*R,2*Half);
 DrawRect(FLinearColor(.55,.99,.86,.86),CX+R*StickX-H*.044f,CY-R*(Linear?0:StickY)-H*.044f,H*.088f,H*.088f);
}
