#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ValeEssenceOrb.generated.h"

class UPaperSpriteComponent;
class USphereComponent;

UCLASS()
class VILASOMBRIA_API AValeEssenceOrb : public AActor
{
    GENERATED_BODY()
public:
    AValeEssenceOrb();
    void Initialize(const FVector& Floor, float Reward, float Lifetime);
    virtual void Tick(float Delta) override;

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Pickup;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPaperSpriteComponent> Visual;
    FVector FloorPosition = FVector::ZeroVector;
    float Age = 0;
    float Essence = 0;
    float CollectTime = 0;
    bool bCollected = false;
};
