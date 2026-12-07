#include "ValePixel.h"
#include "ValeEssenceOrb.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#if WITH_EDITOR
#include "SpriteEditorOnlyTypes.h"
#endif
#include "HAL/IConsoleManager.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogReaper, Log, All);

static bool ReaperFloor(UWorld* World, const FVector& Point, FVector& Result, AActor* Ignore=nullptr, bool bCheckSpace=true)
{
    if (Point.X < -572 || Point.X > 2692) return false;
    FCollisionQueryParams Query; if (Ignore) Query.AddIgnoredActor(Ignore);
    FHitResult Hit;
    FCollisionObjectQueryParams Objects; Objects.AddObjectTypesToQuery(ECC_WorldStatic); Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    if (!World->LineTraceSingleByObjectType(Hit,FVector(Point.X,0,Point.Z+100),FVector(Point.X,0,Point.Z-300),Objects,Query) || Hit.ImpactNormal.Z<.7f) return false;
    Result=FVector(Point.X,0,Hit.ImpactPoint.Z+90.5f);
    return !bCheckSpace || !World->OverlapBlockingTestByChannel(Result,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28,88),Query);
}

static bool ClearMeleePath(UWorld* World, AActor* Attacker, AActor* Target)
{
    FCollisionQueryParams Query;Query.AddIgnoredActor(Attacker);Query.AddIgnoredActor(Target);
    FHitResult Obstacle;
    FCollisionObjectQueryParams Objects; Objects.AddObjectTypesToQuery(ECC_WorldStatic); Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    return !World->LineTraceSingleByObjectType(Obstacle,Attacker->GetActorLocation(),Target->GetActorLocation(),Objects,Query);
}

AValePixelCharacter::AValePixelCharacter()
{
    GetCapsuleComponent()->SetCapsuleRadius(30.f);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = false;
    CoatVisual->SetVisibility(false); HoodVisual->SetVisibility(false); BootsVisual->SetVisibility(false);
    PixelBody = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("PixelBody"));
    PixelBody->SetupAttachment(RootComponent);
    PixelBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CameraBoom->bEnableCameraLag = false;
    CameraBoom->SetRelativeRotation(FRotator(0,-90,0));
    SideCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
    SideCamera->OrthoWidth = 1536;
    SideCamera->bAutoCalculateOrthoPlanes = false;
    SideCamera->bUpdateOrthoPlanes = false;
    SideCamera->OrthoNearClipPlane = 0;
    SideCamera->OrthoFarClipPlane = 10000;
    SideCamera->AspectRatio = 16.f/9.f;
    SideCamera->bConstrainAspectRatio = false;
    SideCamera->bOverrideAspectRatioAxisConstraint = true;
    SideCamera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
    MinimumX = -600; MaximumX = 2720;
}
namespace
{
    enum PlayerAnimation { Idle, Walk, Run, Jump, Fall, Land, Draw, Attack, Sheathe, Hurt, Death, Intro };
}

