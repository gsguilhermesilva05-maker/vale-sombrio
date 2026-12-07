// Teste direcionado: injeta eventos de teclas no Controller e usa os mappings reais.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Components/LightComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ValeCharacter.h"

class FValeControlsCommand : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    TWeakObjectPtr<AValeCharacter> Pawn;
    int32 Stage = 0;
    double Since = FPlatformTime::Seconds();
    FString Report;
    bool Passed = true;
    bool LightBefore = false;
    TWeakObjectPtr<ULightComponent> Lamp;
    float JumpStart = 0;
    void Key(FKey KeyCode, bool Down)
    {
        Cast<APlayerController>(Pawn->GetController())->InputKey(
            FInputKeyEventArgs::CreateSimulated(KeyCode, Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f));
    }
    void Check(const TCHAR* Name, bool Result)
    {
        Passed &= Result;
        Test->TestTrue(Name, Result);
        Report += FString::Printf(TEXT("%s: %s\n"), Name, Result ? TEXT("OK") : TEXT("FALHOU"));
    }
    void Next() { ++Stage; Since = FPlatformTime::Seconds(); }
public:
    explicit FValeControlsCommand(FAutomationTestBase* InTest) : Test(InTest) {}
    virtual bool Update() override
    {
        const double Elapsed = FPlatformTime::Seconds() - Since;
        if (!Pawn.IsValid())
        {
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
                if (Context.WorldType == EWorldType::PIE)
                    Pawn = Cast<AValeCharacter>(UGameplayStatics::GetPlayerCharacter(Context.World(), 0));
            if (!Pawn.IsValid())
            {
                if (Elapsed < 20) return false;
                FFileHelper::SaveStringToFile(TEXT("FALHOU: PIE sem personagem"), *(FPaths::ProjectLogDir() / TEXT("CodexControles.txt")));
                Test->AddError(TEXT("PIE sem personagem"));
                return true;
            }
        }
        auto* Movement = Pawn->GetCharacterMovement();
        switch (Stage)
        {
        case 0:
            if (Elapsed < 1) break;
            Key(EKeys::D, true); Next(); break;
        case 1:
            if (Elapsed < .5) break;
            Check(TEXT("D move para direita"), Pawn->GetVelocity().X > 100);
            Key(EKeys::D, false); Key(EKeys::A, true); Next(); break;
        case 2:
            if (Elapsed < .5) break;
            Check(TEXT("A move para esquerda"), Pawn->GetVelocity().X < -100);
            Key(EKeys::A, false); Key(EKeys::LeftShift, true); Key(EKeys::D, true); Next(); break;
        case 3:
            if (Elapsed < .7) break;
            Check(TEXT("Shift acelera corrida"), Movement->MaxWalkSpeed > 500 && Pawn->GetVelocity().X > 400);
            Key(EKeys::D, false); Key(EKeys::LeftShift, false); Next(); break;
        case 4:
            if (Elapsed < .5) break;
            Check(TEXT("Soltar Shift restaura caminhada"), Movement->MaxWalkSpeed < 400);
            JumpStart = Pawn->GetActorLocation().Z;
            Key(EKeys::SpaceBar, true); Next(); break;
        case 5:
            if (Elapsed < .2) break;
            Check(TEXT("Espaco aciona salto"), Pawn->GetActorLocation().Z > JumpStart + 30);
            Key(EKeys::SpaceBar, false); Next(); break;
        case 6:
            if (Elapsed < 1) break;
            Key(EKeys::LeftControl, true); Next(); break;
        case 7:
            if (Elapsed < .3) break;
            Check(TEXT("Ctrl mantem a postura em pe"), !Pawn->bIsCrouched);
            Key(EKeys::LeftControl, false); Next(); break;
        case 8:
            if (Elapsed < .3) break;
            Check(TEXT("Capsula continua em pe"), Pawn->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() > 80);
            for (TActorIterator<AActor> It(Pawn->GetWorld()); It; ++It)
                if (It->ActorHasTag(TEXT("Interactable")))
                    if (auto* Light = It->FindComponentByClass<ULightComponent>())
                    {
                        Lamp = Light; LightBefore = Light->IsVisible();
                        Pawn->SetActorLocation(FVector(It->GetActorLocation().X, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
                        Movement->StopMovementImmediately();
                        break;
                    }
            Key(EKeys::E, true); Next(); break;
        case 9:
            if (Elapsed < .3) break;
            Check(TEXT("E alterna lanterna"), Lamp.IsValid() && Lamp->IsVisible() != LightBefore);
            Key(EKeys::E, false); Next(); break;
        case 10:
            if (Elapsed < .1) break;
            Key(EKeys::E, true); Next(); break;
        case 11:
            if (Elapsed < .2) break;
            Check(TEXT("E restaura lanterna"), Lamp.IsValid() && Lamp->IsVisible() == LightBefore);
            Key(EKeys::E, false); Key(EKeys::Escape, true); Next(); break;
        case 12:
            if (Elapsed < .3) break;
            Check(TEXT("Esc pausa"), UGameplayStatics::IsGamePaused(Pawn->GetWorld()));
            Key(EKeys::Escape, false); Next(); break;
        case 13:
            if (Elapsed < .2) break;
            Key(EKeys::Escape, true); Next(); break;
        case 14:
            if (Elapsed < .3) break;
            Check(TEXT("Esc retoma"), !UGameplayStatics::IsGamePaused(Pawn->GetWorld()));
            Key(EKeys::Escape, false);
            UGameplayStatics::SetGamePaused(Pawn->GetWorld(), false);
            for (TActorIterator<AActor> It(Pawn->GetWorld()); It; ++It)
                if (It->ActorHasTag(TEXT("Exit"))) { Pawn->SetActorLocation(It->GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics); break; }
            Movement->StopMovementImmediately(); Next(); break;
        case 15:
            if (Elapsed < .3) break;
            Check(TEXT("Saida apresenta conclusao"), Pawn->GetStatusMessage() == TEXT("Você concluiu o protótipo de Vale Sombrio!"));
            Report += Passed ? TEXT("RESULTADO: SUCESSO\n") : TEXT("RESULTADO: FALHOU\n");
            FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectLogDir() / TEXT("CodexControles.txt")));
            return true;
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValeControlsTest, "VilaSombria.Controles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FValeControlsTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FValeControlsCommand(this));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "ValePixel.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"

class FValeSwordCommand : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    TWeakObjectPtr<AValePixelCharacter> Player;
    TWeakObjectPtr<AValePixelEnemy> Enemy;
    double Started = FPlatformTime::Seconds();
    bool bSawAttack = false;
    bool bSawDraw = false;
    bool bSawSheathe = false;
    bool bSprintStarted = false;
    bool bSawActiveFrame = false;

    void Key(FKey Code, EInputEvent Event)
    {
        Cast<APlayerController>(Player->GetController())->InputKey(
            FInputKeyEventArgs::CreateSimulated(Code, Event, Event == IE_Pressed ? 1.f : 0.f));
    }

public:
    explicit FValeSwordCommand(FAutomationTestBase* InTest) : Test(InTest) {}

    bool Update() override
    {
        const double Elapsed = FPlatformTime::Seconds() - Started;
        if (!Player.IsValid())
        {
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
                if (Context.WorldType == EWorldType::PIE)
                    Player = Cast<AValePixelCharacter>(UGameplayStatics::GetPlayerPawn(Context.World(), 0));
            if (!Player.IsValid())
            {
                if (Elapsed < 20) return false;
                Test->AddError(TEXT("PIE sem protagonista"));
                return true;
            }
            auto* World = Player->GetWorld();
            for (TActorIterator<AValePixelEnemy> It(World); It; ++It) It->SetActorTickEnabled(false);
            Player->SetActorLocationAndRotation(FVector(400, 0, 92.2), FRotator::ZeroRotator);
            Player->GetCharacterMovement()->StopMovementImmediately();
            Enemy = World->SpawnActor<AValePixelEnemy>(FVector(520, 0, 92.2), FRotator::ZeroRotator);
            if (!Enemy.IsValid()) { Test->AddError(TEXT("Alvo de teste ausente")); return true; }
            Enemy->SetActorTickEnabled(false);
            Enemy->Configure(5, 25, FLinearColor::White);
            Started = FPlatformTime::Seconds();
            Key(EKeys::LeftMouseButton, IE_Pressed);
            return false;
        }
        auto* Body = Player->FindComponentByClass<UPaperFlipbookComponent>();
        if (bSprintStarted)
        {
            if (Elapsed < .35) return false;
            Test->TestTrue(TEXT("Shift e D executam Run"), Body && Body->GetFlipbook() &&
                Body->GetFlipbook()->GetFName() == TEXT("FB_Run") && Player->GetVelocity().X > 300);
            Key(EKeys::D, IE_Released);
            Key(EKeys::LeftShift, IE_Released);
            return true;
        }
        const FName Book = Body && Body->GetFlipbook() ? Body->GetFlipbook()->GetFName() : NAME_None;
        const bool bAttack = Book == TEXT("FB_Attack");
        bSawDraw |= Book == TEXT("FB_Draw") && !bSawAttack;
        bSawSheathe |= Book == TEXT("FB_Sheathe") && bSawAttack;
        if (!bSawAttack && bAttack) Key(EKeys::LeftMouseButton, IE_Released);
        bSawAttack |= bAttack;
        if (bAttack && Body->GetPlaybackPositionInFrames() < 6)
            Test->TestEqual(TEXT("Preparacao sem dano"), Enemy->Health, 5.f);
        if (bAttack && Body->GetPlaybackPositionInFrames() >= 6 && Body->GetPlaybackPositionInFrames() < 9)
        {
            bSawActiveFrame = true;
            Test->TestEqual(TEXT("Dano nos quadros ativos"), Enemy->Health, 4.f);
        }
        if (Elapsed < 2.5) return false;
        Test->TestTrue(TEXT("Ataque e quadro ativo observados"), bSawAttack && bSawActiveFrame);
        Test->TestTrue(TEXT("Saque e guarda executados em ordem"), bSawDraw && bSawSheathe);
        Test->TestTrue(TEXT("Recuperacao concluida"), Book == TEXT("FB_Idle"));
        Test->TestEqual(TEXT("Um dano por ataque"), Enemy->Health, 4.f);
        Enemy->Destroy();
        bSprintStarted = true;
        Started = FPlatformTime::Seconds();
        Key(EKeys::LeftShift, IE_Pressed);
        Key(EKeys::D, IE_Pressed);
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValeSwordTest, "VilaSombria.EspadaKiro", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FValeSwordTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FValeSwordCommand(this));
    return true;
}
#endif

