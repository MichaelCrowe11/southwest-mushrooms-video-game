#include "BasinMode.h"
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
   Journey.load(Save->Stage,Save->Endings);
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
 GetWorld()->SpawnActor<AExponentialHeightFog>();
 const FLinearColor Cream(1,.74,.4),Cap(.48,.105,.032),Teal(.02,.54,.45),Boot(.14,.042,.02),Blue(.05,.38,.94);
 const TCHAR* Ball=TEXT("Sphere");
 Shape(TEXT("Cube"),{1600,0,-57},{60,38,1},FLinearColor(.43,.24,.13));
 Shape(TEXT("Cylinder"),{2000,0,-7},{10,10,.08},Blue);
 FRandomStream Seed(781);
 for(int i=0;i<64;i++){
  float X=Seed.FRandRange(-800,4200),Y=Seed.FRandRange(850,1750)*(i%2?1:-1),H=Seed.FRandRange(110,550);
  Shape(TEXT("Cylinder"),{X,Y,H/2},{.77,.77,H/100},Cream);
  Shape(Ball,{X,Y,H},{H/125,H/125,H/290},i%3?Cap:Teal);
 }
 auto Runner=[&](FLinearColor Hat){
  auto* Body=Shape(Ball,{0,0,0},{1,1,1},Cream);
  Shape(Ball,{0,0,45},{1.1,1.1,1},Cream,Body);
  Shape(Ball,{0,0,94},{2.2,2.2,.78},Hat,Body);
  Shape(Ball,{0,0,12},{1.15,1.15,.29},Teal,Body);
  Shape(TEXT("Cube"),{-45,0,0},{.35,.62,.59},Boot,Body);
  for(int S:{-1,1}){
   Shape(Ball,{49,S*18.,44},{.12,.12,.22},Boot,Body);
   Hands.Add(Shape(Ball,{0,S*52.,-10},{.34,.34,.39},Boot,Body));
   Legs.Add(Shape(Ball,{0,S*21.,-49},{.54,.38,.38},Boot,Body));
  }
  return Body;
 };
 Hero=Runner(Cap);Pip=Runner(Blue);Pip->SetActorScale3D(FVector(.68));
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
   if(U<.44f){X=(.75f-V)*6;Y=(U-.2f)*6;}
   else if(V>.40f&&V<.60f&&U>.80f&&!Journey.waiting)Attack|=!Held[i];
   else if(V<.6f)Turn=U<.72f?-1:1;
   else if(U<.65f){Jump|=!Held[i];Glide=true;}
   else if(U<.82f)Burst|=!Held[i];else Use|=!Held[i];
  }
  Held[i]=Touch;
 }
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
 for(auto* Child:Eye->GetRootComponent()->GetAttachChildren())Child->SetVisibility(Run.battle());
 Eye->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(Yaw),0));
 Eye->SetActorScale3D(FVector(Run.open()?1.22:1));
 for(int i=0;i<12;i++){
  float Angle=Run.time*(Run.inward()?-1:1)+i*PI/6;
  Plates[i]->GetRootComponent()->SetRelativeLocationAndRotation(FVector(0,133*sin(Angle),133*cos(Angle)),FRotator(0,0,FMath::RadiansToDegrees(Angle)));
 }
 Wave->SetActorHiddenInGame(!Run.battle()||Run.wave()<5);
 for(auto* Child:Wave->GetRootComponent()->GetAttachChildren())Child->SetVisibility(Run.battle()&&Run.wave()>=5);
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
 if(Journey.waiting){
  DrawRect(FLinearColor(.01,.05,.06,.92),0,Screen.Y*.28,Screen.X,Screen.Y*.38);
  DrawText(FString::Printf(TEXT("SPORE RUN   /   %s"),StageNames[Journey.stage]),FLinearColor::Yellow,30,Screen.Y*.33,nullptr,1.6f);
  const TCHAR* Line=Journey.failed?TEXT("Trail lost. Jump to retry."):
    Journey.stage==8?TEXT("The valley answers Pip. Jump to play again."):
    Journey.arcade()&&Journey.stage!=3?TEXT("Collect gold. Jump barriers or break them with J."):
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
 default: Hint=FString::Printf(TEXT("%s   %d/3   HP %d   %s"),Run.act==Act::Gate?TEXT("Keeper"):TEXT("Heart"),Run.hits,Run.hp,Run.open()?TEXT("Strike now! J / E"):Run.inward()?TEXT("Jump the closing ring"):TEXT("Jump the outward ring"));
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
 DrawText(TEXT("MOVE"),FLinearColor::White,Screen.X*.16,Screen.Y*.75);
 DrawText(TEXT("JUMP"),FLinearColor::White,Screen.X*.5,Screen.Y*.75);
 DrawText(TEXT("ATTACK / J"),FLinearColor::Yellow,Screen.X*.82,Screen.Y*.5);
 if(Journey.arcade())return;
 DrawText(TEXT("DASH"),FLinearColor::White,Screen.X*.69,Screen.Y*.75);
 DrawText(TEXT("PULSE"),FLinearColor::White,Screen.X*.84,Screen.Y*.75);
}
