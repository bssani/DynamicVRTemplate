#pragma once

#include "CoreMinimal.h"

namespace DvtSun
{
    struct FAngles { float ElevationDeg = 0, AzimuthDeg = 0; };

    inline float WrapAzimuth(float Degrees)
    {
        const float Wrapped = FMath::Fmod(Degrees,360.f);
        return Wrapped < 0 ? Wrapped + 360.f : Wrapped;
    }

    inline FRotator ToRotation(float ElevationDeg, float AzimuthDeg)
    {
        // Light travels away from the sun, in world coordinates (S9 D1).
        return FRotator(-FMath::Clamp(ElevationDeg,0.f,90.f),WrapAzimuth(AzimuthDeg) + 180.0,0);
    }

    inline FAngles FromRotation(const FRotator& Rotation)
    {
        return {FMath::Clamp(static_cast<float>(-Rotation.Pitch),0.f,90.f),WrapAzimuth(static_cast<float>(Rotation.Yaw - 180.0))};
    }
}
