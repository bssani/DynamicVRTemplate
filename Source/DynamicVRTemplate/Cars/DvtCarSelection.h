#pragma once

#include "CoreMinimal.h"
#include "UI/DvtCommandDecision.h"
#include "UObject/Interface.h"
#include "DvtCarSelection.generated.h"

class AActor;
class UWorld;

UINTERFACE(meta=(CannotImplementInterfaceInBlueprint))
class UDvtCarSelection : public UInterface
{
    GENERATED_BODY()
};

class IDvtCarSelection
{
    GENERATED_BODY()
public:
    static AActor* FindSingleSource(UWorld* World);

    virtual void SelectCar(int32 Index) = 0;
    virtual void NextCar() = 0;
    virtual void PreviousCar() = 0;
    virtual int32 GetCarCount() const = 0;
    virtual int32 GetCarIndex() const = 0;
    virtual FText GetCarName() const = 0;
    virtual FText GetCarNameAt(int32 Index) const = 0;
    virtual FDvtCommandDecision CanSelectCar(int32 Index) const = 0;
    virtual FDvtCommandDecision CanStepCar() const = 0;

    virtual void SelectVariant(int32 Index) = 0;
    virtual void NextVariant() = 0;
    virtual void PreviousVariant() = 0;
    virtual int32 GetVariantCount() const = 0;
    virtual int32 GetVariantIndex() const = 0;
    virtual FText GetVariantName() const = 0;
    virtual FText GetVariantNameAt(int32 Index) const = 0;
    virtual FDvtCommandDecision CanSelectVariant(int32 Index) const = 0;
    virtual FDvtCommandDecision CanStepVariant() const = 0;
};
