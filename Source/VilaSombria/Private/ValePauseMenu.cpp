#include "ValePauseMenu.h"

#include "AudioDevice.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "Fonts/CompositeFont.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "ValePlayerController.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor Ivory(.92f, .76f, .63f);
const FLinearColor Silver(.51f, .39f, .36f);
const FLinearColor Blood(.5f, .015f, .025f);
const FLinearColor Ember(1.f, .13f, .075f);
constexpr TCHAR AudioSection[] = TEXT("VilaSombria.Audio");
constexpr float Limits[] = {30.f, 60.f, 120.f, 0.f};
using FChoice = TSharedPtr<FString>;

FText Txt(const TCHAR* Value) { return FText::FromString(Value); }

FSlateFontInfo MenuFont(int32 Size, bool bDisplay = false)
{
#if PLATFORM_WINDOWS
    static const auto LoadTypeface = [](bool bBold) -> TSharedPtr<const FCompositeFont>
    {
        const FString Path = FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot"))
            / TEXT("Fonts") / (bBold ? TEXT("georgiab.ttf") : TEXT("georgia.ttf"));
        if (!IFileManager::Get().FileExists(*Path)) return nullptr;
        return MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
    };
    static const auto Regular = LoadTypeface(false);
    static const auto Display = LoadTypeface(true);
    const auto& Typeface = bDisplay ? Display : Regular;
    if (Typeface) return FSlateFontInfo(Typeface, Size);
#endif
    return FCoreStyle::GetDefaultFontStyle(bDisplay ? TEXT("Bold") : TEXT("Regular"), Size);
}

TSharedRef<STextBlock> Label(const TCHAR* Text, int32 Size, bool bDisplay = false)
{
    return SNew(STextBlock).Text(Txt(Text)).Font(MenuFont(Size, bDisplay)).ColorAndOpacity(Ivory);
}

float ReadVolume()
{
    float Volume = 1.f;
    GConfig->GetFloat(AudioSection, TEXT("VolumeGeral"), Volume, GGameUserSettingsIni);
    return FMath::Clamp(Volume, 0.f, 1.f);
}

void SetVolume(UWorld* World, float Volume)
{
    if (!World) return;
    if (FAudioDeviceHandle Audio = World->GetAudioDevice())
        Audio->SetTransientPrimaryVolume(Volume);
}

