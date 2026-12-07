#include "ValeWorldBuilder.h"

#include "GameFramework/PlayerStart.h"
#include "Engine/TriggerBox.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AValeWorldBuilder::AValeWorldBuilder()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AValeWorldBuilder::BeginPlay()
{
    Super::BeginPlay();

    TArray<AActor*> PlayerStarts;
    UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayerStarts);
    if (PlayerStarts.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("ValeSombria: o mapa nao possui um PlayerStart persistente."));
    }

    int32 CheckpointCount = 0;
    int32 ExitCount = 0;
    for (TActorIterator<ATriggerBox> It(GetWorld()); It; ++It)
    {
        CheckpointCount += It->ActorHasTag(TEXT("Checkpoint")) ? 1 : 0;
        ExitCount += It->ActorHasTag(TEXT("Exit")) ? 1 : 0;
    }

    if (CheckpointCount == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("ValeSombria: nenhum gatilho de checkpoint foi encontrado."));
    }

    if (ExitCount == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("ValeSombria: nenhum gatilho de conclusao foi encontrado."));
    }
}
