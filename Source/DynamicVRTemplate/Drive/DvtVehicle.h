#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "Cars/DvtCarSelection.h"
#include "Cars/DvtSelectionLogic.h"
#include "DvtVehicle.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class ADvtCarBody;
class UPrimitiveComponent;
class UVRCalAlignmentComponent;
class UVRCalAlignPointComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDvtSelectionChanged, int32, CarIndex, int32, VariantIndex);

UCLASS()
class DYNAMICVRTEMPLATE_API ADvtVehicle : public AWheeledVehiclePawn, public IDvtCarSelection
{
    GENERATED_BODY()
public:
    ADvtVehicle();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alignment")
    TObjectPtr<UVRCalAlignmentComponent> Alignment;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alignment")
    TObjectPtr<UVRCalAlignPointComponent> AlignPoint1;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alignment")
    TObjectPtr<UVRCalAlignPointComponent> AlignPoint2;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alignment")
    TObjectPtr<UVRCalAlignPointComponent> AlignPoint3;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alignment")
    TObjectPtr<UVRCalAlignPointComponent> AlignPoint4;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    void ApplySteering(float Value);
    void ApplyThrottle(float Value);
    void ApplyBrake(float Value);
    void TeleportForReset(const FTransform& Target);
    void SetParked(bool bInParked);
    bool IsParked() const { return bParked; }
    FDvtCommandDecision CanPark() const;
    FDvtCommandDecision CanDrive() const;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Cars")
    TArray<TObjectPtr<ADvtCarBody>> Cars;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars")
    int32 InitialCar = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars", meta=(Units="s", ClampMin="0"))
    float SwitchCooldownSeconds = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cars")
    bool bHideChassisWhenCarsExist = true;
    UPROPERTY(BlueprintAssignable, Category="Cars")
    FDvtSelectionChanged OnSelectionChanged;

    UFUNCTION(BlueprintCallable, Category="Cars")
    virtual void SelectCar(int32 Index) override;
    UFUNCTION(BlueprintCallable, Category="Cars")
    virtual void NextCar() override;
    UFUNCTION(BlueprintCallable, Category="Cars")
    virtual void PreviousCar() override;
    UFUNCTION(BlueprintCallable, Category="Cars")
    virtual void SelectVariant(int32 Index) override;
    UFUNCTION(BlueprintCallable, Category="Cars")
    virtual void NextVariant() override;
    UFUNCTION(BlueprintCallable, Category="Cars")
    virtual void PreviousVariant() override;
    UFUNCTION(BlueprintPure, Category="Cars")
    virtual int32 GetCarIndex() const override { return Selection.CarIndex; }
    UFUNCTION(BlueprintPure, Category="Cars")
    virtual int32 GetCarCount() const override { return Cars.Num(); }
    UFUNCTION(BlueprintPure, Category="Cars")
    virtual FText GetCarName() const override;
    UFUNCTION(BlueprintPure, Category="Cars")
    virtual int32 GetVariantIndex() const override { return Selection.VariantIndex; }
    UFUNCTION(BlueprintPure, Category="Cars")
    virtual int32 GetVariantCount() const override { return Selection.VariantCount(); }
    UFUNCTION(BlueprintPure, Category="Cars")
    virtual FText GetVariantName() const override;

    virtual FDvtCommandDecision CanSelectCar(int32 Index) const override { return Selection.CanSelectCar(Index); }
    virtual FDvtCommandDecision CanSelectVariant(int32 Index) const override { return Selection.CanSelectVariant(Index); }
    virtual FDvtCommandDecision CanStepCar() const override { return Selection.CanStepCar(ReadSwitchTimeSeconds(), SwitchCooldownSeconds); }
    virtual FDvtCommandDecision CanStepVariant() const override { return Selection.CanStepVariant(ReadSwitchTimeSeconds(), SwitchCooldownSeconds); }
    virtual FText GetCarNameAt(int32 Index) const override;
    virtual FText GetVariantNameAt(int32 Index) const override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Drive")
    TObjectPtr<USceneComponent> DriverOrigin;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Drive")
    TObjectPtr<USceneComponent> SteeringWheelPivot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Drive")
    TObjectPtr<UStaticMeshComponent> SteeringWheelMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Drive", meta=(Units="deg", ClampMin="0"))
    float SteeringLockToLockDegrees = 900;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Drive")
    TEnumAsByte<EAxis::Type> SteeringSpinAxis = EAxis::X;
    UPROPERTY(EditAnywhere, Category="Drive", meta=(Units="km/h", ClampMin="0"))
    float ParkMaxSpeedKmh = 5.f;

    const FTransform& GetStartTransform() const { return StartTransform; }

private:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drive", meta=(AllowPrivateAccess="true"))
    bool bParked = false;

    void ApplyParkedState(bool bInParked);
    void InitializeCars();
    void ApplySelection(bool bCarChanged, bool bNotify);
    void StepCar(int32 Direction);
    void StepVariant(int32 Direction);
    double ReadSwitchTimeSeconds() const;
    ADvtCarBody* GetSelectedCar() const;
    DvtSelection::FSelection Selection;
    struct FBodyVisibility
    {
        TWeakObjectPtr<UPrimitiveComponent> Component;
        bool bHiddenInGame;
    };
    TArray<FBodyVisibility> OriginalBodyVisibility;
    FTransform StartTransform;
    FQuat InitialWheelRotation = FQuat::Identity;
};
