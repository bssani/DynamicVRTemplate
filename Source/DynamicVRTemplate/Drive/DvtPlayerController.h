#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Drive/DvtDriveLogic.h"
#include "DvtPlayerController.generated.h"

class ADvtVehicle;
class ADvtStaticCarSet;
class ADirectionalLight;
class IDvtCarSelection;
class UInputAction;
class UInputMappingContext;
class UVRCalAlignmentComponent;
struct FInputActionValue;

UCLASS()
class DYNAMICVRTEMPLATE_API ADvtPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    ADvtPlayerController();
    virtual void BeginPlay() override;
    virtual void OnPossess(APawn* InPawn) override;
    virtual void SetupInputComponent() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Drive")
    void ResetVehicle();
    UFUNCTION(BlueprintCallable, Category="Drive")
    void Park();
    UFUNCTION(BlueprintCallable, Category="Drive")
    void Drive();

    UFUNCTION(BlueprintCallable, Category="Alignment")
    void ReapplyAlignment();

    UFUNCTION(BlueprintCallable, Category="Cars")
    void PreviousCar();
    UFUNCTION(BlueprintCallable, Category="Cars")
    void NextCar();
    UFUNCTION(BlueprintCallable, Category="Cars")
    void PreviousVariant();
    UFUNCTION(BlueprintCallable, Category="Cars")
    void NextVariant();
    UFUNCTION(BlueprintCallable, Category="Cars")
    void SelectCar(int32 Index);
    UFUNCTION(BlueprintCallable, Category="Cars")
    void SelectVariant(int32 Index);
    ADvtVehicle* GetDriveVehicle() const;
    IDvtCarSelection* GetCarSelection() const;
    UVRCalAlignmentComponent* GetAlignment() const;
    FDvtCommandDecision CanResetVehicle() const;

    UFUNCTION(BlueprintCallable, Category="Sun")
    void SetSunAngles(float ElevationDeg, float AzimuthDeg);
    UFUNCTION(BlueprintCallable, Category="Sun")
    void ResetSun();
    UFUNCTION(BlueprintPure, Category="Sun")
    void GetSunAngles(float& ElevationDeg, float& AzimuthDeg) const;
    UFUNCTION(BlueprintPure, Category="Sun")
    bool HasControllableSun() const;
    FDvtCommandDecision CanControlSun() const;

    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> ReapplyAlignmentAction;

    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputMappingContext> DriveMappingContext;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> SteerAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> ThrottleAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> BrakeAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> ResetAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> PreviousCarAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> NextCarAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> PreviousVariantAction;
    UPROPERTY(EditDefaultsOnly, Category="Drive|Input")
    TObjectPtr<UInputAction> NextVariantAction;
    UPROPERTY(EditAnywhere, Category="Drive|Reset", meta=(Units="cm", ClampMin="0"))
    float ResetLiftCm = 20;
    UPROPERTY(EditAnywhere, Category="Drive|Reset", meta=(Units="s", ClampMin="0"))
    float ResetFadeOutSeconds = 0.3f;
    UPROPERTY(EditAnywhere, Category="Drive|Reset", meta=(Units="s", ClampMin="0"))
    float ResetFadeInSeconds = 0.4f;

private:
    friend class FDvtInputs;
#if WITH_DEV_AUTOMATION_TESTS
    friend struct FDvtCalibrationTestAccess;
    friend struct FDvtOperatorTestAccess;
    TFunction<bool(UVRCalAlignmentComponent*)> ReapplyForTest;
    void SetDriveVehicleForTest(ADvtVehicle* InVehicle) { Vehicle = InVehicle; }
#endif
    void AttachVRPawn();
    void Steer(const FInputActionValue& Value);
    void Throttle(const FInputActionValue& Value);
    void Brake(const FInputActionValue& Value);
    void SteerCompleted(const FInputActionValue& Value);
    void ThrottleCompleted(const FInputActionValue& Value);
    void BrakeCompleted(const FInputActionValue& Value);
    void AdvanceReset(float DeltaSeconds);
    void FindSun();
    bool AcceptSunCommand();

    TWeakObjectPtr<ADirectionalLight> Sun;
    FRotator LevelSunRotation = FRotator::ZeroRotator;
    bool bLoggedUnavailableSun = false;

    UPROPERTY(Transient)
    TObjectPtr<ADvtVehicle> Vehicle;
    UPROPERTY(Transient)
    TObjectPtr<ADvtStaticCarSet> StaticCarSet;
    DvtDrive::FResetSequence ResetSequence;
    FTransform PendingResetTarget;
};
