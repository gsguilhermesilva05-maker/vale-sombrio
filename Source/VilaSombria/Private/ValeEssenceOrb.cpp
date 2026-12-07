#include "ValeEssenceOrb.h"

#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "ValePixel.h"

AValeEssenceOrb::AValeEssenceOrb()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 1.f/30.f;
    Pickup = CreateDefaultSubobject<USphereComponent>(TEXT("Pickup"));
    SetRootComponent(Pickup);
    Pickup->InitSphereRadius(24.f);
    Pickup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pickup->SetCollisionObjectType(ECC_Pawn);
    Pickup->SetCollisionResponseToAllChannels(ECR_Ignore);
    Pickup->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Pickup->SetGenerateOverlapEvents(true);

    Visual = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("EssenceSprite"));
    Visual->SetupAttachment(Pickup);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Visual->TranslucencySortPriority = 12;
    static ConstructorHelpers::FObjectFinder<UPaperSprite> Sprite(
        TEXT("/Game/ValePixel/CombatFX/S_Essence.S_Essence"));
    Visual->SetSprite(Sprite.Object);
}

void AValeEssenceOrb::Initialize(const FVector& Floor, float Reward, float Lifetime)
{
    FloorPosition = Floor;
    Essence = Reward;
    SetLifeSpan(FMath::Max(.5f, Lifetime));
}

void AValeEssenceOrb::Tick(float Delta)
{
    Super::Tick(Delta);
    Age += Delta;
    if (bCollected)
    {
        CollectTime += Delta;
        const float Progress = FMath::Clamp(CollectTime/.18f, 0.f, 1.f);
        Visual->SetRelativeLocation(FVector(0, 0, 14.f*Progress));
        Visual->SetRelativeScale3D(FVector(1.f + Progress*.65f));
        Visual->SetSpriteColor(FLinearColor(1.f, .65f, .85f, 1.f-Progress));
        return;
    }

    constexpr float FallDuration = .32f;
    const float Fall = FMath::Clamp(Age/FallDuration, 0.f, 1.f);
    if (Pickup->GetCollisionEnabled()==ECollisionEnabled::NoCollision)
        SetActorLocation(FloorPosition + FVector(0, 0, 14.f + 42.f*(1.f-Fall*Fall)));
    const float Pulse = FMath::Sin(Age*7.f);
    Visual->SetRelativeLocation(FVector(0, 0, Fall*2.f*Pulse));
    Visual->SetRelativeScale3D(FVector(1.f + .10f*Pulse));
    if (Fall < 1.f) return;

    if (Pickup->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
        Pickup->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

    // Reavalia o overlap quando a barra volta a aceitar carga, mesmo sem o jogador sair da esfera.
    auto* Player = Cast<AValePixelCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (Player && Pickup->IsOverlappingActor(Player) && Player->CollectAbyssEssence(Essence))
    {
        bCollected = true;
        Pickup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SetLifeSpan(.18f);
    }
}
