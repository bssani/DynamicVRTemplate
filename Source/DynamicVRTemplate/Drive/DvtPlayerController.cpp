#include "Drive/DvtPlayerController.h"
#include "Drive/DvtSunLogic.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Drive/DvtResetPoint.h"
#include "Drive/DvtVehicle.h"
#include "Drive/DvtVRPawn.h"
#include "Cars/DvtStaticCarSet.h"
#include "Calibration/DvtCalibrationLogic.h"
#include "VRCalAlignmentComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"

DEFINE_LOG_CATEGORY_STATIC(LogDvtDrive, Log, All);

ADvtPlayerController::ADvtPlayerController()
{
    PrimaryActorTick.bCanEverTick = true;
}

ADvtVehicle* ADvtPlayerController::GetDriveVehicle() const { return Vehicle.Get(); }
IDvtCarSelection* ADvtPlayerController::GetCarSelection() const
{
    if (IsValid(Vehicle)) { return Vehicle.Get(); }
    return IsValid(StaticCarSet) ? StaticCarSet.Get() : nullptr;
}

UVRCalAlignmentComponent* ADvtPlayerController::GetAlignment() const
{
    if (IsValid(Vehicle)) { return Vehicle->Alignment; }
    return IsValid(StaticCarSet) ? StaticCarSet->Alignment.Get() : nullptr;
}

FDvtCommandDecision ADvtPlayerController::CanResetVehicle() const
{
    return IsValid(Vehicle) ? ResetSequence.CanRequest() : FDvtCommandDecision{false, TEXT("No drive vehicle")};
}

void ADvtPlayerController::BeginPlay()
{
    Super::BeginPlay();
    FindSun();
    AActor* Source = IDvtCarSelection::FindSingleSource(GetWorld());
    if (!Source)
    {
        UE_LOG(LogDvtDrive, Error, TEXT("Expected exactly one drive vehicle or static car set. Car mode disabled."));
        return;
    }
    Vehicle = Cast<ADvtVehicle>(Source);
    StaticCarSet = Cast<ADvtStaticCarSet>(Source);
    AttachVRPawn();
    if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
    {
        if (auto* Inputs = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(); Inputs && DriveMappingContext)
        {
            Inputs->AddMappingContext(DriveMappingContext, 0);
        }
    }
}

void ADvtPlayerController::FindSun()
{
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        if (!Sun.IsValid()) { Sun = *It; }
        const auto* Component = Cast<UDirectionalLightComponent>(It->GetLightComponent());
        if (Component && Component->bAtmosphereSunLight && Component->AtmosphereSunLightIndex == 0)
        {
            Sun = *It;
            break;
        }
    }
    if (Sun.IsValid()) { LevelSunRotation = Sun->GetActorRotation(); }
}

FDvtCommandDecision ADvtPlayerController::CanControlSun() const
{
    if (!Sun.IsValid()) { return {false,TEXT("No sun in this level")}; }
    const auto* Component = Sun->GetLightComponent();
    return IsValid(Component) && Component->Mobility == EComponentMobility::Movable
        ? FDvtCommandDecision{} : FDvtCommandDecision{false,TEXT("Sun light is not movable")};
}

bool ADvtPlayerController::HasControllableSun() const { return CanControlSun().bAccepted; }

bool ADvtPlayerController::AcceptSunCommand()
{
    const auto Decision = CanControlSun();
    if (!Decision && !bLoggedUnavailableSun)
    {
        UE_LOG(LogDvtDrive,Log,TEXT("%s"),*Decision.Reason);
        bLoggedUnavailableSun = true;
    }
    return Decision.bAccepted;
}

void ADvtPlayerController::SetSunAngles(float ElevationDeg, float AzimuthDeg)
{
    if (AcceptSunCommand()) { Sun->SetActorRotation(DvtSun::ToRotation(ElevationDeg,AzimuthDeg)); }
}

void ADvtPlayerController::ResetSun()
{
    if (AcceptSunCommand()) { Sun->SetActorRotation(LevelSunRotation); }
}

void ADvtPlayerController::GetSunAngles(float& ElevationDeg, float& AzimuthDeg) const
{
    const auto Angles = Sun.IsValid() ? DvtSun::FromRotation(Sun->GetActorRotation()) : DvtSun::FAngles{};
    ElevationDeg = Angles.ElevationDeg;
    AzimuthDeg = Angles.AzimuthDeg;
}

void ADvtPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    AttachVRPawn();
}

