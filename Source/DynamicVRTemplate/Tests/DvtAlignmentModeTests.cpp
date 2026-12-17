#if WITH_DEV_AUTOMATION_TESTS
#include "Calibration/DvtAlignmentComponent.h"
#include "Cars/DvtStaticCarSet.h"
#include "Drive/DvtVehicle.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "VRCalAlignPointComponent.h"

struct FDvtAlignmentTestAccess
{
    static FString Directory(const UDvtAlignmentComponent& Alignment, const FString& Root)
    {
        return Alignment.ModeDirectory(Root);
    }

    static FString LegacyWarning(const UDvtAlignmentComponent& Alignment, const FString& Root)
    {
        return Alignment.LegacyWarning(Root);
    }
};

namespace
{
    constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
    constexpr TCHAR SampleVehiclePath[] = TEXT("/Game/Samples/Blueprints/BP_SampleVehicle.BP_SampleVehicle_C");
    constexpr TCHAR StaticCarSetPath[] = TEXT("/Game/Samples/Blueprints/BP_DvtStaticCarSet.BP_DvtStaticCarSet_C");

    struct FTempCalibrationRoot
    {
        const FString Path = FPaths::Combine(FPlatformProcess::UserTempDir(), TEXT("DvtS13-") + FGuid::NewGuid().ToString());
        ~FTempCalibrationRoot() { IFileManager::Get().DeleteDirectory(*Path, false, true); }
    };

