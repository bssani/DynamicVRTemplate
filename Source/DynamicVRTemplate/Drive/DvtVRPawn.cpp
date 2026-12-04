#include "Drive/DvtVRPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Features/IModularFeatures.h"
#include "HeadMountedDisplayTypes.h"
#include "IHandTracker.h"
#include "OculusXRHandComponent.h"

ADvtVRPawn::ADvtVRPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("StageOrigin"));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    Camera->bLockToHmd = true;
    LeftTrackedHand = CreateDefaultSubobject<UOculusXRHandComponent>(TEXT("LeftTrackedHand"));
    RightTrackedHand = CreateDefaultSubobject<UOculusXRHandComponent>(TEXT("RightTrackedHand"));
    LeftTrackedHand->SkeletonType = EOculusXRHandType::HandLeft;
    LeftTrackedHand->MeshType = EOculusXRHandType::HandLeft;
    RightTrackedHand->SkeletonType = EOculusXRHandType::HandRight;
    RightTrackedHand->MeshType = EOculusXRHandType::HandRight;
    for (auto* Hand : {LeftTrackedHand.Get(), RightTrackedHand.Get()})
    {
        Hand->SetupAttachment(RootComponent);
        // Pawn owns visibility; Meta owns the hidden flag and bone pose (S8 D2).
        Hand->ConfidenceBehavior = EOculusXRConfidenceBehavior::None;
        Hand->bInitializePhysics = false;
        Hand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hand->SetVisibility(false, true);
    }
    SetActorEnableCollision(false);
}

void ADvtVRPawn::BeginPlay()
{
    Super::BeginPlay();
    // Place wrists after Meta updates the bone pose and scale (S8 D2).
    AddTickPrerequisiteComponent(LeftTrackedHand);
    AddTickPrerequisiteComponent(RightTrackedHand);
}

void ADvtVRPawn::ApplyHandSample(EControllerHand Hand, bool bTrackerValid, bool bTracked, const FTransform& WristTransform)
{
    bTrackingAvailable = bTrackerValid;
    const bool bVisible = bTrackerValid && bTracked;
    (Hand == EControllerHand::Left ? bLeftTracked : bRightTracked) = bVisible;
    auto* Visual = Hand == EControllerHand::Left ? LeftTrackedHand.Get() : RightTrackedHand.Get();
    if (bVisible)
    {
        Visual->SetWorldLocationAndRotation(WristTransform.GetLocation(),
            WristTransform.GetRotation() * TrackedHandRotationOffset.Quaternion());
    }
    Visual->SetVisibility(bVisible, true);
}

void ADvtVRPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const TArray<IHandTracker*> Trackers = IModularFeatures::Get().GetModularFeatureImplementations<IHandTracker>(IHandTracker::GetModularFeatureName());
    IHandTracker* Tracker = Trackers.IsEmpty() ? nullptr : Trackers[0];
    const bool bTrackerValid = Tracker && Tracker->IsHandTrackingStateValid();
    for (EControllerHand Hand : {EControllerHand::Left, EControllerHand::Right})
    {
        TArray<FVector> Positions;
        TArray<FQuat> Rotations;
        TArray<float> Radii;
        bool bTracked = false;
        const int32 Wrist = static_cast<int32>(EHandKeypoint::Wrist);
        bTracked = bTrackerValid && Tracker->GetAllKeypointStates(Hand, Positions, Rotations, Radii, bTracked)
            && bTracked && Positions.IsValidIndex(Wrist) && Rotations.IsValidIndex(Wrist);
        ApplyHandSample(Hand, bTrackerValid, bTracked,
            bTracked ? FTransform(Rotations[Wrist], Positions[Wrist]) : FTransform::Identity);
    }
}