class SGothicFrame : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SGothicFrame) : _Kind(0), _Heat(0.f) {}
        SLATE_ARGUMENT(int32, Kind)
        SLATE_ATTRIBUTE(float, Heat)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args) { Kind = Args._Kind; Heat = Args._Heat; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(1, 1); }

    int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style, bool) const override
    {
        const FVector2f Size(Geo.GetLocalSize());
        const float W = Size.X, H = Size.Y;
        const float Glow = Heat.Get();
        const FLinearColor Tint = Style.GetColorAndOpacityTint();
        const auto* Brush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        auto Box = [&](float X, float Y, float Width, float Height, FLinearColor Color)
        {
            FSlateDrawElement::MakeBox(Out, Layer,
                Geo.ToPaintGeometry(FVector2f(Width, Height), FSlateLayoutTransform(FVector2f(X, Y))),
                Brush, ESlateDrawEffect::None, Color * Tint);
        };
        auto Line = [&](TArray<FVector2f> Points, FLinearColor Color, float Width = 1.f)
        {
            FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), MoveTemp(Points),
                ESlateDrawEffect::None, Color * Tint, false, Width);
        };
        auto Diamond = [&](float X, float Y, float Width, float Height, FLinearColor Color)
        {
            Line({{X-Width,Y},{X,Y-Height},{X+Width,Y},{X,Y+Height},{X-Width,Y}}, Color, 2.f);
        };
        auto Cross = [&](float X, float Y, float Scale)
        {
            Line({{X,Y-22*Scale},{X,Y+23*Scale}}, Blood, 7*Scale);
            Line({{X-16*Scale,Y-3*Scale},{X+16*Scale,Y-3*Scale}}, Blood, 6*Scale);
            Line({{X,Y-25*Scale},{X-4*Scale,Y-7*Scale},{X-19*Scale,Y-3*Scale},
                  {X-4*Scale,Y+1*Scale},{X,Y+25*Scale},{X+4*Scale,Y+1*Scale},
                  {X+19*Scale,Y-3*Scale},{X+4*Scale,Y-7*Scale},{X,Y-25*Scale}}, Ivory);
        };

        if (Kind == 2)
        {
            Box(15, 4, W-30, H-8, FMath::Lerp(FLinearColor(.023f,.018f,.025f,.96f),
                FLinearColor(.24f,.016f,.02f,.98f), Glow));
            const TArray<FVector2f> Path = {{2,H/2},{19,3},{W-19,3},{W-2,H/2},{W-19,H-3},{19,H-3},{2,H/2}};
            if (Glow > .01f) Line(Path, FLinearColor(1,.023f,.01f,.25f*Glow), 12);
            Line(Path, FMath::Lerp(Silver, Ember, Glow), 3);
            Line({{9,H/2},{23,9},{W-23,9},{W-9,H/2},{W-23,H-9},{23,H-9},{9,H/2}},
                FMath::Lerp(FLinearColor(.29f,.20f,.19f), Ivory, Glow), 1);
            Diamond(W/2, 3, 6, 3, Ivory);
            Diamond(W/2, H-3, 6, 3, Ivory);
            return Layer;
        }

        Box(19, 20, W-38, H-40, FLinearColor(.016f,.012f,.021f,.97f));
        for (int32 I = 0; I < 26; ++I)
        {
            const float X = 26 + (I*97) % FMath::Max(1, static_cast<int32>(W-70));
            const float Y = 37 + (I*71) % FMath::Max(1, static_cast<int32>(H-90));
            Box(X, Y, 12+I%17, 3, FLinearColor(.18f,.055f,.072f,.10f));
        }
        const float ArtX = Kind == 0 ? W*.58f : 107.f;
        const float ArtY = Kind == 0 ? 135.f : H-208.f;
        const float Radius = Kind == 0 ? 88.f : 56.f;
        for (int32 Y = -Radius; Y < Radius; Y += 4)
        {
            const float Span = FMath::Sqrt(Radius*Radius - Y*Y);
            const float Shade = .6f + .36f * FMath::Sin(static_cast<float>(Y) * .046f);
            Box(ArtX-Span, ArtY+Y, Span*2, 4, FLinearColor(.39f*Shade,.034f*Shade,.052f*Shade,.87f));
        }
        for (int32 I = 0; I != 17; ++I)
        {
            const float X = ArtX-Radius+I*(Radius/8.f);
            const float Tower = 17.f + (I*37 % 62);
            const float Y = ArtY+Radius*.62f-Tower;
            Box(X, Y, 8, Tower+20, FLinearColor(.027f,.013f,.027f));
            Line({{X-2,Y},{X+4,Y-14-(I%3)*4.f},{X+10,Y}}, FLinearColor(.06f,.016f,.036f), 2);
            Box(X+3, Y+12, 2, 4, FLinearColor(.42f,.08f,.055f,.7f));
        }

        const TArray<FVector2f> Outline = {{12,52},{26,38},{38,21},{W-38,21},{W-26,38},{W-12,52},
            {W-12,H-52},{W-26,H-38},{W-38,H-21},{38,H-21},{26,H-38},{12,H-52},{12,52}};
        Line(Outline, FLinearColor(.12f,.07f,.095f), 13);
        Line(Outline, Silver*.68f, 5);
        Line(Outline, FLinearColor(.40f,.28f,.26f), 1);
        for (int32 Side : {-1, 1})
        {
            const float X = Side < 0 ? 24.f : W-24.f;
            for (float Y : {42.f, H-42.f})
            {
                const float Sign = Y < H/2 ? 1.f : -1.f;
                Diamond(X, Y, 23, 23, Silver);
                Line({{X+34*Side,Y-13*Sign},{X,Y},{X-44*Side,Y-29*Sign},{X-67*Side,Y-23*Sign}},
                    Ivory, 2);
                Line({{X+13*Side,Y+43*Sign},{X,Y},{X-34*Side,Y+21*Sign},{X-49*Side,Y+11*Sign}},
                    Silver, 2);
            }
            for (int32 I = 0; I < 9; ++I)
            {
                const float DripX = X-Side*(8+I*7);
                Box(DripX, 52+I%4*3, 3+I%3, 11+(I*13)%43, FLinearColor(.46f,.01f,.025f,.65f));
                Box(DripX, H-32, 2+I%3, 9+(I*7)%18, FLinearColor(.34f,.013f,.033f,.7f));
            }
            Diamond(X-12*Side,H*.5f,11,19,Silver);
        }
        Line({{51,34},{W*.34f,34},{W*.5f,13},{W*.66f,34},{W-51,34}}, Blood, 2);
        if (Kind == 0)
        {
            for (float X : {42.f, W-62.f})
            {
                Box(X, 41, 20, 142, FLinearColor(.16f,.018f,.037f,.88f));
                Box(X+3, 41, 5, 149, Blood);
                Box(X+11, 41, 3, 159, FLinearColor(.34f,.016f,.026f));
                Cross(X+10, 100, .48f);
            }
            Cross(W/2, 45, 1.65f);
            Line({{104,258},{W/2-19,258},{W/2,268},{W/2+19,258},{W-104,258}}, Blood, 2);
            Diamond(W/2,258,7,10,Ember);
            const float X = W/2, Y = H-29;
            Diamond(X, Y, 49, 27, Silver);
            Line({{X-19,Y},{X-16,Y-15},{X,Y-21},{X+16,Y-15},{X+19,Y},{X+10,Y+6},
                   {X+7,Y+18},{X-7,Y+18},{X-10,Y+6},{X-19,Y}}, Ivory, 3);
            Box(X-13,Y-6,9,5,Blood); Box(X+4,Y-6,9,5,Blood);
            Box(X-2,Y+2,4,6,Silver);
        }
        else
        {
            Diamond(W/2, 29, 24, 23, Silver);
            Diamond(W/2, 29, 12, 12, Blood);
            const FVector2f Center(W/2, 29);
            for (int32 I = 0; I < 8; ++I)
            {
                const float Angle = 2.f * UE_PI * I / 8.f;
                const FVector2f Direction(FMath::Cos(Angle), FMath::Sin(Angle));
                Line({Center+Direction*15.f, Center+Direction*23.f}, Ivory, 3);
            }
            Diamond(W/2, 29, 5, 5, Ember);
        }
        return Layer;
    }

