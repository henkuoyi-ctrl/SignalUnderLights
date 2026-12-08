#include "UI/SULHUD.h"
#include "Character/SULCharacter.h"
#include "Interaction/SULInteractionComponent.h"
#include "Inventory/SULInventoryComponent.h"
#include "World/SULWorldStateSubsystem.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Engine/FontFace.h"
#include "Engine/Font.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/Engine.h"

#define LOCTEXT_NAMESPACE "SULHUD"

namespace
{
	/**
	 * FCanvasTextItem only draws when FSlateFontInfo.FontObject is a UFont (Font != nullptr), so wrap the
	 * runtime-loaded face in a transient runtime-cache UFont rather than a bare FCompositeFont.
	 */
	FSlateFontInfo MakeFont(UObject* Outer, TArray<TObjectPtr<UFont>>& Keep, UFontFace* Face, float Size)
	{
		UFont* Font = NewObject<UFont>(Outer);
		Font->FontCacheType = EFontCacheType::Runtime;
		Font->LegacyFontSize = FMath::RoundToInt(Size);
		FTypefaceEntry& Entry = Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
		Entry.Name = TEXT("Regular");
		Entry.Font = FFontData(Face);
		Keep.Add(Font);
		return FSlateFontInfo(Font, Size);
	}
}
UFontFace* ASULHUD::LoadFace(const FString& File)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *File))
	{
		return nullptr;
	}
	UFontFace* Face = NewObject<UFontFace>(this);
	Face->Hinting = EFontHinting::Default;
	Face->LoadingPolicy = EFontLoadingPolicy::Inline;
	Face->FontFaceData = FFontFaceData::MakeFontFaceData(MoveTemp(Bytes));
	Faces.Add(Face);
	return Face;
}

void ASULHUD::BeginPlay()
{
	Super::BeginPlay();
	const FString Dir = FPaths::ProjectContentDir() / TEXT("SUL/Fonts");
	const FString Sans = Dir / TEXT("SUL_Sans.ttf");
	const FString Serif = Dir / TEXT("SUL_Serif.ttf");
	UFontFace* SansFace = LoadFace(Sans);
	UFontFace* SerifFace = LoadFace(Serif);
	if (SansFace && SerifFace)
	{
		PromptFont = MakeFont(this, RuntimeFonts, SansFace, 20.f);
		SmallFont = MakeFont(this, RuntimeFonts, SansFace, 14.f);
		TitleFont = MakeFont(this, RuntimeFonts, SerifFace, 54.f);
		SubtitleFont = MakeFont(this, RuntimeFonts, SerifFace, 18.f);
		bFontsReady = true;
		UE_LOG(LogTemp, Display, TEXT("SULHUD: fonts loaded"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SULHUD: fonts missing in %s"), *Dir);
	}
}

FText ASULHUD::ItemName(FName ItemId)
{
	if (ItemId == ASULCharacter::UmbrellaId) return LOCTEXT("Umbrella", "伞");
	if (ItemId == FName(TEXT("Soymilk"))) return LOCTEXT("Soymilk", "热豆浆");
	return FText::FromName(ItemId);
}

void ASULHUD::DrawText2(const FText& Text, const FSlateFontInfo& Font, FVector2D Pos, const FLinearColor& Color, bool bCentre)
{
	if (!Canvas || Text.IsEmpty()) return;
	if (bCentre && FSlateApplication::IsInitialized())
	{
		// FCanvasTextItem's own centring measures through the legacy UFont path, which is empty for runtime fonts.
		const FVector2D Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
		Pos -= Size * 0.5f;
	}
	FCanvasTextItem Item(Pos, Text, Font, Color);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.55f * Color.A), FVector2D(1.5f, 1.5f));
	Canvas->DrawItem(Item);
}

void ASULHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !bFontsReady) return;

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = H / 1080.f; // scale fonts with resolution
	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	const USULWorldStateSubsystem* WS = World ? World->GetSubsystem<USULWorldStateSubsystem>() : nullptr;
	ASULCharacter* Char = Cast<ASULCharacter>(GetOwningPawn());

	auto Scaled = [S](FSlateFontInfo F) { F.Size = FMath::Max(8.f, F.Size * S); return F; };
	const FLinearColor Ink(0.96f, 0.93f, 0.86f, 0.92f);

	const bool bEnding = WS && WS->bEndingReached;

	if (!bMinimalForShots && !bEnding)
	{
		// Focus dot
		FCanvasTileItem Dot(FVector2D(W * 0.5f - 2.f, H * 0.5f - 2.f), FVector2D(4.f, 4.f), FLinearColor(1.f, 1.f, 1.f, 0.55f));
		Dot.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Dot);

		if (Char && Char->Interaction)
		{
			const FText Prompt = Char->Interaction->GetFocusPrompt();
			if (!Prompt.IsEmpty())
			{
				DrawText2(FText::Format(LOCTEXT("PromptFmt", "E  {0}"), Prompt), Scaled(PromptFont), FVector2D(W * 0.5f, H * 0.58f), Ink, true);
			}
		}

		// Held / bag line, bottom left
		if (Char && Char->Inventory)
		{
			FString Line;
			if (Char->IsHoldingUmbrella())
			{
				Line = Char->bUmbrellaOpen ? TEXT("手里：伞（撑开）   F 收伞") : TEXT("手里：伞   F 撑开");
			}
			int32 Bag = 0;
			for (const FName& Slot : Char->Inventory->BagSlots) { if (!Slot.IsNone()) ++Bag; }
			if (Bag > 0)
			{
				const int32 Soy = Char->Inventory->CountInBag(FName(TEXT("Soymilk")));
				if (!Line.IsEmpty()) Line += TEXT("      ");
				Line += FString::Printf(TEXT("包里：%s ×%d"), *ItemName(FName(TEXT("Soymilk"))).ToString(), Soy);
			}
			if (!Line.IsEmpty())
			{
				DrawText2(FText::FromString(Line), Scaled(SmallFont), FVector2D(48.f * S, H - 64.f * S), Ink, false);
			}
		}

		if (Now < ControlsHintSeconds)
		{
			const float A = FMath::Clamp((ControlsHintSeconds - Now) / 2.f, 0.f, 1.f);
			DrawText2(LOCTEXT("Controls", "WASD 走   鼠标 看   E 交互   F 开 / 合伞   Esc 暂停"), Scaled(SmallFont),
				FVector2D(W * 0.5f, H - 64.f * S), FLinearColor(Ink.R, Ink.G, Ink.B, 0.8f * A), true);
		}
	}

	if (bEnding)
	{
		const float T = Now - WS->EndingTime - CaptionDelay;
		if (T > 0.f)
		{
			const float A = FMath::Clamp(T / CaptionFade, 0.f, 1.f);
			// gentle darkening so the caption reads on any frame
			FCanvasTileItem Veil(FVector2D(0.f, H * 0.64f), FVector2D(W, H * 0.22f), FLinearColor(0.02f, 0.03f, 0.06f, 0.42f * A));
			Veil.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Veil);
			DrawText2(LOCTEXT("Title", "信号灯下"), Scaled(TitleFont), FVector2D(W * 0.5f, H * 0.72f), FLinearColor(Ink.R, Ink.G, Ink.B, A), true);
			const FText Sub = WS->EndingReason == FName(TEXT("Shop"))
				? LOCTEXT("SubShop", "进来躲一会儿雨。")
				: LOCTEXT("SubCross", "绿灯亮了，雨还在下。");
			const float A2 = FMath::Clamp((T - 1.2f) / CaptionFade, 0.f, 1.f);
			DrawText2(Sub, Scaled(SubtitleFont), FVector2D(W * 0.5f, H * 0.80f), FLinearColor(Ink.R, Ink.G, Ink.B, 0.85f * A2), true);
		}
	}

	if (World && World->IsPaused() && !bMinimalForShots)
	{
		FCanvasTileItem Veil(FVector2D(0.f, 0.f), FVector2D(W, H), FLinearColor(0.02f, 0.03f, 0.06f, 0.5f));
		Veil.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Veil);
		DrawText2(LOCTEXT("Paused", "暂停"), Scaled(TitleFont), FVector2D(W * 0.5f, H * 0.45f), Ink, true);
		DrawText2(LOCTEXT("PausedHint", "Esc 继续      Q 退出"), Scaled(SmallFont), FVector2D(W * 0.5f, H * 0.55f), Ink, true);
	}
}

#undef LOCTEXT_NAMESPACE
