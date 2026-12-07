#pragma once
#include "CoreMinimal.h"
#include "ValeCharacter.h"
#include "ValeGameMode.h"
#include "GameFramework/Actor.h"
#include "ValePixel.generated.h"
class UPaperFlipbookComponent;
class UPaperFlipbook;
class UPaperSpriteComponent;
class UPaperSprite;
class UTexture2D;
class UCapsuleComponent;
class UMaterialInterface;
DECLARE_MULTICAST_DELEGATE_TwoParams(FValeHealthChanged, int32, int32);

UCLASS()
class VILASOMBRIA_API AValePixelCharacter : public AValeCharacter
{
    GENERATED_BODY()
public:
    FValeHealthChanged OnHealthChanged;
    AValePixelCharacter();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual float TakeDamage(float Amount, struct FDamageEvent const& Event, AController* Instigator, AActor* Causer) override;
    UFUNCTION(BlueprintPure) int32 GetHealth() const { return Health; }
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") int32 MaxHealth = 5;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Progression") TArray<int32> LevelRequirements = {100,150,225,340,510};
    UPROPERTY(BlueprintReadOnly) int32 Experience = 0;
    UPROPERTY(BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(BlueprintReadOnly) float AbyssCharge = 0;
    UPROPERTY(BlueprintReadOnly) float AbyssRemaining = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Abyss") float AbyssDuration = 15;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Abyss") float AbyssDamageMultiplier = 1.5f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Abyss") float AbyssAttackRate = 1.25f;
    UFUNCTION(BlueprintPure) int32 GetXPRequirement() const;
    void RewardDamage(float ActualDamage, bool bKill, int32 XP, bool bGrantKillCharge = true);
    bool CollectAbyssEssence(float Amount);
    UFUNCTION(BlueprintPure) FString GetPixelMessage() const { return GetStatusMessage(); }
    UFUNCTION(BlueprintCallable) static void InitializePixelSprite(UPaperSprite* Sprite, UTexture2D* Texture);
    UFUNCTION(BlueprintCallable) static void InitializeKiroSprite(UPaperSprite* Sprite, UTexture2D* Texture, int32 Frame, int32 PivotX, int32 PivotY);
    UFUNCTION(BlueprintCallable) static void InitializeHunterSprite(UPaperSprite* Sprite, UTexture2D* Texture);
protected:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPaperFlipbookComponent> PixelBody;
    UPROPERTY() TArray<TObjectPtr<UPaperFlipbook>> Animations;
    virtual void Respawn() override;
    virtual void Landed(const FHitResult& Hit) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    void StartSwordAttack();
    void ResolveSwordAttack();
    TSet<TWeakObjectPtr<class AValePixelEnemy>> HitEnemies;
    int32 SwordPhase = -1;
    float AttackTime = -1.f;
    float IntroTime = 0.f;
    float LandTime = 0.f;
    float AttackDirection = 1.f;
    int32 Health = 5;
    int32 AnimationState = -1;
    float HurtTime = 0;
    float HurtVisualTime = 0;
    float DeathVisualTime = 0;
};

UENUM(BlueprintType)
enum class EReaperState : uint8 { Idle, Detect, Chase, Attack, Recover, Hurt, Death, Windup };

UCLASS()
class VILASOMBRIA_API AValePixelEnemy : public AActor
{
    GENERATED_BODY()
public:
    AValePixelEnemy();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float MaxHealth = 5;
    UPROPERTY(BlueprintReadOnly) float Health = 5;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") int32 XPReward = 25;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float AttackDamage = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="1.5")) float AttackRecovery = 1.5f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0")) float DetectionRange = 360;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0")) float AttackRange = 110;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0")) float LeashRange = 480;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0")) float MoveSpeed = 85;
    UPROPERTY(BlueprintReadOnly, Category="Combat") int32 AttackHitCount = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float PatrolRadius = 40;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0")) float AttackTolerance = 16;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(ClampMin="0")) float HurtRecoil = 23;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Essence", meta=(ClampMin="0.5")) float OrbLifetime = 20;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Essence", meta=(ClampMin="0.1", ClampMax="100")) float OrbReward = 10;
    UPROPERTY(BlueprintReadOnly, Category="Combat") EReaperState AIState = EReaperState::Idle;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") FLinearColor EnemyTint = FLinearColor::White;
    UPROPERTY(BlueprintReadOnly) bool bDead = false;
    void ResetHome() { Home=GetActorLocation(); }
    void SetImpactPause(float Duration);
    void Configure(float HP, int32 XP, const FLinearColor& Tint);
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual float TakeDamage(float Amount, struct FDamageEvent const& Event, AController* Instigator, AActor* Causer) override;
protected:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> EnemyCollision;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPaperFlipbookComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UPaperFlipbook>> EnemyAnimations;
    void PlayEnemyAnimation(int32 State);
    void SetAIState(EReaperState State);
    void MoveOnGround(float Distance);
    void ResolveScythe(AValePixelCharacter* Player);
    void UpdateDeath(float Delta);
    float AnimationDuration(int32 Index, float Fallback) const;
    UPROPERTY() TObjectPtr<UMaterialInterface> CorpseFadeMaterial;
    TWeakObjectPtr<AValePixelCharacter> TrackedPlayer;
    bool bTrackingPlayer = false;
    bool bHoldingRange = false;
    float SenseRemaining = 0;
    int32 EnemyAnimationState = -1;
    float ScytheTime = -1;
    FVector Home;
    float Direction = 1;
    float AttackCooldown = .8f;
    float RecoverRemaining = 0;
    float HurtRemaining = 0;
    float HitstopRemaining = 0;
    float RecoilRemaining = 0;
    float RecoilDirection = 1;
    float DeathTime = 0;
    float DeathDuration = 0;
    bool bDeathDropDone = false;
};

UCLASS()
class VILASOMBRIA_API ACeifadorSombrio : public AValePixelEnemy
{
    GENERATED_BODY()
public:
    ACeifadorSombrio();
};

UCLASS()
class VILASOMBRIA_API AValePixelParallax : public AActor
{
    GENERATED_BODY()
public:
    AValePixelParallax();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
protected:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPaperSpriteComponent> Image;
    FVector Home;
};

UCLASS()
class VILASOMBRIA_API AValePixelGameMode : public AValeGameMode
{
    GENERATED_BODY()
public:
    AValePixelGameMode();
    virtual void StartPlay() override;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemies") TArray<FVector> ReaperSpawnPoints = {FVector(200,0,88),FVector(1250,0,88),FVector(2200,0,88)};
private:
    bool bEncountersInitialized = false;
};
