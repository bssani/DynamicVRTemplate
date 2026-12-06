#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Drive/DvtSunLogic.h"
#include "Drive/DvtPlayerController.h"
#include "Drive/DvtVehicle.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
    struct FSunWorld
    {
        UWorld* World;
        FSunWorld()
        {
            const auto Values = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(true)
                .ShouldSimulatePhysics(false).CreateNavigation(false).CreateAISystem(false);
            World = UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Values);
            GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
            World->InitializeActorsForPlay(FURL());
            World->SpawnActor<ADvtVehicle>();
        }
        ~FSunWorld() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
        ADirectionalLight* Light(bool bSun, int32 Index = 0, EComponentMobility::Type Mobility = EComponentMobility::Movable)
        {
            auto* Light = World->SpawnActor<ADirectionalLight>();
            auto* Component = CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
            Component->bAtmosphereSunLight = bSun;
            Component->AtmosphereSunLightIndex = Index;
            Component->SetMobility(Mobility);
            return Light;
        }
        ADvtPlayerController* Controller()
        {
            auto* Controller = World->SpawnActor<ADvtPlayerController>();
            Controller->DispatchBeginPlay();
            return Controller;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtSunConversion,"DynamicVRTemplate.S9.E1.Conversion",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtSunConversion::RunTest(const FString&)
{
    const FRotator Rotation = DvtSun::ToRotation(35,120);
    TestEqual(TEXT("Pitch points down"),Rotation.Pitch,-35.0);
    TestEqual(TEXT("Yaw points away from sun"),Rotation.Yaw,300.0);
    TestEqual(TEXT("Roll removed"),Rotation.Roll,0.0);
    for (const DvtSun::FAngles Input : {DvtSun::FAngles{35,120}, {0,0}, {90,217}, {10,359.6f}})
    {
        const auto Output = DvtSun::FromRotation(DvtSun::ToRotation(Input.ElevationDeg,Input.AzimuthDeg));
        TestTrue(TEXT("Elevation round trip"),FMath::IsNearlyEqual(Output.ElevationDeg,Input.ElevationDeg));
        TestTrue(TEXT("Azimuth round trip"),FMath::IsNearlyEqual(Output.AzimuthDeg,Input.AzimuthDeg));
    }
    const auto Below = DvtSun::FromRotation(FRotator(10,180,0));
    TestEqual(TEXT("Below horizon clamps to zero"),Below.ElevationDeg,0.f);
    const auto Clamped = DvtSun::FromRotation(DvtSun::ToRotation(120,-30));
    TestEqual(TEXT("Elevation clamps to 90"),Clamped.ElevationDeg,90.f);
    TestEqual(TEXT("Azimuth wraps to 330"),Clamped.AzimuthDeg,330.f);
    TestEqual(TEXT("Full turn wraps to zero"),DvtSun::FromRotation(DvtSun::ToRotation(0,360)).AzimuthDeg,0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtSunSelection,"DynamicVRTemplate.S9.E3.Selection",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtSunSelection::RunTest(const FString&)
{
    FSunWorld F;
    auto* Ordinary = F.Light(false);
    auto* Secondary = F.Light(true,1);
    auto* Sun = F.Light(true);
    auto* LaterSun = F.Light(true);
    const FRotator OtherRotation = Ordinary->GetActorRotation();
    auto* Controller = F.Controller();
    TestTrue(TEXT("Movable sun available"),Controller->HasControllableSun());
    Controller->SetSunAngles(35,120);
    TestTrue(TEXT("First atmosphere sun index zero selected"),Sun->GetActorRotation().Equals(FRotator(-35,300,0)));
    TestTrue(TEXT("Ordinary light untouched"),Ordinary->GetActorRotation().Equals(OtherRotation));
    TestTrue(TEXT("Second atmosphere sun untouched"),Secondary->GetActorRotation().Equals(OtherRotation));
    TestTrue(TEXT("Later matching sun untouched"),LaterSun->GetActorRotation().Equals(OtherRotation));
    F.World->DestroyActor(Sun);
    TestFalse(TEXT("Destroyed light does not trigger reselection"),Controller->HasControllableSun());
    Controller->SetSunAngles(20,30);
    TestTrue(TEXT("No fallback after destruction"),Ordinary->GetActorRotation().Equals(OtherRotation));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtSunCommands,"DynamicVRTemplate.S9.E2E5.Commands",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtSunCommands::RunTest(const FString&)
{
    FSunWorld F;
    auto* Light = F.Light(false);
    auto* Other = F.Light(false);
    Light->SetActorRotation(FRotator(10,25,15));
    const FRotator Original = Light->GetActorRotation();
    const FRotator OtherOriginal = Other->GetActorRotation();
    auto* Controller = F.Controller();
    Controller->SetSunAngles(120,-30);
    TestTrue(TEXT("Command clamps and wraps"),Light->GetActorQuat().Equals(FRotator(-90,510,0).Quaternion(),1.e-5));
    TestTrue(TEXT("Fallback changes first light only"),Other->GetActorRotation().Equals(OtherOriginal));
    Controller->ResetSun();
    TestTrue(TEXT("Default restores below horizon pitch and roll"),Light->GetActorRotation().Equals(Original));
    float Elevation = -1, Azimuth = -1;
    Light->SetActorRotation(FRotator(-42,250,0));
    Controller->GetSunAngles(Elevation,Azimuth);
    TestTrue(TEXT("Reads external elevation change"),FMath::IsNearlyEqual(Elevation,42.f));
    TestTrue(TEXT("Reads external azimuth change"),FMath::IsNearlyEqual(Azimuth,70.f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtSunUnavailable,"DynamicVRTemplate.S9.E3E4.Unavailable",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtSunUnavailable::RunTest(const FString&)
{
    for (const auto Mobility : {EComponentMobility::Static,EComponentMobility::Stationary,EComponentMobility::Movable})
    {
        FSunWorld F;
        auto* Light = Mobility == EComponentMobility::Movable ? nullptr : F.Light(true,0,Mobility);
        const FRotator Original = Light ? Light->GetActorRotation() : FRotator::ZeroRotator;
        auto* Controller = F.Controller();
        TestFalse(TEXT("Missing or immovable sun unavailable"),Controller->HasControllableSun());
        TestEqual(TEXT("Unavailable reason"),Controller->CanControlSun().Reason,
            FString(Light ? TEXT("Sun light is not movable") : TEXT("No sun in this level")));
        Controller->SetSunAngles(35,120); Controller->ResetSun(); Controller->SetSunAngles(10,30);
        if (Light)
        {
            TestTrue(TEXT("Unavailable commands preserve rotation"),Light->GetActorRotation().Equals(Original));
            TestTrue(TEXT("Mobility unchanged"),Light->GetLightComponent()->Mobility == Mobility);
        }
    }
    return true;
}
#endif
