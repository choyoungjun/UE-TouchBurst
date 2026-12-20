#include "TouchBurstState.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTouchBurstPointerTest,"TouchBurst.Input.ScaledTouches",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTouchBurstPointerTest::RunTest(const FString&)
{
    FTouchBurstState State;
    const FGeometry G = FGeometry::MakeRoot(FVector2f(400,200), FSlateLayoutTransform(2.f,FVector2f(30,50)));
    auto Touch = [](uint32 I, FVector2f Point){return FPointerEvent(0u,I,Point,Point,1.f,false);};
    TestTrue(TEXT("Finger one"),State.Press(G,Touch(0,{230,250})));
    TestTrue(TEXT("Finger two"),State.Press(G,Touch(1,{630,150})));
    if (!TestEqual(TEXT("Both active"),State.Items.Num(),2)) return false;
    TestTrue(TEXT("Origin and DPI"),State.Items[0].UV.Equals(FVector2f(.25f,.5f)));
    TestTrue(TEXT("Independent position"),State.Items[1].UV.Equals(FVector2f(.75f,.25f)));
    TestFalse(TEXT("Outside"),State.Press(G,Touch(2,{29,60})));
    TestTrue(TEXT("Top edge"),State.Press(G,Touch(2,{30,50})));
    TestFalse(TEXT("No geometry"),State.Press(FGeometry(),Touch(0,{0,0})));
    const TSet<FKey> Keys;
    auto Click=[&](FKey Button){return State.Press(G,FPointerEvent(0u,FVector2f(70,85),FVector2f(70,85),Keys,Button,0.f,FModifierKeysState()));};
    TestFalse(TEXT("Ignore right"),Click(EKeys::RightMouseButton));
    TestTrue(TEXT("Allow left"),Click(EKeys::LeftMouseButton));
    State.bMouse=false;
    TestFalse(TEXT("Mouse off"),Click(EKeys::LeftMouseButton));
    TestTrue(TEXT("Touch still works"),State.Press(G,Touch(3,{50,55})));
    State.bMultiTouch=false;
    TestFalse(TEXT("Secondary finger off"),State.Press(G,Touch(1,{50,55})));
    TestTrue(TEXT("Primary finger on"),State.Press(G,Touch(0,{50,55})));
    State.bEnabled=false;
    TestFalse(TEXT("Disabled"),State.Press(G,Touch(0,{150,200})));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTouchBurstLifetimeTest,"TouchBurst.State.LifetimeAndLimits",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTouchBurstLifetimeTest::RunTest(const FString&)
{
    FTouchBurstState State;
    State.Capacity=2;
    State.Style.Duration=.5f;
    State.Add({0,0});
    State.Add({.25,.25});
    State.Advance(.25f);
    State.Style.Duration=1.f;
    State.Style.Sparks=200;
    State.Add({1,1});
    if (!TestEqual(TEXT("Bounded"),State.Items.Num(),2)) return false;
    TestEqual(TEXT("Oldest discarded"),State.Items[0].UV.X,.25f);
    TestEqual(TEXT("Spark limit"),State.Items[1].Style.Sparks,32);
    State.Advance(.25f);
    TestEqual(TEXT("Independent expiry"),State.Items.Num(),1);
    State.Advance(.75f);
    TestEqual(TEXT("Empty after effect"),State.Items.Num(),0);
    return true;
}
#endif
