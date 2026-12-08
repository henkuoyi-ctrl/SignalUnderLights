#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Fonts/SlateFontInfo.h"
#include "SULHUD.generated.h"

class UFontFace;
class UFont;

/**
 * Minimal Canvas HUD: a small dot, the focused interactable's prompt, what you hold / carry,
 * a first-seconds controls line and the soft ending caption. Fonts are subsets of Noto Sans/Serif SC (OFL)
 * loaded from Content/SUL/Fonts at runtime.
 */
UCLASS()
class SIGNALUNDERLIGHTS_API ASULHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;

	/** Seconds after the ending is reached before the caption starts fading in. */
	UPROPERTY(EditAnywhere, Category="SUL")
	float CaptionDelay = 2.5f;

	UPROPERTY(EditAnywhere, Category="SUL")
	float CaptionFade = 2.5f;

	UPROPERTY(EditAnywhere, Category="SUL")
	float ControlsHintSeconds = 12.f;

	/** Shot director hides everything except the caption. */
	UPROPERTY(Transient)
	bool bMinimalForShots = false;

protected:
	virtual void BeginPlay() override;

	void DrawText2(const FText& Text, const FSlateFontInfo& Font, FVector2D Pos, const FLinearColor& Color, bool bCentre);

	static FText ItemName(FName ItemId);

	UFontFace* LoadFace(const FString& File);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFontFace>> Faces;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFont>> RuntimeFonts;

	FSlateFontInfo PromptFont;
	FSlateFontInfo SmallFont;
	FSlateFontInfo TitleFont;
	FSlateFontInfo SubtitleFont;
	bool bFontsReady = false;
};
