#include "ValeHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "ValeCharacter.h"
#include "ValePixel.h"

#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

AValeHUD::AValeHUD()
{
    static ConstructorHelpers::FObjectFinder<UTexture2D> Empty(TEXT("/Game/ValeSombrio/UI/T_PulseEmpty.T_PulseEmpty"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Full(TEXT("/Game/ValeSombrio/UI/T_PulseFull.T_PulseFull"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Heart(TEXT("/Game/ValeSombrio/UI/T_PulseHeart.T_PulseHeart"));
    PulseEmpty=Empty.Object; PulseFull=Full.Object; PulseHeart=Heart.Object;
}

void AValeHUD::UpdateHealth(int32 Current,int32 Maximum)
{
    HealthFraction=Maximum>0 ? FMath::Clamp(float(Current)/Maximum,0.f,1.f) : 0.f;
    HealthPixels=FMath::RoundToInt(60*HealthFraction);
    HealthLabel=FString::Printf(TEXT("VIDA %d/%d"),Current,Maximum);
}

void AValeHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (BoundPlayer.IsValid()) BoundPlayer->OnHealthChanged.Remove(HealthHandle);
    Super::EndPlay(Reason);
}

void AValeHUD::DrawHUD()
{
    Super::DrawHUD();

    if (Canvas == nullptr || GEngine == nullptr)
    {
        return;
    }

    UFont* Font = GEngine->GetSmallFont();
    DrawText(TEXT("VALE SOMBRIO"), FLinearColor(0.82f, 0.84f, 0.88f, 1.0f), 36.0f, 28.0f, Font, 1.3f);
    DrawText(TEXT("A / D mover   Shift correr   Espaco pular   Mouse esquerdo atacar   E interagir   Esc pausar   F9: 30/60 FPS"),
        FLinearColor(0.72f, 0.74f, 0.78f, 1.0f), 36.0f, 58.0f, Font, 0.9f);

    const AValeCharacter* Character = Cast<AValeCharacter>(GetOwningPawn());
    if (auto* PixelPlayer = Cast<AValePixelCharacter>(GetOwningPawn()))
    {
        if (BoundPlayer.Get()!=PixelPlayer)
        {
            if (BoundPlayer.IsValid()) BoundPlayer->OnHealthChanged.Remove(HealthHandle);
            BoundPlayer=PixelPlayer;
            HealthHandle=PixelPlayer->OnHealthChanged.AddUObject(this,&AValeHUD::UpdateHealth);
            UpdateHealth(PixelPlayer->GetHealth(),PixelPlayer->MaxHealth);
        }
        const float PixelScale=Canvas->ClipX>=1920 && Canvas->ClipY>=1080 ? 3.f : 2.f;
        const float LifeY=105.f;
        const float XpY=LifeY+28*PixelScale+12;
        auto Bar=[&](float Y,float Fraction,FLinearColor Color)
        { DrawRect(FLinearColor(.03f,.03f,.04f,.9f),36,Y,220,7); DrawRect(Color,36,Y,220*FMath::Clamp(Fraction,0.f,1.f),7); };
        DrawText(HealthLabel,FLinearColor(1,.65f,.3f),36,84,Font,1.f);
        if (PulseEmpty && PulseFull && PulseHeart)
        {
            DrawTexture(PulseEmpty,36,LifeY,90*PixelScale,28*PixelScale,0,0,1,1);
            if (HealthPixels>0)
                DrawTexture(PulseFull,36+28*PixelScale,LifeY+8*PixelScale,HealthPixels*PixelScale,7*PixelScale,28.f/90,8.f/28,HealthPixels/90.f,7.f/28);
            const int32 PulseFrame=int32(GetWorld()->GetTimeSeconds()*4)%2;
            DrawTexture(PulseHeart,36,LifeY,90*PixelScale,28*PixelScale,PulseFrame*.5f,0,.5f,1);
            // A faixa inferior permanece vazia: o personagem nao possui mana.
        }
        else Bar(LifeY,HealthFraction,FLinearColor(.75f,.12f,.15f));
        DrawText(FString::Printf(TEXT("Nv. %d   XP %d/%d"),PixelPlayer->Level,PixelPlayer->Experience,PixelPlayer->GetXPRequirement()),FLinearColor(.65f,.75f,.85f),36,XpY,Font,.85f);
        Bar(XpY+19,float(PixelPlayer->Experience)/PixelPlayer->GetXPRequirement(),FLinearColor(.25f,.45f,.65f));
        const bool Active=PixelPlayer->AbyssRemaining>0;
        const bool Ready=PixelPlayer->AbyssCharge>=100;
        const FString Label=Active?FString::Printf(TEXT("DESPERTAR ABISSAL %.1fs"),PixelPlayer->AbyssRemaining):Ready?TEXT("ABISSAL 100/100"):FString::Printf(TEXT("ABISSAL %.0f/100"),PixelPlayer->AbyssCharge);
        DrawText(Label,Ready?FLinearColor(1,.25f,.2f):FLinearColor(.8f,.5f,.55f),36,XpY+31,Font,.85f);
        Bar(XpY+50,Active?PixelPlayer->AbyssRemaining/FMath::Max(.01f,PixelPlayer->AbyssDuration):PixelPlayer->AbyssCharge/100,FLinearColor(.65f,.04f,.12f));
    }
    if (Character != nullptr && GetWorld()->GetTimeSeconds() <= Character->GetStatusMessageEndTime())
    {
        DrawText(Character->GetStatusMessage(), FLinearColor(1.0f, 0.78f, 0.42f, 1.0f),
            Canvas->ClipX * 0.5f - 210.0f, Canvas->ClipY - 92.0f, Font, 1.2f);
    }
}