private:
    int32 Kind = 0;
    TAttribute<float> Heat;
};
} // namespace

class SValePauseMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SValePauseMenu) {}
        SLATE_ARGUMENT(TWeakObjectPtr<AValePlayerController>, Owner)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Owner = Args._Owner;
        Started = FPlatformTime::Seconds();
        Settings = UGameUserSettings::GetGameUserSettings();
        Volume = ReadVolume();
        ChildSlot
        [
            SAssignNew(Root, SOverlay)
            + SOverlay::Slot()
            [
                SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                    .BorderBackgroundColor(FLinearColor(.014f,.010f,.025f,.57f))
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(24, 70, 24, 44))
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()[BuildMain()]
                    + SHorizontalBox::Slot().AutoWidth().Padding(36, 0, 0, 0)
                    [
                        SAssignNew(Options, SBox).WidthOverride(770).HeightOverride(734)
                        .Visibility_Lambda([this] { return bOptions ? EVisibility::Visible : EVisibility::Collapsed; })
                        [BuildOptions()]
                    ]
                ]
            ]
        ];
        Root->SetRenderOpacity(0.f);
    }

    bool SupportsKeyboardFocus() const override { return true; }

    FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
    {
        if (Event.GetKey() != EKeys::Escape) return FReply::Unhandled();
        if (!Event.IsRepeat()) Escape();
        return FReply::Handled();
    }

    void Escape()
    {
        if (Deadline > 0.) Revert();
        else if (bOptions) Back();
        else Resume();
    }

    void Tick(const FGeometry& Geo, const double Time, const float Delta) override
    {
        SCompoundWidget::Tick(Geo, Time, Delta);
        const double Now = FPlatformTime::Seconds();
        if (Deadline > 0. && Now >= Deadline) Revert();
        if (Closing > 0. && Now-Closing >= .14)
        {
            Closing = 0.;
            if (auto* PC = Owner.Get()) PC->ClosePauseMenu();
            return;
        }
        Root->SetRenderOpacity(FMath::Clamp(static_cast<float>(Closing > 0. ? 1.-(Now-Closing)/.14 : (Now-Started)/.22), 0.f, 1.f));
        if (TabContent) TabContent->SetRenderOpacity(FMath::Clamp(static_cast<float>((Now-TabStarted)/.16), 0.f, 1.f));
    }

