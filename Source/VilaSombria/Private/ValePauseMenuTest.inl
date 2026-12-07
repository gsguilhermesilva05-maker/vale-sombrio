#include "AudioThread.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "InputKeyEventArgs.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

class FMenuEscLatent : public IAutomationLatentCommand
{
public:
    explicit FMenuEscLatent(FAutomationTestBase* InTest) : Test(InTest) {}

    bool Update() override
    {
        if (!Controller.IsValid())
        {
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
                if (Context.WorldType == EWorldType::PIE)
                    Controller = Cast<AValePlayerController>(UGameplayStatics::GetPlayerController(Context.World(), 0));
            if (!Controller.IsValid())
            {
                if (FPlatformTime::Seconds()-Since < 30.) return false;
                Test->AddError(TEXT("PIE sem controlador"));
                return true;
            }
        }

        const double Elapsed = FPlatformTime::Seconds()-Since;
        if (Elapsed < .37) return false;

        auto* PC = Controller.Get();
        UWorld* World = PC->GetWorld();
        auto* Settings = UGameUserSettings::GetGameUserSettings();
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UValePauseMenu::StaticClass(), true);
        TSharedPtr<SValePauseMenu> Menu = Widgets.Num() == 1 ? CastChecked<UValePauseMenu>(Widgets[0])->Menu : nullptr;

        switch (Stage++)
        {
        case 0:
            InitialTime = World->GetTimeSeconds();
            Input(EKeys::Escape);
            break;
        case 1:
            Test->TestTrue(TEXT("ESC cria uma instância, pausa e libera cursor"),
                Menu.IsValid() && PC->IsPaused() && PC->bShowMouseCursor);
            Test->TestTrue(TEXT("A pausa bloqueia movimento"), PC->IsMoveInputIgnored());
            InitialTime = World->GetTimeSeconds();
            InitialLocation = PC->GetPawn()->GetActorLocation();
            Input(EKeys::D, false);
            if (!Menu || !Click(*Menu, TEXT("CONFIGURAÇÕES"))) return true;
            break;
        case 2:
            Input(EKeys::D, true, true);
            Test->TestTrue(TEXT("Tempo e personagem congelados"), World->GetTimeSeconds() == InitialTime &&
                PC->GetPawn()->GetActorLocation() == InitialLocation);
            if (!Menu || !Menu->bOptions) { Test->AddError(TEXT("Configurações fechadas")); return true; }
            Test->TestTrue(TEXT("Painel direito com geometria útil"),
                Menu->Options->GetCachedGeometry().GetLocalSize().X > 0 &&
                Menu->Options->GetCachedGeometry().GetAbsolutePosition().X >
                    Menu->GetCachedGeometry().GetAbsolutePosition().X + 400);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectLogDir()/TEXT("MenuEsc-PIE.png"), true, false);
            OldFPS = Settings->GetFrameRateLimit();
            OldVSync = Settings->IsVSyncEnabled();
            OldVolume = ReadVolume();
            break;
        case 3:
            if (!Menu || !Click(*Menu, TEXT("ALTERNAR"))) return true;
            Menu->FPSChoice = OldFPS == 120.f ? 3 : 2;
            if (!Click(*Menu, TEXT("APLICAR"))) return true;
            Test->TestEqual(TEXT("FPS aplicado"), Settings->GetFrameRateLimit(), Limits[Menu->FPSChoice]);
            if (const auto* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
                Test->TestEqual(TEXT("Limite FPS ativo"), CVar->GetFloat(), Limits[Menu->FPSChoice]);
            Test->TestEqual(TEXT("VSync aplicado"), Settings->IsVSyncEnabled(), !OldVSync);
            if (!Click(*Menu, TEXT("ÁUDIO"))) return true;
            Test->TestEqual(TEXT("Aba Áudio ativa"), Menu->Tab, 1);
            break;
        case 4:
            if (!Menu) return true;
            if (auto Slider = Find(*Menu, TEXT("SSlider")))
            {
                const FGeometry& Geometry = Slider->GetCachedGeometry();
                const FVector2D Point = Geometry.LocalToAbsolute(FVector2D(
                    Geometry.GetLocalSize().X * (OldVolume > .5f ? .30 : .70),
                    Geometry.GetLocalSize().Y * .5));
                const FPointerEvent ClickEvent(0, Point, Point, {EKeys::LeftMouseButton}, EKeys::LeftMouseButton,
                    0, FModifierKeysState());
                Slider->OnMouseButtonDown(Geometry, ClickEvent);
                Slider->OnMouseButtonUp(Geometry, ClickEvent);
            }
            if (!Click(*Menu, TEXT("APLICAR"))) return true;
            Settings->LoadSettings(true);
            Test->TestEqual(TEXT("FPS reaparece na leitura do arquivo"), Settings->GetFrameRateLimit(), Limits[Menu->FPSChoice]);
            Test->TestEqual(TEXT("VSync reaparece na leitura do arquivo"), Settings->IsVSyncEnabled(), !OldVSync);
            Test->TestEqual(TEXT("Volume gravado"), ReadVolume(), Menu->Volume);
            Test->TestTrue(TEXT("Slider alterou volume"), !FMath::IsNearlyEqual(OldVolume, Menu->Volume));
            if (FAudioDeviceHandle Audio = World->GetAudioDevice())
            {
                FAudioThread::RunCommandOnAudioThread([this, Audio] { MeasuredVolume = Audio->GetTransientPrimaryVolume(); });
                FAudioCommandFence Fence;
                Fence.BeginFence();
                Fence.Wait();
                Test->TestEqual(TEXT("Dispositivo recebeu o volume"), MeasuredVolume, Menu->Volume);
            }
            Settings->SetVSyncEnabled(OldVSync);
            Settings->SetFrameRateLimit(OldFPS);
            Settings->ApplyNonResolutionSettings();
            Settings->SaveSettings();
            AValePlayerController::ApplyFrameLimit(OldFPS);
            GConfig->SetFloat(AudioSection, TEXT("VolumeGeral"), OldVolume, GGameUserSettingsIni);
            GConfig->Flush(false, GGameUserSettingsIni);
            if (!Click(*Menu, TEXT("JOGO"))) return true;
            Test->TestEqual(TEXT("Aba Jogo ativa"), Menu->Tab, 2);
            if (!Click(*Menu, TEXT("VÍDEO"))) return true;
            OriginalMode = Settings->GetFullscreenMode();
            OriginalResolution = Settings->GetScreenResolution();
            Menu->ModeChoice = OriginalMode == EWindowMode::WindowedFullscreen ?
                EWindowMode::Windowed : EWindowMode::WindowedFullscreen;
            if (!Click(*Menu, TEXT("APLICAR"))) return true;
            Test->TestTrue(TEXT("Novo modo pede confirmação"), Menu->Deadline > FPlatformTime::Seconds());
            Test->TestTrue(TEXT("Modo solicitado durante prévia"), OriginalMode != Settings->GetFullscreenMode());
            Menu->Deadline = FPlatformTime::Seconds()+.12;
            break;
        case 5:
            if (!Menu) return true;
            Test->TestTrue(TEXT("Prazo expirado restaura modo e resolução"), Menu->Deadline == 0. &&
                Settings->GetFullscreenMode() == OriginalMode && Settings->GetScreenResolution() == OriginalResolution);
            if (!Click(*Menu, TEXT("VOLTAR"))) return true;
            Test->TestFalse(TEXT("Voltar fecha só a configuração"), Menu->bOptions);
            Input(EKeys::Escape);
            break;
        case 6:
            Test->TestTrue(TEXT("ESC retoma, fecha menu e restaura input"),
                !PC->IsPaused() && !PC->bShowMouseCursor && !PC->IsMoveInputIgnored() && Widgets.IsEmpty());
            Input(EKeys::Escape);
            break;
        case 7:
            if (!Menu || !Click(*Menu, TEXT("RETOMAR"))) return true;
            break;
        default:
            Test->TestTrue(TEXT("Retomar fecha a única instância"), Widgets.IsEmpty() && !PC->IsPaused());
            return true;
        }
        Since = FPlatformTime::Seconds();
        return false;
    }

