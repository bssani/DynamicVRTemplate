#include "Operator/DvtOperatorModel.h"
#include "Drive/DvtPlayerController.h"
#include "Drive/DvtVehicle.h"
#include "Drive/DvtVRPawn.h"
#include "VRCalAlignmentComponent.h"
#include "Engine/World.h"

using namespace DvtOperator;

FPlacement& FPlacement::Session() { static FPlacement Placement; return Placement; }

ADvtPlayerController* DvtOperator::FindController(UWorld* World)
{
    auto* Controller = World && World->IsGameWorld() ? Cast<ADvtPlayerController>(World->GetFirstPlayerController()) : nullptr;
    return Controller && Controller->GetCarSelection() ? Controller : nullptr;
}

FDvtCommandDecision DvtOperator::Evaluate(const ADvtPlayerController* Controller, FButton Button)
{
    const auto* Selection = IsValid(Controller) ? Controller->GetCarSelection() : nullptr;
    const FDvtCommandDecision NoVehicle{false, TEXT("No drive vehicle")};
    if (!Selection) { return NoVehicle; }
    const auto* Vehicle = Controller->GetDriveVehicle();
    switch (Button.Command)
    {
    case ECommand::PreviousCar: case ECommand::NextCar: return Selection->CanStepCar();
    case ECommand::PreviousVariant: case ECommand::NextVariant: return IsValid(Vehicle) ? Vehicle->CanStepVariant() : NoVehicle;
    case ECommand::SelectCar: return Selection->CanSelectCar(Button.Index);
    case ECommand::SelectVariant: return IsValid(Vehicle) ? Vehicle->CanSelectVariant(Button.Index) : NoVehicle;
    case ECommand::Drive: return IsValid(Vehicle) ? Vehicle->CanDrive() : NoVehicle;
    case ECommand::Park: return IsValid(Vehicle) ? Vehicle->CanPark() : NoVehicle;
    case ECommand::Reset: return Controller->CanResetVehicle();
    case ECommand::LowerSun: case ECommand::RaiseSun:
    {
        const auto Decision = Controller->CanControlSun();
        if (!Decision) { return Decision; }
        float Elevation, Azimuth; Controller->GetSunAngles(Elevation,Azimuth);
        return (Button.Command == ECommand::LowerSun ? Elevation <= 0 : Elevation >= 90)
            ? FDvtCommandDecision{false,TEXT("Elevation limit")} : FDvtCommandDecision{};
    }
    case ECommand::PreviousAzimuth: case ECommand::NextAzimuth: case ECommand::ResetSun:
        return Controller->CanControlSun();
    case ECommand::Reapply:
    {
        const auto* Alignment = Controller->GetAlignment();
        return CanReapply(IsValid(Alignment), IsValid(Alignment) && Alignment->IsFindingAnchor());
    }
    }
    return {false, TEXT("Unknown command")};
}

FDvtCommandDecision DvtOperator::CanReapply(bool bPresent, bool bFinding)
{
    if (!bPresent) { return {false, TEXT("No alignment in this level")}; }
    return bFinding ? FDvtCommandDecision{false, TEXT("Finding anchor\u2026")} : FDvtCommandDecision{};
}

void DvtOperator::Execute(ADvtPlayerController* Controller, FButton Button)
{
    if (!IsValid(Controller)) { return; }
    // Dispatch to the exact functions bound to keys; commands own acceptance (S6 D3).
    switch (Button.Command)
    {
    case ECommand::PreviousCar: Controller->PreviousCar(); break;
    case ECommand::NextCar: Controller->NextCar(); break;
    case ECommand::SelectCar: Controller->SelectCar(Button.Index); break;
    case ECommand::PreviousVariant: Controller->PreviousVariant(); break;
    case ECommand::NextVariant: Controller->NextVariant(); break;
    case ECommand::SelectVariant: Controller->SelectVariant(Button.Index); break;
    case ECommand::Reapply: Controller->ReapplyAlignment(); break;
    case ECommand::Drive: Controller->Drive(); break;
    case ECommand::Park: Controller->Park(); break;
    case ECommand::Reset: Controller->ResetVehicle(); break;
    case ECommand::ResetSun: Controller->ResetSun(); break;
    case ECommand::LowerSun: case ECommand::RaiseSun: case ECommand::PreviousAzimuth: case ECommand::NextAzimuth:
    {
        float Elevation, Azimuth; Controller->GetSunAngles(Elevation,Azimuth);
        if (Button.Command == ECommand::LowerSun) { Elevation -= 1; }
        if (Button.Command == ECommand::RaiseSun) { Elevation += 1; }
        if (Button.Command == ECommand::PreviousAzimuth) { Azimuth -= 1; }
        if (Button.Command == ECommand::NextAzimuth) { Azimuth += 1; }
        Controller->SetSunAngles(Elevation,Azimuth);
        break;
    }
    }
}

EStyle DvtOperator::Style(const ADvtPlayerController* Controller, FButton Button)
{
    const FDvtCommandDecision Decision = Evaluate(Controller, Button);
    if (!Decision) { return Decision.Reason == TEXT("Current") ? EStyle::Current : EStyle::Disabled; }
    return Button.Command == ECommand::Reapply && Controller->GetAlignment()->State == EVRCalAlignmentState::NeedsCheck
        ? EStyle::Primary : EStyle::Secondary;
}