void AValePixelCharacter::BeginPlay()
{
    Super::BeginPlay();
    Health=MaxHealth;
    OnHealthChanged.Broadcast(Health,MaxHealth);
    for (const TCHAR* Name : {TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Jump"), TEXT("Fall"), TEXT("Land"), TEXT("Draw"), TEXT("Attack"), TEXT("Sheathe"), TEXT("Hurt"), TEXT("Death"), TEXT("Intro")})
        Animations.Add(LoadObject<UPaperFlipbook>(nullptr, *FString::Printf(TEXT("/Game/ValeSombrio/Characters/Kiro/Flipbooks/FB_%s.FB_%s"),Name,Name)));
    IntroTime = Animations[Intro] ? Animations[Intro]->GetTotalDuration() : 0.f;
    PixelBody->SetFlipbook(Animations[Intro] ? Animations[Intro] : Animations[Idle]);
}
void AValePixelCharacter::InitializePixelSprite(UPaperSprite* Sprite, UTexture2D* Texture)
{
#if WITH_EDITOR
    if (!Sprite || !Texture) return;
    FSpriteAssetInitParameters Params; Params.SetTextureAndFill(Texture); Params.SetPixelsPerUnrealUnit(.25f);
    Params.DefaultMaterialOverride=LoadObject<UMaterialInterface>(nullptr,TEXT("/Paper2D/MaskedUnlitSpriteMaterial.MaskedUnlitSpriteMaterial"));
    Sprite->InitializeSprite(Params);
    Sprite->MarkPackageDirty();
#endif
}
void AValePixelCharacter::InitializeHunterSprite(UPaperSprite* Sprite, UTexture2D* Texture)
{
#if WITH_EDITOR
    if (!Sprite || !Texture) return;
    FSpriteAssetInitParameters Params; Params.SetTextureAndFill(Texture); Params.SetPixelsPerUnrealUnit(.5f);
    Params.DefaultMaterialOverride=LoadObject<UMaterialInterface>(nullptr,TEXT("/Paper2D/MaskedUnlitSpriteMaterial.MaskedUnlitSpriteMaterial"));
    Sprite->InitializeSprite(Params); Sprite->MarkPackageDirty();
#endif
}
void AValePixelCharacter::InitializeKiroSprite(UPaperSprite* Sprite, UTexture2D* Texture, int32 Frame, int32 PivotX, int32 PivotY)
{
#if WITH_EDITOR
    if (!Sprite || !Texture) return;
    FSpriteAssetInitParameters Params;
    Params.Texture = Texture;
    Params.Offset = FIntPoint((Frame % 8) * 256, (Frame / 8) * 256);
    Params.Dimension = FIntPoint(256, 256);
    Params.SetPixelsPerUnrealUnit(.6f);
    Params.DefaultMaterialOverride = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Paper2D/MaskedUnlitSpriteMaterial.MaskedUnlitSpriteMaterial"));
    Sprite->InitializeSprite(Params);
    Sprite->SetPivotMode(ESpritePivotMode::Custom, FVector2D(Params.Offset.X + PivotX, Params.Offset.Y + PivotY));
    Sprite->MarkPackageDirty();
#endif
}

void AValePixelCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAction(TEXT("SwordAttack"), IE_Pressed, this, &AValePixelCharacter::StartSwordAttack);
}

void AValePixelCharacter::StartSwordAttack()
{
    if (Health <= 0 || HurtVisualTime > 0 || AttackTime >= 0 || !Animations[Draw] || !Animations[Attack] || !Animations[Sheathe]) return;
    SwordPhase = Draw;
    HitEnemies.Reset();
    AttackDirection = GetActorForwardVector().X < 0 ? -1.f : 1.f;
    AttackTime = 0;
    AnimationState = -1;
}

void AValePixelCharacter::ResolveSwordAttack()
{
    const FVector Origin = GetActorLocation();
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    TArray<FOverlapResult> Hits;
    GetWorld()->OverlapMultiByObjectType(Hits, Origin + FVector(77 * AttackDirection, 0, 10),
        FQuat::Identity, Objects, FCollisionShape::MakeBox(FVector(77, 28, 82)), Query);
    for (const FOverlapResult& Hit : Hits)
    {
        auto* Enemy = Cast<AValePixelEnemy>(Hit.GetActor());
        if (!Enemy || Enemy->bDead || HitEnemies.Contains(Enemy)) continue;
        if ((Enemy->GetActorLocation().X - Origin.X) * AttackDirection <= 0) continue;
        if (!ClearMeleePath(GetWorld(), this, Enemy)) continue;
        HitEnemies.Add(Enemy);
        UGameplayStatics::ApplyDamage(Enemy, 1.f, GetController(), this, nullptr);
    }
}


void AValePixelCharacter::Tick(float Delta)
{
    Super::Tick(Delta);
    HurtTime = FMath::Max(0.f, HurtTime - Delta);
    LandTime = FMath::Max(0.f, LandTime - Delta);
    if (AnimationState == Intro) IntroTime = FMath::Max(0.f, IntroTime - Delta);
    HurtVisualTime = FMath::Max(0.f, HurtVisualTime - Delta);
    if (DeathVisualTime > 0)
    {
        if (AnimationState == Death) DeathVisualTime -= Delta;
        if (DeathVisualTime <= 0) Respawn();
    }
    if (AttackTime >= 0 && AnimationState == SwordPhase)
    {
        const UPaperFlipbook* Book = Animations[SwordPhase];
        const float Previous = AttackTime;
        AttackTime += Delta;
        // Frames 7–9 cover the swing and contact. Check the interval even if a tick skips frames.
        const float FPS = Book->GetFramesPerSecond();
        if (SwordPhase == Attack && Previous < 9.f / FPS && AttackTime >= 6.f / FPS)
            ResolveSwordAttack();

        if (AttackTime >= Book->GetTotalDuration())
        {
            if (SwordPhase == Sheathe) AttackTime = -1.f;
            else
            {
                SwordPhase = SwordPhase == Draw ? Attack : Sheathe;
                AttackTime = 0.f;
            }
        }
    }

    const float Speed = FMath::Abs(GetVelocity().X);
    const bool bWasMoving = AnimationState == Walk || AnimationState == Run;
    int32 Index = Speed > (bWasMoving ? 3.f : 10.f) ? (bIsRunning ? Run : Walk) : Idle;
    if (DeathVisualTime > 0) Index = Death;
    else if (HurtVisualTime > 0) Index = Hurt;
    else if (AttackTime >= 0) Index = SwordPhase;
    else if (GetCharacterMovement()->IsFalling())
        Index = GetVelocity().Z > 0 ? PlayerAnimation::Jump : Fall;
    else if (LandTime > 0) Index = Land;
    else if (IntroTime > 0 && Index == Idle) Index = Intro;

    if (Index != Intro) IntroTime = 0.f;
    const bool bSword = Index == Draw || Index == Attack || Index == Sheathe;
    if (AnimationState != Index)
    {
        AnimationState = Index;
        PixelBody->SetFlipbook(Animations[Index].Get());
        PixelBody->SetLooping(Index == Idle || Index == Walk || Index == Run);
        if (bSword) PixelBody->Stop();
        else PixelBody->PlayFromStart();
    }
    if (bSword) PixelBody->SetPlaybackPosition(AttackTime, false);
    PixelBody->SetPlayRate(Index == Walk || Index == Run
        ? FMath::Clamp(Speed / (Index == Run ? RunSpeed : WalkSpeed), .45f, 1.25f) : 1.f);
    PixelBody->SetWorldRotation(bSword
        ? FRotator(0, AttackDirection < 0 ? 180.f : 0.f, 0)
        : GetActorRotation());
    const float Tone = Index == Death ? FMath::Clamp(DeathVisualTime / .35f, 0.f, 1.f) : 1.f;
    PixelBody->SetSpriteColor(FLinearColor(Tone, Tone, Tone, 1.f));

    PixelBody->SetWorldLocation(FVector(GetActorLocation().X, 2,
        GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
    if (auto* PC=Cast<APlayerController>(GetController()))
    {
        int32 Width=0,Height=0; PC->GetViewportSize(Width,Height);
        if (Width>0) SideCamera->OrthoWidth=4.f*Width/FMath::Max(1,Width/384);
    }
    CameraBoom->SetWorldLocation(FVector(FMath::GridSnap(FMath::Clamp(GetActorLocation().X,0.f,2000.f),4.f),0,320));
}
float AValePixelCharacter::TakeDamage(float Amount, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
    if (Amount<=0 || !FMath::IsFinite(Amount) || HurtTime>0 || DeathVisualTime>0) return 0;
    const int32 Actual=FMath::Min(Health,FMath::CeilToInt(Amount));
    Health-=Actual; HurtTime=1;
    HurtVisualTime = Animations[Hurt] ? Animations[Hurt]->GetTotalDuration() : .3f;
    AttackTime = -1;
    AnimationState = -1;
    OnHealthChanged.Broadcast(Health,MaxHealth);
    if (Health<=0)
    {
        DeathVisualTime=Animations.IsValidIndex(Death) && Animations[Death]?Animations[Death]->GetTotalDuration():.8f;
        HurtVisualTime = 0;
        AnimationState = -1;
        GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
    }
    ShowMessage(FString::Printf(TEXT("Vida: %d/%d"),Health,MaxHealth),2);
    return Actual;
}
void AValePixelCharacter::Landed(const FHitResult& Hit)
{
    Super::Landed(Hit);
    LandTime = Animations.IsValidIndex(Land) && Animations[Land] ? Animations[Land]->GetTotalDuration() : 0.f;
}
void AValePixelCharacter::Respawn()
{
    DeathVisualTime=0; HurtVisualTime=0;
    LandTime = 0.f;
    IntroTime = 0.f;
    Health = MaxHealth;
    HurtTime = 1;
    AttackTime = -1;
    AnimationState = -1;
    OnHealthChanged.Broadcast(Health, MaxHealth);
    Super::Respawn();
}
int32 AValePixelCharacter::GetXPRequirement() const
{
    if (LevelRequirements.IsValidIndex(Level-1)) return FMath::Max(1,LevelRequirements[Level-1]);
    return FMath::Clamp(FMath::RoundToInt((LevelRequirements.Num()?FMath::Max(1,LevelRequirements.Last()):100)*FMath::Pow(1.5f,FMath::Min(Level-LevelRequirements.Num(),25))),1,100000000);
}
void AValePixelCharacter::RewardDamage(float ActualDamage, bool bKill, int32 XP, bool bGrantKillCharge)
{
    if (AbyssRemaining<=0) AbyssCharge=FMath::Clamp(AbyssCharge+ActualDamage/10.f+(bKill && bGrantKillCharge?10.f:0.f),0.f,100.f);
    if (bKill)
    {
        Experience+=FMath::Max(0,XP);
        while (Experience>=GetXPRequirement()) { Experience-=GetXPRequirement(); ++Level; }
    }
}
bool AValePixelCharacter::CollectAbyssEssence(float Amount)
{
    if (Health<=0 || AbyssRemaining>0 || AbyssCharge>=100.f || Amount<=0 || !FMath::IsFinite(Amount)) return false;
    const float Granted=FMath::Min(Amount,100.f-AbyssCharge);
    AbyssCharge+=Granted;
    ShowMessage(FString::Printf(TEXT("Essência Abissal +%g"),Granted),2);
    return true;
}
AValePixelEnemy::AValePixelEnemy()
{
    PrimaryActorTick.bCanEverTick=true;
    EnemyCollision=CreateDefaultSubobject<UCapsuleComponent>(TEXT("EnemyCollision"));
    SetRootComponent(EnemyCollision);
    EnemyCollision->InitCapsuleSize(28,88);
    EnemyCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    EnemyCollision->SetCollisionObjectType(ECC_Pawn);
    EnemyCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
    EnemyCollision->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    EnemyCollision->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
    EnemyCollision->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
    Body=CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("EnemySprite"));
    Body->SetupAttachment(EnemyCollision);
    Body->SetRelativeLocation(FVector(0,0,40));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->TranslucencySortPriority=10;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> FadeMaterial(
        TEXT("/Paper2D/TranslucentUnlitSpriteMaterial.TranslucentUnlitSpriteMaterial"));
    CorpseFadeMaterial=FadeMaterial.Object;
}
ACeifadorSombrio::ACeifadorSombrio() { Tags.Add(TEXT("CeifadorSombrio")); }
void AValePixelEnemy::BeginPlay()
{
    Super::BeginPlay();
    FVector FloorPosition;
    if (ReaperFloor(GetWorld(),GetActorLocation(),FloorPosition,this)) SetActorLocation(FloorPosition);
    Home=GetActorLocation();
    Health=MaxHealth;
    for (const TCHAR* Name : {TEXT("Idle"),TEXT("Walk"),TEXT("Attack"),TEXT("Hurt"),TEXT("Death")})
        EnemyAnimations.Add(LoadObject<UPaperFlipbook>(nullptr,*FString::Printf(TEXT("/Game/ValePixel/CeifadorSombrio/Flipbooks/FB_%s.FB_%s"),Name,Name)));
    PlayEnemyAnimation(0);
    Body->SetSpriteColor(EnemyTint);
    UE_LOG(LogReaper,Log,TEXT("Spawn %s pos=%s HP=%.0f"),*GetName(),*GetActorLocation().ToString(),Health);
}
void AValePixelEnemy::EndPlay(const EEndPlayReason::Type Reason)
{
    UE_LOG(LogReaper,Log,TEXT("End %s reason=%d HP=%.0f dead=%d"),*GetName(),int32(Reason),Health,bDead);
    Super::EndPlay(Reason);
}
void AValePixelEnemy::SetAIState(EReaperState State)
{
    if (AIState==State) return;
    UE_LOG(LogReaper,Verbose,TEXT("State %s %d -> %d"),*GetName(),int32(AIState),int32(State));
    AIState=State;
}
void AValePixelEnemy::PlayEnemyAnimation(int32 State)
{
    if (EnemyAnimationState==State || !EnemyAnimations.IsValidIndex(State) || !EnemyAnimations[State]) return;
    EnemyAnimationState=State;
    Body->SetFlipbook(EnemyAnimations[State]); Body->SetLooping(State<2); Body->PlayFromStart();
}
void AValePixelEnemy::Configure(float HP, int32 XP, const FLinearColor& Tint)
{
    MaxHealth=HP; Health=HP; XPReward=XP; EnemyTint=Tint; Body->SetSpriteColor(Tint);
}
float AValePixelEnemy::AnimationDuration(int32 Index, float Fallback) const
{
    const auto* Book=EnemyAnimations.IsValidIndex(Index)?EnemyAnimations[Index].Get():nullptr;
    return Book && Book->GetTotalDuration()>0 ? Book->GetTotalDuration() : Fallback;
}

void AValePixelEnemy::SetImpactPause(float Duration)
{
    if (Duration<=0.f) return;
    HitstopRemaining=Duration;
    Body->Stop();
}

void AValePixelEnemy::MoveOnGround(float Distance)
{
    FVector Next=GetActorLocation();
    Next.X=FMath::Clamp(Next.X+Distance,-572.f,2692.f);
    if (FMath::IsNearlyEqual(Next.X,GetActorLocation().X)) return;
    FVector Grounded;
    if (ReaperFloor(GetWorld(),Next,Grounded,this,false) && FMath::Abs(Grounded.Z-Next.Z)<=20.f)
        SetActorLocation(Grounded,true);
}

void AValePixelEnemy::ResolveScythe(AValePixelCharacter* Player)
{
    if (!Player || Player->GetHealth()<=0) return;
    const FVector Offset=Player->GetActorLocation()-GetActorLocation();
    if (Offset.X*Direction<0 || !ClearMeleePath(GetWorld(),this,Player)) return;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    FCollisionObjectQueryParams Targets(ECC_Pawn);
    TArray<FOverlapResult> Contacts;
    const FVector Center=GetActorLocation()+FVector(Direction*AttackRange*.5f,0,-10);
    GetWorld()->OverlapMultiByObjectType(Contacts,Center,FQuat::Identity,Targets,
        FCollisionShape::MakeBox(FVector(AttackRange*.5f,28,34)),Query);
    for (const FOverlapResult& Contact : Contacts)
        if (Contact.GetActor()==Player)
        {
            if (UGameplayStatics::ApplyDamage(Player,AttackDamage,nullptr,this,nullptr)>0) ++AttackHitCount;
            return;
        }
}

void AValePixelEnemy::UpdateDeath(float Delta)
{
    constexpr float BodyHold=.32f;
    constexpr float FadeDuration=.42f;
    DeathTime+=Delta;
    if (DeathTime<DeathDuration) return;

    if (!bDeathDropDone)
    {
        bDeathDropDone=true;
        if (IsA<ACeifadorSombrio>())
        {
            FVector Grounded;
            if (ReaperFloor(GetWorld(),GetActorLocation(),Grounded,this,false))
            {
                const FVector Floor=Grounded-FVector(0,0,90.5);
                if (auto* Orb=GetWorld()->SpawnActor<AValeEssenceOrb>(Floor+FVector(0,0,56),FRotator::ZeroRotator))
                    Orb->Initialize(Floor,OrbReward,OrbLifetime);
            }
        }
    }

    const float Fade=FMath::Clamp((DeathTime-DeathDuration-BodyHold)/FadeDuration,0.f,1.f);
    if (Fade<=0) return;
    if (Fade>=1) { Destroy(); return; }
    if (CorpseFadeMaterial && Body->GetMaterial(0)!=CorpseFadeMaterial) Body->SetMaterial(0,CorpseFadeMaterial);
    FLinearColor Tint=EnemyTint;
    Tint.A*=1.f-Fade;
    Body->SetSpriteColor(Tint);
}

void AValePixelEnemy::Tick(float Delta)
{
    Super::Tick(Delta);
    if (HitstopRemaining>0)
    {
        const float Paused=FMath::Min(HitstopRemaining,Delta);
        HitstopRemaining-=Paused;
        Delta-=Paused;
        if (HitstopRemaining<=0) Body->Play();
        if (Delta<=0) return;
    }
    if (bDead) { UpdateDeath(Delta); return; }

    AttackCooldown=FMath::Max(0.f,AttackCooldown-Delta);
    if (AIState==EReaperState::Hurt)
    {
        const float Before=HurtRemaining;
        HurtRemaining=FMath::Max(0.f,HurtRemaining-Delta);
        const float Fraction=FMath::Square(HurtRemaining/Before);
        MoveOnGround(RecoilDirection*RecoilRemaining*(1.f-Fraction));
        RecoilRemaining*=Fraction;
        if (HurtRemaining<AnimationDuration(3,.3f)-.08f) Body->SetSpriteColor(EnemyTint);
        if (HurtRemaining>0) return;
        SetAIState(EReaperState::Idle);
        SenseRemaining=0;
    }

    auto* Player=TrackedPlayer.Get();
    if (ScytheTime>=0)
    {
        ScytheTime+=Delta;
        const auto* AttackBook=EnemyAnimations[2].Get();
        const float FPS=AttackBook && AttackBook->GetFramesPerSecond()>0?AttackBook->GetFramesPerSecond():8.f;
        if (AIState==EReaperState::Windup && ScytheTime>=3.f/FPS)
        {
            SetAIState(EReaperState::Attack);
            ResolveScythe(Player);
        }
        if (ScytheTime>=AnimationDuration(2,.75f))
        {
            ScytheTime=-1;
            RecoverRemaining=.25f;
            SetAIState(EReaperState::Recover);
            PlayEnemyAnimation(0);
            SenseRemaining=0;
        }
        return;
    }

    RecoverRemaining=FMath::Max(0.f,RecoverRemaining-Delta);
    if (RecoverRemaining>0) return;
    SenseRemaining-=Delta;
    if (SenseRemaining<=0)
    {
        SenseRemaining=.10f;
        Player=Cast<AValePixelCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
        TrackedPlayer=Player;
        const FVector Offset=Player?Player->GetActorLocation()-GetActorLocation():FVector::ZeroVector;
        const bool Visible=Player && Player->GetHealth()>0 && DetectionRange>0 &&
            FMath::Abs(Offset.X)<=(bTrackingPlayer?DetectionRange+80:DetectionRange) &&
            FMath::Abs(Player->GetActorLocation().X-Home.X)<=LeashRange && FMath::Abs(Offset.Y)<48 &&
            FMath::Abs(Offset.Z)<100 && ClearMeleePath(GetWorld(),this,Player);
        const bool bNewContact=Visible && !bTrackingPlayer;
        bTrackingPlayer=Visible;

        if (Visible)
        {
            if (FMath::Abs(Offset.X)>10) Direction=Offset.X>=0?1.f:-1.f;
            Body->SetRelativeScale3D(FVector(Direction,1,1));
            const float Distance=FMath::Abs(Offset.X);
            bHoldingRange=Distance<=AttackRange+(bHoldingRange?AttackTolerance:0.f);
            if (bNewContact)
            {
                SetAIState(EReaperState::Detect);
                PlayEnemyAnimation(0);
            }
            else if (bHoldingRange)
            {
                if (AttackCooldown<=0 && Distance<=AttackRange)
                {
                    AttackCooldown=FMath::Max(1.5f,AttackRecovery);
                    ScytheTime=0;
                    SetAIState(EReaperState::Windup);
                    PlayEnemyAnimation(2);
                    return;
                }
                SetAIState(EReaperState::Recover);
                PlayEnemyAnimation(0);
                // Pode fechar a folga depois do cooldown, sem oscilar durante a recuperacao.
                if (AttackCooldown<=0 && Distance>AttackRange) SetAIState(EReaperState::Chase);
            }
            else SetAIState(EReaperState::Chase);
        }
        else
        {
            bHoldingRange=false;
            SetAIState(EReaperState::Idle);
        }
    }

    const bool bChasing=AIState==EReaperState::Chase && Player;
    if (!bChasing && (AIState!=EReaperState::Idle || PatrolRadius<=0))
    {
        if (AIState==EReaperState::Idle) PlayEnemyAnimation(0);
        return;
    }

    const float X=GetActorLocation().X;
    float Distance=Direction*MoveSpeed*Delta;
    if (bChasing)
    {
        const double Gap=(Player->GetActorLocation().X-X)*Direction;
        Distance=Direction*FMath::Min(FMath::Max(0.0,Gap-AttackRange+2.0),double(MoveSpeed*Delta));
    }
    else
    {
        if (FMath::Abs(X-Home.X)>PatrolRadius) Direction=X>Home.X?-1.f:1.f;
        const float Edge=Home.X+Direction*PatrolRadius;
        Distance=Direction*FMath::Min(FMath::Max(0.f,(Edge-X)*Direction),MoveSpeed*Delta);
        if (FMath::Abs(Edge-X)<1.f) Direction=-Direction;
    }
    MoveOnGround(Distance);
    Body->SetRelativeScale3D(FVector(Direction,1,1));
    PlayEnemyAnimation(FMath::Abs(GetActorLocation().X-X)>.01f?1:0);
}

float AValePixelEnemy::TakeDamage(float Amount, FDamageEvent const&, AController* DamageInstigator, AActor* Causer)
{
    if (bDead || Amount<=0 || !FMath::IsFinite(Amount)) return 0;
    const float Actual=FMath::Min(Health,Amount);
    Health-=Actual;
    bDead=Health<=0;
    ScytheTime=-1;
    RecoverRemaining=0;
    HitstopRemaining=0;
    auto* Player=Cast<AValePixelCharacter>(Causer);
    if (!Player && DamageInstigator) Player=Cast<AValePixelCharacter>(DamageInstigator->GetPawn());
    if (bDead)
    {
        SetAIState(EReaperState::Death);
        SetActorEnableCollision(false);
        SetCanBeDamaged(false);
        TrackedPlayer.Reset();
        DeathDuration=AnimationDuration(4,.75f);
        Body->SetSpriteColor(EnemyTint);
        PlayEnemyAnimation(4);
    }
    else
    {
        SetAIState(EReaperState::Hurt);
        HurtRemaining=AnimationDuration(3,.3f);
        RecoilRemaining=HurtRecoil;
        const AActor* Source=Causer?Causer:Player;
        RecoilDirection=Source && !FMath::IsNearlyEqual(GetActorLocation().X,Source->GetActorLocation().X)
            ? FMath::Sign(GetActorLocation().X-Source->GetActorLocation().X) : -Direction;
        AttackCooldown=FMath::Max(AttackCooldown,.4f);
        Body->SetSpriteColor(EnemyTint*FLinearColor(1,.62f,.62f,1));
        EnemyAnimationState=-1;
        PlayEnemyAnimation(3);
    }
    UE_LOG(LogReaper,Log,TEXT("Damage %s amount=%.1f HP=%.1f dead=%d"),*GetName(),Actual,Health,bDead);
    if (Player) Player->RewardDamage(Actual,bDead,XPReward,!IsA<ACeifadorSombrio>());
    return Actual;
}
AValePixelParallax::AValePixelParallax()
{
    PrimaryActorTick.bCanEverTick=true;
    Image=CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("Layer")); SetRootComponent(Image);
    Image->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AValePixelParallax::BeginPlay() { Super::BeginPlay(); Home=GetActorLocation(); }
void AValePixelParallax::Tick(float Delta)
{
    Super::Tick(Delta);
    if (auto* Player=UGameplayStatics::GetPlayerPawn(this,0))
    { FVector Position=Home; Position.X+=FMath::GridSnap(Player->GetActorLocation().X*(ActorHasTag(TEXT("Far"))?.85f:.55f),4.f); if (!Position.Equals(GetActorLocation())) SetActorLocation(Position); }
}
AValePixelGameMode::AValePixelGameMode() { DefaultPawnClass=AValePixelCharacter::StaticClass(); }

void AValePixelGameMode::StartPlay()
{
    Super::StartPlay();
    if (bEncountersInitialized) return;
    bEncountersInitialized=true;
    ACeifadorSombrio* Active=nullptr;
    for (TActorIterator<AValePixelEnemy> It(GetWorld()); It; ++It)
    {
        auto* Existing=Cast<ACeifadorSombrio>(*It);
        if (!Active && Existing && !Existing->bDead) Active=Existing;
        else It->Destroy();
    }

    for (const FVector& SpawnPoint : ReaperSpawnPoints)
    {
        if (Active) break;
        FVector Position;
        if (!ReaperFloor(GetWorld(),SpawnPoint,Position)) continue;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        Active=GetWorld()->SpawnActor<ACeifadorSombrio>(Position,FRotator::ZeroRotator,Params);
    }
    UE_LOG(LogReaper,Log,TEXT("Encounters active=%d limit=1"),Active?1:0);
}
