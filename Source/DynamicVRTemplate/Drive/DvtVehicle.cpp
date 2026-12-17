#include "Drive/DvtVehicle.h"
#include "Drive/DvtDriveLogic.h"
#include "Cars/DvtCarBody.h"
#include "ChaosVehicleMovementComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Calibration/DvtAlignmentComponent.h"
#include "VRCalAlignPointComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDvtSelection, Log, All);

ADvtVehicle::ADvtVehicle()
{
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;
    GetVehicleMovementComponent()->SetRequiresControllerForInputs(false);
    Alignment = CreateDefaultSubobject<UDvtAlignmentComponent>(TEXT("Alignment"));
    AlignPoint1 = CreateDefaultSubobject<UVRCalAlignPointComponent>(TEXT("AlignPoint1"));
    AlignPoint2 = CreateDefaultSubobject<UVRCalAlignPointComponent>(TEXT("AlignPoint2"));
    AlignPoint3 = CreateDefaultSubobject<UVRCalAlignPointComponent>(TEXT("AlignPoint3"));
    AlignPoint4 = CreateDefaultSubobject<UVRCalAlignPointComponent>(TEXT("AlignPoint4"));
    int32 Order = 1;
    for (auto* Point : {AlignPoint1.Get(), AlignPoint2.Get(), AlignPoint3.Get(), AlignPoint4.Get()})
    {
        Point->SetupAttachment(GetRootComponent());
        Point->Order = Order++;
    }
    DriverOrigin = CreateDefaultSubobject<USceneComponent>(TEXT("DriverOrigin"));
    DriverOrigin->SetupAttachment(GetMesh());
    SteeringWheelPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SteeringWheelPivot"));
    SteeringWheelPivot->SetupAttachment(GetMesh());
    SteeringWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SteeringWheelMesh"));
    SteeringWheelMesh->SetupAttachment(SteeringWheelPivot);
    SteeringWheelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADvtVehicle::BeginPlay()
{
    Super::BeginPlay();
    StartTransform = GetActorTransform();
    InitialWheelRotation = SteeringWheelPivot->GetRelativeRotation().Quaternion();
    ApplyParkedState(bParked);
    InitializeCars();
}

void ADvtVehicle::InitializeCars()
{
    TArray<TObjectPtr<ADvtCarBody>> ValidCars;
    for (ADvtCarBody* Car : Cars)
    {
        if (!IsValid(Car)) { UE_LOG(LogDvtSelection, Warning, TEXT("Removed null car entry.")); }
        else if (ValidCars.Contains(Car)) { UE_LOG(LogDvtSelection, Warning, TEXT("Removed duplicate car entry: %s."), *Car->GetName()); }
        else { ValidCars.Add(Car); }
    }
    Cars = MoveTemp(ValidCars);
    TArray<int32> Counts;
    for (ADvtCarBody* Car : Cars)
    {
        Car->PrepareForSelection();
        Counts.Add(Car->GetVariantCount());
    }
    Selection.Initialize(Counts, InitialCar);
    if (Cars.IsEmpty()) { UE_LOG(LogDvtSelection, Warning, TEXT("No cars configured; keeping the sample chassis.")); }
    else
    {
        if (bHideChassisWhenCarsExist)
        {
            TInlineComponentArray<UPrimitiveComponent*> Components(this);
            for (UPrimitiveComponent* Component : Components)
            {
                if (Component == SteeringWheelPivot || Component->IsAttachedTo(SteeringWheelPivot)) { continue; }
                OriginalBodyVisibility.Add({Component, bool(Component->bHiddenInGame)});
                // Keep the wheel independent of the shared chassis (S3 D8).
                Component->SetHiddenInGame(true);
            }
        }
        ApplySelection(true, false);
    }
}

void ADvtVehicle::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (ADvtCarBody* Car : Cars) { if (IsValid(Car)) { Car->RestoreVisibility(); } }
    for (const FBodyVisibility& Saved : OriginalBodyVisibility)
    {
        if (Saved.Component.IsValid()) { Saved.Component->SetHiddenInGame(Saved.bHiddenInGame); }
    }
    OriginalBodyVisibility.Reset();
    Super::EndPlay(EndPlayReason);
}

ADvtCarBody* ADvtVehicle::GetSelectedCar() const
{
    return Cars.IsValidIndex(Selection.CarIndex) && IsValid(Cars[Selection.CarIndex]) ? Cars[Selection.CarIndex].Get() : nullptr;
}

FText ADvtVehicle::GetCarName() const
{
    const ADvtCarBody* Car = GetSelectedCar();
    return Car ? Car->DisplayName : FText::GetEmpty();
}

FText ADvtVehicle::GetVariantName() const
{
    const ADvtCarBody* Car = GetSelectedCar();
    return Car ? Car->GetVariantName(Selection.VariantIndex) : FText::GetEmpty();
}

double ADvtVehicle::ReadSwitchTimeSeconds() const { return GetWorld()->GetTimeSeconds(); }

FText ADvtVehicle::GetCarNameAt(int32 Index) const
{
    return Cars.IsValidIndex(Index) && IsValid(Cars[Index]) ? Cars[Index]->DisplayName : FText::GetEmpty();
}

