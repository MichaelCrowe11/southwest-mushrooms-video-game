#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Campaign.h"
#include "CopperWash.h"
#include "GameFramework/SaveGame.h"
#include "BasinMode.generated.h"

UCLASS()
class USporeCheckpoint : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY(SaveGame) int32 Stage=0;
 UPROPERTY(SaveGame) int32 Endings=0;
};
class ACameraActor;
class AStaticMeshActor;

UCLASS()
class ABasinMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ABasinMode();
};
UCLASS()
class ABasinHUD : public AHUD {
 GENERATED_BODY()
public:
 ABasinHUD();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void DrawHUD() override;
private:
 Spore::Campaign Journey;
 Spore::CopperWash Duel;
 bool Prologue=true;
 void StartWash();
 void UpdateWash(float Dt,float Axis,bool Tap,bool Leap,bool Dash,bool Use);
 void DrawPad(bool Fighting);
 AStaticMeshActor *Horn=nullptr,*Warning=nullptr,*CounterRing=nullptr;
 float StickX=0, StickY=0;
 TArray<AStaticMeshActor*> Trail;
 bool SaveError=false;
 void SaveProgress();
 ACameraActor* Lens=nullptr;
 AStaticMeshActor *Hero=nullptr,*Pip=nullptr,*Target=nullptr,*Wave=nullptr,*Eye=nullptr;
 TArray<AStaticMeshActor*> Plates,Legs,Hands;
 FVector2D Screen{1280,720};
 bool Held[5]={};
 float Yaw=0;
 AStaticMeshActor* Shape(const TCHAR* Type,FVector P,FVector Scale,FLinearColor Color,AStaticMeshActor* Parent=nullptr);
};
