#include "TouchBurstUI.h"
#include "TouchBurstSubsystem.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitter.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraDataSetAccessor.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

static const UNiagaraSpriteRendererProperties* FindBurstSprite(TConstArrayView<UNiagaraRendererProperties*> Renderers)
{
    for (const auto* Renderer : Renderers)
    {
        auto* Sprite = Cast<UNiagaraSpriteRendererProperties>(Renderer);
        if (Sprite && Sprite->GetIsEnabled() && Sprite->SourceMode == ENiagaraRendererSourceDataMode::Particles)
            return Sprite;
    }
    return nullptr;
}

bool FTouchBurstUI::Supports(const UNiagaraSystem& Asset)
{
    for (const auto& Handle : Asset.GetEmitterHandles())
    {
        if (!Handle.GetIsEnabled() || Handle.GetEmitterMode() != ENiagaraEmitterMode::Standard) continue;
        const auto* Data = Handle.GetEmitterData();
        if (Data && Data->SimTarget == ENiagaraSimTarget::CPUSim && FindBurstSprite(Data->GetRenderers())) return true;
    }
    return false;
}

void FTouchBurstUI::Prepare()
{
    if (Texture.IsValid()) return;
    Texture.Reset(GetDefault<UTouchBurstSettings>()->UISpriteTexture.LoadSynchronous());
    if (!Texture.IsValid())
    {
        constexpr int32 Size = 64;
        TArray<uint8> Pixels;
        Pixels.Reserve(Size*Size*4);
        for (int Y=0; Y<Size; ++Y)
        for (int X=0; X<Size; ++X)
        {
            const float R2 = (FMath::Square(X-31.5f)+FMath::Square(Y-31.5f))/1024.f;
            Pixels.Add(255); Pixels.Add(255); Pixels.Add(255);
            Pixels.Add(uint8(255.f*FMath::Square(FMath::Max(0.f,1.f-R2))));
        }
        Texture.Reset(UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Pixels));
        if (Texture.IsValid()) Texture->UpdateResource();
    }
    Brush.SetResourceObject(Texture.Get());
    Brush.DrawAs = ESlateBrushDrawType::Image;
}

void FTouchBurstUI::Capture(UNiagaraComponent& Component, FVector2D UV, float Scale, int32 Limit)
{
    check(IsInGameThread());
    if (Sprites.Num() >= Limit) return;
    auto Controller = Component.GetSystemInstanceController();
    if (!Controller || !Controller->IsValid()) return;
    auto* Instance = Controller->GetSystemInstance_Unsafe();
    Instance->WaitForConcurrentTickDoNotFinalize();
    if (Instance->IsComplete()) return;
    for (const auto& Emitter : Instance->GetEmitters())
    {
        if (!Emitter->AsStateful() || Emitter->GetSimTarget()!=ENiagaraSimTarget::CPUSim ||
            Emitter->IsComplete() || Emitter->GetNumParticles()<=0) continue;
        const UNiagaraSpriteRendererProperties* Renderer = nullptr;
        Emitter->ForEachEnabledRenderer([&](const UNiagaraRendererProperties* Candidate)
        {
            const auto* Sprite = Cast<UNiagaraSpriteRendererProperties>(Candidate);
            if (!Renderer && Sprite && Sprite->SourceMode == ENiagaraRendererSourceDataMode::Particles)
                Renderer = Sprite;
        });
        if (!Renderer) continue;
        const auto* Buffer = Emitter->GetParticleData().GetCurrentData();
        if (!Buffer) continue;
        const auto Pos = FNiagaraDataSetAccessor<FNiagaraPosition>::CreateReader(Buffer,Renderer->PositionBinding.GetDataSetBindableVariable().GetName());
        if (!Pos.IsValid()) continue;
        const auto Size = FNiagaraDataSetAccessor<FVector2f>::CreateReader(Buffer,Renderer->SpriteSizeBinding.GetDataSetBindableVariable().GetName());
        const auto Rot = FNiagaraDataSetAccessor<float>::CreateReader(Buffer,Renderer->SpriteRotationBinding.GetDataSetBindableVariable().GetName());
        const auto Color = FNiagaraDataSetAccessor<FLinearColor>::CreateReader(Buffer,Renderer->ColorBinding.GetDataSetBindableVariable().GetName());
        const int32 Count = FMath::Min(int32(Buffer->GetNumInstances()), Limit-Sprites.Num());
        for (int32 I=0; I<Count; ++I)
        {
            const auto P = Pos.Get(I);
            const FVector2f S = Size.GetSafe(I,FVector2f(10.f,10.f))*Scale;
            const float Angle = Rot.GetSafe(I,0.f);
            const FLinearColor Tint = Color.GetSafe(I,FLinearColor::White);
            AddSprite(FVector2f(UV),FVector2f(P.Y,-P.Z)*Scale,S,FVector2f(Renderer->PivotInUVSpace),Angle,Tint);
        }
        if (Sprites.Num()>=Limit) break;
    }
}

void FTouchBurstUI::AddSprite(FVector2f UV, FVector2f Offset, FVector2f Size, FVector2f Pivot, float Degrees, FLinearColor Color)
{
    if (Offset.ContainsNaN() || Size.ContainsNaN() || Pivot.ContainsNaN() ||
        !FMath::IsFinite(Degrees) || !FMath::IsFinite(Color.A) || Color.A<=0.f ||
        !FMath::IsFinite(Color.R) || !FMath::IsFinite(Color.G) || !FMath::IsFinite(Color.B)) return;
    float Sin, Cos;
    FMath::SinCos(&Sin,&Cos,FMath::DegreesToRadians(Degrees));
    const FVector2f Right = FVector2f(Cos,Sin)*Size.X;
    const FVector2f Down = FVector2f(-Sin,Cos)*Size.Y;
    Sprites.Add({UV,Offset-Right*Pivot.X-Down*Pivot.Y,Right,Down,Color.ToFColor(true)});
}

void FTouchBurstUI::Paint(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const
{
    if (Sprites.IsEmpty() || !Texture.IsValid()) return;
    const auto Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(Brush, FVector2f(64,64),1.f);
    if (!Handle.IsValid()) return;
    const auto& Transform = G.GetAccumulatedRenderTransform();
    Vertices.Reset(4*Sprites.Num());
    Indices.Reset(6*Sprites.Num());
    for (const auto& S : Sprites)
    {
        const FVector2f O = FVector2f(G.GetLocalSize())*S.UV+S.Offset;
        const SlateIndex N = SlateIndex(Vertices.Num());
        auto Corner = [&](FVector2f P, FVector2f Tex)
        {
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform,P,Tex,S.Color));
        };
        Corner(O,{0,0}); Corner(O+S.Right,{1,0});
        Corner(O+S.Right+S.Down,{1,1}); Corner(O+S.Down,{0,1});
        Indices.Add(N); Indices.Add(N+1); Indices.Add(N+2);
        Indices.Add(N); Indices.Add(N+2); Indices.Add(N+3);
    }
    FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Vertices,Indices,nullptr,0,0);
}
