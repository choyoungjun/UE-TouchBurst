#pragma once
#include "TouchBurstSubsystem.h"
#include "Input/Events.h"
#include "Layout/Geometry.h"

struct FBurstSample
{
    FVector2f UV;
    FTouchBurstStyle Style;
    float Age;
    float Phase;
};

struct FTouchBurstState
{
    TArray<FBurstSample> Items;
    FTouchBurstStyle Style;
    int32 Capacity = 16;
    bool bEnabled = true;
    bool bMouse = true;
    bool bMultiTouch = true;
    uint32 Serial = 0;

    bool CanAdd(FVector2D UV) const
    {
        return bEnabled && !UV.ContainsNaN() && UV.X >= 0 && UV.Y >= 0 && UV.X <= 1 && UV.Y <= 1;
    }

    bool Add(FVector2D UV)
    {
        if (!CanAdd(UV)) return false;
        FTouchBurstStyle Safe = Style;
        Safe.Radius = FMath::Clamp(Safe.Radius, 8.f, 512.f);
        Safe.Duration = FMath::Clamp(Safe.Duration, .1f, 3.f);
        Safe.Sparks = FMath::Clamp(Safe.Sparks, 0, 32);
        if (!FMath::IsFinite(Safe.Tint.R) || !FMath::IsFinite(Safe.Tint.G) || !FMath::IsFinite(Safe.Tint.B) || !FMath::IsFinite(Safe.Tint.A)) Safe.Tint = FLinearColor::White;
        const int32 Limit = FMath::Clamp(Capacity, 1, 64);
        if (Items.Num() >= Limit) Items.RemoveAt(0, Items.Num()-Limit+1, EAllowShrinking::No);
        Items.Add(FBurstSample{FVector2f(UV), Safe, 0.f, float(Serial++ % 128) * 2.39996f});
        return true;
    }

    bool Accepts(const FPointerEvent& Event) const
    {
        return bEnabled && (Event.IsTouchEvent() ? (bMultiTouch || Event.GetPointerIndex() == 0) : (bMouse && Event.GetEffectingButton() == EKeys::LeftMouseButton));
    }

    bool Press(const FGeometry& Geometry, const FPointerEvent& Event)
    {
        const FVector2D Size = Geometry.GetLocalSize();
        if (!Accepts(Event) || Size.X <= 0 || Size.Y <= 0) return false;
        const FVector2D Point = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        return Add(Point / Size);
    }

    void Advance(float Delta)
    {
        for (auto& Sample : Items) Sample.Age += Delta;
        Items.RemoveAll([](const FBurstSample& S){ return S.Age >= S.Style.Duration; });
    }
};