    FVRCalSavedAlignment MakeAlignment(double OffsetCm)
    {
        FVRCalSavedAlignment Value;
        Value.SavedAt = TEXT("2026-01-01T00:00:00Z");
        Value.Points = {{1, FVector(OffsetCm, 0, 40), 0, 30}, {2, FVector(OffsetCm, 40, 40), 0, 30}};
        return Value;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtAlignmentModes, "DynamicVRTemplate.S13.E1.OwnerModes", Flags)
bool FDvtAlignmentModes::RunTest(const FString&)
{
    const UClass* SampleVehicle = LoadClass<ADvtVehicle>(nullptr, SampleVehiclePath);
    const UClass* StaticCarSet = LoadClass<ADvtStaticCarSet>(nullptr, StaticCarSetPath);
    if (!TestNotNull(TEXT("Sample vehicle class"), SampleVehicle) || !TestNotNull(TEXT("Static car set class"), StaticCarSet)) { return false; }

    const auto Check = [this](const AActor* Owner, const UVRCalAlignmentComponent* Alignment, EDvtAlignmentMode Mode)
    {
        const auto* DvtAlignment = Cast<UDvtAlignmentComponent>(Alignment);
        if (TestNotNull(Owner->GetName(), DvtAlignment))
        {
            TestTrue(Owner->GetName() + TEXT(" alignment mode"), DvtAlignment->GetMode() == Mode);
        }
    };
    const auto* Vehicle = GetDefault<ADvtVehicle>();
    const auto* VehicleBP = SampleVehicle->GetDefaultObject<ADvtVehicle>();
    const auto* Set = GetDefault<ADvtStaticCarSet>();
    const auto* SetBP = StaticCarSet->GetDefaultObject<ADvtStaticCarSet>();
    Check(Vehicle, Vehicle->Alignment, EDvtAlignmentMode::Dynamic);
    Check(VehicleBP, VehicleBP->Alignment, EDvtAlignmentMode::Dynamic);
    Check(Set, Set->Alignment, EDvtAlignmentMode::Static);
    Check(SetBP, SetBP->Alignment, EDvtAlignmentMode::Static);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtAlignmentPaths, "DynamicVRTemplate.S13.E2E3.ModeStorage", Flags)
bool FDvtAlignmentPaths::RunTest(const FString&)
{
    const auto* Dynamic = CastChecked<UDvtAlignmentComponent>(GetDefault<ADvtVehicle>()->Alignment.Get());
    const auto* Static = CastChecked<UDvtAlignmentComponent>(GetDefault<ADvtStaticCarSet>()->Alignment.Get());
    const FTempCalibrationRoot Root;
    const FString DynamicDir = FDvtAlignmentTestAccess::Directory(*Dynamic, Root.Path);
    const FString StaticDir = FDvtAlignmentTestAccess::Directory(*Static, Root.Path);
    TestEqual(TEXT("Dynamic directory"), DynamicDir, FPaths::Combine(Root.Path, TEXT("Dynamic")));
    TestEqual(TEXT("Static directory"), StaticDir, FPaths::Combine(Root.Path, TEXT("Static")));
    TestTrue(TEXT("Separate mode directories"), DynamicDir != StaticDir);
    TestEqual(TEXT("Runtime dynamic directory"), Dynamic->CalibrationDirectory(), FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Calibration/Dynamic")));
    TestEqual(TEXT("Runtime static directory"), Static->CalibrationDirectory(), FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Calibration/Static")));

    const FString DynamicPath = FPaths::Combine(DynamicDir, TEXT("Alignment.json"));
    const FString StaticPath = FPaths::Combine(StaticDir, TEXT("Alignment.json"));
    FString Reason;
    const auto Save = [this, &Reason](const FString& Path, double OffsetCm)
    {
        const bool bSaved = FVRCalAlignmentStore::Save(Path, MakeAlignment(OffsetCm), Reason);
        TestTrue(FString::Printf(TEXT("Save %.0f: %s"), OffsetCm, *Reason), bSaved);
    };
    const auto Load = [this, &Reason](const FString& Path, double OffsetCm)
    {
        FVRCalSavedAlignment Value;
        const bool bLoaded = FVRCalAlignmentStore::Load(Path, Value, Reason);
        if (TestTrue(FString::Printf(TEXT("Load %.0f: %s"), OffsetCm, *Reason), bLoaded))
        {
            TestEqual(TEXT("Saved marker X (cm)"), Value.Points[0].StageCm.X, OffsetCm);
        }
    };
    Save(DynamicPath, 10);
    Save(StaticPath, 20);
    Load(DynamicPath, 10);
    Load(StaticPath, 20);
    Save(DynamicPath, 30);
    Load(DynamicPath, 30);
    Load(StaticPath, 20);
    Save(StaticPath, 40);
    Load(StaticPath, 40);
    Load(DynamicPath, 30);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtAlignmentLegacy, "DynamicVRTemplate.S13.E4.LegacyWarning", Flags)
bool FDvtAlignmentLegacy::RunTest(const FString&)
{
    auto* Alignment = NewObject<UDvtAlignmentComponent>();
    const FTempCalibrationRoot Root;
    const FString LegacyPath = FPaths::Combine(Root.Path, TEXT("Alignment.json"));
    const FString DynamicPath = FPaths::Combine(Root.Path, TEXT("Dynamic/Alignment.json"));
    const auto Warning = [&] { return FDvtAlignmentTestAccess::LegacyWarning(*Alignment, Root.Path); };

    TestTrue(TEXT("Missing legacy file is silent"), Warning().IsEmpty());
    FString Reason;
    if (!TestTrue(TEXT("Write temporary legacy file"), FVRCalAlignmentStore::Save(LegacyPath, MakeAlignment(10), Reason))) { return false; }
    const FString Message = Warning();
    TestTrue(TEXT("Warning names both paths"), Message.Contains(LegacyPath) && Message.Contains(DynamicPath));
    TestTrue(TEXT("Legacy file remains in place"), FPaths::FileExists(LegacyPath));
    TestFalse(TEXT("No mode file created"), FPaths::FileExists(DynamicPath));
    Alignment->Bucks.AddDefaulted();
    TestTrue(TEXT("Buck profiles suppress warning"), Warning().IsEmpty());
    Alignment->Bucks.Reset();
    if (!TestTrue(TEXT("Write temporary mode file"), FVRCalAlignmentStore::Save(DynamicPath, MakeAlignment(20), Reason))) { return false; }
    TestTrue(TEXT("Mode file suppresses warning"), Warning().IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticAlignmentPoints, "DynamicVRTemplate.S13.E5.StaticBlueprintPoints", Flags)
bool FDvtStaticAlignmentPoints::RunTest(const FString&)
{
    const UClass* Class = LoadClass<ADvtStaticCarSet>(nullptr, StaticCarSetPath);
    if (!TestNotNull(TEXT("Static car set class"), Class)) { return false; }
    const auto* Set = Class->GetDefaultObject<ADvtStaticCarSet>();
    if (!TestNotNull(TEXT("Root"), Set->GetRootComponent()) || !TestNotNull(TEXT("Alignment"), Set->Alignment.Get())) { return false; }
    TestTrue(TEXT("Unit root scale"), Set->GetRootComponent()->GetRelativeScale3D().Equals(FVector::OneVector));
    TArray<UVRCalAlignPointComponent*> Points;
    Set->GetComponents(Points);
    TestEqual(TEXT("Four points"), Points.Num(), 4);
    TSet<int32> Orders;
    double SpanCm = 0;
    for (const auto* Point : Points)
    {
        TestTrue(TEXT("Point is under the root"), Point->GetAttachParent() == Set->GetRootComponent());
        Orders.Add(Point->Order);
        for (const auto* Other : Points)
        {
            SpanCm = FMath::Max(SpanCm, FVector::Dist2D(Point->GetRelativeLocation(), Other->GetRelativeLocation()));
        }
    }
    for (int32 Order = 1; Order <= 4; ++Order)
    {
        TestTrue(FString::Printf(TEXT("Has point order %d"), Order), Orders.Contains(Order));
    }
    TestTrue(TEXT("Point span meets kit minimum (cm)"), SpanCm >= Set->Alignment->PointMinSpanCm);
    return true;
}
#endif