FString DvtOperator::Name(const FText& Value, const TCHAR* Kind, int32 Index)
{
    return Value.IsEmpty() ? FString::Printf(TEXT("%s %d"), Kind, Index + 1) : Value.ToString();
}

FString DvtOperator::AlignmentText(bool bPresent, bool bApplied, bool bNeedsCheck, const FString& Reason, bool bFinding)
{
    if (!bPresent) { return TEXT("No alignment in this level"); }
    FString Text = bApplied ? TEXT("Applied") : bNeedsCheck ? TEXT("Needs check \u2014 ") + Reason : TEXT("No saved alignment");
    if (bFinding) { Text += TEXT(" \u00b7 Finding anchor\u2026"); }
    return Text;
}

FString DvtOperator::HandText(bool bAvailable, bool bTracked)
{
    return bAvailable ? bTracked ? TEXT("Tracked") : TEXT("Not tracked") : TEXT("Hand tracking off");
}

FStatus DvtOperator::ReadStatus(const ADvtPlayerController* Controller)
{
    FStatus Status;
    Status.Sun = IsValid(Controller) ? Controller->CanControlSun().Reason : TEXT("No sun in this level");
    Status.bControllableSun = IsValid(Controller) && Controller->HasControllableSun();
    if (IsValid(Controller)) { Controller->GetSunAngles(Status.SunElevationDeg,Status.SunAzimuthDeg); }
    const auto* Selection = IsValid(Controller) ? Controller->GetCarSelection() : nullptr;
    if (!Selection) { return Status; }
    const auto* Vehicle = Controller->GetDriveVehicle();
    Status.Car = Selection->GetCarCount() == 0
        ? (IsValid(Vehicle) ? TEXT("No cars in this vehicle") : TEXT("No cars in this set"))
        : FString::Printf(TEXT("%s (%d/%d)"), *Name(Selection->GetCarName(), TEXT("Car"), Selection->GetCarIndex()),
            Selection->GetCarIndex()+1, Selection->GetCarCount());
    if (IsValid(Vehicle))
    {
        Status.DriveState = Vehicle->IsParked() ? TEXT("Parked") : TEXT("Driving");
        Status.Variant = Vehicle->GetVariantCount() == 0 ? TEXT("No variants") : FString::Printf(TEXT("%s (%d/%d)"),
            *Name(Vehicle->GetVariantName(), TEXT("Variant"), Vehicle->GetVariantIndex()), Vehicle->GetVariantIndex()+1, Vehicle->GetVariantCount());
    }
    else { Status.Variant.Reset(); }
    const auto* Alignment = Controller->GetAlignment();
    Status.bApplied = IsValid(Alignment) && Alignment->State == EVRCalAlignmentState::Applied;
    Status.bNeedsCheck = IsValid(Alignment) && Alignment->State == EVRCalAlignmentState::NeedsCheck;
    Status.Alignment = AlignmentText(IsValid(Alignment), Status.bApplied, Status.bNeedsCheck,
        IsValid(Alignment) ? Alignment->Reason : FString(), IsValid(Alignment) && Alignment->IsFindingAnchor());
    const auto* Pawn = Cast<ADvtVRPawn>(Controller->GetPawn());
    const auto Hand = [Pawn](EControllerHand Side)
    {
        return HandText(IsValid(Pawn) && Pawn->IsHandTrackingAvailable(), IsValid(Pawn) && Pawn->IsHandTracked(Side));
    };
    Status.LeftHand = Hand(EControllerHand::Left); Status.RightHand = Hand(EControllerHand::Right);
    return Status;
}

const TCHAR* DvtOperator::Label(ECommand Command)
{
    switch (Command)
    {
    case ECommand::PreviousCar: return TEXT("Previous car");
    case ECommand::NextCar: return TEXT("Next car");
    case ECommand::PreviousVariant: return TEXT("Previous variant");
    case ECommand::NextVariant: return TEXT("Next variant");
    case ECommand::Reapply: return TEXT("Reapply alignment");
    case ECommand::Drive: return TEXT("Drive");
    case ECommand::Park: return TEXT("Park");
    case ECommand::Reset: return TEXT("Reset vehicle");
    case ECommand::LowerSun: case ECommand::PreviousAzimuth: return TEXT("\u2212");
    case ECommand::RaiseSun: case ECommand::NextAzimuth: return TEXT("+");
    case ECommand::ResetSun: return TEXT("Level default");
    default: return TEXT("");
    }
}

const TCHAR* DvtOperator::Key(ECommand Command)
{
    switch (Command)
    {
    case ECommand::PreviousCar: return TEXT("PageUp");
    case ECommand::NextCar: return TEXT("PageDown");
    case ECommand::PreviousVariant: return TEXT("[");
    case ECommand::NextVariant: return TEXT("]");
    case ECommand::Reapply: return TEXT("F9");
    case ECommand::Reset: return TEXT("Backspace");
    default: return TEXT("");
    }
}
