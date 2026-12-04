#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "Drive/DvtVRPawn.h"

struct FDvtTrackedHandTestAccess
{
    static void Sample(ADvtVRPawn* Pawn, EControllerHand Hand, bool Available, bool Tracked,
        const FTransform& Wrist = FTransform::Identity)
    {
        Pawn->ApplyHandSample(Hand, Available, Tracked, Wrist);
    }
};
#endif
