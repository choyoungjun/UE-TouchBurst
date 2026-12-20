#pragma once
#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"
#include "UObject/StrongObjectPtr.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UTexture2D;

// Own the snapshot: Slate must never dereference live simulation buffers.
struct FTouchBurstUI
{
    struct FSprite
    {
        FVector2f UV, Offset, Right, Down;
        FColor Color;
    };
    TArray<FSprite> Sprites;
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;
    mutable TArray<FSlateVertex> Vertices;
    mutable TArray<SlateIndex> Indices;

    static bool Supports(const UNiagaraSystem& Asset);
    void Prepare();
    void Capture(UNiagaraComponent& Component, FVector2D UV, float Scale, int32 Limit);
    void AddSprite(FVector2f UV, FVector2f Offset, FVector2f Size, FVector2f Pivot, float Degrees, FLinearColor Color);
    void Paint(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
