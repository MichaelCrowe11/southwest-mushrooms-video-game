#pragma once
#include "CoreMinimal.h"
#include "BasinSculpt.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace BasinStage {
using Art=BasinArt::Model;
inline AStaticMeshActor* joint(UWorld* World,AStaticMeshActor* Parent,FVector Pos){
 auto* A=World->SpawnActor<AStaticMeshActor>();
 auto* Root=A->GetStaticMeshComponent();
 Root->SetMobility(EComponentMobility::Movable);
 Root->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(Parent)A->AttachToActor(Parent,FAttachmentTransformRules::KeepRelativeTransform);
 Root->SetRelativeLocation(Pos);
 return A;
}
inline void upload(UProceduralMeshComponent* Mesh,const Art& Data,bool Dynamic=false){
 TArray<FVector> Positions,Normals;
 TArray<FVector2D> UV;
 TArray<FLinearColor> Paint;
 TArray<FProcMeshTangent> Tangents;
 const int32 Count=int32(Data.verts.size());
 Positions.Reserve(Count);Normals.Reserve(Count);Paint.Reserve(Count);UV.Reserve(Count);
 for(const auto& V:Data.verts){
  Positions.Emplace(V.p.x,V.p.y,V.p.z);
  Normals.Emplace(V.n.x,V.n.y,V.n.z);
  UV.Emplace(V.u,V.v);
  auto Linear=[](double Value){return float(FMath::Pow(FMath::Clamp(Value/255.,0.,1.),2.2));};
  Paint.Emplace(Linear(V.color.r),Linear(V.color.g),Linear(V.color.b),float(FMath::Clamp(.16+V.glow,0.,1.)));
 }
 if(Dynamic){
  Mesh->UpdateMeshSection_LinearColor(0,Positions,Normals,UV,Paint,Tangents,false);return;
 }
 TArray<int32> Triangles;Triangles.Reserve(int32(Data.faces.size()));
 for(size_t I=0;I<Data.faces.size();I+=3){
  Triangles.Add(Data.faces[I]);Triangles.Add(Data.faces[I+2]);Triangles.Add(Data.faces[I+1]);
 }
 Mesh->CreateMeshSection_LinearColor(0,Positions,Triangles,Normals,UV,Paint,Tangents,false,false);
}
inline UProceduralMeshComponent* attach(AStaticMeshActor* Pivot,const Art& Data,UMaterialInterface* Surface,bool Shadows=true){
 auto* Part=NewObject<UProceduralMeshComponent>(Pivot);
 Part->SetupAttachment(Pivot->GetRootComponent());
 Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Part->SetCastShadow(Shadows);
 Part->SetMaterial(0,Surface);
 upload(Part,Data);Part->RegisterComponent();return Part;
}
inline UProceduralMeshComponent* runner(UWorld* World,UMaterialInterface* Surface,AStaticMeshActor* Base,bool IsHero,
                   TArray<AStaticMeshActor*>& Gloves,TArray<AStaticMeshActor*>& Boots){
 Art Body;Body.face(!IsHero);auto* Torso=attach(Base,Body,Surface);
 for(double Side:{-1.,1.}){
  auto* Fist=joint(World,Base,{0,Side*52,-10});auto* Foot=joint(World,Base,{0,Side*21,-49});
  Art Glove,Boot;Glove.glove(Side);Boot.shoe();
  attach(Fist,Glove,Surface);attach(Foot,Boot,Surface);
  if(IsHero){Gloves.Add(Fist);Boots.Add(Foot);}
 }
 return Torso;
}
}
