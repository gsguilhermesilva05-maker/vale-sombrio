#include "ValeGameMode.h"

#include "ValeCharacter.h"
#include "ValeHUD.h"
#include "ValePlayerController.h"
#include "ValeWorldBuilder.h"

AValeGameMode::AValeGameMode()
{
    DefaultPawnClass = AValeCharacter::StaticClass();
    PlayerControllerClass = AValePlayerController::StaticClass();
    HUDClass = AValeHUD::StaticClass();
}

void AValeGameMode::StartPlay()
{
    Super::StartPlay();

    if (GetWorld() != nullptr)
    {
        GetWorld()->SpawnActor<AValeWorldBuilder>(AValeWorldBuilder::StaticClass());
    }
}
