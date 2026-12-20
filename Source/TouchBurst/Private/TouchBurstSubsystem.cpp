#include "TouchBurstSubsystem.h"
#include "TouchBurstState.h"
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
        return Layer;
    }
};

class FTouchBurstInput final : public IInputProcessor
{
    TWeakObjectPtr<UGameInstance> Game;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakPtr<SViewport> ViewWidget;

    void Observe(FSlateApplication& App, const FPointerEvent& Event)
    {
        if (!Canvas->State.Accepts(Event) || !ViewWidget.IsValid() || !Viewport.IsValid()) return;
        const auto& Geometry = Canvas->GetCachedGeometry();
        if (!Geometry.IsUnderLocation(Event.GetScreenSpacePosition())) return;
        const FWidgetPath Hit = App.LocateWindowUnderMouse(Event.GetScreenSpacePosition(),
            App.GetInteractiveTopLevelWindows(), false, Event.GetUserIndex());
        if (!Hit.IsValid() || App.FindWidgetWindow(Canvas) != Hit.GetWindow()) return;
        if (Canvas->State.Press(Geometry,Event)) Canvas->Invalidate(EInvalidateWidgetReason::Paint);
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
    }

    void Detach()
    {
        if (auto* Client = Viewport.Get()) Client->RemoveViewportWidgetContent(Canvas);
        Viewport.Reset();
        ViewWidget.Reset();
        Canvas->State.Items.Reset();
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
                Client->AddViewportWidgetContent(Canvas, 10000);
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
    bool Trigger(FVector2D UV)
    {
        if (!ViewWidget.IsValid() || !Canvas->State.Add(UV)) return false;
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
        FSlateApplication::Get().RegisterInputPreProcessor(Processor,0);
    }
}

void UTouchBurstSubsystem::Deinitialize()
{
    if (Processor)
    {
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
        State.Items.Reset();
        Processor->Canvas->Invalidate(EInvalidateWidgetReason::Paint);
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
    return Processor ? Processor->Canvas->State.Items.Num() : 0;
}