FText ADvtVehicle::GetVariantNameAt(int32 Index) const
{
    const ADvtCarBody* Car = GetSelectedCar();
    return Car ? Car->GetVariantName(Index) : FText::GetEmpty();
}

void ADvtVehicle::ApplySelection(bool bCarChanged, bool bNotify)
{
    ADvtCarBody* Selected = GetSelectedCar();
    if (!Selected) { return; }
    if (bCarChanged)
    {
        for (ADvtCarBody* Car : Cars) { if (IsValid(Car)) { Car->SetActorHiddenInGame(Car != Selected); } }
        SteeringWheelMesh->SetStaticMesh(Selected->SteeringWheelMesh);
        SteeringWheelMesh->SetRelativeTransform(Selected->SteeringWheelMeshTransform);
        SteeringWheelMesh->SetVisibility(Selected->SteeringWheelMesh != nullptr);
    }
    Selected->ApplyVariant(Selection.VariantIndex);
    if (bNotify)
    {
        UE_LOG(LogDvtSelection, Log, TEXT("Selected car %d, variant %d."), Selection.CarIndex, Selection.VariantIndex);
        OnSelectionChanged.Broadcast(Selection.CarIndex, Selection.VariantIndex);
    }
}

void ADvtVehicle::SelectCar(int32 Index)
{
    if (Cars.IsEmpty()) { return; }
    if (!Cars.IsValidIndex(Index))
    {
        UE_LOG(LogDvtSelection, Warning, TEXT("Invalid car index %d (count %d)."), Index, Cars.Num());
        return;
    }
    if (Selection.SelectCar(Index, ReadSwitchTimeSeconds())) { ApplySelection(true, true); }
}

void ADvtVehicle::SelectVariant(int32 Index)
{
    if (Cars.IsEmpty()) { return; }
    if (Index < 0 || Index >= GetVariantCount())
    {
        UE_LOG(LogDvtSelection, Warning, TEXT("Invalid variant index %d (count %d)."), Index, GetVariantCount());
        return;
    }
    if (Selection.SelectVariant(Index, ReadSwitchTimeSeconds())) { ApplySelection(false, true); }
}

void ADvtVehicle::StepCar(int32 Direction)
{
    if (Selection.StepCar(Direction, ReadSwitchTimeSeconds(), SwitchCooldownSeconds)) { ApplySelection(true, true); }
}

void ADvtVehicle::StepVariant(int32 Direction)
{
    if (Selection.StepVariant(Direction, ReadSwitchTimeSeconds(), SwitchCooldownSeconds)) { ApplySelection(false, true); }
}

void ADvtVehicle::NextCar() { StepCar(1); }
void ADvtVehicle::PreviousCar() { StepCar(-1); }
void ADvtVehicle::NextVariant() { StepVariant(1); }
void ADvtVehicle::PreviousVariant() { StepVariant(-1); }

void ADvtVehicle::ApplySteering(float Value)
{
    Value = DvtDrive::Steering(Value);
    GetVehicleMovementComponent()->SetSteeringInput(Value);
    FVector Axis = FVector::ForwardVector;
    if (SteeringSpinAxis == EAxis::Y) { Axis = FVector::RightVector; }
    else if (SteeringSpinAxis == EAxis::Z) { Axis = FVector::UpVector; }
    SteeringWheelPivot->SetRelativeRotation(InitialWheelRotation * FQuat(Axis,
        FMath::DegreesToRadians(DvtDrive::WheelAngle(Value, SteeringLockToLockDegrees))));
}

void ADvtVehicle::ApplyThrottle(float Value)
{
    if (!IsParked()) { GetVehicleMovementComponent()->SetThrottleInput(DvtDrive::Pedal(Value)); }
}

void ADvtVehicle::ApplyBrake(float Value)
{
    if (!IsParked()) { GetVehicleMovementComponent()->SetBrakeInput(DvtDrive::Pedal(Value)); }
}

FDvtCommandDecision ADvtVehicle::CanPark() const
{
    if (IsParked()) { return {false, TEXT("Current")}; }
    if (!DvtDrive::CanParkAtSpeed(GetVehicleMovementComponent()->GetForwardSpeed(), ParkMaxSpeedKmh))
    {
        return {false, TEXT("Stop the car first")};
    }
    return {};
}

FDvtCommandDecision ADvtVehicle::CanDrive() const
{
    return IsParked() ? FDvtCommandDecision{} : FDvtCommandDecision{false, TEXT("Current")};
}

void ADvtVehicle::SetParked(bool bInParked)
{
    if (bInParked ? CanPark() : CanDrive()) { ApplyParkedState(bInParked); }
}

void ADvtVehicle::ApplyParkedState(bool bInParked)
{
    auto* Movement = GetVehicleMovementComponent();
    // Clear held pedals until the next input event (S10 D1, D4).
    Movement->SetThrottleInput(0.f);
    Movement->SetBrakeInput(0.f);
    Movement->SetParked(bInParked);
    bParked = bInParked;
}

void ADvtVehicle::TeleportForReset(const FTransform& Target)
{
    SetActorLocationAndRotation(Target.GetLocation(), Target.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
    GetMesh()->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
    GetMesh()->SetAllPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
    GetVehicleMovementComponent()->ResetVehicle();
    ApplySteering(0);
}
