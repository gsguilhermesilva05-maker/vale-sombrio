#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ValeCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class USpringArmComponent;

UCLASS()
class VILASOMBRIA_API AValeCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AValeCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void SetCheckpoint(const FVector& Location);
    void ShowMessage(const FString& Message, float Duration = 3.0f);

    const FString& GetStatusMessage() const { return StatusMessage; }
    float GetStatusMessageEndTime() const { return StatusMessageEndTime; }

protected:
    void MoveRight(float Value);
    void StartRun();
    void StopRun();
    virtual void StartCrouch();
    virtual void StopCrouch();
    void Interact();
    UFUNCTION()
    void HandleTriggerOverlap(AActor* OverlappedActor, AActor* OtherActor);
    virtual void Respawn();
    void UpdateFacingDirection();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> CoatVisual;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> HoodVisual;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BootsVisual;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> SideCamera;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float WalkSpeed = 320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float RunSpeed = 560.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float Acceleration = 1500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float Deceleration = 1800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float JumpVelocity = 620.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float FallRespawnHeight = -800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float MinimumX = -2800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float MaximumX = 2800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    bool bIsRunning = false;

private:
    FVector CheckpointLocation = FVector::ZeroVector;
    FString StatusMessage;
    float StatusMessageEndTime = 0.0f;
    bool bHasCheckpoint = false;
    bool bCompleted = false;
};
