#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ValeGameMode.generated.h"

UCLASS()
class VILASOMBRIA_API AValeGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AValeGameMode();

    virtual void StartPlay() override;
};
