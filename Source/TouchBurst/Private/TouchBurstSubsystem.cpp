#include "TouchBurstSubsystem.h"
#include "TouchBurstState.h"
#include "TouchBurstUI.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Modules/ModuleManager.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, TouchBurst)

class STouchBurstCanvas final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STouchBurstCanvas) {}
    SLATE_END_ARGS()

    FTouchBurstState State;
    FTouchBurstUI UI;
    void Construct(const FArguments&)
    {
        SetVisibility(EVisibility::HitTestInvisible);
        SetClipping(EWidgetClipping::ClipToBounds);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const auto Paint = G.ToPaintGeometry();
        for (const auto& S : State.Items)
        {
            const float T = FMath::Clamp(S.Age / S.Style.Duration, 0.f, 1.f);
            const float Fade = 1.f-T;
            const float Ease = 1.f-Fade*Fade*Fade;
            const float R = S.Style.Radius;
            const FVector2f Center = FVector2f(G.GetLocalSize()) * S.UV;
            const FLinearColor Base = S.Style.Tint;
            auto Draw = [&](TArray<FVector2f> Points, float Width, float Alpha, float White)
            {
                FLinearColor Color = FMath::Lerp(Base, FLinearColor::White, White);
                Color.A = Base.A * Alpha;
                FSlateDrawElement::MakeLines(Out,Layer,Paint,MoveTemp(Points),ESlateDrawEffect::None,Color,true,Width);
            };
            auto Dir = [](float A){return FVector2f(FMath::Cos(A),FMath::Sin(A));};
            auto Ring = [&](float Radius, float Width, float Opacity, float White)
            {
                TArray<FVector2f> Points;
                Points.Reserve(49);
                for (int32 I=0; I<=48; ++I)
                    Points.Add(Center + Dir(I*(2.f*PI/48.f))*Radius);
                Draw(MoveTemp(Points), Width, Opacity, White);
            };
            const float Wave = R*(.06f+.73f*Ease);
            Ring(Wave, 8.f*Fade+1.f, .18f*Fade, 0.f);
            Ring(Wave, 1.f+2.f*Fade, Fade, .28f);
            Ring(Wave*.68f, 1.3f, Fade*Fade, .6f);
            for(int32 I=0; I<S.Style.Sparks; ++I)
            {
                const FVector2f D = Dir(S.Phase+I*(2.f*PI/S.Style.Sparks)+.1f*FMath::Sin(I*8.f));
                const float Distance = R*(.13f+(.72f+.15f*FMath::Cos(I*4.f))*Ease);
                const FVector2f Tip = Center + D*Distance;
                Draw({Tip-D*(R*.11f*Fade+1.f),Tip}, 1.f+2.6f*Fade, Fade, I%3==0 ? .85f : .06f);
            }
            for(int32 I=0; I<2; ++I)
            {
                const FVector2f Arm = Dir(I*PI*.5f)*R*.24f*Fade*Fade;
                Draw({Center-Arm,Center+Arm}, 1.f+3.f*Fade, Fade*Fade, .94f);
            }
        }
        UI.Paint(G,Out,Layer+1);
        return Layer+1;
    }
};

class FTouchBurstInput final : public IInputProcessor
{
    TWeakObjectPtr<UGameInstance> Game;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakPtr<SViewport> ViewWidget;

    struct FParticle
    {
        TWeakObjectPtr<UNiagaraComponent> Component;
        FVector2D UV;
        float Age;
        bool bManual;
        bool bUI;
        float UIScale;
    };
    TArray<FParticle> Particles;
    TStrongObjectPtr<UNiagaraSystem> System;
    float Scale = 1.f;
    int32 Priority = 100;
    bool bUseUI = false;

    bool Project(FVector2D UV, FVector& Location, FRotator& Rotation) const
    {
        auto* PC = Game.IsValid() ? Game->GetFirstLocalPlayerController() : nullptr;
        if (!PC || !PC->PlayerCameraManager || !Viewport.IsValid()) return false;
        FVector2D Size;
        Viewport->GetViewportSize(Size);
        FVector Start, Ray;
        if (Size.X <= 0 || Size.Y <= 0 || !PC->DeprojectScreenPositionToWorld(
            UV.X*Size.X, UV.Y*Size.Y, Start, Ray)) return false;
        Rotation = PC->PlayerCameraManager->GetCameraRotation();
        const FVector Forward = Rotation.Vector();
        const double Dot = Forward.Dot(Ray);
        if (Dot <= UE_SMALL_NUMBER) return false;
        // Intersect the pixel ray with a plane parallel to the camera.
        const double Depth = FMath::Max(1.f, GetDefault<UTouchBurstSettings>()->CameraDistance);
        const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
        Location = Start + Ray*((Depth - Forward.Dot(Start-Eye))/Dot);
        return !Location.ContainsNaN();
    }