private:
    friend class FMenuEscLatent;

    TSharedRef<SWidget> Button(const TCHAR* Text, FSimpleDelegate Action, TFunction<bool()> Selected = {}, int32 FontSize = 22)
    {
        auto Hover = MakeShared<float>(0.f);
        auto ButtonRef = MakeShared<TWeakPtr<SButton>>();
        TSharedRef<SButton> Control = SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
            .ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            .OnClicked_Lambda([this, Action] { if (Closing <= 0.) Action.ExecuteIfBound(); return FReply::Handled(); })
            [
                SNew(SOverlay)
                + SOverlay::Slot()
                [
                    SNew(SGothicFrame).Kind(2).Visibility(EVisibility::HitTestInvisible)
                    .Heat_Lambda([Selected, Hover, ButtonRef]
                    {
                        const auto SlateButton = ButtonRef->Pin();
                        const bool bSelected = Selected && Selected();
                        const float Target = SlateButton && SlateButton->IsPressed() ? 1.f :
                            SlateButton && (SlateButton->IsHovered() || SlateButton->HasKeyboardFocus()) ? .92f :
                            bSelected ? .65f + .07f*FMath::Sin(FPlatformTime::Seconds()*3.) : 0.f;
                        *Hover = FMath::Lerp(*Hover, Target, .22f);
                        return *Hover;
                    })
                ]
                + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                [Label(Text, FontSize, true)]
            ];
        *ButtonRef = Control;
        Control->SetEnabled(TAttribute<bool>::CreateLambda([this] { return Closing <= 0.; }));
        return Control;
    }

    TSharedRef<SWidget> BuildMain()
    {
        return SNew(SBox).WidthOverride(555).HeightOverride(734)
        [
            SNew(SOverlay)
            + SOverlay::Slot()[SNew(SGothicFrame)]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 176, 0, 0)
            [
                SNew(SBox).WidthOverride(483).HeightOverride(69)
                [
                    SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    [Label(TEXT("VILA SOMBRIA"), 47, true)]
                ]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 295, 0, 0)
            [Label(TEXT("J O G O   P A U S A D O"), 21, true)]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 372, 0, 0)
            [
                SNew(SBox).WidthOverride(362)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,19)
                    [SNew(SBox).HeightOverride(63)[Button(TEXT("RETOMAR"), FSimpleDelegate::CreateSP(this, &SValePauseMenu::Resume))]]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,19)
                    [SNew(SBox).HeightOverride(63)[Button(TEXT("CONFIGURAÇÕES"), FSimpleDelegate::CreateSP(this, &SValePauseMenu::OpenOptions), [this]{return bOptions;})]]
                    + SVerticalBox::Slot().AutoHeight()
                    [SNew(SBox).HeightOverride(63)[Button(TEXT("SAIR DO JOGO"), FSimpleDelegate::CreateSP(this, &SValePauseMenu::Quit))]]
                ]
            ]
        ];
    }

    TSharedRef<SWidget> BuildOptions()
    {
        return SNew(SOverlay)
            + SOverlay::Slot()[SNew(SGothicFrame).Kind(1)]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 63, 0, 0)
            [Label(TEXT("C O N F I G U R A Ç Õ E S"), 27, true)]
            + SOverlay::Slot().Padding(37, 128, 42, 130)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(144)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,13)[TabButton(TEXT("VÍDEO"), 0)]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,13)[TabButton(TEXT("ÁUDIO"), 1)]
                        + SVerticalBox::Slot().AutoHeight()[TabButton(TEXT("JOGO"), 2)]
                    ]
                ]
                + SHorizontalBox::Slot().FillWidth(1).Padding(29,0,0,0)
                [SAssignNew(TabContent, SBox)]
            ]
            + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,43,61)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,15,0)
                [
                    SNew(SBox).WidthOverride(241).HeightOverride(55)
                    [
                        SNew(SOverlay)
                        + SOverlay::Slot()
                        [
                            SNew(SBox).Visibility_Lambda([this]{return Deadline > 0. ? EVisibility::Collapsed : EVisibility::Visible;})
                            [Button(TEXT("APLICAR"), FSimpleDelegate::CreateSP(this,&SValePauseMenu::Apply), []{return true;})]
                        ]
                        + SOverlay::Slot()
                        [
                            SNew(SBox).Visibility_Lambda([this]{return Deadline > 0. ? EVisibility::Visible : EVisibility::Collapsed;})
                            [Button(TEXT("CONFIRMAR"), FSimpleDelegate::CreateSP(this,&SValePauseMenu::Confirm), []{return true;})]
                        ]
                    ]
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [SNew(SBox).WidthOverride(170).HeightOverride(55)[Button(TEXT("VOLTAR"), FSimpleDelegate::CreateSP(this,&SValePauseMenu::Back))]]
            ];
    }

    TSharedRef<SWidget> TabButton(const TCHAR* Text, int32 Index)
    {
        return SNew(SBox).HeightOverride(54)
            [Button(Text, FSimpleDelegate::CreateLambda([this, Index] { if (Deadline <= 0.) ShowTab(Index); }),
                [this, Index] { return Tab == Index; }, 20)];
    }

    TSharedRef<SWidget> Combo(TArray<FChoice>& Values, int32 Selected, TFunction<void(int32)> Changed)
    {
        auto* Source = &Values;
        return SNew(SComboBox<FChoice>).OptionsSource(Source).InitiallySelectedItem(Values[Selected])
            .ContentPadding(FMargin(10, 8))
            .OnGenerateWidget_Lambda([](FChoice Item) -> TSharedRef<SWidget> { return Label(**Item, 17); })
            .OnSelectionChanged_Lambda([Source, Changed](FChoice Item, ESelectInfo::Type)
            {
                const int32 Index = Source->IndexOfByKey(Item);
                if (Index != INDEX_NONE) Changed(Index);
            })
            [
                SNew(STextBlock).Font(MenuFont(17)).ColorAndOpacity(Ivory)
                .Text_Lambda([this, Source]
                {
                    const int32 Index = Source == &ResolutionLabels ? ResolutionChoice :
                        Source == &ModeLabels ? ModeChoice : FPSChoice;
                    return FText::FromString(*(*Source)[Index]);
                })
            ];
    }

    void LoadDraft()
    {
        if (!Settings.IsValid()) return;
        const FIntPoint Current = Settings->GetScreenResolution();
        const FIntPoint Desktop = Settings->GetDesktopResolution();
        Resolutions.Reset();
        UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
        Resolutions.RemoveAll([](FIntPoint Size){return Size.X < 640 || Size.Y < 480;});
        if (Desktop.X > 0 && Desktop.Y > 0) Resolutions.AddUnique(Desktop);
        Resolutions.AddUnique(Current);
        Resolutions.Sort([](FIntPoint A, FIntPoint B){return A.X == B.X ? A.Y < B.Y : A.X < B.X;});
        ResolutionLabels.Reset();
        for (FIntPoint Size : Resolutions)
            ResolutionLabels.Add(MakeShared<FString>(FString::Printf(TEXT("%d × %d"), Size.X, Size.Y)));
        ResolutionChoice = Resolutions.IndexOfByKey(Current);
        ModeChoice = static_cast<int32>(Settings->GetFullscreenMode());
        bVSync = Settings->IsVSyncEnabled();
        const float FPS = Settings->GetFrameRateLimit();
        FPSChoice = FPS <= 0.f ? 3 : FPS <= 30.f ? 0 : FPS <= 60.f ? 1 : 2;
        Volume = ReadVolume();
    }

    TSharedRef<SWidget> Row(const TCHAR* Title, TSharedRef<SWidget> Control)
    {
        return SNew(SHorizontalBox).IsEnabled_Lambda([this]{return Deadline <= 0.;})
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Title, 19)]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(216)[Control]];
    }

    void ShowTab(int32 Index)
    {
        Tab = Index;
        TabStarted = FPlatformTime::Seconds();
        auto Rows = SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().Padding(0,0,0,20)
            [Label(Index == 0 ? TEXT("V Í D E O") : Index == 1 ? TEXT("Á U D I O") : TEXT("J O G O"), 24, true)];
        if (Index == 0 && Settings.IsValid())
        {
            if (ModeLabels.IsEmpty())
            {
                for (const TCHAR* Name : {TEXT("Tela cheia"), TEXT("Janela sem bordas"), TEXT("Janela")})
                    ModeLabels.Add(MakeShared<FString>(Name));
                for (const TCHAR* Name : {TEXT("30 FPS"), TEXT("60 FPS"), TEXT("120 FPS"), TEXT("Sem limite")})
                    FPSLabels.Add(MakeShared<FString>(Name));
            }
            Rows->AddSlot().AutoHeight().Padding(0,0,0,14)
                [Row(TEXT("Resolução"), SNew(SBox).IsEnabled_Lambda([this]{return ModeChoice != 1 && Deadline <= 0.;})
                    [Combo(ResolutionLabels, ResolutionChoice, [this](int32 I){ResolutionChoice=I;})])];
            Rows->AddSlot().AutoHeight().Padding(0,0,0,14)
                [Row(TEXT("Modo de tela"), Combo(ModeLabels, ModeChoice, [this](int32 I){ModeChoice=I;}))];
            Rows->AddSlot().AutoHeight().Padding(0,0,0,14)
                [Row(TEXT("VSync"), SNew(SBox).HeightOverride(34)[Button(TEXT("ALTERNAR"), FSimpleDelegate::CreateLambda([this]{bVSync=!bVSync;}), [this]{return bVSync;}, 15)])];
            Rows->AddSlot().AutoHeight().Padding(0,0,0,14)
                [Row(TEXT("Limite de FPS"), Combo(FPSLabels, FPSChoice, [this](int32 I){FPSChoice=I;}))];
            Rows->AddSlot().AutoHeight().Padding(0,10,0,0)
            [
                SNew(STextBlock).Font(MenuFont(16)).ColorAndOpacity(Ivory).AutoWrapText(true)
                    .Text_Lambda([this]
                    {
                        if (Deadline > 0.) return FText::FromString(FString::Printf(
                            TEXT("Manter este modo de vídeo? Reversão em %d s."),
                            FMath::Max(0, FMath::CeilToInt(Deadline-FPlatformTime::Seconds()))));
                        return Txt(bVSync ? TEXT("VSync ativado") : TEXT("VSync desativado"));
                    })
            ];
        }
        else if (Index == 1)
        {
            Rows->AddSlot().AutoHeight().Padding(0,0,0,17)
            [
                Row(TEXT("Volume geral"), SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                    [
                        SNew(SSlider).RequiresControllerLock(false).SliderBarColor(Blood).SliderHandleColor(Ember)
                            .Value_Lambda([this]{return Volume;})
                            .OnValueChanged_Lambda([this](float Value)
                            {
                                Volume=Value;
                                if (const auto* PC = Owner.Get()) SetVolume(PC->GetWorld(), Volume);
                            })
                    ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0).VAlign(VAlign_Center)
                    [SNew(STextBlock).Font(MenuFont(18)).ColorAndOpacity(Ivory)
                        .Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Volume*100)));})])
            ];
            Rows->AddSlot().AutoHeight()[Label(TEXT("Música e efeitos sem canais dedicados."), 17)];
        }
        else if (Index == 2)
        {
            for (const TCHAR* Line : {TEXT("Idioma   Português (Brasil)"), TEXT("A / D   Mover"), TEXT("Shift   Correr     Espaço   Pular"),
                TEXT("Mouse esquerdo   Atacar     E   Interagir"),
                TEXT("Esc   Pausar / Voltar"), TEXT("Vibração indisponível")})
                Rows->AddSlot().AutoHeight().Padding(0,0,0,11)[Label(Line,17)];
        }
        TabContent->SetContent(Rows);
    }

    void OpenOptions()
    {
        if (bOptions) return;
        bOptions = true;
        LoadDraft();
        ShowTab(0);
    }

    void RestoreVolume()
    {
        Volume = ReadVolume();
        if (const auto* PC = Owner.Get()) SetVolume(PC->GetWorld(), Volume);
    }

    void Back()
    {
        if (Deadline > 0.) { Revert(); return; }
        RestoreVolume();
        bOptions = false;
    }

    void Resume()
    {
        if (Closing > 0.) return;
        if (Deadline > 0.) Revert();
        RestoreVolume();
        Closing = FPlatformTime::Seconds();
    }

    void Quit()
    {
        if (Deadline > 0.) Revert();
        if (auto* PC = Owner.Get()) UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
    }

    void Apply()
    {
        if (!Settings.IsValid() || Deadline > 0.) return;
        const EWindowMode::Type Mode = static_cast<EWindowMode::Type>(ModeChoice);
        const FIntPoint Size = Mode == EWindowMode::WindowedFullscreen && Settings->GetDesktopResolution().X > 0
            ? Settings->GetDesktopResolution() : Resolutions[ResolutionChoice];
        if (Mode != Settings->GetFullscreenMode() || Size != Settings->GetScreenResolution())
        {
            PreviousMode = Settings->GetFullscreenMode();
            PreviousSize = Settings->GetScreenResolution();
            Settings->SetFullscreenMode(Mode);
            Settings->SetScreenResolution(Size);
            Deadline = FPlatformTime::Seconds()+15.;
            ShowTab(0);
            Settings->ApplyResolutionSettings(false);
            return;
        }
        Confirm();
    }

    void Confirm()
    {
        if (!Settings.IsValid()) return;
        Deadline = 0.;
        Settings->ConfirmVideoMode();
        Settings->SetVSyncEnabled(bVSync);
        Settings->SetFrameRateLimit(Limits[FPSChoice]);
        Settings->ApplyNonResolutionSettings();
        AValePlayerController::ApplyFrameLimit(Limits[FPSChoice]);
        Settings->SaveSettings();
        GConfig->SetFloat(AudioSection, TEXT("VolumeGeral"), Volume, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
        const int32 CurrentTab = Tab;
        ShowTab(CurrentTab);
    }

    void Revert()
    {
        if (Deadline <= 0. || !Settings.IsValid()) return;
        Deadline = 0.;
        Settings->SetFullscreenMode(PreviousMode);
        Settings->SetScreenResolution(PreviousSize);
        Settings->ApplyResolutionSettings(false);
        Back();
        OpenOptions();
    }

    TWeakObjectPtr<AValePlayerController> Owner;
    TWeakObjectPtr<UGameUserSettings> Settings;
    TSharedPtr<SOverlay> Root;
    TSharedPtr<SBox> Options;
    TSharedPtr<SBox> TabContent;
    TArray<FIntPoint> Resolutions;
    TArray<FChoice> ResolutionLabels, ModeLabels, FPSLabels;
    FIntPoint PreviousSize;
    EWindowMode::Type PreviousMode = EWindowMode::Windowed;
    int32 ResolutionChoice = 0, ModeChoice = 2, FPSChoice = 1, Tab = 0;
    float Volume = 1.f;
    double Started = 0., Closing = 0., Deadline = 0., TabStarted = 0.;
    bool bOptions = false, bVSync = true;
};

TSharedRef<SWidget> UValePauseMenu::RebuildWidget()
{
    return SAssignNew(Menu, SValePauseMenu).Owner(Cast<AValePlayerController>(GetOwningPlayer()));
}

void UValePauseMenu::ReleaseSlateResources(bool bReleaseChildren)
{
    Super::ReleaseSlateResources(bReleaseChildren);
    Menu.Reset();
}

void UValePauseMenu::HandleEscape()
{
    if (Menu) Menu->Escape();
}

void UValePauseMenu::LoadVolume(UWorld* World)
{
    SetVolume(World, ReadVolume());
}

#if WITH_DEV_AUTOMATION_TESTS
#include "ValePauseMenuTest.inl"
#endif
