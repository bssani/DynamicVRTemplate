#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "DvtVRPawn.generated.h"

class UCameraComponent;
class UOculusXRHandComponent;

UCLASS()
class DYNAMICVRTEMPLATE_API ADvtVRPawn : public APawn
{
    GENERATED_BODY()
public:
    ADvtVRPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR")
    TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR")
    TObjectPtr<UOculusXRHandComponent> LeftTrackedHand;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR")
    TObjectPtr<UOculusXRHandComponent> RightTrackedHand;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VR|Hands", meta=(Units="deg"))
    FRotator TrackedHandRotationOffset = FRotator::ZeroRotator;

    bool IsHandTracked(EControllerHand Hand) const { return Hand == EControllerHand::Left ? bLeftTracked : bRightTracked; }
    bool IsHandTrackingAvailable() const { return bTrackingAvailable; }

private:
    friend struct FDvtTrackedHandTestAccess;
    void ApplyHandSample(EControllerHand Hand, bool bTrackerValid, bool bTracked, const FTransform& WristTransform);
    bool bTrackingAvailable = false, bLeftTracked = false, bRightTracked = false;
};
