#include "ValeCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TriggerBox.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AValeCharacter::AValeCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(34.0f, 90.0f);
    GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));

    GetMesh()->SetVisibility(false);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Game/ValeSombrio/Materials/M_Cloth.M_Cloth"));

    CoatVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoatVisual"));
    CoatVisual->SetupAttachment(RootComponent);
    CoatVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CoatVisual->SetCastShadow(true);
    if (CubeMesh.Succeeded())
    {
        CoatVisual->SetStaticMesh(CubeMesh.Object);
        CoatVisual->SetRelativeLocation(FVector(0.0f, 0.0f, -8.0f));
        CoatVisual->SetRelativeScale3D(FVector(0.48f, 0.32f, 0.72f));
    }

    HoodVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HoodVisual"));
    HoodVisual->SetupAttachment(RootComponent);
    HoodVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HoodVisual->SetCastShadow(true);
    if (SphereMesh.Succeeded())
    {
        HoodVisual->SetStaticMesh(SphereMesh.Object);
        HoodVisual->SetRelativeLocation(FVector(0.0f, 0.0f, 51.0f));
        HoodVisual->SetRelativeScale3D(FVector(0.34f, 0.32f, 0.36f));
    }

    BootsVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BootsVisual"));
    BootsVisual->SetupAttachment(RootComponent);
    BootsVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BootsVisual->SetCastShadow(true);
    if (CubeMesh.Succeeded())
    {
        BootsVisual->SetStaticMesh(CubeMesh.Object);
        BootsVisual->SetRelativeLocation(FVector(0.0f, 0.0f, -68.0f));
        BootsVisual->SetRelativeScale3D(FVector(0.48f, 0.34f, 0.18f));
    }

    if (ShapeMaterial.Succeeded())
    {
        CoatVisual->SetMaterial(0, ShapeMaterial.Object);
        HoodVisual->SetMaterial(0, ShapeMaterial.Object);
        BootsVisual->SetMaterial(0, ShapeMaterial.Object);
    }

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 950.0f;
    CameraBoom->bUsePawnControlRotation = false;
    CameraBoom->SetUsingAbsoluteRotation(true);
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 5.0f;
    CameraBoom->bEnableCameraRotationLag = false;
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
    CameraBoom->SetRelativeRotation(FRotator(-5.0f, 90.0f, 0.0f));

    SideCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SideCamera"));
    SideCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    SideCamera->bUsePawnControlRotation = false;
    SideCamera->FieldOfView = 65.0f;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = false;
    Movement->RotationRate = FRotator::ZeroRotator;
    Movement->JumpZVelocity = JumpVelocity;
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->MaxWalkSpeedCrouched = 160.0f;
    Movement->SetCrouchedHalfHeight(50.0f);
    Movement->MaxAcceleration = Acceleration;
    Movement->BrakingDecelerationWalking = Deceleration;
    Movement->BrakingDecelerationFalling = Deceleration * 0.5f;
    Movement->AirControl = 0.45f;
    Movement->GravityScale = 1.8f;
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->SetPlaneConstraintEnabled(true);
    Movement->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
    Movement->SetPlaneConstraintOrigin(FVector::ZeroVector);
}

void AValeCharacter::BeginPlay()
{
    Super::BeginPlay();

    CheckpointLocation = GetActorLocation();
    bHasCheckpoint = true;
    for (TActorIterator<ATriggerBox> It(GetWorld()); It; ++It)
    {
        ATriggerBox* Trigger = *It;
        if (Trigger->ActorHasTag(TEXT("Checkpoint")) || Trigger->ActorHasTag(TEXT("Exit")))
        {
            Trigger->OnActorBeginOverlap.AddDynamic(this, &AValeCharacter::HandleTriggerOverlap);
        }
    }
}

void AValeCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const FVector Location = GetActorLocation();
    if (Location.Z < FallRespawnHeight)
    {
        Respawn();
        return;
    }

    if (Location.X < MinimumX || Location.X > MaximumX)
    {
        FVector ClampedLocation = Location;
        ClampedLocation.X = FMath::Clamp(Location.X, MinimumX, MaximumX);
        SetActorLocation(ClampedLocation, true);
    }

    UpdateFacingDirection();
}

void AValeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AValeCharacter::MoveRight);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("Run"), IE_Pressed, this, &AValeCharacter::StartRun);
    PlayerInputComponent->BindAction(TEXT("Run"), IE_Released, this, &AValeCharacter::StopRun);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Pressed, this, &AValeCharacter::StartCrouch);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Released, this, &AValeCharacter::StopCrouch);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AValeCharacter::Interact);
}

void AValeCharacter::MoveRight(float Value)
{
    if (!FMath::IsNearlyZero(Value))
    {
        AddMovementInput(FVector::ForwardVector, Value);
    }
}

void AValeCharacter::StartRun()
{
    bIsRunning = true;
    GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

void AValeCharacter::StopRun()
{
    bIsRunning = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AValeCharacter::StartCrouch()
{
    Crouch();
}

void AValeCharacter::StopCrouch()
{
    UnCrouch();
}

void AValeCharacter::Interact()
{
    AActor* NearestInteractable = nullptr;
    float NearestDistance = 320.0f;

    TArray<AActor*> Interactables;
    UGameplayStatics::GetAllActorsWithTag(this, TEXT("Interactable"), Interactables);
    for (AActor* Actor : Interactables)
    {
        const float Distance = FVector::Dist(GetActorLocation(), Actor->GetActorLocation());
        if (Distance < NearestDistance)
        {
            NearestDistance = Distance;
            NearestInteractable = Actor;
        }
    }

    if (NearestInteractable == nullptr)
    {
        ShowMessage(TEXT("Não há nada para interagir por perto."));
        return;
    }

    TArray<ULightComponent*> Lights;
    NearestInteractable->GetComponents<ULightComponent>(Lights);
    bool bTurnedOn = false;
    for (ULightComponent* Light : Lights)
    {
        const bool bNewVisibility = !Light->IsVisible();
        Light->SetVisibility(bNewVisibility);
        bTurnedOn = bNewVisibility;
    }

    ShowMessage(bTurnedOn ? TEXT("A lanterna foi acesa.") : TEXT("A lanterna foi apagada."));
}

void AValeCharacter::HandleTriggerOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
    if (OtherActor != this || bCompleted)
    {
        return;
    }

    if (OverlappedActor->ActorHasTag(TEXT("Checkpoint")))
    {
        SetCheckpoint(OverlappedActor->GetActorLocation());
        ShowMessage(TEXT("Checkpoint ativado."));
    }
    else if (OverlappedActor->ActorHasTag(TEXT("Exit")))
    {
        bCompleted = true;
        ShowMessage(TEXT("Você concluiu o protótipo de Vale Sombrio!"), 30.0f);
    }
}

void AValeCharacter::SetCheckpoint(const FVector& Location)
{
    // O centro do volume salvo fica acima da estrada e fora das plataformas.
    CheckpointLocation = FVector(Location.X, 0.0f, Location.Z);
    bHasCheckpoint = true;
}

void AValeCharacter::ShowMessage(const FString& Message, float Duration)
{
    StatusMessage = Message;
    StatusMessageEndTime = GetWorld()->GetTimeSeconds() + Duration;
}

void AValeCharacter::Respawn()
{
    StopJumping();
    StopRun();
    UnCrouch();
    SetActorLocation(CheckpointLocation, false, nullptr, ETeleportType::TeleportPhysics);
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    ShowMessage(TEXT("Você voltou ao último checkpoint."));
}

void AValeCharacter::UpdateFacingDirection()
{
    const float HorizontalSpeed = GetVelocity().X;
    if (!FMath::IsNearlyZero(HorizontalSpeed))
    {
        SetActorRotation(FRotator(0.0f, HorizontalSpeed > 0.0f ? 0.0f : 180.0f, 0.0f));
    }
}
