#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ValeHUD.generated.h"
class UTexture2D;
class AValePixelCharacter;

UCLASS()
class VILASOMBRIA_API AValeHUD : public AHUD
{
    GENERATED_BODY()

public:
    AValeHUD();
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UFUNCTION(BlueprintPure) float GetHealthFraction() const { return HealthFraction; }
private:
    UPROPERTY() TObjectPtr<UTexture2D> PulseEmpty;
    UPROPERTY() TObjectPtr<UTexture2D> PulseFull;
    UPROPERTY() TObjectPtr<UTexture2D> PulseHeart;
    TWeakObjectPtr<AValePixelCharacter> BoundPlayer;
    FDelegateHandle HealthHandle;
    float HealthFraction=1.f;
    int32 HealthPixels=60;
    FString HealthLabel;
    void UpdateHealth(int32 Current, int32 Maximum);
};
