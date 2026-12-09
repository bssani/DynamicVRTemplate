#pragma once

#include "CoreMinimal.h"
#include "HeadMountedDisplayTypes.h"

class AActor;
class UWorld;

namespace DvtSpectator
{
    struct FLayout
    {
        FSpectatorScreenModeTexturePlusEyeLayout Layout;
        FIntPoint PanelPixels = FIntPoint::ZeroValue;
        float DrawScale = 1;
        bool Update(FIntPoint WindowSize, float EyeAspect, float MinPanelWidth);
        FVector2D DesignSize() const { return FVector2D(PanelPixels)/DrawScale; }
    private:
        FIntPoint LastSize = FIntPoint::ZeroValue;
        float LastAspect = 0, LastPanelWidth = 0;
    };

    struct FPanel
    {
        FText Car, Variant;
        bool bShowVariant = false;
    };

    AActor* FindSource(UWorld* World);
    FPanel ReadPanel(const AActor& Source);
}
