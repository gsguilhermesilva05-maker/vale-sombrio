#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ValePlayerController.generated.h"

class UValePauseMenu;

UCLASS()
class VILASOMBRIA_API AValePlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AValePlayerController();
    virtual void BeginPlay() override;
    void ClosePauseMenu();
    static void ApplyFrameLimit(float Limit);

    virtual void SetupInputComponent() override;

protected:
    void TogglePause();
    void ToggleFrameLimit();

    UPROPERTY() TObjectPtr<UValePauseMenu> PauseMenu;
};
