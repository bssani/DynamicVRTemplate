#pragma once

#include "VRCalAlignmentComponent.h"
#include "DvtAlignmentComponent.generated.h"

UENUM()
enum class EDvtAlignmentMode : uint8 { Dynamic, Static };

UCLASS()
class DYNAMICVRTEMPLATE_API UDvtAlignmentComponent : public UVRCalAlignmentComponent
{
    GENERATED_BODY()

public:
    EDvtAlignmentMode GetMode() const { return Mode; }
    virtual FString CalibrationDirectory() const override;

protected:
    virtual void BeginPlay() override;

private:
    friend class ADvtStaticCarSet;
    friend struct FDvtAlignmentTestAccess;

    UPROPERTY(VisibleAnywhere, Category="Alignment")
    EDvtAlignmentMode Mode = EDvtAlignmentMode::Dynamic;

    FString ModeDirectory(const FString& Root) const;
    FString LegacyWarning(const FString& Root) const;
};
