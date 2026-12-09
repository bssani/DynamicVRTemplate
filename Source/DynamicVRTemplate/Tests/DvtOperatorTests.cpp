#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Operator/DvtOperatorModel.h"
#include "Operator/DvtOperatorSubsystem.h"
#include "Operator/SDvtOperatorPanel.h"
#include "Drive/DvtPlayerController.h"
#include "Drive/DvtVehicle.h"
#include "Cars/DvtCarBody.h"
#include "Cars/DvtVariantComponent.h"
#include "Tests/DvtTrackedHandTestAccess.h"
#include "UI/DvtUiStyle.h"
#include "VRCalAlignmentComponent.h"
#include "ChaosVehicleMovementComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SWindow.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SToolTip.h"
#include "InputCoreTypes.h"
#include "UObject/UnrealType.h"

using namespace DvtOperator;

struct FDvtOperatorTestAccess
{
    static void Link(ADvtPlayerController* C, ADvtVehicle* V) { C->Vehicle = V; }
    static void Pedals(ADvtPlayerController* C, float Throttle, float Brake)
    {
        C->Throttle(FInputActionValue(Throttle));
        C->Brake(FInputActionValue(Brake));
    }
    static DvtDrive::EResetPhase Phase(const ADvtPlayerController* C) { return C->ResetSequence.Phase; }
    static void Reset(ADvtPlayerController* C) { C->ResetSequence = {}; }
    static void Reapply(ADvtPlayerController* C, TFunction<bool(UVRCalAlignmentComponent*)> Fn) { C->ReapplyForTest = MoveTemp(Fn); }
    static void Focus(UDvtOperatorSubsystem* S, TFunction<void()> Fn) { S->RestoreFocusForTest = MoveTemp(Fn); }
    static bool HasWindow(UDvtOperatorSubsystem* S) { return S->Window.IsValid(); }
    static TSharedRef<SWindow> MakeWindow(UDvtOperatorSubsystem* S) { return S->MakeWindow(); }
    static bool ButtonsUnfocusable(const TSharedRef<SDvtOperatorPanel>& Panel)
    {
        for (const auto& B : Panel->Buttons) { if (B.Widget->SupportsKeyboardFocus()) { return false; } }
        return !Panel->Scroll->SupportsKeyboardFocus();
    }
    static TSharedRef<SWidget> LongStatus(const TSharedRef<SDvtOperatorPanel>& Panel)
    {
        Panel->Status.Alignment = FString::ChrN(200,TEXT('W'));
        return Panel->StatusText(&FStatus::Alignment,14);
    }
    static TSharedPtr<SSlider> Slider(const TSharedRef<SDvtOperatorPanel>& Panel, int32 Axis) { return Panel->SunSliders[Axis]; }
    static bool SunEnabled(const TSharedRef<SDvtOperatorPanel>& Panel) { Panel->SlatePrepass(1.f); return Panel->SunControls->IsEnabled(); }
    static void Refresh(const TSharedRef<SDvtOperatorPanel>& Panel, ADvtPlayerController* C)
    { Panel->Status = ReadStatus(C); Panel->SlatePrepass(1.f); }
    static TSharedPtr<SButton> FindButton(const TSharedRef<SDvtOperatorPanel>& Panel, ECommand Command)
    {
        for (const auto& Entry : Panel->Buttons)
        {
            if (Entry.Command.Command == Command) { return Entry.Widget; }
        }
        return nullptr;
    }
    static bool ButtonEnabled(const TSharedRef<SDvtOperatorPanel>& Panel, ECommand Command)
    {
        Panel->SlatePrepass(1.f);
        for (const auto& B : Panel->Buttons) { if (B.Command.Command == Command) { return B.Widget->IsEnabled(); } }
        return false;
    }
    static float ButtonWidth(const TSharedRef<SDvtOperatorPanel>& Panel, ECommand Command)
    {
        Panel->SlatePrepass(1.f);
        for (const auto& B : Panel->Buttons) { if (B.Command.Command == Command) { return B.Widget->GetDesiredSize().X; } }
        return TNumericLimits<float>::Max();
    }
};

namespace
{
    struct FParkSpeedSample : UChaosVehicleMovementComponent
    {
        static void Set(UChaosVehicleMovementComponent& Movement, float ForwardSpeedCmPerSecond)
        {
            // Seed the captured speed without running a physics tick (S10 E4).
            const auto State = &FParkSpeedSample::VehicleState;
            (Movement.*State).ForwardSpeed = ForwardSpeedCmPerSecond;
        }
    };

