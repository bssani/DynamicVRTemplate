#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DvtCarBody.generated.h"

class UStaticMesh;
class UDvtVariantComponent;
class USceneComponent;

UCLASS()
class DYNAMICVRTEMPLATE_API ADvtCarBody : public AActor
{
    GENERATED_BODY()
public:
    ADvtCarBody();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars")
    FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars|Wheel")
    TObjectPtr<UStaticMesh> SteeringWheelMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars|Wheel")
    FTransform SteeringWheelMeshTransform;

    void PrepareForSelection();
    void ApplyVariant(int32 Index);
    void RestoreVisibility();
    int32 GetVariantCount() const { return Variants.Num(); }
    FText GetVariantName(int32 Index) const;

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UDvtVariantComponent>> Variants;
    struct FVisibility
    {
        TWeakObjectPtr<USceneComponent> Component;
        bool bVisible;
    };
    TArray<FVisibility> OriginalVisibility;
    bool bOriginalHidden = false;
};
