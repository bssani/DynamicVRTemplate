#include "Calibration/DvtAlignmentComponent.h"

#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogDvtAlignment, Log, All);

FString UDvtAlignmentComponent::ModeDirectory(const FString& Root) const
{
    return FPaths::Combine(Root, Mode == EDvtAlignmentMode::Static ? TEXT("Static") : TEXT("Dynamic"));
}

FString UDvtAlignmentComponent::CalibrationDirectory() const
{
    return ModeDirectory(Super::CalibrationDirectory());
}

FString UDvtAlignmentComponent::LegacyWarning(const FString& Root) const
{
    if (!Bucks.IsEmpty()) { return {}; }

    const FString LegacyPath = FPaths::Combine(Root, TEXT("Alignment.json"));
    const FString CurrentPath = FPaths::Combine(ModeDirectory(Root), TEXT("Alignment.json"));
    if (!FPaths::FileExists(LegacyPath) || FPaths::FileExists(CurrentPath)) { return {}; }

    const FString DynamicPath = FPaths::Combine(Root, TEXT("Dynamic"), TEXT("Alignment.json"));
    return FString::Printf(TEXT("Legacy alignment found at %s. Move it to %s if it was measured for driving, or recalibrate in the mode's calibration level."),
        *LegacyPath, *DynamicPath);
}

void UDvtAlignmentComponent::BeginPlay()
{
    const FString Warning = LegacyWarning(Super::CalibrationDirectory());
    if (!Warning.IsEmpty()) { UE_LOG(LogDvtAlignment, Warning, TEXT("%s"), *Warning); }
    Super::BeginPlay();
}