    void RemoveParticle(int32 Index)
    {
        auto Weak = Particles[Index].Component;
        Particles.RemoveAt(Index);
        if (auto* C = Weak.Get()) C->DestroyComponent();
    }

    void Observe(FSlateApplication& App, const FPointerEvent& Event)
    {
        if (!Canvas->State.Accepts(Event) || !ViewWidget.IsValid() || !Viewport.IsValid()) return;
        const auto& Geometry = Canvas->GetCachedGeometry();
        if (!Geometry.IsUnderLocation(Event.GetScreenSpacePosition())) return;
        const FWidgetPath Hit = App.LocateWindowUnderMouse(Event.GetScreenSpacePosition(),
            App.GetInteractiveTopLevelWindows(), false, Event.GetUserIndex());
        if (!Hit.IsValid() || App.FindWidgetWindow(Canvas) != Hit.GetWindow()) return;
        const FVector2D Size = Geometry.GetLocalSize();
        if (Size.X > 0 && Size.Y > 0) Trigger(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()) / Size);
    }
public:
    TSharedRef<STouchBurstCanvas> Canvas;
    explicit FTouchBurstInput(UGameInstance* InGame) : Game(InGame), Canvas(SNew(STouchBurstCanvas))
    {
        auto& State = Canvas->State;
        const auto* Config = GetDefault<UTouchBurstSettings>();
        State.Style = Config->Style;
        State.Capacity = Config->MaxBursts;
        State.bEnabled = Config->bEnabled;
        State.bMouse = Config->bMouseClicks;
        State.bMultiTouch = Config->bMultiTouch;
        if (Config->EffectType != ETouchBurstEffectType::Slate)
            Configure(Config->NiagaraSystem.LoadSynchronous(),Config->Scale,Config->SortPriority, Config->EffectType==ETouchBurstEffectType::NiagaraScreenSpace);
    }

    bool Configure(UNiagaraSystem* Asset, float InScale, int32 InPriority, bool bUI=false)
    {
        if (Asset && bUI && !FTouchBurstUI::Supports(*Asset))
        {
            UE_LOG(LogTemp, Warning, TEXT("Touch Burst Screen Space needs a standard CPU Sprite emitter: %s"), *GetNameSafe(Asset));
            return false;
        }
        bUseUI = bUI;
        Clear(false);
        System.Reset(Asset);
        Scale = FMath::Max(.001f, InScale);
        Priority = InPriority;
        return true;
    }

    void Clear(bool bIncludeManual = true)
    {
        for (int32 I=Particles.Num()-1; I>=0; --I)
            if (bIncludeManual || !Particles[I].bManual) RemoveParticle(I);
        if (bIncludeManual) Canvas->UI.Sprites.Reset();
        Canvas->State.Items.Reset();
        Canvas->Invalidate(EInvalidateWidgetReason::Paint);
    }

    int32 Count() const { return Particles.Num()+Canvas->State.Items.Num(); }

    void UpdateParticles(UWorld* World, ELevelTick, float Delta)
    {
        if (Particles.IsEmpty() || !Game.IsValid() || Game->GetWorld() != World) return;
        const float Limit = FMath::Clamp(GetDefault<UTouchBurstSettings>()->NiagaraMaxLifetime,.1f,30.f);
        for (int32 I=Particles.Num()-1; I>=0; --I)
        {
            auto& P = Particles[I];
            auto* C = P.Component.Get();
            P.Age += Delta;
            if (!C || C->GetWorld()!=World || P.Age>=Limit)
            {
                RemoveParticle(I);
                continue;
            }
            if (P.bUI) continue;
            FVector Position;
            FRotator Rotation;
            if (Project(P.UV, Position, Rotation)) C->SetWorldLocationAndRotation(Position, Rotation);
            else RemoveParticle(I);
        }
    }

    void CaptureUI(UWorld* World, ELevelTick, float)
    {
        if ((Particles.IsEmpty() && Canvas->UI.Sprites.IsEmpty()) || !Game.IsValid() || Game->GetWorld()!=World) return;
        auto& UI = Canvas->UI;
        const bool bHadSprites = !UI.Sprites.IsEmpty();
        UI.Sprites.Reset();
        const int32 Limit = FMath::Clamp(GetDefault<UTouchBurstSettings>()->MaxUISprites,1,8192);
        for (const auto& P : Particles)
        {
            if (!P.bUI) continue;
            if (auto* C=P.Component.Get(); C && C->GetWorld()==World)
                UI.Capture(*C,P.UV,P.UIScale,Limit);
            if (UI.Sprites.Num()>=Limit) break;
        }
        if (bHadSprites || !UI.Sprites.IsEmpty()) Canvas->Invalidate(EInvalidateWidgetReason::Paint);
    }

    void Detach()
    {
        if (auto* Client = Viewport.Get()) Client->RemoveViewportWidgetContent(Canvas);
        Viewport.Reset();
        ViewWidget.Reset();
        Clear();
    }

    virtual void Tick(float Delta, FSlateApplication&, TSharedRef<ICursor>) override
    {
        auto* Client = Game.IsValid() ? Game->GetGameViewportClient() : nullptr;
        TSharedPtr<SViewport> Current = Client ? Client->GetGameViewportWidget() : nullptr;
        if (Client != Viewport.Get() || Current != ViewWidget.Pin())
        {
            Detach();
            if (Client && Current.IsValid())
            {
                Client->AddViewportWidgetContent(Canvas, GetDefault<UTouchBurstSettings>()->OverlayZOrder);
                Viewport = Client;
                ViewWidget = Current;
            }
        }
        if (!Canvas->State.Items.IsEmpty())
        {
            Canvas->State.Advance(Delta);
            Canvas->Invalidate(EInvalidateWidgetReason::Paint);
        }
    }
    UNiagaraComponent* SpawnScreenEffect(UNiagaraSystem* Asset, FVector2D Point, float InScale,
        int32 InPriority, bool bPixels, bool bManual, bool bUI=false)
    {
        if (!IsValid(Asset) || !FMath::IsFinite(InScale) || InScale <= 0.f ||
            !ViewWidget.IsValid() || !Viewport.IsValid()) return nullptr;
        if (bPixels)
        {
            FVector2D Size;
            Viewport->GetViewportSize(Size);
            if (Size.X <= 0 || Size.Y <= 0) return nullptr;
            Point /= Size;
        }
        FVector Position = FVector::ZeroVector;
        FRotator Rotation = FRotator::ZeroRotator;
        if (!Game.IsValid() || !Game->GetWorld() || !Canvas->State.CanAdd(Point)) return nullptr;
        if (bUI)
        {
            if (!FTouchBurstUI::Supports(*Asset)) return nullptr;
            Canvas->UI.Prepare();
        }
        else if (!Project(Point, Position, Rotation)) return nullptr;
        auto* Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Game->GetWorld(),
            Asset, Position, Rotation, FVector(bUI ? 1.f : InScale), true, false, ENCPoolMethod::None, false);
        if (!Component) return nullptr;
        if (bUI)
        {
            Component->SetHiddenInGame(true);
            Component->SetRenderingEnabled(false);
            Component->SetAllowScalability(false);
        }
        else Component->SetTranslucentSortPriority(InPriority);

        // Keep separate budgets so frequent clicks cannot evict scripted effects.
        const int32 Limit = FMath::Clamp(Canvas->State.Capacity,1,64);
        int32 Matching = 0;
        for (int32 I=Particles.Num()-1; I>=0; --I)
        {
            if (!Particles[I].Component.IsValid() ||
                (Particles[I].bManual == bManual && ++Matching >= Limit)) RemoveParticle(I);
        }
        Particles.Add(FParticle{Component,Point,0.f,bManual,bUI,InScale});
        Component->Activate(true);
        return IsValid(Component) ? Component : nullptr;
    }

    bool Trigger(FVector2D UV)
    {
        if (!ViewWidget.IsValid()) return false;
        if (System.IsValid())
            return SpawnScreenEffect(System.Get(), UV, Scale, Priority, false, false, bUseUI) != nullptr;
        if (!Canvas->State.Add(UV)) return false;
        Canvas->Invalidate(EInvalidateWidgetReason::Paint);
        return true;
    }
    virtual bool HandleMouseButtonDownEvent(FSlateApplication& App,const FPointerEvent& Event) override
    {
        Observe(App, Event);
        return false;
    }
    virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& App,const FPointerEvent& Event) override
    {
        Observe(App, Event);
        return false;
    }
    virtual const TCHAR* GetDebugName() const override { return TEXT("TouchBurst"); }
};

void UTouchBurstSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (!IsRunningDedicatedServer() && !IsRunningCommandlet() && FSlateApplication::IsInitialized())
    {
        Processor = MakeShared<FTouchBurstInput>(GetGameInstance());
        FWorldDelegates::OnWorldTickEnd.AddSP(Processor.ToSharedRef(), &FTouchBurstInput::CaptureUI);
        FWorldDelegates::OnWorldPostActorTick.AddSP(Processor.ToSharedRef(), &FTouchBurstInput::UpdateParticles);
        FSlateApplication::Get().RegisterInputPreProcessor(Processor,0);
    }
}

void UTouchBurstSubsystem::Deinitialize()
{
    if (Processor)
    {
        FWorldDelegates::OnWorldTickEnd.RemoveAll(Processor.Get());
        FWorldDelegates::OnWorldPostActorTick.RemoveAll(Processor.Get());
        if (FSlateApplication::IsInitialized())
        {
            FSlateApplication::Get().UnregisterInputPreProcessor(Processor);
            Processor->Detach();
        }
        Processor.Reset();
    }
    Super::Deinitialize();
}

void UTouchBurstSubsystem::SetBurstEnabled(bool bEnabled)
{
    if (!Processor) return;
    auto& State = Processor->Canvas->State;
    State.bEnabled = bEnabled;
    if (!bEnabled)
    {
        Processor->Clear();
    }
}
void UTouchBurstSubsystem::SetBurstStyle(FTouchBurstStyle Style)
{
    if (Processor) Processor->Canvas->State.Style = Style;
}
void UTouchBurstSubsystem::SetMouseClicksEnabled(bool bEnabled)
{
    if (Processor) Processor->Canvas->State.bMouse = bEnabled;
}
bool UTouchBurstSubsystem::PlayBurstAtUV(FVector2D UV)
{
    return Processor && Processor->Trigger(UV);
}
int32 UTouchBurstSubsystem::GetActiveBurstCount() const
{
    return Processor ? Processor->Count() : 0;
}
void UTouchBurstSubsystem::SetNiagaraSystem(UNiagaraSystem* System, float Scale, int32 SortPriority)
{
    if (Processor) Processor->Configure(System, Scale, SortPriority);
}

