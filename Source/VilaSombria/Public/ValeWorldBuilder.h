#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ValeWorldBuilder.generated.h"

UCLASS()
class VILASOMBRIA_API AValeWorldBuilder : public AActor
{
    GENERATED_BODY()

public:
    AValeWorldBuilder();

protected:
    virtual void BeginPlay() override;
};
