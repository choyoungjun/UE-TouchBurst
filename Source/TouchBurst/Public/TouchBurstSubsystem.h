#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TouchBurstSubsystem.generated.h"

class UTexture2D;
class UNiagaraSystem;
class UNiagaraComponent;

UENUM(BlueprintType)
enum class ETouchBurstEffectType : uint8 { Slate, Niagara UMETA(DisplayName="Niagara (World Space)"), NiagaraScreenSpace UMETA(DisplayName="Niagara Screen Space") };

USTRUCT(BlueprintType)
struct TOUCHBURST_API FTouchBurstStyle
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Touch Burst")
    FLinearColor Tint = FLinearColor(1.f, .39f, .045f, 1.f);

    /** Outer radius in viewport Slate units. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Touch Burst", meta=(ClampMin="8", ClampMax="512"))
    float Radius = 76.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Touch Burst", meta=(ClampMin="0.1", ClampMax="3", Units="s"))
    float Duration = .46f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Touch Burst", meta=(ClampMin="0", ClampMax="32"))
    int32 Sparks = 12;
};

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Touch Burst"))
class TOUCHBURST_API UTouchBurstSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
    UPROPERTY(EditAnywhere, Config, Category="Input")
    bool bEnabled = true;
    UPROPERTY(EditAnywhere, Config, Category="Input")
    bool bMouseClicks = true;
    UPROPERTY(EditAnywhere, Config, Category="Appearance")
    FTouchBurstStyle Style;
    UPROPERTY(EditAnywhere, Config, Category="Input")
    bool bMultiTouch = true;
    UPROPERTY(EditAnywhere, Config, Category="Appearance")
    ETouchBurstEffectType EffectType = ETouchBurstEffectType::Slate;
    UPROPERTY(EditAnywhere, Config, Category="Niagara")
    TSoftObjectPtr<UNiagaraSystem> NiagaraSystem;
    UPROPERTY(EditAnywhere, Config, Category="Niagara", meta=(ClampMin="0.001"))
    float Scale = 1.f;
    UPROPERTY(EditAnywhere, Config, Category="Niagara")
    int32 SortPriority = 100;
    UPROPERTY(EditAnywhere, Config, Category="Niagara", meta=(ClampMin="1", Units="cm"))
    float CameraDistance = 100.f;
    UPROPERTY(EditAnywhere, Config, Category="Niagara", meta=(ClampMin="0.1", ClampMax="30", Units="s"))
    float NiagaraMaxLifetime = 3.f;
    UPROPERTY(EditAnywhere, Config, Category="Appearance", meta=(ClampMin="1", ClampMax="64"))
    int32 MaxBursts = 16;

    /** Optional shared sprite texture. Defaults to a soft white disc. */
    UPROPERTY(EditAnywhere, Config, Category="Screen Space")
    TSoftObjectPtr<UTexture2D> UISpriteTexture;
    UPROPERTY(EditAnywhere, Config, Category="Screen Space", meta=(ClampMin="1", ClampMax="8192"))
    int32 MaxUISprites = 2048;
    UPROPERTY(EditAnywhere, Config, Category="Screen Space")
    int32 OverlayZOrder = 10000;
};

UCLASS()
class TOUCHBURST_API UTouchBurstSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category="Touch Burst")
    void SetBurstEnabled(bool bEnabled);

    UFUNCTION(BlueprintCallable, Category="Touch Burst")
    void SetBurstStyle(FTouchBurstStyle Style);

    UFUNCTION(BlueprintCallable, Category="Touch Burst")
    void SetMouseClicksEnabled(bool bEnabled);

    /** Pass None to return to Slate. Clears existing effects. */
    UFUNCTION(BlueprintCallable, Category="Touch Burst")
    void SetNiagaraSystem(UNiagaraSystem* System, float Scale = 1.f, int32 SortPriority = 100);

    /** Play a separate Niagara effect at normalized viewport UV (0.5,0.5 = center). Returns None on failure. */
    UFUNCTION(BlueprintCallable, Category="Touch Burst", meta=(DisplayName="Play Screen Niagara at UV", CPP_Default_UV="(X=0.5,Y=0.5)"))
    UNiagaraComponent* PlayScreenNiagaraAtUV(UNiagaraSystem* System, FVector2D UV, float Scale = 1.f, int32 SortPriority = 100);

    /** Position in game viewport pixels from the top left, before DPI scaling. */
    UFUNCTION(BlueprintCallable, Category="Touch Burst", meta=(DisplayName="Play Screen Niagara at Pixel"))
    UNiagaraComponent* PlayScreenNiagaraAtPixel(UNiagaraSystem* System, FVector2D Pixel, float Scale = 1.f, int32 SortPriority = 100);

    /** Play CPU sprites above UMG at normalized viewport coordinates. Y goes right, Z goes up. */
    UFUNCTION(BlueprintCallable, Category="Touch Burst|Screen Space", meta=(DisplayName="Play UI Niagara at UV", CPP_Default_UV="(X=0.5,Y=0.5)"))
    UNiagaraComponent* PlayUINiagaraAtUV(UNiagaraSystem* System, FVector2D UV, float Scale = 1.f);

    /** Use viewport pixel coordinates, such as Local to Viewport's Pixel Position. */
    UFUNCTION(BlueprintCallable, Category="Touch Burst|Screen Space", meta=(DisplayName="Play UI Niagara at Pixel"))
    UNiagaraComponent* PlayUINiagaraAtPixel(UNiagaraSystem* System, FVector2D Pixel, float Scale = 1.f);

    /** Select CPU sprite rendering for automatic input. None restores Slate. */
    UFUNCTION(BlueprintCallable, Category="Touch Burst|Screen Space", meta=(DisplayName="Set UI Niagara System"))
    bool SetUINiagaraSystem(UNiagaraSystem* System, float Scale = 1.f);

    /** Trigger at normalized viewport coordinates. Top-left is (0,0). */
    UFUNCTION(BlueprintCallable, Category="Touch Burst")
    bool PlayBurstAtUV(FVector2D UV);

    UFUNCTION(BlueprintPure, Category="Touch Burst")
    int32 GetActiveBurstCount() const;
private:
    TSharedPtr<class FTouchBurstInput> Processor;
};
