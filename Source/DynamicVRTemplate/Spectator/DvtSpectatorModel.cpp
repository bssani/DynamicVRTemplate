#include "Spectator/DvtSpectatorModel.h"
#include "Cars/DvtCarSelection.h"
#include "Drive/DvtVehicle.h"

bool DvtSpectator::FLayout::Update(FIntPoint WindowSize, float EyeAspect, float MinPanelWidth)
{
    if (WindowSize.X <= 0 || WindowSize.Y <= 0) { return false; }
    EyeAspect = FMath::IsFinite(EyeAspect) ? FMath::Max(0.01f,EyeAspect) : 4.f/3;
    MinPanelWidth = FMath::IsFinite(MinPanelWidth) ? FMath::Max(0.01f,MinPanelWidth) : 0.37f;
    if (WindowSize == LastSize && EyeAspect == LastAspect && MinPanelWidth == LastPanelWidth) { return false; }
    LastSize = WindowSize; LastAspect = EyeAspect; LastPanelWidth = MinPanelWidth;
    const double Aspect = static_cast<double>(WindowSize.X)/WindowSize.Y;
    const double Panel = FMath::Min(static_cast<double>(MinPanelWidth),Aspect*0.99);
    const double Height = FMath::Min(1.0,(Aspect-Panel)/EyeAspect);
    const double Width = Height*EyeAspect/Aspect;
    // Panel first avoids clearing the eye on the second copy (S5 D3).
    Layout = FSpectatorScreenModeTexturePlusEyeLayout(FVector2D(0,(1-Height)/2),FVector2D(Width,(1+Height)/2),
        FVector2D(Width,0),FVector2D(1,1),false,true,false);
    PanelPixels = FIntPoint(FMath::Max(1,FMath::RoundToInt((1-Width)*WindowSize.X)),WindowSize.Y);
    DrawScale = WindowSize.Y/1080.f;
    return true;
}

AActor* DvtSpectator::FindSource(UWorld* World)
{
    AActor* Source = IDvtCarSelection::FindSingleSource(World);
    const auto* Selection = Cast<IDvtCarSelection>(Source);
    return Selection && Selection->GetCarCount() >= 1 && Selection->GetCarIndex() >= 0 ? Source : nullptr;
}

DvtSpectator::FPanel DvtSpectator::ReadPanel(const AActor& Source)
{
    FPanel Panel;
    const auto* Selection = CastChecked<IDvtCarSelection>(&Source);
    Panel.Car = Selection->GetCarName();
    if (Panel.Car.IsEmpty())
    {
        Panel.Car = FText::Format(NSLOCTEXT("DvtSpectator","CarFallback","Car {0}"),FText::AsNumber(Selection->GetCarIndex()+1));
    }
    const auto* Vehicle = Cast<ADvtVehicle>(&Source);
    Panel.bShowVariant = Vehicle && Vehicle->GetVariantCount() > 0;
    if (Panel.bShowVariant)
    {
        Panel.Variant = Vehicle->GetVariantName();
        if (Panel.Variant.IsEmpty())
        {
            Panel.Variant = FText::Format(NSLOCTEXT("DvtSpectator","VariantFallback","Variant {0}"),FText::AsNumber(Vehicle->GetVariantIndex()+1));
        }
    }
    return Panel;
}
