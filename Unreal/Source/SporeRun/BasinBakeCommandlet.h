#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "BasinBakeCommandlet.generated.h"

// Generate the atlas in the target engine, without storing version-specific binaries.
UCLASS()
class UBasinBakeCommandlet : public UCommandlet {
 GENERATED_BODY()
public:
 UBasinBakeCommandlet();
 virtual int32 Main(const FString& Params) override;
};