private:
    void Input(FKey Key, bool bTap = true, bool bReleaseOnly = false)
    {
        if (!bReleaseOnly) Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f));
        if (bTap) Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.f));
    }

    static TSharedPtr<SWidget> Find(SWidget& Widget, const TCHAR* Type, const TCHAR* Text = nullptr)
    {
        if (Widget.GetVisibility() == EVisibility::Collapsed) return nullptr;
        if (Widget.GetTypeAsString() == Type)
        {
            if (!Text) return Widget.AsShared();
            if (auto LabelWidget = Find(Widget, TEXT("STextBlock")))
                if (StaticCastSharedPtr<STextBlock>(LabelWidget)->GetText().ToString() == Text) return Widget.AsShared();
        }
        if (FChildren* Children = Widget.GetChildren())
            for (int32 Index = 0; Index < Children->Num(); ++Index)
                if (auto Found = Find(Children->GetChildAt(Index).Get(), Type, Text)) return Found;
        return nullptr;
    }

    bool Click(SWidget& Widget, const TCHAR* Text) const
    {
        const auto Button = Find(Widget, TEXT("SButton"), Text);
        if (!Test->TestTrue(FString::Printf(TEXT("Botão %s presente"), Text), Button.IsValid())) return false;
        StaticCastSharedPtr<SButton>(Button)->SimulateClick();
        return true;
    }

    FAutomationTestBase* Test;
    TWeakObjectPtr<AValePlayerController> Controller;
    int32 Stage = 0;
    double Since = FPlatformTime::Seconds();
    double InitialTime = 0.;
    FVector InitialLocation = FVector::ZeroVector;
    float OldFPS = 0.f, OldVolume = 1.f, MeasuredVolume = 0.f;
    bool OldVSync = true;
    EWindowMode::Type OriginalMode = EWindowMode::Windowed;
    FIntPoint OriginalResolution = FIntPoint::ZeroValue;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenuEscTest, "VilaSombria.MenuEsc",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMenuEscTest::RunTest(const FString&)
{
    ADD_LATENT_AUTOMATION_COMMAND(FMenuEscLatent(this));
    return true;
}