UNiagaraComponent* UTouchBurstSubsystem::PlayScreenNiagaraAtUV(UNiagaraSystem* System, FVector2D UV, float Scale, int32 SortPriority)
{
    return Processor ? Processor->SpawnScreenEffect(System, UV, Scale, SortPriority, false, true) : nullptr;
}

UNiagaraComponent* UTouchBurstSubsystem::PlayScreenNiagaraAtPixel(UNiagaraSystem* System, FVector2D Pixel, float Scale, int32 SortPriority)
{
    return Processor ? Processor->SpawnScreenEffect(System, Pixel, Scale, SortPriority, true, true) : nullptr;
}

UNiagaraComponent* UTouchBurstSubsystem::PlayUINiagaraAtUV(UNiagaraSystem* System, FVector2D UV, float Scale)
{
    return Processor ? Processor->SpawnScreenEffect(System, UV, Scale, 0, false, true, true) : nullptr;
}

UNiagaraComponent* UTouchBurstSubsystem::PlayUINiagaraAtPixel(UNiagaraSystem* System, FVector2D Pixel, float Scale)
{
    return Processor ? Processor->SpawnScreenEffect(System, Pixel, Scale, 0, true, true, true) : nullptr;
}

bool UTouchBurstSubsystem::SetUINiagaraSystem(UNiagaraSystem* System, float Scale)
{
    return Processor && Processor->Configure(System, Scale, 0, true);
}
