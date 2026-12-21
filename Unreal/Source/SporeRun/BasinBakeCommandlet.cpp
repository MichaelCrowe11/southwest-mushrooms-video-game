#include "BasinBakeCommandlet.h"
#if WITH_EDITOR
#include "BasinPaint.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "MaterialEditingLibrary.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "HAL/FileManager.h"
#endif

UBasinBakeCommandlet::UBasinBakeCommandlet(){
 IsClient=false; IsServer=false; IsEditor=true; LogToConsole=true;
}
int32 UBasinBakeCommandlet::Main(const FString&){
#if WITH_EDITOR
 using Edit=UMaterialEditingLibrary;
 auto Store=[](UPackage* OuterPackage,UObject* Asset){
  const FString Path=FPackageName::LongPackageNameToFilename(OuterPackage->GetName(),FPackageName::GetAssetPackageExtension());
  IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
  FSavePackageArgs Args;
  Args.TopLevelFlags=RF_Public|RF_Standalone;
  return UPackage::SavePackage(OuterPackage,Asset,*Path,Args);
 };
 auto* TexPackage=CreatePackage(TEXT("/Game/Basin/Pigment"));
 auto* Sheet=NewObject<UTexture2D>(TexPackage,TEXT("Pigment"),RF_Public|RF_Standalone);
 constexpr int32 N=BasinArt::Size;
 TArray<FColor> Pixels;
 Pixels.SetNumUninitialized(N*N);
 auto Byte=[](double Value){return uint8(FMath::Clamp(Value,0.,255.));};
 for(int32 Y=0;Y<N;Y++)for(int32 X=0;X<N;X++){
  auto C=BasinArt::pixel(X,Y);
  // Keep the alpha channel linear, with pigment variation breaking up highlights.
  constexpr double Roughness[]={.53,.32,.33,.38,.86,.92,.84,.65,.73,.48,.37,.28,.12,.89,.40,.72};
  int32 Tile=X/BasinArt::Cell+4*(Y/BasinArt::Cell);
  double Grain=.09*(.5-(C.r+C.g+C.b)/765.);
  Pixels[X+Y*N]=FColor(Byte(C.r),Byte(C.g),Byte(C.b),Byte(255*(Roughness[Tile]+Grain)));
 }
 Sheet->Source.Init(N,N,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(Pixels.GetData()));
 Sheet->SRGB=true;
 Sheet->PostEditChange();
 if(!Store(TexPackage,Sheet))return 1;
 auto* MatPackage=CreatePackage(TEXT("/Game/Basin/Trail"));
 auto* Mat=NewObject<UMaterial>(MatPackage,TEXT("Trail"),RF_Public|RF_Standalone);
 Mat->TwoSided=true;
 auto* Sample=CastChecked<UMaterialExpressionTextureSample>(Edit::CreateMaterialExpression(Mat,UMaterialExpressionTextureSample::StaticClass(),-700,-250));
 Sample->Texture=Sheet;
 auto* Dye=Edit::CreateMaterialExpression(Mat,UMaterialExpressionVertexColor::StaticClass(),-700,50);
 auto* Color=Edit::CreateMaterialExpression(Mat,UMaterialExpressionMultiply::StaticClass(),-400,0);
 auto* Emission=Edit::CreateMaterialExpression(Mat,UMaterialExpressionMultiply::StaticClass(),-200,200);
 if(!Edit::ConnectMaterialExpressions(Sample,TEXT(""),Color,TEXT("A"))||
    !Edit::ConnectMaterialExpressions(Dye,TEXT(""),Color,TEXT("B"))||
    !Edit::ConnectMaterialExpressions(Color,TEXT(""),Emission,TEXT("A"))||
    !Edit::ConnectMaterialExpressions(Dye,TEXT("A"),Emission,TEXT("B"))||
    !Edit::ConnectMaterialProperty(Sample,TEXT("A"),MP_Roughness)||
    !Edit::ConnectMaterialProperty(Color,TEXT(""),MP_BaseColor)||
    !Edit::ConnectMaterialProperty(Emission,TEXT(""),MP_EmissiveColor)){
  UE_LOG(LogTemp,Error,TEXT("Could not connect the Basin surface material"));return 2;
 }
 Edit::RecompileMaterial(Mat);
 if(!Store(MatPackage,Mat))return 3;
 UE_LOG(LogTemp,Display,TEXT("SPORE_BASIN_MATERIAL_READY"));
 return 0;
#else
 return 1;
#endif
}
