#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RunRules.h"
#include "BasinMode.generated.h"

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
 Spore::Run Run;
 ACameraActor* Lens=nullptr;
 AStaticMeshActor *Hero=nullptr,*Pip=nullptr,*Target=nullptr,*Wave=nullptr,*Eye=nullptr;
 TArray<AStaticMeshActor*> Plates,Legs;
 FVector2D Screen{1280,720};
 bool Held[5]={};
 float Yaw=0;
 AStaticMeshActor* Shape(const TCHAR* Type,FVector P,FVector Scale,FLinearColor Color,AStaticMeshActor* Parent=nullptr);
};
