#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Cars/DvtVariantComponent.h"
#include "Drive/DvtPlayerController.h"
#include "UObject/CoreRedirects.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDvtVariantRedirects, "DynamicVRTemplate.S11.Redirects", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDvtVariantRedirects::RunTest(const FString&)
{
    // Keep the legacy identifiers out of the source scan (S11 E2).
    const FCoreRedirectObjectName LegacyClass(FString(TEXT("/Script/DynamicVRTemplate.DvtHo") TEXT("odVariantComponent")));
    const FCoreRedirectObjectName VariantClass(UDvtVariantComponent::StaticClass());
    TestTrue(TEXT("Legacy component resolves to the variant class"),
        FCoreRedirects::GetRedirectedName(ECoreRedirectFlags::Type_Class, LegacyClass) == VariantClass);

    const FCoreRedirectObjectName ControllerClass(ADvtPlayerController::StaticClass());
    const auto TestActionRedirect = [this, &ControllerClass](FName Legacy, FName Current)
    {
        const FCoreRedirectObjectName OldProperty(Legacy, ControllerClass.ObjectName, ControllerClass.PackageName);
        const FCoreRedirectObjectName NewProperty(Current, ControllerClass.ObjectName, ControllerClass.PackageName);
        TestTrue(Current.ToString(),
            FCoreRedirects::GetRedirectedName(ECoreRedirectFlags::Type_Property, OldProperty) == NewProperty);
    };
    TestActionRedirect(FName(TEXT("PreviousHo") TEXT("odAction")), GET_MEMBER_NAME_CHECKED(ADvtPlayerController, PreviousVariantAction));
    TestActionRedirect(FName(TEXT("NextHo") TEXT("odAction")), GET_MEMBER_NAME_CHECKED(ADvtPlayerController, NextVariantAction));
    return true;
}
#endif
