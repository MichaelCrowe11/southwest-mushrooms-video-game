#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Campaign.h"
#include "PhoneInput.h"
#include "Refuge.h"
#include "CopperWash.h"
#include "GameFramework/SaveGame.h"
#include "Whisperfall.h"
#include "WhisperScore.h"
#include "MemoryRoad.h"
#include "MemoryTrial.h"
#include "Climate.h"
#include "BasinMode.generated.h"

UCLASS()
class USporeCheckpoint : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY(SaveGame) int32 Stage=0;
 UPROPERTY(SaveGame) int32 Endings=0;
 UPROPERTY(SaveGame) int32 RefugeBits=0;
 UPROPERTY(SaveGame) int32 WhisperBits=0;
 UPROPERTY(SaveGame) int32 RegionBits=0;
 UPROPERTY(SaveGame) int32 SkillBits=0;
 UPROPERTY(SaveGame) int32 StoryBits=0;
 UPROPERTY(SaveGame) bool NeedsDuel=false;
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
 Spore::Whisperfall Expedition;
 Spore::Score Music;
 Spore::MemoryRoad Atlas;
 Spore::MemoryTrial Trial;
 Spore::Climate ClimateState;
 bool JournalOpen=false;
 int JournalIndex=7,LoadedRegion=-1,LoadedTier=-1,WornSpecies=0;
 AStaticMeshActor *District=nullptr,*Motes=nullptr,*Relics[4]={};
 class UProceduralMeshComponent *SkyFX=nullptr,*CourierBody=nullptr;
 void UpdateNetwork(double Seconds,float Delta,bool Refresh);
 void NetworkHUD();
 void SelectEntry(int Index);
 void MemoryShot();
 UPROPERTY(Transient) TObjectPtr<class USoundWaveProcedural> ScoreStream;
 UPROPERTY(Transient) TObjectPtr<class UAudioComponent> ScoreVoice;
 UPROPERTY(Transient) TObjectPtr<class UTexture2D> StudioLogo;
 AStaticMeshActor *Valley=nullptr,*Vault=nullptr,*Trader=nullptr,*Warden=nullptr,*Shock=nullptr,*BurstRing=nullptr,*Guide=nullptr;
 class UDirectionalLightComponent* KeyLight=nullptr;
 class UExponentialHeightFogComponent* FogLayer=nullptr;
 class UProceduralMeshComponent *Curtain=nullptr,*Dust=nullptr,*Lagoon=nullptr;
 float StudioTime=0,SurfaceTime=0,FootTime=0;
 int MapIndex=0;
 bool Underground=false;
 void PrepareValley(class UMaterialInterface* Material);
 void UpdateValley(double Now,float Dt);
 void UpdateScore(bool Moving);
 void HandleVisit(Spore::Whisperfall::Event Event);
 void ShowMap();
 void RoamHUD();
 void MapLabel(const FString& Text,float U,float V,float W,float H,FLinearColor Ink);
 void Shot(double Seconds);
 Spore::Refuge Village;
 AStaticMeshActor *Keeper=nullptr,*Bells[3]={},*VillageSign=nullptr,*Charm=nullptr;
 class UProceduralMeshComponent* Ribbon=nullptr;
 FString Subtitle;
 float CaptionLeft=0,IntroLeft=0,ReturnLeft=0,ClothClock=0;
 bool RescuedByCrew=false,Exploring=false,WasPrologue=false;
 Spore::Campaign Suspended;
 float SavedYaw=0;
 void ToggleExploration();
 void PlayVillageLine(Spore::Refuge::Event Event);
 void FramedText(const FString& Message,float Y,float Height,FLinearColor Tint);
 void TitleShot(const FString& Message);
 Spore::CopperWash Duel;
 bool Prologue=true;
 void StartWash();
 void TouchDown(ETouchIndex::Type Index,FVector Location);
 float OpeningTime=0;
 bool Opening=true;
 void UpdateWash(float Dt,float Axis,bool Tap,bool Leap,bool Dash,bool Use);
 void DrawPad(bool Fighting);
 AStaticMeshActor *Horn=nullptr,*Warning=nullptr,*CounterRing=nullptr;
 float StickX=0, StickY=0;
 TArray<AStaticMeshActor*> Trail;
 TArray<AStaticMeshActor*> LaneMarks;
 bool SaveError=false;
 void SaveProgress();
 ACameraActor* Lens=nullptr;
 AStaticMeshActor *Hero=nullptr,*Pip=nullptr,*Target=nullptr,*Wave=nullptr,*Eye=nullptr;
 TArray<AStaticMeshActor*> Plates,Legs,Hands;
 FVector2D Screen{1280,720};
 Spore::ThumbControls Thumbs;
 float Yaw=0;
 AStaticMeshActor* Shape(const TCHAR* Type,FVector P,FVector Scale,FLinearColor Color,AStaticMeshActor* Parent=nullptr);
};
