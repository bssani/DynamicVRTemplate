#pragma once

#include "CoreMinimal.h"
#include "Cars/DvtCarSelection.h"
#include "Cars/DvtSelectionLogic.h"
#include "GameFramework/Actor.h"
#include "DvtStaticCarSet.generated.h"

class USceneComponent;
class UVRCalAlignmentComponent;
class UVRCalAlignPointComponent;

USTRUCT()
struct FDvtStaticVariant
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Variants")
    FText DisplayName;
    UPROPERTY(EditAnywhere, Category="Variants", meta=(ToolTip="Part actors attached below this car's root."))
    TArray<TObjectPtr<AActor>> Parts;
};

USTRUCT()
struct FDvtStaticCar
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Cars")
    TObjectPtr<AActor> Root;
    UPROPERTY(EditAnywhere, Category="Cars")
    FText DisplayName;
    UPROPERTY(EditAnywhere, Category="Cars")
    TArray<FDvtStaticVariant> Variants;
};

UCLASS()
class DYNAMICVRTEMPLATE_API ADvtStaticCarSet : public AActor, public IDvtCarSelection
{
    GENERATED_BODY()
public:
    ADvtStaticCarSet();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    virtual void SelectCar(int32 Index) override;
    virtual void NextCar() override;
    virtual void PreviousCar() override;
    virtual int32 GetCarCount() const override { return Selection.VariantCounts.Num(); }
    virtual int32 GetCarIndex() const override { return Selection.CarIndex; }
    virtual FText GetCarName() const override { return GetCarNameAt(GetCarIndex()); }
    virtual FText GetCarNameAt(int32 Index) const override;
    virtual FDvtCommandDecision CanSelectCar(int32 Index) const override { return Selection.CanSelectCar(Index); }
    virtual FDvtCommandDecision CanStepCar() const override;

    virtual void SelectVariant(int32 Index) override;
    virtual void NextVariant() override;
    virtual void PreviousVariant() override;
    virtual int32 GetVariantCount() const override { return Selection.VariantCount(); }
    virtual int32 GetVariantIndex() const override { return Selection.VariantIndex; }
    virtual FText GetVariantName() const override { return GetVariantNameAt(GetVariantIndex()); }
    virtual FText GetVariantNameAt(int32 Index) const override;
    virtual FDvtCommandDecision CanSelectVariant(int32 Index) const override { return Selection.CanSelectVariant(Index); }
    virtual FDvtCommandDecision CanStepVariant() const override;

    UPROPERTY(EditInstanceOnly, Category="Cars")
    TArray<FDvtStaticCar> Cars;
    UPROPERTY(EditAnywhere, Category="Cars")
    int32 InitialCar = 0;
    UPROPERTY(EditAnywhere, Category="Cars", meta=(Units="s", ClampMin="0"))
    float SwitchCooldownSeconds = 0.5f;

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
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Drive")
    TObjectPtr<USceneComponent> DriverOrigin;

private:
    void InitializeCars();
    static TMap<AActor*, int32> InitializeVariants(FDvtStaticCar& Car);
    void ApplyVisibility();
    void StepCar(int32 Direction);
    void StepVariant(int32 Direction);

    struct FActorVisibility
    {
        TWeakObjectPtr<AActor> Actor;
        bool bInitiallyHidden;
        int32 VariantIndex;
    };
    TArray<TArray<FActorVisibility>> CarActors;
    DvtSelection::FSelection Selection;
};
