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
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Layout/Children.h"
#include "VRCalAlignmentComponent.h"
#include "Widgets/Input/SButton.h"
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

    SButton* FindVisibleButton(SWidget& Widget, const FString& Text)
    {
        if (!Widget.GetVisibility().IsVisible()) { return nullptr; }
        if (Widget.GetType() == TEXT("SButton") && HasVisibleText(Widget, Text)) { return static_cast<SButton*>(&Widget); }
        FChildren* Children = Widget.GetChildren();
        for (int32 Index = 0; Index < Children->Num(); ++Index)
        {
            if (auto* Button = FindVisibleButton(*Children->GetChildAt(Index), Text)) { return Button; }
        }
        return nullptr;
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
    TestTrue(TEXT("Header shows car"), HasVisibleText(*Panel, TEXT("Sample A (1/2)")));
    TestEqual(TEXT("Header reports an empty variant list"), Status.Variant, FString(TEXT("No variants")));
    TestTrue(TEXT("Variant section visible"), HasVisibleText(*Panel, TEXT("Variant")));
    TestTrue(TEXT("No variants shown"), HasVisibleText(*Panel, TEXT("No variants")));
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
    TestFalse(TEXT("Car with zero variants has no variant group"), Panel.bShowVariant);
    F.World->SpawnActor<ADvtVehicle>();
    TestNull(TEXT("Two sources block spectator"), DvtSpectator::FindSource(F.World));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticVariantVisibility, "DynamicVRTemplate.S14.E1E2E4E6.Visibility", StaticViewTestFlags)
