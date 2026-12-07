#pragma once

#include "Blueprint/UserWidget.h"
#include "ValePauseMenu.generated.h"

class SValePauseMenu;

UCLASS()
class UValePauseMenu : public UUserWidget
{
    GENERATED_BODY()

public:
    void HandleEscape();
    static void LoadVolume(UWorld* World);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
    friend class FMenuEscLatent;
    TSharedPtr<SValePauseMenu> Menu;
};
