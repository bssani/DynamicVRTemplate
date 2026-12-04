#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/DvtTrackedHandTestAccess.h"
#include "OculusXRHandComponent.h"
#include "Engine/World.h"

namespace
{
    struct FHandWorld
    {
        UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
        ADvtVRPawn* Pawn = World->SpawnActor<ADvtVRPawn>();
        ~FHandWorld() { World->DestroyWorld(false); }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtHandUnavailable, "DynamicVRTemplate.S8.E1.Unavailable", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtHandUnavailable::RunTest(const FString&)
{
    FHandWorld F;
    TestFalse(TEXT("No initial sample"), F.Pawn->IsHandTrackingAvailable());
    TestFalse(TEXT("Left starts hidden"), F.Pawn->LeftTrackedHand->GetVisibleFlag());
    TestFalse(TEXT("Right starts hidden"), F.Pawn->RightTrackedHand->GetVisibleFlag());
    for (EControllerHand Hand : {EControllerHand::Left, EControllerHand::Right})
    {
        FDvtTrackedHandTestAccess::Sample(F.Pawn, Hand, true, true);
        // Invalid tracker must override a stale tracked flag (S8 E1).
        FDvtTrackedHandTestAccess::Sample(F.Pawn, Hand, false, true);
        TestFalse(TEXT("Invalid tracker is unavailable"), F.Pawn->IsHandTrackingAvailable());
        TestFalse(TEXT("Invalid tracker clears tracked sample"), F.Pawn->IsHandTracked(Hand));
    }
    TestFalse(TEXT("Left hidden without tracker"), F.Pawn->LeftTrackedHand->GetVisibleFlag());
    TestFalse(TEXT("Right hidden without tracker"), F.Pawn->RightTrackedHand->GetVisibleFlag());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtHandWrist, "DynamicVRTemplate.S8.E2.WristWorldTransform", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtHandWrist::RunTest(const FString&)
{
    FHandWorld F;
    F.Pawn->SetActorLocationAndRotation(FVector(300, -200, 100), FRotator(0, 40, 0));
    F.Pawn->TrackedHandRotationOffset = FRotator(90, 0, 0);
    F.Pawn->LeftTrackedHand->SetRelativeScale3D(FVector(1.2));
    F.Pawn->LeftTrackedHand->SetHiddenInGame(true);
    const FTransform Wrist(FRotator(0, 90, 0), FVector(10, 20, 30));
    FDvtTrackedHandTestAccess::Sample(F.Pawn, EControllerHand::Left, true, true, Wrist);
    FDvtTrackedHandTestAccess::Sample(F.Pawn, EControllerHand::Right, true, false);
    TestTrue(TEXT("Left tracked and visible"), F.Pawn->IsHandTracked(EControllerHand::Left) && F.Pawn->LeftTrackedHand->GetVisibleFlag());
    TestTrue(TEXT("World wrist ignores pawn offset"), F.Pawn->LeftTrackedHand->GetComponentLocation().Equals(FVector(10, 20, 30)));
    TestTrue(TEXT("Offset follows wrist rotation"), F.Pawn->LeftTrackedHand->GetComponentQuat().Equals(FRotator(90, 90, 0).Quaternion()));
    TestTrue(TEXT("Meta scale preserved"), F.Pawn->LeftTrackedHand->GetRelativeScale3D().Equals(FVector(1.2)));
    TestTrue(TEXT("Meta hidden flag preserved"), F.Pawn->LeftTrackedHand->bHiddenInGame);
    TestFalse(TEXT("Right untracked and hidden"), F.Pawn->IsHandTracked(EControllerHand::Right) || F.Pawn->RightTrackedHand->GetVisibleFlag());
    TestTrue(TEXT("Tracker remains available"), F.Pawn->IsHandTrackingAvailable());
    TestTrue(TEXT("Hands remain under Stage origin"), F.Pawn->LeftTrackedHand->GetAttachParent() == F.Pawn->GetRootComponent()
        && F.Pawn->RightTrackedHand->GetAttachParent() == F.Pawn->GetRootComponent());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtHandLoss, "DynamicVRTemplate.S8.E3.LossAndRecovery", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtHandLoss::RunTest(const FString&)
{
    FHandWorld F;
    FDvtTrackedHandTestAccess::Sample(F.Pawn, EControllerHand::Left, true, true);
    FDvtTrackedHandTestAccess::Sample(F.Pawn, EControllerHand::Right, true, true);
    FDvtTrackedHandTestAccess::Sample(F.Pawn, EControllerHand::Left, true, false);
    TestFalse(TEXT("Lost left hand hidden immediately"), F.Pawn->LeftTrackedHand->GetVisibleFlag());
    TestFalse(TEXT("Lost sample cached"), F.Pawn->IsHandTracked(EControllerHand::Left));
    TestTrue(TEXT("Right hand stays tracked and visible"), F.Pawn->IsHandTracked(EControllerHand::Right) && F.Pawn->RightTrackedHand->GetVisibleFlag());
    FDvtTrackedHandTestAccess::Sample(F.Pawn, EControllerHand::Left, true, true, FTransform(FVector(50, 60, 70)));
    TestTrue(TEXT("Recovered left hand visible"), F.Pawn->LeftTrackedHand->GetVisibleFlag());
    TestTrue(TEXT("Recovery uses new wrist location"), F.Pawn->LeftTrackedHand->GetComponentLocation().Equals(FVector(50, 60, 70)));
    return true;
}
#endif