bool FDvtStaticVariantVisibility::RunTest(const FString&)
{
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    auto* First = F.Actor();
    auto* Common = F.Actor(First);
    auto* Part0 = F.Actor(First);
    auto* Child0 = F.Actor(Part0);
    auto* Part1 = F.Actor(First);
    auto* Child1 = F.Actor(Part1);
    auto* Second = F.Actor();
    auto* SecondPart = F.Actor(Second);
    Set->Cars = {{First, {}, {{{}, {Part0}}, {{}, {Part1}}}}, {Second, {}, {}}};
    Child1->SetActorHiddenInGame(true);
    Part1->SetActorEnableCollision(false);
    const TArray<AActor*> Actors{First, Common, Part0, Child0, Part1, Child1, Second, SecondPart};
    TArray<FTransform> Transforms;
    TArray<AActor*> Parents;
    for (const AActor* Actor : Actors)
    {
        Transforms.Add(Actor->GetActorTransform());
        Parents.Add(Actor->GetAttachParentActor());
    }
    Set->DispatchBeginPlay();
    TestEqual(TEXT("First variant selected"), Set->GetVariantIndex(), 0);
    for (int32 Index = 0; Index < Actors.Num(); ++Index)
    {
        TestEqual(TEXT("Only first car and first variant start visible"), Actors[Index]->IsHidden(), Index >= 4);
    }
    Set->SelectVariant(1);
    TestTrue(TEXT("First variant subtree hidden"), Part0->IsHidden() && Child0->IsHidden());
    TestTrue(TEXT("Selected part and common actors visible"), !Part1->IsHidden() && !Common->IsHidden() && !First->IsHidden());
    TestTrue(TEXT("Selected variant retains authored hidden child"), Child1->IsHidden());
    Set->NextVariant();
    TestEqual(TEXT("Relative variant command waits for cooldown"), Set->GetVariantIndex(), 1);
    TestTrue(TEXT("Variant cooldown leaves car command available"), Set->CanStepCar().bAccepted);
    Set->SwitchCooldownSeconds = 0;
    Set->NextVariant();
    TestEqual(TEXT("Next variant wraps from last to first"), Set->GetVariantIndex(), 0);
    Set->SelectCar(1);
    TestTrue(TEXT("Second car hierarchy visible"), !Second->IsHidden() && !SecondPart->IsHidden());
    TestTrue(TEXT("First car and its variants hidden"), First->IsHidden() && Part0->IsHidden() && Part1->IsHidden());
    TestEqual(TEXT("No variants decision"), Set->CanStepVariant().Reason, FString(TEXT("No variants")));
    TestEqual(TEXT("No variants selection decision"), Set->CanSelectVariant(0).Reason, FString(TEXT("No variants")));
    Set->SelectVariant(0);
    Set->NextVariant();
    TestEqual(TEXT("No variant selected on second car"), Set->GetVariantIndex(), INDEX_NONE);
    for (int32 Index = 0; Index < Actors.Num(); ++Index)
    {
        TestTrue(TEXT("World transform retained"), Actors[Index]->GetActorTransform().Equals(Transforms[Index]));
        TestEqual(TEXT("Attachment retained"), Actors[Index]->GetAttachParentActor(), Parents[Index]);
    }
    TestFalse(TEXT("Part collision retained"), Part1->GetActorEnableCollision());
    Set->Destroy();
    for (const AActor* Actor : Actors)
    {
        TestEqual(TEXT("EndPlay restores authored visibility"), Actor->IsHidden(), Actor == Child1);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticVariantRetention, "DynamicVRTemplate.S14.E3.RememberVariant", StaticViewTestFlags)
bool FDvtStaticVariantRetention::RunTest(const FString&)
{
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    Set->Cars = {{F.Actor(), {}, {}}, {F.Actor(), {}, {}}};
    Set->Cars[0].Variants.SetNum(3);
    Set->Cars[1].Variants.SetNum(2);
    Set->DispatchBeginPlay();
    Set->SelectVariant(2);
    TestEqual(TEXT("Third variant selected"), Set->GetVariantIndex(), 2);
    Set->SelectCar(1);
    TestEqual(TEXT("Clamp to the last variant in a shorter list"), Set->GetVariantIndex(), 1);
    Set->SelectCar(0);
    TestEqual(TEXT("Restore requested index on the first car"), Set->GetVariantIndex(), 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticVariantCleanup, "DynamicVRTemplate.S14.E5.CleanParts", StaticViewTestFlags)
bool FDvtStaticVariantCleanup::RunTest(const FString&)
{
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    auto* Root = F.Actor();
    auto* Part = F.Actor(Root);
    auto* Child = F.Actor(Part);
    auto* OtherRoot = F.Actor();
    auto* OtherPart = F.Actor(OtherRoot);
    Set->Cars = {{Root, {}, {{{}, {nullptr, OtherPart, Root, Child}}, {{}, {Part, Part}}, {{}, {Part}}}}, {OtherRoot, {}, {}}};
    const auto ExpectWarning = [this, Root](const FString& PartName, int32 VariantNumber, const TCHAR* Reason)
    {
        const FString Message = FString::Printf(TEXT("Skipping variant part %s in car %s variant %d (): %s."),
            *PartName, *Root->GetName(), VariantNumber, Reason);
        AddExpectedMessagePlain(Message, ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
    };
    ExpectWarning(TEXT("None"), 1, TEXT("null"));
    ExpectWarning(Root->GetName(), 1, TEXT("car root"));
    ExpectWarning(OtherPart->GetName(), 1, TEXT("not under car root"));
    ExpectWarning(Part->GetName(), 2, TEXT("duplicate"));
    ExpectWarning(Part->GetName(), 3, TEXT("duplicate"));
    ExpectWarning(Child->GetName(), 1, TEXT("nested"));
    Set->DispatchBeginPlay();
    TestEqual(TEXT("Empty variants still count"), Set->GetVariantCount(), 3);
    TestTrue(TEXT("Foreign, root, null and nested parts removed"), Set->Cars[0].Variants[0].Parts.IsEmpty());
    const auto& Parts = Set->Cars[0].Variants[1].Parts;
    TestTrue(TEXT("First occurrence survives"), Parts.Num() == 1 && Parts[0] == Part);
    TestTrue(TEXT("Duplicate in another variant removed"), Set->Cars[0].Variants[2].Parts.IsEmpty());
    TestTrue(TEXT("Nested part follows its parent variant"), Part->IsHidden() && Child->IsHidden());
    Set->SelectVariant(1);
    TestTrue(TEXT("Cleaned subtree becomes visible together"), !Part->IsHidden() && !Child->IsHidden());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtStaticVariantSurfaces, "DynamicVRTemplate.S14.E7.ControllerOperatorSpectator", StaticViewTestFlags)
bool FDvtStaticVariantSurfaces::RunTest(const FString&)
{
    using namespace DvtOperator;
    FStaticViewWorld F;
    auto* Set = F.CarSet();
    Set->SwitchCooldownSeconds = 0;
    Set->Cars = {{F.Actor(), {}, {{FText::FromString(TEXT("Named part")), {}}, {}}}, {F.Actor(), {}, {}}};
    Set->DispatchBeginPlay();
    auto* Controller = F.World->SpawnActor<ADvtPlayerController>();
    Controller->DispatchBeginPlay();
    Controller->NextVariantAction = NewObject<UInputAction>(Controller);
    auto* Inputs = NewObject<UEnhancedInputComponent>(Controller);
    Controller->InputComponent = Inputs;
    Controller->SetupInputComponent();
    const auto Panel = SNew(SDvtOperatorPanel).Subsystem(F.World->GetSubsystem<UDvtOperatorSubsystem>());
    Panel->SlatePrepass(1.f);
    TestTrue(TEXT("Variant header shown"), HasVisibleText(*Panel, TEXT("Named part (1/2)")));
    TestTrue(TEXT("Variant section visible"), HasVisibleText(*Panel, TEXT("Variant")));
    TestFalse(TEXT("Vehicle section hidden"), HasVisibleText(*Panel, TEXT("Vehicle")));
    TestTrue(TEXT("Static Next is available"), Evaluate(Controller, {ECommand::NextVariant}).bAccepted);
    const auto Named = DvtSpectator::ReadPanel(*Set);
    TestTrue(TEXT("Spectator shows static variant name"), Named.bShowVariant && Named.Variant.ToString() == TEXT("Named part"));
    int32 Bindings = 0;
    for (const auto& Binding : Inputs->GetActionEventBindings())
    {
        if (Binding->GetAction() == Controller->NextVariantAction && Binding->GetTriggerEvent() == ETriggerEvent::Started)
        {
            Binding->Execute(FInputActionInstance(Controller->NextVariantAction));
            ++Bindings;
        }
    }
    TestEqual(TEXT("Next variant input binding"), Bindings, 1);
    TestEqual(TEXT("Next variant input reaches static set"), Set->GetVariantIndex(), 1);
    TestEqual(TEXT("Empty name falls back in the operator header"), ReadStatus(Controller).Variant, FString(TEXT("Variant 2 (2/2)")));
    TestEqual(TEXT("Empty name falls back on spectator screen"), DvtSpectator::ReadPanel(*Set).Variant.ToString(), FString(TEXT("Variant 2")));
    auto* Button = FindVisibleButton(*Panel, TEXT("Named part"));
    if (!TestNotNull(TEXT("Named variant list button"), Button)) { return false; }
    TestTrue(TEXT("Static variant selection is available"), Evaluate(Controller, {ECommand::SelectVariant, 0}).bAccepted);
    Button->SimulateClick();
    TestEqual(TEXT("Operator list selects variant through controller"), Set->GetVariantIndex(), 0);
    Controller->PreviousVariant();
    TestEqual(TEXT("Previous variant reaches static set and wraps"), Set->GetVariantIndex(), 1);
    Controller->SelectCar(1);
    TestEqual(TEXT("Variant-free car disables stepping"), Evaluate(Controller, {ECommand::NextVariant}).Reason, FString(TEXT("No variants")));
    TestEqual(TEXT("Variant-free car header"), ReadStatus(Controller).Variant, FString(TEXT("No variants")));
    TestFalse(TEXT("Variant-free car hides spectator variant"), DvtSpectator::ReadPanel(*Set).bShowVariant);
    return true;
}
#endif
