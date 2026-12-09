#pragma once

#include "CoreMinimal.h"
#include "UI/DvtCommandDecision.h"

namespace DvtSelection
{
    inline bool VariantLess(int32 OrderA, const FString& NameA, int32 OrderB, const FString& NameB)
    {
        return OrderA != OrderB ? OrderA < OrderB : NameA.Compare(NameB, ESearchCase::CaseSensitive) < 0;
    }

    struct FSelection
    {
        TArray<int32> VariantCounts;
        int32 CarIndex = -1;
        int32 VariantIndex = -1;
        int32 RequestedVariantIndex = 0;
        double LastCarTime = -TNumericLimits<double>::Max();
        double LastVariantTime = -TNumericLimits<double>::Max();

        void Initialize(const TArray<int32>& Counts, int32 InitialCar)
        {
            *this = FSelection();
            VariantCounts = Counts;
            CarIndex = Counts.IsEmpty() ? -1 : FMath::Clamp(InitialCar, 0, Counts.Num() - 1);
            ApplyRequestedVariant();
        }

        int32 VariantCount() const { return VariantCounts.IsValidIndex(CarIndex) ? VariantCounts[CarIndex] : 0; }

        void ApplyRequestedVariant()
        {
            VariantIndex = VariantCount() > 0 ? FMath::Min(RequestedVariantIndex, VariantCount() - 1) : -1;
        }

        FDvtCommandDecision CanSelectCar(int32 Index) const
        {
            if (VariantCounts.IsEmpty()) { return {false, TEXT("No cars in this vehicle")}; }
            if (!VariantCounts.IsValidIndex(Index)) { return {false, TEXT("Invalid car index")}; }
            return Index == CarIndex ? FDvtCommandDecision{false, TEXT("Current")} : FDvtCommandDecision{};
        }

        FDvtCommandDecision CanSelectVariant(int32 Index) const
        {
            if (VariantCount() == 0) { return {false, TEXT("No variants")}; }
            if (Index < 0 || Index >= VariantCount()) { return {false, TEXT("Invalid variant index")}; }
            return Index == VariantIndex ? FDvtCommandDecision{false, TEXT("Current")} : FDvtCommandDecision{};
        }

        FDvtCommandDecision CanStepCar(double Now, double Cooldown) const
        {
            if (VariantCounts.IsEmpty()) { return {false, TEXT("No cars in this vehicle")}; }
            if (VariantCounts.Num() <= 1) { return {false, TEXT("Only one car")}; }
            return Cooldown > 0 && Now - LastCarTime < Cooldown
                ? FDvtCommandDecision{false, TEXT("Switching\u2026")} : FDvtCommandDecision{};
        }

        FDvtCommandDecision CanStepVariant(double Now, double Cooldown) const
        {
            if (VariantCount() == 0) { return {false, TEXT("No variants")}; }
            if (VariantCount() <= 1) { return {false, TEXT("Only one variant")}; }
            return Cooldown > 0 && Now - LastVariantTime < Cooldown
                ? FDvtCommandDecision{false, TEXT("Switching\u2026")} : FDvtCommandDecision{};
        }

        bool SelectCar(int32 Index, double Now)
        {
            if (!CanSelectCar(Index)) { return false; }
            CarIndex = Index;
            ApplyRequestedVariant();
            LastCarTime = Now;
            return true;
        }

        bool SelectVariant(int32 Index, double Now)
        {
            if (!CanSelectVariant(Index)) { return false; }
            RequestedVariantIndex = VariantIndex = Index;
            LastVariantTime = Now;
            return true;
        }

        bool StepCar(int32 Direction, double Now, double Cooldown)
        {
            if (!CanStepCar(Now, Cooldown)) { return false; }
            return SelectCar((CarIndex + Direction + VariantCounts.Num()) % VariantCounts.Num(), Now);
        }

        bool StepVariant(int32 Direction, double Now, double Cooldown)
        {
            const int32 Count = VariantCount();
            if (!CanStepVariant(Now, Cooldown)) { return false; }
            return SelectVariant((VariantIndex + Direction + Count) % Count, Now);
        }
    };
}
