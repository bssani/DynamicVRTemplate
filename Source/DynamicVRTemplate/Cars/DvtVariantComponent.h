#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "DvtVariantComponent.generated.h"

UCLASS(ClassGroup=(Cars), meta=(BlueprintSpawnableComponent))
class DYNAMICVRTEMPLATE_API UDvtVariantComponent : public USceneComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars")
    FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars")
    int32 SortOrder = 0;
};
