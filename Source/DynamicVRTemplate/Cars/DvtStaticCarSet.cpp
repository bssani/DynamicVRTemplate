#include "Cars/DvtStaticCarSet.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Calibration/DvtAlignmentComponent.h"
#include "VRCalAlignPointComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDvtStaticCarSet, Log, All);

ADvtStaticCarSet::ADvtStaticCarSet()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    auto* StaticAlignment = CreateDefaultSubobject<UDvtAlignmentComponent>(TEXT("Alignment"));
    StaticAlignment->Mode = EDvtAlignmentMode::Static;
    Alignment = StaticAlignment;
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
    DriverOrigin->SetupAttachment(GetRootComponent());
}

void ADvtStaticCarSet::BeginPlay()
{
    Super::BeginPlay();
    InitializeCars();
    ApplyVisibility();
}

void ADvtStaticCarSet::InitializeCars()
{
    TSet<AActor*> Roots;
    Cars.RemoveAll([&Roots](const FDvtStaticCar& Car)
    {
        if (!IsValid(Car.Root))
        {
            UE_LOG(LogDvtStaticCarSet, Warning, TEXT("Skipping null car root."));
            return true;
        }
        bool bDuplicate;
        Roots.Add(Car.Root.Get(), &bDuplicate);
        if (bDuplicate)
        {
            UE_LOG(LogDvtStaticCarSet, Warning, TEXT("Skipping duplicate car root %s."), *Car.Root->GetName());
        }
        return bDuplicate;
    });
    Cars.RemoveAll([&Roots](const FDvtStaticCar& Car)
    {
        for (AActor* Parent = Car.Root->GetAttachParentActor(); Parent; Parent = Parent->GetAttachParentActor())
        {
            if (Roots.Contains(Parent))
            {
                UE_LOG(LogDvtStaticCarSet, Warning, TEXT("Skipping nested car root %s."), *Car.Root->GetName());
                return true;
            }
        }
        return false;
    });

    TArray<int32> VariantCounts;
    for (FDvtStaticCar& Car : Cars)
    {
        const TMap<AActor*, int32> PartVariants = InitializeVariants(Car);
        VariantCounts.Add(Car.Variants.Num());
        TArray<AActor*> Actors{Car.Root.Get()};
        Car.Root->GetAttachedActors(Actors, false, true);
        auto& Entries = CarActors.AddDefaulted_GetRef();
        for (AActor* Actor : Actors)
        {
            if (!IsValid(Actor)) { continue; }
            const int32* VariantIndex = nullptr;
            for (AActor* Part = Actor; Part && Part != Car.Root && !VariantIndex; Part = Part->GetAttachParentActor())
            {
                VariantIndex = PartVariants.Find(Part);
            }
            Entries.Add({Actor, Actor->IsHidden(), VariantIndex ? *VariantIndex : INDEX_NONE});
        }
    }
    Selection.Initialize(VariantCounts, InitialCar);
}

TMap<AActor*, int32> ADvtStaticCarSet::InitializeVariants(FDvtStaticCar& Car)
{
    TMap<AActor*, int32> PartVariants;
    int32 Removed = 0;
    for (int32 Index = 0; Index < Car.Variants.Num(); ++Index)
    {
        Removed += Car.Variants[Index].Parts.RemoveAll([&](const TObjectPtr<AActor>& Part)
        {
            if (!IsValid(Part) || Part == Car.Root || !Part->IsAttachedTo(Car.Root) || PartVariants.Contains(Part.Get())) { return true; }
            PartVariants.Add(Part.Get(), Index);
            return false;
        });
    }
    // Keep each listed subtree's outermost root, regardless of variant order (S14 D3).
    for (FDvtStaticVariant& Variant : Car.Variants)
    {
        Removed += Variant.Parts.RemoveAll([&](const TObjectPtr<AActor>& Part)
        {
            for (AActor* Parent = Part->GetAttachParentActor(); Parent && Parent != Car.Root; Parent = Parent->GetAttachParentActor())
            {
                if (PartVariants.Contains(Parent))
                {
                    PartVariants.Remove(Part.Get());
                    return true;
                }
            }
            return false;
        });
    }
    if (Removed > 0)
    {
        UE_LOG(LogDvtStaticCarSet, Warning, TEXT("Removed %d invalid variant part entries from car %s."), Removed, *Car.Root->GetName());
    }
    return PartVariants;
}

void ADvtStaticCarSet::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    for (const auto& Entries : CarActors)
    {
        for (const FActorVisibility& Entry : Entries)
        {
            if (AActor* Actor = Entry.Actor.Get()) { Actor->SetActorHiddenInGame(Entry.bInitiallyHidden); }
        }
    }
    CarActors.Reset();
    Super::EndPlay(EndPlayReason);
}

void ADvtStaticCarSet::ApplyVisibility()
{
    for (int32 Index = 0; Index < CarActors.Num(); ++Index)
    {
        for (const FActorVisibility& Entry : CarActors[Index])
        {
            if (AActor* Actor = Entry.Actor.Get())
            {
                const bool bInactiveVariant = Entry.VariantIndex != INDEX_NONE && Entry.VariantIndex != GetVariantIndex();
                Actor->SetActorHiddenInGame(Index != GetCarIndex() || bInactiveVariant || Entry.bInitiallyHidden);
            }
        }
    }
}

FText ADvtStaticCarSet::GetCarNameAt(int32 Index) const
{
    return Cars.IsValidIndex(Index) ? Cars[Index].DisplayName : FText::GetEmpty();
}

FDvtCommandDecision ADvtStaticCarSet::CanStepCar() const
{
    return Selection.CanStepCar(GetWorld()->GetTimeSeconds(), SwitchCooldownSeconds);
}

void ADvtStaticCarSet::SelectCar(int32 Index)
{
    if (Selection.SelectCar(Index, GetWorld()->GetTimeSeconds())) { ApplyVisibility(); }
}

void ADvtStaticCarSet::StepCar(int32 Direction)
{
    if (Selection.StepCar(Direction, GetWorld()->GetTimeSeconds(), SwitchCooldownSeconds)) { ApplyVisibility(); }
}

void ADvtStaticCarSet::NextCar() { StepCar(1); }
void ADvtStaticCarSet::PreviousCar() { StepCar(-1); }

FText ADvtStaticCarSet::GetVariantNameAt(int32 Index) const
{
    if (!Cars.IsValidIndex(GetCarIndex())) { return FText::GetEmpty(); }
    const auto& Variants = Cars[GetCarIndex()].Variants;
    return Variants.IsValidIndex(Index) ? Variants[Index].DisplayName : FText::GetEmpty();
}

FDvtCommandDecision ADvtStaticCarSet::CanStepVariant() const
{
    return Selection.CanStepVariant(GetWorld()->GetTimeSeconds(), SwitchCooldownSeconds);
}

void ADvtStaticCarSet::SelectVariant(int32 Index)
{
    if (Selection.SelectVariant(Index, GetWorld()->GetTimeSeconds())) { ApplyVisibility(); }
}

void ADvtStaticCarSet::StepVariant(int32 Direction)
{
    if (Selection.StepVariant(Direction, GetWorld()->GetTimeSeconds(), SwitchCooldownSeconds)) { ApplyVisibility(); }
}

void ADvtStaticCarSet::NextVariant() { StepVariant(1); }
void ADvtStaticCarSet::PreviousVariant() { StepVariant(-1); }
