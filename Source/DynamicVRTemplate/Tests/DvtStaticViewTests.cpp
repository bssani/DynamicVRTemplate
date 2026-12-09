#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Cars/DvtStaticCarSet.h"
#include "Drive/DvtPlayerController.h"
#include "Drive/DvtVehicle.h"
#include "Drive/DvtVRPawn.h"
#include "Operator/DvtOperatorModel.h"
#include "Operator/DvtOperatorSubsystem.h"
#include "Operator/SDvtOperatorPanel.h"
#include "Spectator/DvtSpectatorModel.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Layout/Children.h"
#include "VRCalAlignmentComponent.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    constexpr auto StaticViewTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

    struct FStaticViewWorld
    {
        UWorld* World;

        FStaticViewWorld()
        {
            const auto Values = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(true)
                .ShouldSimulatePhysics(false).CreateNavigation(false).CreateAISystem(false);
            World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
            GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
            World->InitializeActorsForPlay(FURL());
        }

        ~FStaticViewWorld()
        {
            World->DestroyWorld(false);
            GEngine->DestroyWorldContext(World);
        }

        AActor* Actor(AActor* Parent = nullptr)
        {
            auto* Result = World->SpawnActor<AActor>();
            auto* Root = NewObject<USceneComponent>(Result);
            Result->SetRootComponent(Root);
            Root->RegisterComponent();
            Result->SetActorLocation(FVector(110, -82, 24));
            if (Parent) { Result->AttachToActor(Parent, FAttachmentTransformRules::KeepWorldTransform); }
            return Result;
        }

        ADvtStaticCarSet* CarSet()
        {
            auto* Set = World->SpawnActor<ADvtStaticCarSet>();
            Set->Alignment->Bucks.SetNum(1); // Invalid test profile isolates the fixture from saved alignment.
            return Set;
        }
    };

    bool HasVisibleText(const SWidget& Widget, const FString& Text)
    {
        if (!Widget.GetVisibility().IsVisible()) { return false; }
        if (Widget.GetType() == TEXT("STextBlock") && static_cast<const STextBlock&>(Widget).GetText().ToString() == Text)
        {
            return true;
        }
        FChildren* Children = const_cast<SWidget&>(Widget).GetChildren();
        for (int32 Index = 0; Index < Children->Num(); ++Index)
        {
            if (HasVisibleText(*Children->GetChildAt(Index), Text)) { return true; }
        }
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticVisibility, "DynamicVRTemplate.S12.E1E2E4.Visibility", StaticViewTestFlags)
bool FDvtStaticVisibility::RunTest(const FString&)
{
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    TArray<AActor*> Actors;
    for (int32 Index = 0; Index < 3; ++Index)
    {
        auto* Root = F.Actor();
        auto* Child = F.Actor(Root);
        Actors.Append({Root, Child, F.Actor(Child)});
        Set->Cars.Add({Root, FText::AsNumber(Index + 1)});
    }
    Actors[8]->SetActorHiddenInGame(true);
    TArray<FTransform> Transforms;
    TArray<AActor*> Parents;
    for (const AActor* Actor : Actors)
    {
        Transforms.Add(Actor->GetActorTransform());
        Parents.Add(Actor->GetAttachParentActor());
    }
    Set->DispatchBeginPlay();
    for (int32 Index = 0; Index < Actors.Num(); ++Index)
    {
        TestEqual(TEXT("Only first hierarchy starts visible"), Actors[Index]->IsHidden(), Index >= 3);
    }
    Set->SelectCar(2);
    Set->NextCar();
    TestEqual(TEXT("Relative command waits for cooldown"), Set->GetCarIndex(), 2);
    for (int32 Index = 0; Index < Actors.Num(); ++Index)
    {
        TestEqual(TEXT("Third hierarchy respects originally hidden child"), Actors[Index]->IsHidden(), Index < 6 || Index == 8);
        TestTrue(TEXT("World transform retained"), Actors[Index]->GetActorTransform().Equals(Transforms[Index]));
        TestEqual(TEXT("Attachment retained"), Actors[Index]->GetAttachParentActor(), Parents[Index]);
    }
    Set->SwitchCooldownSeconds = 0;
    Set->NextCar();
    TestEqual(TEXT("Next wraps from last to first"), Set->GetCarIndex(), 0);
    Set->Destroy();
    for (int32 Index = 0; Index < Actors.Num(); ++Index)
    {
        TestEqual(TEXT("EndPlay restores authored visibility"), Actors[Index]->IsHidden(), Index == 8);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticCleanup, "DynamicVRTemplate.S12.E3.CleanRoots", StaticViewTestFlags)
bool FDvtStaticCleanup::RunTest(const FString&)
{
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    auto* Root = F.Actor();
    auto* Child = F.Actor(Root);
    auto* Nested = F.Actor(Child);
    auto* Other = F.Actor();
    Set->Cars = {{Nested, {}}, {nullptr, {}}, {Root, {}}, {Root, {}}, {Other, {}}};
    AddExpectedError(TEXT("null car root"), EAutomationExpectedErrorFlags::Contains, 2);
    AddExpectedError(TEXT("duplicate car root"), EAutomationExpectedErrorFlags::Contains, 1);
    AddExpectedError(TEXT("nested car root"), EAutomationExpectedErrorFlags::Contains, 1);
    Set->DispatchBeginPlay();
    TestEqual(TEXT("Only unique top-level entries remain"), Set->GetCarCount(), 2);
    TestFalse(TEXT("Nested actor follows parent's entry"), Nested->IsHidden());
    TestTrue(TEXT("Other car hidden"), Other->IsHidden());
    auto* Empty = F.CarSet();
    Empty->Cars.AddDefaulted();
    Empty->DispatchBeginPlay();
    TestEqual(TEXT("No valid entries"), Empty->GetCarCount(), 0);
    TestEqual(TEXT("No selection"), Empty->GetCarIndex(), INDEX_NONE);
    TestFalse(TEXT("Empty set leaves unrelated actor visible"), F.Actor()->IsHidden());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticMode, "DynamicVRTemplate.S12.E5.ModeAndAttachment", StaticViewTestFlags)
bool FDvtStaticMode::RunTest(const FString&)
{
    AddExpectedError(TEXT("Expected exactly one drive vehicle or static car set"), EAutomationExpectedErrorFlags::Contains, 4);
    for (const FIntPoint Counts : {FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(1, 1), FIntPoint(0, 2), FIntPoint(2, 0), FIntPoint(0, 0)})
    {
        FStaticViewWorld F;
        ADvtVehicle* Vehicle = nullptr;
        ADvtStaticCarSet* Set = nullptr;
        for (int32 Index = 0; Index < Counts.X; ++Index) { Vehicle = F.World->SpawnActor<ADvtVehicle>(); }
        for (int32 Index = 0; Index < Counts.Y; ++Index) { Set = F.CarSet(); }
        auto* Controller = F.World->SpawnActor<ADvtPlayerController>();
        auto* Pawn = F.World->SpawnActor<ADvtVRPawn>();
        Controller->Possess(Pawn);
        Controller->DispatchBeginPlay();
        const bool bDrive = Counts == FIntPoint(1, 0);
        const bool bStatic = Counts == FIntPoint(0, 1);
        TestEqual(TEXT("Drive vehicle selected only in drive mode"), Controller->GetDriveVehicle(), bDrive ? Vehicle : nullptr);
        const IDvtCarSelection* ExpectedSource = bDrive ? Cast<IDvtCarSelection>(Vehicle) : bStatic ? Cast<IDvtCarSelection>(Set) : nullptr;
        TestTrue(TEXT("Controller selects the single source"), Controller->GetCarSelection() == ExpectedSource);
        TestEqual(TEXT("Pawn uses the selected DriverOrigin"), Pawn->GetRootComponent()->GetAttachParent(),
            bDrive ? Vehicle->DriverOrigin.Get() : bStatic ? Set->DriverOrigin.Get() : nullptr);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticOperator, "DynamicVRTemplate.S12.E6E8.OperatorAndSun", StaticViewTestFlags)
bool FDvtStaticOperator::RunTest(const FString&)
{
    using namespace DvtOperator;
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    Set->SwitchCooldownSeconds = 0;
    Set->Cars = {{F.Actor(), FText::FromString(TEXT("Sample A"))}, {F.Actor(), FText::FromString(TEXT("Sample B"))}};
    Set->DispatchBeginPlay();
    Set->Alignment->State = EVRCalAlignmentState::Applied;
    auto* Sun = F.World->SpawnActor<ADirectionalLight>();
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    auto* Controller = F.World->SpawnActor<ADvtPlayerController>();
    Controller->DispatchBeginPlay();
    TestEqual(TEXT("Static mode can open operator window"), FindController(F.World), Controller);
    const auto Status = ReadStatus(Controller);
    TestEqual(TEXT("Alignment read from static set"), Status.Alignment, FString(TEXT("Applied")));
    const auto Panel = SNew(SDvtOperatorPanel).Subsystem(F.World->GetSubsystem<UDvtOperatorSubsystem>());
    Panel->SlatePrepass(1.f);
    TestTrue(TEXT("Header shows car only"), HasVisibleText(*Panel, TEXT("Sample A (1/2)")) && Status.Variant.IsEmpty());
    TestFalse(TEXT("Variant section collapsed"), HasVisibleText(*Panel, TEXT("Variant")));
    TestFalse(TEXT("Vehicle section collapsed"), HasVisibleText(*Panel, TEXT("Vehicle")));
    TestTrue(TEXT("Car section visible"), HasVisibleText(*Panel, TEXT("Car")));
    TestTrue(TEXT("Car buttons available"), Evaluate(Controller, {ECommand::SelectCar, 1}).bAccepted);
    Execute(Controller, {ECommand::SelectCar, 1});
    TestEqual(TEXT("List selects static car"), Set->GetCarIndex(), 1);
    Execute(Controller, {ECommand::NextCar});
    TestEqual(TEXT("Next button wraps"), Set->GetCarIndex(), 0);
    Execute(Controller, {ECommand::PreviousCar});
    TestEqual(TEXT("Previous button wraps"), Set->GetCarIndex(), 1);
    Controller->SetSunAngles(25, 130);
    float Elevation, Azimuth;
    Controller->GetSunAngles(Elevation, Azimuth);
    TestTrue(TEXT("Sun responds in static mode"), FMath::IsNearlyEqual(Elevation, 25.f) && FMath::IsNearlyEqual(Azimuth, 130.f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticSpectator, "DynamicVRTemplate.S12.E7.Spectator", StaticViewTestFlags)
bool FDvtStaticSpectator::RunTest(const FString&)
{
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    Set->Cars = {{F.Actor(), FText::FromString(TEXT("Sample A"))}, {F.Actor(), {}}};
    TestNull(TEXT("Selection must be ready"), DvtSpectator::FindSource(F.World));
    Set->DispatchBeginPlay();
    TestTrue(TEXT("One selected static set starts spectator"), DvtSpectator::FindSource(F.World) == Set);
    auto Panel = DvtSpectator::ReadPanel(*Set);
    TestEqual(TEXT("Car name displayed"), Panel.Car.ToString(), FString(TEXT("Sample A")));
    Set->SelectCar(1);
    Panel = DvtSpectator::ReadPanel(*Set);
    TestEqual(TEXT("Empty car name falls back to index"), Panel.Car.ToString(), FString(TEXT("Car 2")));
    TestFalse(TEXT("No variant group"), Panel.bShowVariant);
    F.World->SpawnActor<ADvtVehicle>();
    TestNull(TEXT("Two sources block spectator"), DvtSpectator::FindSource(F.World));
    return true;
}
#endif
