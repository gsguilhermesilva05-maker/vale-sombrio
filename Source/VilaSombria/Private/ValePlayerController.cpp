#include "ValePlayerController.h"

#include "ValeCharacter.h"
#include "ValePauseMenu.h"
#include "Components/InputComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"

AValePlayerController::AValePlayerController()
{
    bShouldPerformFullTickWhenPaused = true;
}

void AValePlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction(TEXT("Pause"), IE_Pressed, this, &AValePlayerController::TogglePause).bExecuteWhenPaused = true;
    InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &AValePlayerController::ToggleFrameLimit);
}

void AValePlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Settings = UGameUserSettings::GetGameUserSettings())
    {
        Settings->ApplyNonResolutionSettings();
        ApplyFrameLimit(Settings->GetFrameRateLimit());
    }
    UValePauseMenu::LoadVolume(GetWorld());
}

void AValePlayerController::ApplyFrameLimit(float Limit)
{
    if (auto* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
        Variable->Set(Limit, ECVF_SetByConsole);
}

void AValePlayerController::ToggleFrameLimit()
{
    if (auto* Settings = UGameUserSettings::GetGameUserSettings())
    {
        const float Limit = FMath::IsNearlyEqual(Settings->GetFrameRateLimit(), 30.f) ? 60.f : 30.f;
        Settings->SetFrameRateLimit(Limit);
        Settings->ApplyNonResolutionSettings();
        ApplyFrameLimit(Limit);
        Settings->SaveSettings();
        if (auto* ValePawn = Cast<AValeCharacter>(GetPawn()))
            ValePawn->ShowMessage(FString::Printf(TEXT("Limite: %.0f FPS (F9: 30/60)"), Limit));
    }
}

void AValePlayerController::TogglePause()
{
    if (PauseMenu)
    {
        PauseMenu->HandleEscape();
        return;
    }

    if (!IsLocalController()) return;
    auto* Menu = CreateWidget<UValePauseMenu>(this);
    if (!Menu || !SetPause(true)) return;

    PauseMenu = Menu;
    SetIgnoreMoveInput(true);
    SetIgnoreLookInput(true);
    Menu->AddToViewport(100);
    FInputModeGameAndUI InputMode;
    InputMode.SetWidgetToFocus(Menu->TakeWidget());
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);
    bShowMouseCursor = true;
}

void AValePlayerController::ClosePauseMenu()
{
    if (!PauseMenu) return;
    PauseMenu->RemoveFromParent();
    PauseMenu = nullptr;
    bShowMouseCursor = false;
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
    FlushPressedKeys();
    // Reproduz as solturas que o foco da interface pode ter consumido durante a pausa.
    if (APawn* ControlledPawn = GetPawn(); ControlledPawn && ControlledPawn->InputComponent)
    {
        UInputComponent* PawnInput = ControlledPawn->InputComponent;
        static const TSet<FName> HeldActions = {TEXT("Jump"), TEXT("Run"), TEXT("Crouch")};
        for (int32 Index = 0; Index < PawnInput->GetNumActionBindings(); ++Index)
        {
            const FInputActionBinding& Binding = PawnInput->GetActionBinding(Index);
            if (Binding.KeyEvent == IE_Released && HeldActions.Contains(Binding.GetActionName()))
                Binding.ActionDelegate.Execute(FKey());
        }
    }
    SetIgnoreMoveInput(false);
    SetIgnoreLookInput(false);
    SetPause(false);
}
