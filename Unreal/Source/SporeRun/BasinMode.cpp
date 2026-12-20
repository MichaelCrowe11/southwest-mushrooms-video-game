#include "BasinMode.h"
#include "PhoneInput.h"
#include "DuelAudio.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Modules/ModuleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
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
void ABasinHUD::SaveProgress(){
 auto* Save=NewObject<USporeCheckpoint>();
 Save->Stage=Journey.stage;Save->Endings=Journey.endings;
 SaveError=!UGameplayStatics::SaveGameToSlot(Save,SlotName,0);
}
void ABasinHUD::BeginPlay(){
 Super::BeginPlay();
 if(UGameplayStatics::DoesSaveGameExist(SlotName,0)){
  if(auto* Save=Cast<USporeCheckpoint>(UGameplayStatics::LoadGameFromSlot(SlotName,0)))
   {Journey.load(Save->Stage,Save->Endings);Prologue=false;}
 }
 PlayerOwner->bAutoManageActiveCameraTarget=false;
 PlayerOwner->bShowMouseCursor=true;
 Lens=GetWorld()->SpawnActor<ACameraActor>();
 PlayerOwner->SetViewTarget(Lens);
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
 auto* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
 Light->SetMobility(EComponentMobility::Movable);
 Light->SetAtmosphereSunLight(true);
 Sun->SetActorRotation(FRotator(-34,128,0));
 Light->SetLightColor(FLinearColor(1,.75,.48));Light->SetIntensity(7);
 auto* Mist=GetWorld()->SpawnActor<AExponentialHeightFog>();
 auto* Haze=Mist->GetComponent();
 Haze->SetFogInscatteringColor(FLinearColor(.93f,.47f,.27f));
 Haze->SetFogDensity(.059f);
 Haze->SetStartDistance(560.f);
 Light->SetDynamicShadowDistanceMovableLight(2350.f);
 Light->SetDynamicShadowCascades(1);
 const FLinearColor Cream(1,.74,.4),Cap(.48,.105,.032),Teal(.02,.54,.45),Boot(.14,.042,.02),Blue(.05,.38,.94);
 const TCHAR* Ball=TEXT("Sphere");
 Shape(TEXT("Cube"),{1600,0,-57},{60,38,1},FLinearColor(.43,.24,.13));
 Shape(TEXT("Cylinder"),{2000,0,-7},{10,10,.08},Blue);
 // Reuse the two grove meshes. Each material submits a single batch
 // instead of a separate movable actor for each stem and crown.
 auto Grove=[&](const TCHAR* Name,FLinearColor Tint){
  auto* Batch=NewObject<UInstancedStaticMeshComponent>(this);
  Batch->SetMobility(EComponentMobility::Movable);
  Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  const FString Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Name,Name);
  Batch->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
  Batch->RegisterComponent();
  if(auto* Mat=Batch->CreateDynamicMaterialInstance(0))Mat->SetVectorParameterValue(TEXT("Color"),Tint);
  return Batch;
 };
 auto* Stems=Grove(TEXT("Cylinder"),Cream);
 auto* Russet=Grove(Ball,Cap);
 auto* Golden=Grove(Ball,FLinearColor(1,.44,.058));
 auto* Azure=Grove(Ball,Blue);
 FRandomStream Seed(781);
 for(int i=0;i<64;i++){
  float X=Seed.FRandRange(-800,4200),Y=Seed.FRandRange(850,1750)*(i%2?1:-1),H=Seed.FRandRange(110,550);
  Stems->AddInstance(FTransform(FQuat::Identity,FVector(X,Y,H/2),FVector(.77,.77,H/100)));
  auto* Tops=i%5==0?Golden:i%3?Russet:Azure;
  Tops->AddInstance(FTransform(FQuat::Identity,FVector(X,Y,H),FVector(H/125,H/125,H/290)));
 }
 auto Runner=[&](FLinearColor Hat,bool IsCourier){
  const FLinearColor Wrap=IsCourier?Teal:FLinearColor(.73,.34,.08);
  auto* Body=Shape(Ball,{0,0,0},{1,1,1},Cream);
  Shape(Ball,{0,0,45},{1.1,1.1,1},Cream,Body);
  // Keep the courier's broad shiitake; Pip has an offset oyster fan.
  if(IsCourier){
   Shape(Ball,{0,0,104},{2.32,2.32,.85},Hat,Body);
   Shape(Ball,{0,0,79},{2.12,2.12,.28},FLinearColor(1,.53,.19),Body);
  }else{
   auto* Fan=Shape(Ball,{-20,-34,92},{1.6,2.48,.51},Hat,Body);
   Fan->GetRootComponent()->SetRelativeRotation(FRotator(-11,16,13));
   auto* Gills=Shape(Ball,{-20,-34,78},{1.52,2.38,.20},Cream,Body);
   Gills->GetRootComponent()->SetRelativeRotation(FRotator(-11,16,13));
   Shape(Ball,{-21,61,92},{1.17,1.42,.41},Hat,Body);
  }
  Shape(Ball,{55,0,28},{.059,.27,.19},Boot,Body);
  Shape(Ball,{57,0,24},{.049,.17,.074},FLinearColor(.99,.18,.12),Body);
  Shape(Ball,{-61,0,1},{.18,.72,.51},FLinearColor(.32,.12,.05),Body);
  Shape(TEXT("Cube"),{-71,0,-4},{.04,.16,.14},FLinearColor(.93,.53,.11),Body);
  for(int J=0;IsCourier&&J<12;J++){
   const double Angle=J*PI/6;
   auto* Gill=Shape(Ball,{76*cos(Angle),76*sin(Angle),72},{.54,.049,.08},Cream,Body);
   Gill->GetRootComponent()->SetRelativeRotation(FRotator(0,J*30,0));
  }
  Shape(Ball,{0,0,12},{1.15,1.15,.29},Wrap,Body);
  Shape(TEXT("Cube"),{-45,0,0},{.35,.62,.59},Boot,Body);
  for(int S:{-1,1}){
   Shape(Ball,{49,S*(IsCourier?18.:22.),44},IsCourier?FVector(.12,.12,.22):FVector(.10,.155,.15),Boot,Body);
   Shape(Ball,{54,S*(IsCourier?17.:21.),48},{.041,.058,.061},FLinearColor::White,Body);
   Shape(Ball,{44,S*28.,32},{.056,.19,.093},FLinearColor(1,.29,.16),Body);
   auto* Hand=Shape(Ball,{0,S*52.,-10},{.34,.34,.39},Boot,Body);
   auto* Leg=Shape(Ball,{0,S*21.,-49},{.54,.38,.38},Boot,Body);
   // Only the player is driven by the combat and stride controllers.
   if(IsCourier){ Hands.Add(Hand); Legs.Add(Leg); }
  }
  return Body;
 };
 Hero=Runner(Cap,true);Pip=Runner(FLinearColor(.22,.43,.55),false);Pip->SetActorScale3D(FVector(.68));
 Target=Shape(Ball,{0,0,0},{.54,.54,.54},FLinearColor(1,.63,.02));
 Eye=Shape(Ball,{3000,0,176},{2,2,2},Boot);
 Shape(Ball,{-97,0,0},{.35,1.1,.7},FLinearColor(1,.31,.03),Eye);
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

 StartWash();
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
void ABasinHUD::Tick(float Dt){
 Super::Tick(Dt);
 if(!Lens)return;
 auto Down=[&](FKey K){return PlayerOwner->IsInputKeyDown(K);};
 auto Press=[&](FKey K){return PlayerOwner->WasInputKeyJustPressed(K);};
 float X=float(Down(EKeys::W))-Down(EKeys::S)+PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 float Y=float(Down(EKeys::D))-Down(EKeys::A)+PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 auto& Run=Journey.run;
 const int OldStage=Journey.stage;
 const int OldHarvest=Journey.harvest;
 const auto Previous=Run.act;
 const int PreviousHits=Run.hits;
 bool Jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom);
 bool Glide=Down(EKeys::SpaceBar)||Down(EKeys::Gamepad_FaceButton_Bottom);
 bool Burst=Press(EKeys::LeftShift)||Press(EKeys::Gamepad_FaceButton_Right);
 bool Attack=Press(EKeys::J)||Press(EKeys::Gamepad_FaceButton_Top);
 bool Use=Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Left);
 float Turn=float(Down(EKeys::Right))-Down(EKeys::Left)+PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
 for(int i=0;i<5;i++){
  float U=0,V=0;bool Touch=false;
  PlayerOwner->GetInputTouchState(static_cast<ETouchIndex::Type>(i),U,V,Touch);
  if(Touch){
   U/=Screen.X;V/=Screen.Y;
   using Pad=Spore::PhoneInput;
   if(U<.44f){
    X=Pad::axis((Pad::stick.y-V)*2/Pad::stick.h);
    Y=Pad::axis((U-Pad::stick.x)*2/Pad::stick.w);
   }else if(Pad::attack.contains(U,V))Attack|=!Held[i];
   else if(Pad::jump.contains(U,V)){Jump|=!Held[i];Glide=true;}
   else if(Pad::dash.contains(U,V))Burst|=!Held[i];
   else if(Pad::pulse.contains(U,V))Use|=!Held[i];
   else if(!Prologue&&Journey.waiting)Use|=!Held[i];
   else if(!Prologue&&V<.65f)Turn=U<.72f?-1:1;
  }
  Held[i]=Touch;
 }
 StickX=Y;StickY=X;
 if(Prologue){
  UpdateWash(Dt,Y,Attack,Jump,Burst,Use);
  if(FParse::Param(FCommandLine::Get(),TEXT("SporeSmoke"))){
   UE_LOG(LogTemp,Display,TEXT("SPORE_BASIN_READY"));
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(Journey.waiting&&Attack)Use=true;
 if(Journey.arcade()||Journey.waiting)Yaw=0;
 else Yaw+=Turn*Dt*2;
 if(Run.battle())Yaw=FMath::Atan2(-Run.pos.y,3000.f-Run.pos.x);

 const Spore::Point Move{X*FMath::Cos(Yaw)-Y*FMath::Sin(Yaw),Y*FMath::Cos(Yaw)+X*FMath::Sin(Yaw)};
 float Remaining=FMath::Min(Dt,.15f);
 while(Remaining>.00001f){
  float Step=FMath::Min(Remaining,1.f/90);
  Journey.tick(Step,Move,Jump,Burst,Glide,Use,Attack);
  Remaining-=Step;Jump=Burst=Use=Attack=false;
  if(Journey.waiting)break;
 }
 if(OldStage!=Journey.stage){SaveProgress();Yaw=0;}

 const bool Road=Journey.arcade();
 for(int i=0;i<Trail.Num();++i){
  float Ahead=(i+1)*Journey.Gap-Journey.distance;
  bool Visible=Road&&i>=Journey.row&&Ahead<3800;
  Trail[i]->SetActorHiddenInGame(!Visible);
  if(Visible)Trail[i]->SetActorLocation(FVector(Ahead,Journey.lane(i),Journey.hurdle(i)?28:85));
 }
 if(OldHarvest!=Journey.harvest||OldStage!=Journey.stage||Run.act!=Previous||PreviousHits!=Run.hits)PlayCall(this,Run.act==Act::Lake||Run.act==Act::Ending);
 FVector P(Run.pos.x,Run.pos.y,69+Run.height);
 const auto& StrikeState=Journey.strike;
 const int M=StrikeState.move;
 const float U=M?float(StrikeState.age)/Spore::Strike::length[M]:0;
 const float Push=M?FMath::Max(0.f,1.f-FMath::Abs(float(StrikeState.age-Spore::Strike::contact[M]))/9.f):0;
 const float Sign=M==2?-1.f:1.f;
 FRotator Facing=FVector(Run.dir.x,Run.dir.y,0).Rotation();
 Facing.Yaw+=M==3?360*U:Sign*Push*33;
 Facing.Pitch-=Push*(M==5?41:13);
 Hero->SetActorLocationAndRotation(P,Facing);
 for(int i=0;i<2;++i){
  float Side=i?1.f:-1.f;
  float Extension=Side==Sign||M==5?Push:-Push*.35f;
  Hands[i]->GetRootComponent()->SetRelativeLocation(FVector(Extension*88,Side*(52+(M==3?54*FMath::Sin(PI*U):0)),Extension*40-10));
 }
 const bool Scene=Run.act==Act::Lake||Run.act==Act::Choice;
 const float Progress=Scene?FMath::Clamp(Run.time/5,0.f,1.f):1;
 FVector Friend=P+FVector(-100,110+600*(1-Progress),-20);
 if(Road)Friend=P+FVector(-115,-125,25+12*sin(Run.time*4));
 else if(Run.act==Act::Dawn)Friend=FVector(2000,0,49);
 Pip->SetActorLocationAndRotation(Friend,(P-Friend).Rotation());
 for(int i=0;i<Legs.Num();i++){
  float Swing=FMath::Sin(Run.time*14)*(i%2?1:-1)*(Road?1.f:FMath::Min(1.f,FMath::Abs(X)+FMath::Abs(Y)));
  Legs[i]->GetRootComponent()->SetRelativeLocation(FVector(28*Swing,i%2?21:-21,-49+16*FMath::Abs(Swing)));
 }
 auto Goal=Run.aim();
 Target->SetActorHiddenInGame(Road||Journey.waiting||Run.battle()||Scene||Run.act==Act::Ending);
 Target->SetActorLocation(FVector(Goal.x,Goal.y,90+20*FMath::Sin(Run.time*4)));
 Eye->SetActorHiddenInGame(!Run.battle());
 for(const auto& Child:Eye->GetRootComponent()->GetAttachChildren())if(Child)Child->SetVisibility(Run.battle());
 Eye->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(Yaw),0));
 Eye->SetActorScale3D(FVector(Run.open()?1.22:1));
 for(int i=0;i<12;i++){
  float Angle=Run.time*(Run.inward()?-1:1)+i*PI/6;
  Plates[i]->GetRootComponent()->SetRelativeLocationAndRotation(FVector(0,133*sin(Angle),133*cos(Angle)),FRotator(0,0,FMath::RadiansToDegrees(Angle)));
 }
 Wave->SetActorHiddenInGame(!Run.battle()||Run.wave()<5);
 for(const auto& Child:Wave->GetRootComponent()->GetAttachChildren())if(Child)Child->SetVisibility(Run.battle()&&Run.wave()>=5);
 Wave->SetActorScale3D(FVector(Run.wave()/100,Run.wave()/100,.55));
 FVector Aim=P+FVector(0,0,56);
 FVector Cam=Aim-FVector(cos(Yaw),sin(Yaw),0)*590+FVector(0,0,285);
 if(Scene||Run.act==Act::Ending){
  float T=FMath::Min(7.f,Run.time)*.36f;
  Aim=(P+Friend)*.5+FVector(0,0,32);
  Cam=Aim+FVector(cos(T),sin(T),.31)*(408+300*(1-Progress));
 }
 Lens->SetActorLocationAndRotation(Cam,(Aim-Cam).Rotation());
 Lens->GetCameraComponent()->SetFieldOfView(Scene?57:Journey.strike.stop>0?78:Run.dash>0?96:82);
 if(FParse::Param(FCommandLine::Get(),TEXT("SporeSmoke"))){
  UE_LOG(LogTemp,Display,TEXT("SPORE_BASIN_READY"));
  FPlatformMisc::RequestExit(false);
 }
}
void ABasinHUD::DrawHUD(){
 Super::DrawHUD();
 if(!Canvas)return;
 Screen=FVector2D(Canvas->SizeX,Canvas->SizeY);
 if(Prologue){
  const float Size=FMath::Clamp(float(Screen.Y/430.),.85f,3.f);
  DrawRect(FLinearColor(.015,.065,.068,.91),Screen.X*.06,Screen.Y*.045,Screen.X*.88,Screen.Y*.15);
  FString Message=Duel.won()?TEXT("Pip's whistle! Two notes here, one from the well. Tap Attack to follow."):
   Duel.lost()?TEXT("Cinderhorn got away. Tap Attack to retry."):
   !Duel.awake?TEXT("Cinderhorn stole Pip's whistle. Tap Attack three times to spin."):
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
  DrawRect(FLinearColor(.01,.05,.06,.92),0,Screen.Y*.28,Screen.X,Screen.Y*.38);
  DrawText(FString::Printf(TEXT("SPORE RUN   /   %s"),StageNames[Journey.stage]),FLinearColor::Yellow,30,Screen.Y*.33,nullptr,1.6f);
  const TCHAR* Line=Journey.failed?TEXT("Trail lost. Jump to retry."):
    Journey.stage==8?TEXT("The valley answers Pip. Jump to play again."):
    Journey.arcade()&&Journey.stage!=3?TEXT("Collect gold. Jump barriers or break them with Attack."):
    Journey.stage==2?TEXT("Choose your rescue. Pulse for the crew or dash to dive."):
    Journey.stage==3?TEXT("Ines is safe. Bring the harvest home before dusk."):
    Journey.stage==7?TEXT("Two guardians. Leap the wave, then pulse."):
    TEXT("Follow the lights. Find Pip at the dry well.");
  DrawText(Line,FLinearColor::White,30,Screen.Y*.44,nullptr,1.1f);
  DrawText(TEXT("Space / E / tap bottom right to continue"),FLinearColor::White,30,Screen.Y*.54);
  if(SaveError)DrawText(TEXT("Checkpoint save failed"),FLinearColor::Red,30,Screen.Y*.59);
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
 DrawRect(FLinearColor(0,.03,.04,.85),0,0,Screen.X,75);
 DrawText(Hint,FLinearColor::White,20,14,nullptr,1.22f);
 DrawRect(FLinearColor(.1,.88,.68),20,55,160*Run.energy,6);
 auto G=Run.aim();
 float DX=G.x-Run.pos.x,DY=G.y-Run.pos.y;
 if(!Journey.arcade()&&!Run.battle()&&Run.act!=Act::Lake&&Run.act!=Act::Ending&&Run.act!=Act::Choice){
  float A=FMath::Atan2(DY,DX)-Yaw;
  DrawText(FString::Printf(TEXT("Goal %.1fm   %s"),std::hypot(DX,DY)/100,cos(A)<-.5?TEXT("Behind"):sin(A)>.22?TEXT("Right"):sin(A)<-.22?TEXT("Left"):TEXT("Ahead")),FLinearColor::Yellow,208,44);
 }
 DrawPad(false);
}

static void ShowTree(AStaticMeshActor* Root,bool Visible){
 Root->GetRootComponent()->SetHiddenInGame(!Visible,true);
}
void ABasinHUD::StartWash(){
 if(!Prologue)return;
 ShowTree(Pip,false);ShowTree(Target,false);ShowTree(Eye,false);ShowTree(Wave,false);
 for(auto* Item:Trail)ShowTree(Item,false);
 const FLinearColor Rust(.87,.115,.028),Ink(.038,.014,.028),Gold(1,.46,.06);
 Horn=Shape(TEXT("Sphere"),{0,-152,77},{1,1,1},Ink);
 for(int Side:{-1,1}){
  Shape(TEXT("Sphere"),{Side*31.,-9,20},{.96,1.48,1.08},Rust,Horn);
  Shape(TEXT("Sphere"),{Side*23.,46,9},{.19,.09,.12},FLinearColor::White,Horn);
  auto* Fang=Shape(TEXT("Cone"),{Side*36.,51,24},{.26,.25,.76},Gold,Horn);
  Fang->GetRootComponent()->SetRelativeRotation(FRotator(0,0,53));
  for(int j=-1;j<=1;j++){
   auto* Foot=Shape(TEXT("Sphere"),{Side*57.,j*36.,-34},{.76,.19,.23},Ink,Horn);
   Foot->GetRootComponent()->SetRelativeRotation(FRotator(-45*Side,0,0));
  }
 }
 Shape(TEXT("Sphere"),{0,0,64},{.17,1.22,.22},Gold,Horn);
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
void ABasinHUD::DrawPad(bool Fighting){
 using Input=Spore::PhoneInput;
 const float W=Screen.X,H=Screen.Y;
 auto Button=[&](Spore::Pad P,const TCHAR* Caption,bool Gold=false){
  const float Width=W*P.w,Height=H*P.h;
  const float Scale=FMath::Clamp(H/390.f,.84f,3.2f);
  float TW=0,TH=0;
  GetTextSize(Caption,TW,TH,nullptr,Scale);
  DrawRect(Gold?FLinearColor(1,.56,.095,.95):FLinearColor(.015,.08,.079,.77),
    W*P.x-Width/2,H*P.y-Height/2,Width,Height);
  DrawText(Caption,Gold?FLinearColor::Black:FLinearColor::White,W*P.x-TW/2,H*P.y-TH/2,nullptr,Scale);
 };
 Button(Input::jump,TEXT("JUMP"));Button(Input::dash,TEXT("DASH"),Fighting&&Duel.evadeNow());
 if(!Fighting&&!Journey.arcade())Button(Input::pulse,TEXT("PULSE"));
 Button(Input::attack,Fighting&&Duel.won()?TEXT("FOLLOW"):Fighting&&Duel.lost()?TEXT("RETRY"):Fighting&&Duel.strike.echo?TEXT("ECHO"):TEXT("ATTACK"),true);
 const auto P=Input::stick;
 DrawRect(FLinearColor(.01,.09,.08,.48),W*(P.x-P.w/2),H*(P.y-P.h/2),P.w*W,P.h*H);
 DrawRect(FLinearColor(.55,.99,.86,.86),W*(P.x+.055f*StickX)-H*.044f,H*(P.y-.11f*StickY-.044f),H*.088f,H*.088f);
}