void ADvtPlayerController::AttachVRPawn()
{
    USceneComponent* DriverOrigin = IsValid(Vehicle) ? Vehicle->DriverOrigin.Get()
        : IsValid(StaticCarSet) ? StaticCarSet->DriverOrigin.Get() : nullptr;
    if (DriverOrigin && GetPawn() && DvtCalibration::ShouldAttachToDriver(GetPawn()->GetAttachParentActor(), DriverOrigin->GetOwner()))
    {
        // Preserve the kit's relative transform in either startup order (S4 D3).
        GetPawn()->AttachToComponent(DriverOrigin, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    }
}

void ADvtPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (auto* Inputs = Cast<UEnhancedInputComponent>(InputComponent))
    {
        if (SteerAction)
        {
            Inputs->BindAction(SteerAction, ETriggerEvent::Triggered, this, &ADvtPlayerController::Steer);
            Inputs->BindAction(SteerAction, ETriggerEvent::Completed, this, &ADvtPlayerController::SteerCompleted);
        }
        if (ThrottleAction)
        {
            Inputs->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &ADvtPlayerController::Throttle);
            Inputs->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &ADvtPlayerController::ThrottleCompleted);
        }
        if (BrakeAction)
        {
            Inputs->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &ADvtPlayerController::Brake);
            Inputs->BindAction(BrakeAction, ETriggerEvent::Completed, this, &ADvtPlayerController::BrakeCompleted);
        }
        if (ResetAction) { Inputs->BindAction(ResetAction, ETriggerEvent::Started, this, &ADvtPlayerController::ResetVehicle); }
        if (ReapplyAlignmentAction) { Inputs->BindAction(ReapplyAlignmentAction, ETriggerEvent::Started, this, &ADvtPlayerController::ReapplyAlignment); }
        if (PreviousCarAction) { Inputs->BindAction(PreviousCarAction, ETriggerEvent::Started, this, &ADvtPlayerController::PreviousCar); }
        if (NextCarAction) { Inputs->BindAction(NextCarAction, ETriggerEvent::Started, this, &ADvtPlayerController::NextCar); }
        if (PreviousVariantAction) { Inputs->BindAction(PreviousVariantAction, ETriggerEvent::Started, this, &ADvtPlayerController::PreviousVariant); }
        if (NextVariantAction) { Inputs->BindAction(NextVariantAction, ETriggerEvent::Started, this, &ADvtPlayerController::NextVariant); }
    }
}

void ADvtPlayerController::Steer(const FInputActionValue& Value)
{
    if (IsValid(Vehicle)) { Vehicle->ApplySteering(DvtDrive::Steering(Value.Get<float>())); }
}

void ADvtPlayerController::ReapplyAlignment()
{
    auto* Alignment = GetAlignment();
    if (!IsValid(Alignment)) { return; }
    bool bRequested;
#if WITH_DEV_AUTOMATION_TESTS
    if (ReapplyForTest) { bRequested = ReapplyForTest(Alignment); }
    else
#endif
    { bRequested = Alignment->RequestReapply(); }
    if (!bRequested)
    {
        UE_LOG(LogDvtDrive, Log, TEXT("Alignment reapply deferred while finding an anchor."));
    }
}

void ADvtPlayerController::Throttle(const FInputActionValue& Value)
{
    if (IsValid(Vehicle)) { Vehicle->ApplyThrottle(Value.Get<float>()); }
}

void ADvtPlayerController::Brake(const FInputActionValue& Value)
{
    if (IsValid(Vehicle)) { Vehicle->ApplyBrake(Value.Get<float>()); }
}

void ADvtPlayerController::SteerCompleted(const FInputActionValue&) { Steer(FInputActionValue(0.f)); }
void ADvtPlayerController::ThrottleCompleted(const FInputActionValue&) { Throttle(FInputActionValue(0.f)); }
void ADvtPlayerController::BrakeCompleted(const FInputActionValue&) { Brake(FInputActionValue(0.f)); }

void ADvtPlayerController::PreviousCar() { if (auto* Selection = GetCarSelection()) { Selection->PreviousCar(); } }
void ADvtPlayerController::SelectCar(int32 Index) { if (auto* Selection = GetCarSelection()) { Selection->SelectCar(Index); } }
void ADvtPlayerController::SelectVariant(int32 Index) { if (auto* Selection = GetCarSelection()) { Selection->SelectVariant(Index); } }
void ADvtPlayerController::NextCar() { if (auto* Selection = GetCarSelection()) { Selection->NextCar(); } }
void ADvtPlayerController::PreviousVariant() { if (auto* Selection = GetCarSelection()) { Selection->PreviousVariant(); } }
void ADvtPlayerController::NextVariant() { if (auto* Selection = GetCarSelection()) { Selection->NextVariant(); } }
void ADvtPlayerController::Park() { if (IsValid(Vehicle)) { Vehicle->SetParked(true); } }
void ADvtPlayerController::Drive() { if (IsValid(Vehicle)) { Vehicle->SetParked(false); } }

void ADvtPlayerController::ResetVehicle()
{
    if (!IsValid(Vehicle) || !ResetSequence.Request(ResetFadeOutSeconds, ResetFadeInSeconds)) { return; }
    TArray<FTransform> Points;
    for (TActorIterator<ADvtResetPoint> It(GetWorld()); It; ++It) { Points.Add(It->GetActorTransform()); }
    PendingResetTarget = DvtDrive::ResetTarget(Vehicle->GetActorLocation(), Points, Vehicle->GetStartTransform(), ResetLiftCm);
    if (PlayerCameraManager)
    {
        PlayerCameraManager->StartCameraFade(0, 1, FMath::Max(0.f, ResetFadeOutSeconds), FLinearColor::Black, false, true);
    }
    AdvanceReset(0);
}

void ADvtPlayerController::AdvanceReset(float DeltaSeconds)
{
    if (ResetSequence.Advance(DeltaSeconds))
    {
        if (IsValid(Vehicle)) { Vehicle->TeleportForReset(PendingResetTarget); }
        if (PlayerCameraManager)
        {
            PlayerCameraManager->StartCameraFade(1, 0, FMath::Max(0.f, ResetFadeInSeconds), FLinearColor::Black, false, false);
        }
    }
}

void ADvtPlayerController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AdvanceReset(DeltaSeconds);
}