    struct FOperatorWorld
    {
        UWorld* World;
        ADvtVehicle* Vehicle;
        ADvtPlayerController* Controller;
        UDvtOperatorSubsystem* Subsystem;
        FOperatorWorld()
        {
            const auto Values = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(true)
                .ShouldSimulatePhysics(false).CreateNavigation(false).CreateAISystem(false);
            World = UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Values);
            GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
            World->InitializeActorsForPlay(FURL());
            Vehicle = World->SpawnActor<ADvtVehicle>();
            for (int32 Count : {3,2,0})
            {
                auto* Car = World->SpawnActor<ADvtCarBody>();
                Car->AttachToActor(Vehicle,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
                for (int32 I = 0; I < Count; ++I)
                {
                    auto* Variant = NewObject<UDvtVariantComponent>(Car);
                    Car->AddInstanceComponent(Variant); Variant->SetupAttachment(Car->GetRootComponent());
                    Variant->SortOrder = I; Variant->RegisterComponent();
                }
                Vehicle->Cars.Add(Car);
            }
            Vehicle->DispatchBeginPlay();
            Controller = World->SpawnActor<ADvtPlayerController>();
            FDvtOperatorTestAccess::Link(Controller,Vehicle);
            Subsystem = World->GetSubsystem<UDvtOperatorSubsystem>();
        }
        ~FOperatorWorld()
        {
            World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtOperatorGates,"DynamicVRTemplate.S6.E1E8E9E10.Window",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtOperatorGates::RunTest(const FString&)
{
    FOperatorWorld F;
    TestTrue(TEXT("Drive controller with vehicle"),FindController(F.World) == F.Controller);
    TestFalse(TEXT("Automation cannot create a native window"),UDvtOperatorSubsystem::CanCreateWindow());
    F.Subsystem->ShowOperatorWindow(); F.Subsystem->Tick(0.1f);
    TestFalse(TEXT("Explicit show and tick stay windowless"),FDvtOperatorTestAccess::HasWindow(F.Subsystem));
    FDvtOperatorTestAccess::Link(F.Controller,nullptr);
    TestNull(TEXT("No vehicle cannot show"),FindController(F.World));
    F.World->DestroyActor(F.Controller);
    F.World->SpawnActor<APlayerController>();
    TestNull(TEXT("Calibration controller cannot show"),FindController(F.World));

    if (!FSlateApplication::IsInitialized()) { AddError(TEXT("Slate required")); return false; }
    const FPlacement Previous = FPlacement::Session();
    FPlacement::Session() = {};
    auto First = FDvtOperatorTestAccess::MakeWindow(F.Subsystem);
    TestTrue(TEXT("Never activates"),First->ActivationPolicy() == EWindowActivationPolicy::Never);
    TestFalse(TEXT("No initial focus"),First->IsFocusedInitially());
    TestTrue(TEXT("Default client size"),FVector2D(First->GetClientSizeInScreen()).Equals(FVector2D(560,860)));
    FPlacement::Session().Remember(FVector2D(120,150),FVector2D(600,700));
    auto Next = FDvtOperatorTestAccess::MakeWindow(F.Subsystem);
    TestTrue(TEXT("Remembered client size"),FVector2D(Next->GetClientSizeInScreen()).Equals(FVector2D(600,700)));
    TestTrue(TEXT("Remembered creation position"),FVector2D(Next->GetInitialDesiredPositionInScreen()).Equals(FVector2D(120,150)));
    FPlacement::Session() = Previous;
    auto Panel = SNew(SDvtOperatorPanel).Subsystem(F.Subsystem);
    TestFalse(TEXT("Panel takes no keyboard focus"),Panel->SupportsKeyboardFocus());
    TestTrue(TEXT("Buttons and scroll do not take focus"),FDvtOperatorTestAccess::ButtonsUnfocusable(Panel));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtOperatorPredicates,"DynamicVRTemplate.S6.E3E4.Predicates",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtOperatorPredicates::RunTest(const FString&)
{
    for (int32 Cars : {0,1,3}) for (int32 Variants : {0,1,2}) for (double Now : {0.0,0.4,0.5})
    {
        DvtSelection::FSelection S; TArray<int32> Counts; Counts.Init(Variants,Cars); S.Initialize(Counts,0);
        S.LastCarTime = S.LastVariantTime = 0;
        for (int32 I = -1; I <= Cars; ++I)
        {
            auto Copy = S;
            TestEqual(TEXT("Car select gate matches command"),S.CanSelectCar(I).bAccepted,Copy.SelectCar(I,Now));
        }
        for (int32 I = -1; I <= Variants; ++I)
        {
            auto Copy = S;
            TestEqual(TEXT("Variant select gate matches command"),S.CanSelectVariant(I).bAccepted,Copy.SelectVariant(I,Now));
        }
        for (int32 Direction : {-1,1})
        {
            auto Copy = S;
            TestEqual(TEXT("Car step gate matches command"),S.CanStepCar(Now,0.5).bAccepted,Copy.StepCar(Direction,Now,0.5));
            Copy = S;
            TestEqual(TEXT("Variant step gate matches command"),S.CanStepVariant(Now,0.5).bAccepted,Copy.StepVariant(Direction,Now,0.5));
        }
    }
    DvtSelection::FSelection S; S.Initialize({2,2,2},0);
    S.StepCar(1,0,0.5);
    TestEqual(TEXT("Cooldown tooltip"),S.CanStepCar(0.4,0.5).Reason,FString(TEXT("Switching\u2026")));
    TestTrue(TEXT("Absolute selection available during cooldown"),S.CanSelectCar(2).bAccepted);
    TestTrue(TEXT("Exact boundary enabled"),S.CanStepCar(0.5,0.5).bAccepted);
    TestEqual(TEXT("Current tooltip"),S.CanSelectCar(1).Reason,FString(TEXT("Current")));
    S.Initialize({1},0);
    TestEqual(TEXT("Single car tooltip"),S.CanStepCar(0,0.5).Reason,FString(TEXT("Only one car")));
    TestEqual(TEXT("Single variant tooltip"),S.CanStepVariant(0,0.5).Reason,FString(TEXT("Only one variant")));
    S.Initialize({0},0);
    TestEqual(TEXT("No variant tooltip"),S.CanStepVariant(0,0.5).Reason,FString(TEXT("No variants")));
    S.Initialize({},0);
    TestEqual(TEXT("No cars tooltip"),S.CanStepCar(0,0.5).Reason,FString(TEXT("No cars in this vehicle")));
    DvtDrive::FResetSequence Reset;
    const bool IdleGate = Reset.CanRequest().bAccepted;
    TestEqual(TEXT("Reset idle gate matches"),IdleGate,Reset.Request(0.3f,0.4f));
    const bool ActiveGate = Reset.CanRequest().bAccepted;
    TestEqual(TEXT("Reset active gate matches"),ActiveGate,Reset.Request(0.3f,0.4f));
    TestEqual(TEXT("Reset tooltip"),Reset.CanRequest().Reason,FString(TEXT("Reset in progress")));
    TestTrue(TEXT("Reapply idle"),CanReapply(true,false).bAccepted);
    TestEqual(TEXT("Missing component tooltip"),CanReapply(false,false).Reason,FString(TEXT("No alignment in this level")));
    TestEqual(TEXT("Finding tooltip"),CanReapply(true,true).Reason,FString(TEXT("Finding anchor\u2026")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtOperatorDispatch,"DynamicVRTemplate.S6.E2E5E8.Dispatch",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtOperatorDispatch::RunTest(const FString&)
{
    const ECommand Commands[] = {ECommand::PreviousCar,ECommand::NextCar,ECommand::PreviousVariant,ECommand::NextVariant,ECommand::Reset,ECommand::Reapply};
    for (ECommand Command : Commands)
    {
        FOperatorWorld KeyWorld, ButtonWorld;
        auto* C = KeyWorld.Controller;
        C->PreviousCarAction = NewObject<UInputAction>(C); C->NextCarAction = NewObject<UInputAction>(C);
        C->PreviousVariantAction = NewObject<UInputAction>(C); C->NextVariantAction = NewObject<UInputAction>(C);
        C->ResetAction = NewObject<UInputAction>(C); C->ReapplyAlignmentAction = NewObject<UInputAction>(C);
        UInputAction* Action = Command == ECommand::PreviousCar ? C->PreviousCarAction.Get() : Command == ECommand::NextCar ? C->NextCarAction.Get()
            : Command == ECommand::PreviousVariant ? C->PreviousVariantAction.Get() : Command == ECommand::NextVariant ? C->NextVariantAction.Get()
            : Command == ECommand::Reset ? C->ResetAction.Get() : C->ReapplyAlignmentAction.Get();
        auto* Inputs = NewObject<UEnhancedInputComponent>(C); C->InputComponent = Inputs; C->SetupInputComponent();
        int32 KeyReapply = 0, ButtonReapply = 0, Focus = 0, Bindings = 0;
        FDvtOperatorTestAccess::Reapply(C,[&](UVRCalAlignmentComponent*) { ++KeyReapply; return true; });
        FDvtOperatorTestAccess::Reapply(ButtonWorld.Controller,[&](UVRCalAlignmentComponent*) { ++ButtonReapply; return true; });
        FDvtOperatorTestAccess::Focus(ButtonWorld.Subsystem,[&]() { ++Focus; });
        for (const auto& Binding : Inputs->GetActionEventBindings())
        {
            if (Binding->GetAction() == Action)
            {
                TestTrue(TEXT("Key binds Started"),Binding->GetTriggerEvent() == ETriggerEvent::Started);
                Binding->Execute(FInputActionInstance(Action)); ++Bindings;
            }
        }
        ButtonWorld.Subsystem->PressButton({Command});
        TestEqual(TEXT("Exactly one key binding"),Bindings,1);
        TestEqual(TEXT("Same resulting car"),ButtonWorld.Vehicle->GetCarIndex(),KeyWorld.Vehicle->GetCarIndex());
        TestEqual(TEXT("Same resulting variant"),ButtonWorld.Vehicle->GetVariantIndex(),KeyWorld.Vehicle->GetVariantIndex());
        TestEqual(TEXT("Same car cooldown"),ButtonWorld.Vehicle->CanStepCar().bAccepted,KeyWorld.Vehicle->CanStepCar().bAccepted);
        TestEqual(TEXT("Same variant cooldown"),ButtonWorld.Vehicle->CanStepVariant().bAccepted,KeyWorld.Vehicle->CanStepVariant().bAccepted);
        TestTrue(TEXT("Same reset phase"),FDvtOperatorTestAccess::Phase(C) == FDvtOperatorTestAccess::Phase(ButtonWorld.Controller));
        TestEqual(TEXT("Same reapply calls"),ButtonReapply,KeyReapply);
        TestEqual(TEXT("Focus restored once"),Focus,1);
        if (Command == ECommand::Reapply) { TestEqual(TEXT("One reapply command"),ButtonReapply,1); }
    }
    FOperatorWorld F;
    int32 Focus = 0; FDvtOperatorTestAccess::Focus(F.Subsystem,[&]() { ++Focus; });
    F.Subsystem->PressButton({ECommand::SelectVariant,2});
    F.Subsystem->PressButton({ECommand::SelectCar,1});
    TestEqual(TEXT("Clamped variant"),F.Vehicle->GetVariantIndex(),1);
    F.Subsystem->PressButton({ECommand::SelectCar,2});
    TestEqual(TEXT("Third car selected"),F.Vehicle->GetCarIndex(),2);
    TestTrue(TEXT("Current selection style"),Style(F.Controller,{ECommand::SelectCar,2}) == EStyle::Current);
    F.Subsystem->PressButton({ECommand::SelectCar,0});
    TestEqual(TEXT("Requested variant restored"),F.Vehicle->GetVariantIndex(),2);
    F.Subsystem->PressButton({ECommand::SelectCar,0});
    TestEqual(TEXT("Rejected current command still restores focus"),Focus,5);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtOperatorStatus,"DynamicVRTemplate.S6.E6E7.Status",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtOperatorStatus::RunTest(const FString&)
{
    FOperatorWorld F;
    auto Status = ReadStatus(F.Controller);
    TestEqual(TEXT("Empty car name fallback and count"),Status.Car,FString(TEXT("Car 1 (1/3)")));
    TestEqual(TEXT("Empty variant name fallback and count"),Status.Variant,FString(TEXT("Variant 1 (1/3)")));
    F.Vehicle->Cars[0]->DisplayName = FText::FromString(TEXT("Sample"));
    TestEqual(TEXT("Authored car name"),ReadStatus(F.Controller).Car,FString(TEXT("Sample (1/3)")));
    F.Controller->SelectCar(2);
    TestEqual(TEXT("No variants state"),ReadStatus(F.Controller).Variant,FString(TEXT("No variants")));
    TestEqual(TEXT("Applied state"),AlignmentText(true,true,false,TEXT(""),false),FString(TEXT("Applied")));
    TestEqual(TEXT("Reason unchanged with anchor suffix"),AlignmentText(true,false,true,TEXT("Check origin"),true),FString(TEXT("Needs check \u2014 Check origin \u00b7 Finding anchor\u2026")));
    TestEqual(TEXT("No saved state"),AlignmentText(true,false,false,TEXT(""),false),FString(TEXT("No saved alignment")));
    TestEqual(TEXT("No component state"),AlignmentText(false,false,false,TEXT(""),false),FString(TEXT("No alignment in this level")));
    TestEqual(TEXT("No pawn means tracking off"),ReadStatus(F.Controller).LeftHand,FString(TEXT("Hand tracking off")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtOperatorTrackedHands,"DynamicVRTemplate.S8.E5.OperatorHands",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtOperatorTrackedHands::RunTest(const FString&)
{
    FOperatorWorld F;
    TestEqual(TEXT("Missing pawn left"),ReadStatus(F.Controller).LeftHand,FString(TEXT("Hand tracking off")));
    TestEqual(TEXT("Missing pawn right"),ReadStatus(F.Controller).RightHand,FString(TEXT("Hand tracking off")));
    auto* Pawn = F.World->SpawnActor<ADvtVRPawn>();
    F.Controller->Possess(Pawn);
    for (EControllerHand Hand : {EControllerHand::Left, EControllerHand::Right})
    { FDvtTrackedHandTestAccess::Sample(Pawn,Hand,false,false); }
    TestEqual(TEXT("Unavailable left"),ReadStatus(F.Controller).LeftHand,FString(TEXT("Hand tracking off")));
    TestEqual(TEXT("Unavailable right"),ReadStatus(F.Controller).RightHand,FString(TEXT("Hand tracking off")));
    FDvtTrackedHandTestAccess::Sample(Pawn,EControllerHand::Left,true,true);
    FDvtTrackedHandTestAccess::Sample(Pawn,EControllerHand::Right,true,false);
    TestEqual(TEXT("Left tracked"),ReadStatus(F.Controller).LeftHand,FString(TEXT("Tracked")));
    TestEqual(TEXT("Right lost"),ReadStatus(F.Controller).RightHand,FString(TEXT("Not tracked")));
    F.Controller->UnPossess();
    TestEqual(TEXT("Unpossessed pawn ignored"),ReadStatus(F.Controller).LeftHand,FString(TEXT("Hand tracking off")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtOperatorDesign,"DynamicVRTemplate.S6.E11E12E13.Design",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtOperatorDesign::RunTest(const FString&)
{
    FOperatorWorld F;
    const ECommand Commands[] = {ECommand::PreviousCar,ECommand::NextCar,ECommand::PreviousVariant,ECommand::NextVariant,ECommand::SelectCar,ECommand::SelectVariant,ECommand::Reset,ECommand::Reapply};
    for (EVRCalAlignmentState State : {EVRCalAlignmentState::Applied,EVRCalAlignmentState::NeedsCheck,EVRCalAlignmentState::NoSavedValue})
    {
        F.Vehicle->Alignment->State = State;
        int32 Primaries = 0;
        for (ECommand Command : Commands)
        {
            if (Style(F.Controller,{Command,0}) == EStyle::Primary)
            { ++Primaries; TestTrue(TEXT("Only reapply can be primary"),Command == ECommand::Reapply); }
        }
        TestEqual(TEXT("At most one primary, needs check only"),Primaries,State == EVRCalAlignmentState::NeedsCheck ? 1 : 0);
    }
    TestTrue(TEXT("Regular secondary"),Style(F.Controller,{ECommand::NextCar}) == EStyle::Secondary);
    F.Controller->NextCar();
    TestTrue(TEXT("Cooldown disabled style"),Style(F.Controller,{ECommand::NextCar}) == EStyle::Disabled);
    const FLinearColor Colors[] = {DvtUiStyle::Window,DvtUiStyle::Background,DvtUiStyle::Selected,DvtUiStyle::Line,DvtUiStyle::ButtonOutline,DvtUiStyle::Text,DvtUiStyle::SecondaryText,DvtUiStyle::Accent,DvtUiStyle::Header,DvtUiStyle::Applied,DvtUiStyle::NeedsCheck};
    const TCHAR* Hex[] = {TEXT("0b0f17"),TEXT("131a26"),TEXT("1c2534"),TEXT("2e3a4e"),TEXT("66748a"),TEXT("eef2f7"),TEXT("9aa6b8"),TEXT("5b8cff"),TEXT("0d2a66"),TEXT("3cc285"),TEXT("f2b544")};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Colors); ++I)
    { TestTrue(TEXT("Exact palette sRGB"),Colors[I].ToFColorSRGB() == FColor::FromHex(Hex[I])); }
    for (EStyle Kind : {EStyle::Primary,EStyle::Secondary,EStyle::Disabled,EStyle::Current})
    {
        const auto Button = ButtonStyle(Kind);
        TestTrue(TEXT("Rounded corners 6 px"),Button.Normal.OutlineSettings.CornerRadii == FVector4(6,6,6,6));
        TestEqual(TEXT("Outline 1 px"),Button.Normal.OutlineSettings.Width,1.f);
        TestTrue(TEXT("Disabled drawing uses same brush"),Button.Disabled.TintColor == Button.Normal.TintColor);
    }
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    for (ECommand Command : Commands)
    {
        const double Width = Measure->Measure(Label(Command),Font(14)).X + Measure->Measure(Key(Command),Font(12)).X + 32;
        TestTrue(TEXT("Button name plus key fits default panel"),Width < 232);
    }
    for (const TCHAR* Text : {TEXT("Hand tracking off"),TEXT("Not tracked"),TEXT("No alignment in this level")})
    { TestTrue(TEXT("Status fits one line"),Measure->Measure(Text,Font(14)).X < 400); }
    TestTrue(TEXT("Long name requires ellipsis"),Measure->Measure(FString::ChrN(50,TEXT('W')),Font(20,true)).X > 456);
    auto Panel = SNew(SDvtOperatorPanel).Subsystem(F.Subsystem);
    auto LongText = FDvtOperatorTestAccess::LongStatus(Panel);
    auto Constrained = SNew(SBox).WidthOverride(456).HeightOverride(24)[LongText];
    Constrained->SlatePrepass(1.f);
    TestEqual(TEXT("Long status stays in constrained row"),Constrained->GetDesiredSize().X,456.f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtSunPanel,"DynamicVRTemplate.S9.E6.Panel",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtSunPanel::RunTest(const FString&)
{
    FOperatorWorld F;
    auto EmptyPanel = SNew(SDvtOperatorPanel).Subsystem(F.Subsystem);
    TestFalse(TEXT("Missing sun disables controls"),FDvtOperatorTestAccess::SunEnabled(EmptyPanel));
    TestEqual(TEXT("Missing sun status line"),ReadStatus(F.Controller).Sun,FString(TEXT("No sun in this level")));
    auto* Light = F.World->SpawnActor<ADirectionalLight>();
    auto* Component = CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
    Component->SetMobility(EComponentMobility::Movable);
    Light->SetActorRotation(FRotator(-35,300,0));
    F.Controller->DispatchBeginPlay();
    auto Panel = SNew(SDvtOperatorPanel).Subsystem(F.Subsystem);
    TestTrue(TEXT("Movable sun enables controls"),FDvtOperatorTestAccess::SunEnabled(Panel));
    TestTrue(TEXT("All new buttons unfocusable"),FDvtOperatorTestAccess::ButtonsUnfocusable(Panel));
    for (ECommand Command : {ECommand::LowerSun,ECommand::RaiseSun,ECommand::PreviousAzimuth,ECommand::NextAzimuth})
    { TestTrue(TEXT("Step label fits its 40 px button"),FDvtOperatorTestAccess::ButtonWidth(Panel,Command) <= 40); }
    for (int32 Axis : {0,1})
    { TestFalse(TEXT("Slider unfocusable"),FDvtOperatorTestAccess::Slider(Panel,Axis)->SupportsKeyboardFocus()); }
    F.Controller->SetSunAngles(0,120);
    TestFalse(TEXT("Lower disabled at horizon"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::LowerSun));
    TestTrue(TEXT("Raise enabled at horizon"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::RaiseSun));
    F.Controller->SetSunAngles(90,120);
    TestTrue(TEXT("Lower enabled at zenith"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::LowerSun));
    TestFalse(TEXT("Raise disabled at zenith"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::RaiseSun));
    int32 Focus = 0; FDvtOperatorTestAccess::Focus(F.Subsystem,[&]() { ++Focus; });
    F.Controller->SetSunAngles(35,0);
    F.Subsystem->PressButton({ECommand::PreviousAzimuth});
    float Elevation, Azimuth; F.Controller->GetSunAngles(Elevation,Azimuth);
    TestTrue(TEXT("Minus azimuth wraps"),FMath::IsNearlyEqual(Azimuth,359.f));
    F.Subsystem->PressButton({ECommand::NextAzimuth});
    F.Controller->GetSunAngles(Elevation,Azimuth);
    TestTrue(TEXT("Plus azimuth wraps"),FMath::IsNearlyZero(Azimuth));
    F.Subsystem->PressButton({ECommand::LowerSun});
    F.Controller->GetSunAngles(Elevation,Azimuth);
    TestTrue(TEXT("Minus elevation steps one degree"),FMath::IsNearlyEqual(Elevation,34.f));
    F.Subsystem->PressButton({ECommand::RaiseSun});
    F.Subsystem->PressButton({ECommand::ResetSun});
    TestTrue(TEXT("Default button restores level rotation"),Light->GetActorRotation().Equals(FRotator(-35,300,0)));
    TestEqual(TEXT("All buttons restore focus"),Focus,5);

    FDvtOperatorTestAccess::Refresh(Panel,F.Controller);
    const auto Slider = FDvtOperatorTestAccess::Slider(Panel,0);
    const auto Geometry = FGeometry::MakeRoot(FVector2D(200,40),FSlateLayoutTransform());
    const TSet<FKey> Pressed = {EKeys::LeftMouseButton};
    const FPointerEvent Mouse(0,FVector2D(100,20),FVector2D(100,20),Pressed,EKeys::LeftMouseButton,0,FModifierKeysState());
    TestTrue(TEXT("Slider handles mouse down"),Slider->OnMouseButtonDown(Geometry,Mouse).IsEventHandled());
    F.Controller->GetSunAngles(Elevation,Azimuth);
    TestTrue(TEXT("Slider updates light immediately in degrees"),FMath::IsNearlyEqual(Elevation,45.f));
    Light->SetActorRotation(FRotator(-25,250,0));
    FDvtOperatorTestAccess::Refresh(Panel,F.Controller);
    TestEqual(TEXT("During drag keeps slider value"),Slider->GetValue(),45.f);
    Slider->OnMouseCaptureLost(FCaptureLostEvent(0,0));
    Panel->SlatePrepass(1.f);
    TestEqual(TEXT("Release restores game focus"),Focus,6);
    TestTrue(TEXT("After release reads live light"),FMath::IsNearlyEqual(Slider->GetValue(),25.f));
    Component->SetMobility(EComponentMobility::Stationary);
    FDvtOperatorTestAccess::Refresh(Panel,F.Controller);
    TestFalse(TEXT("Immovable sun disables controls"),FDvtOperatorTestAccess::SunEnabled(Panel));
    TestEqual(TEXT("Immovable status line"),ReadStatus(F.Controller).Sun,FString(TEXT("Sun light is not movable")));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtParkedInputs,"DynamicVRTemplate.S10.E1E2E3E7.Inputs",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtParkedInputs::RunTest(const FString&)
{
    FOperatorWorld F;
    auto* Movement = F.Vehicle->GetVehicleMovementComponent();
    F.Vehicle->ApplySteering(0.4f);
    const FQuat DrivingWheelRotation = F.Vehicle->SteeringWheelPivot->GetRelativeRotation().Quaternion();
    F.Vehicle->ApplySteering(0.f);
    FDvtOperatorTestAccess::Pedals(F.Controller,0.6f,0.2f);
    F.Controller->Park();
    TestTrue(TEXT("Vehicle is parked"),F.Vehicle->IsParked());
    TestTrue(TEXT("Chaos is parked"),Movement->IsParked());
    TestEqual(TEXT("Parking clears held throttle"),Movement->GetThrottleInput(),0.f);
    TestEqual(TEXT("Parking clears held brake"),Movement->GetBrakeInput(),0.f);
    FDvtOperatorTestAccess::Pedals(F.Controller,0.7f,0.3f);
    TestEqual(TEXT("Parked throttle ignored"),Movement->GetThrottleInput(),0.f);
    TestEqual(TEXT("Parked brake ignored"),Movement->GetBrakeInput(),0.f);

    F.Vehicle->ApplySteering(0.4f);
    TestEqual(TEXT("Parked steering reaches Chaos"),Movement->GetSteeringInput(),0.4f);
    TestTrue(TEXT("Wheel rotates as it does in Drive"),
        F.Vehicle->SteeringWheelPivot->GetRelativeRotation().Quaternion().Equals(DrivingWheelRotation));
    F.Controller->Park();
    TestTrue(TEXT("Repeated Park stays parked"),F.Vehicle->IsParked() && Movement->IsParked());
    TestEqual(TEXT("Repeated Park preserves steering"),Movement->GetSteeringInput(),0.4f);

    F.Controller->Drive();
    TestFalse(TEXT("Vehicle is driving"),F.Vehicle->IsParked());
    TestFalse(TEXT("Chaos released parking brakes"),Movement->IsParked());
    TestEqual(TEXT("Drive starts with zero throttle"),Movement->GetThrottleInput(),0.f);
    TestEqual(TEXT("Drive starts with zero brake"),Movement->GetBrakeInput(),0.f);
    FDvtOperatorTestAccess::Pedals(F.Controller,0.7f,0.3f);
    TestEqual(TEXT("Next throttle reaches Chaos"),Movement->GetThrottleInput(),0.7f);
    TestEqual(TEXT("Next brake reaches Chaos"),Movement->GetBrakeInput(),0.3f);
    F.Controller->Drive();
    TestFalse(TEXT("Repeated Drive stays driving"),F.Vehicle->IsParked() || Movement->IsParked());
    TestEqual(TEXT("Repeated Drive preserves throttle"),Movement->GetThrottleInput(),0.7f);
    TestEqual(TEXT("Repeated Drive preserves brake"),Movement->GetBrakeInput(),0.3f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtParkedSpeed,"DynamicVRTemplate.S10.E4.SpeedLimit",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtParkedSpeed::RunTest(const FString&)
{
    TestTrue(TEXT("Stationary at zero limit"),DvtDrive::CanParkAtSpeed(0.f,0.f));
    TestTrue(TEXT("Exactly 5 km/h accepted"),DvtDrive::CanParkAtSpeed(138.88889f,5.f));
    TestTrue(TEXT("Exactly 5 km/h in reverse accepted"),DvtDrive::CanParkAtSpeed(-138.88889f,5.f));
    TestFalse(TEXT("Above 5 km/h rejected"),DvtDrive::CanParkAtSpeed(139.f,5.f));
    TestFalse(TEXT("Above 5 km/h in reverse rejected"),DvtDrive::CanParkAtSpeed(-139.f,5.f));

    FOperatorWorld F;
    auto* Movement = F.Vehicle->GetVehicleMovementComponent();
    FParkSpeedSample::Set(*Movement,150.f);
    TestFalse(TEXT("Moving vehicle cannot park"),F.Vehicle->CanPark().bAccepted);
    TestEqual(TEXT("Reason to stop"),F.Vehicle->CanPark().Reason,FString(TEXT("Stop the car first")));
    FDvtOperatorTestAccess::Pedals(F.Controller,0.7f,0.3f);
    F.Controller->Park();
    TestFalse(TEXT("Rejected Park leaves vehicle driving"),F.Vehicle->IsParked() || Movement->IsParked());
    TestEqual(TEXT("Rejected Park preserves throttle"),Movement->GetThrottleInput(),0.7f);
    TestEqual(TEXT("Rejected Park preserves brake"),Movement->GetBrakeInput(),0.3f);

    F.Vehicle->ParkMaxSpeedKmh = 6.f;
    F.Controller->Park();
    TestTrue(TEXT("Configured limit is used"),F.Vehicle->IsParked() && Movement->IsParked());
    FParkSpeedSample::Set(*Movement,-200.f);
    TestTrue(TEXT("Drive can release Park at any speed"),F.Vehicle->CanDrive().bAccepted);
    F.Controller->Drive();
    TestFalse(TEXT("Drive has no speed gate"),F.Vehicle->IsParked() || Movement->IsParked());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtParkedLifecycle,"DynamicVRTemplate.S10.E5E6.Lifecycle",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtParkedLifecycle::RunTest(const FString&)
{
    FOperatorWorld F;
    TestFalse(TEXT("Defaults to driving"),F.Vehicle->IsParked() || F.Vehicle->GetVehicleMovementComponent()->IsParked());
    auto* Vehicle = F.World->SpawnActor<ADvtVehicle>();
    auto* Movement = Vehicle->GetVehicleMovementComponent();
    auto* StartParked = FindFProperty<FBoolProperty>(ADvtVehicle::StaticClass(),TEXT("bParked"));
    if (!TestNotNull(TEXT("Authored parked property"),StartParked)) { return false; }
    StartParked->SetPropertyValue_InContainer(Vehicle,true);
    FParkSpeedSample::Set(*Movement,200.f);
    Vehicle->Cars.Add(F.World->SpawnActor<ADvtCarBody>());
    Vehicle->DispatchBeginPlay();
    TestTrue(TEXT("Starts parked without checking speed"),Vehicle->IsParked() && Movement->IsParked());

    const FTransform Target(FVector(500,0,20));
    Vehicle->TeleportForReset(Target);
    TestTrue(TEXT("Reset teleports the vehicle"),Vehicle->GetActorLocation().Equals(Target.GetLocation()));
    TestTrue(TEXT("Reset preserves Park"),Vehicle->IsParked() && Movement->IsParked());

    F.Controller->Park();
    F.Controller->SelectVariant(1);
    F.Controller->SelectCar(1);
    TestTrue(TEXT("Selection preserves Park"),F.Vehicle->IsParked() && F.Vehicle->GetVehicleMovementComponent()->IsParked());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtParkedPanel,"DynamicVRTemplate.S10.E8.Panel",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtParkedPanel::RunTest(const FString&)
{
    FOperatorWorld F;
    const auto Panel = SNew(SDvtOperatorPanel).Subsystem(F.Subsystem);
    const auto Drive = FDvtOperatorTestAccess::FindButton(Panel,ECommand::Drive);
    const auto Park = FDvtOperatorTestAccess::FindButton(Panel,ECommand::Park);
    if (!TestTrue(TEXT("Drive and Park widgets are present"),Drive.IsValid() && Park.IsValid())) { return false; }
    TestFalse(TEXT("Drive cannot take keyboard focus"),Drive->SupportsKeyboardFocus());
    TestFalse(TEXT("Park cannot take keyboard focus"),Park->SupportsKeyboardFocus());
    TestTrue(TEXT("Drive is Current while driving"),Style(F.Controller,{ECommand::Drive}) == EStyle::Current);
    TestFalse(TEXT("Drive button disabled while driving"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::Drive));
    TestEqual(TEXT("Driving status"),ReadStatus(F.Controller).DriveState,FString(TEXT("Driving")));

    auto* Movement = F.Vehicle->GetVehicleMovementComponent();
    FParkSpeedSample::Set(*Movement,150.f);
    TestFalse(TEXT("Park button disabled while moving"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::Park));
    TestTrue(TEXT("Park uses the disabled style"),Style(F.Controller,{ECommand::Park}) == EStyle::Disabled);
    const auto Tooltip = Park->GetToolTip();
    if (!TestTrue(TEXT("Park has a tooltip"),Tooltip.IsValid())) { return false; }
    TestEqual(TEXT("Park tooltip shows the speed rejection"),StaticCastSharedRef<SToolTip>(Tooltip->AsWidget())->GetTextTooltip().ToString(),
        FString(TEXT("Park \u2014 Stop the car first")));

    FParkSpeedSample::Set(*Movement,0.f);
    int32 FocusRestorations = 0;
    FDvtOperatorTestAccess::Focus(F.Subsystem,[&]() { ++FocusRestorations; });
    TestTrue(TEXT("Park button enabled at rest"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::Park));
    Park->SimulateClick();
    TestTrue(TEXT("Park button parks the vehicle"),F.Vehicle->IsParked() && Movement->IsParked());
    TestEqual(TEXT("Parked status"),ReadStatus(F.Controller).DriveState,FString(TEXT("Parked")));
    TestTrue(TEXT("Park is Current while parked"),Style(F.Controller,{ECommand::Park}) == EStyle::Current);
    TestFalse(TEXT("Park button disabled while parked"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::Park));
    TestTrue(TEXT("Drive enabled while parked"),FDvtOperatorTestAccess::ButtonEnabled(Panel,ECommand::Drive));
    Drive->SimulateClick();
    TestFalse(TEXT("Drive button releases Park"),F.Vehicle->IsParked() || Movement->IsParked());
    TestEqual(TEXT("Both clicks restore game focus"),FocusRestorations,2);
    return true;
}
#endif
