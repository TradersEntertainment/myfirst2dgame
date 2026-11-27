// SunturnHUD.h - draws the UI draw list (FSunturnUiCmd) with the engine Canvas.
//
// The list is written in a virtual 1920 x 1080 canvas. The HUD scales it uniformly to the real
// window and centres it (letterboxing: on a wider or taller window the UI keeps its shape and
// the extra space stays empty; the 3D picture still fills the whole window).
//
// Supported commands: rect (filled / outlined), rounded rect (approximated with thin strips),
// line, arc and circle outline (short line segments), filled circle (strips), image, text.
//
// Fonts: title.ttf, ui.ttf, hand.ttf from Content/Sunturn/Data/fonts are used directly from
// disk (no import needed) through a small run-time UFont per file (see SunturnHUD.cpp). If a
// TTF is missing or draws nothing, that font falls back to the engine's built-in font
// (GEngine->GetLargeFont()), which has Turkish letters.
#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "UObject/ObjectPtr.h"

#include "Shell/SunturnFrame.h"

#include "SunturnHUD.generated.h"

class UFont;
class USunturnAssetLibrary;

UCLASS()
class ASunturnHUD : public AHUD
{
	GENERATED_BODY()

public:
	ASunturnHUD();

	virtual void DrawHUD() override;

	// One line per font for the F1 overlay / F9 report.
	void GetFontStatus(TArray<FString>& OutLines) const;

private:
	void InitFonts();
	void DrawList(const TArray<FSunturnUiCmd>& Cmds, USunturnAssetLibrary* Library);

	// Screen-space primitives (pixels of the real window).
	FVector2D ToScreen(float X, float Y) const;
	void FillRect(float X, float Y, float W, float H, const FLinearColor& Color);
	void DrawSegment(const FVector2D& A, const FVector2D& B, float Thickness, const FLinearColor& Color);
	void DrawRectCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color);
	void DrawRoundRectCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color);
	void DrawArcCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color, float A0, float A1);
	void DrawFilledCircle(const FSunturnUiCmd& Cmd, const FLinearColor& Color);
	void DrawImageCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color, USunturnAssetLibrary* Library);
	void DrawTextCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color);

	// Draws one run of text at a screen position; OutSize = drawn size in pixels.
	void DrawRun(const FString& Text, int32 FontIndex, float PixelSize, const FVector2D& Pos,
		const FLinearColor& Color, FVector2D& OutSize);
	bool DrawSlateRun(const FString& Text, int32 FontIndex, float PixelSize, const FVector2D& Pos,
		const FLinearColor& Color, FVector2D& OutSize);
	void DrawFallbackRun(const FString& Text, float PixelSize, const FVector2D& Pos,
		const FLinearColor& Color, FVector2D& OutSize);

	// Virtual canvas -> window: Screen = Offset + Virtual * UiScale.
	float UiScale = 1.0f;
	float UiOffsetX = 0.0f;
	float UiOffsetY = 0.0f;

	// Index 0 = title, 1 = ui, 2 = hand (same order as ESunturnFont).
	bool bFontsInitialized = false;
	bool bFontStatusSent = false;
	// (Plain arrays are initialised in the constructor: no brace initialisers inside a UCLASS.)
	FString FontPaths[3];
	bool bFontFileFound[3];
	bool bSlateFontFailed[3];
	float LastRequestedPx[3];
	float LastDrawnHeight[3];

	// One run-time UFont per TTF file (index as above; null when the file is missing). Made in
	// InitFonts, never saved; this UPROPERTY keeps them alive for the HUD's lifetime.
	UPROPERTY()
	TArray<TObjectPtr<UFont>> FileFonts;

	// Slate font descriptions by (font, point size); they point at the UFonts above.
	TMap<int32, FSlateFontInfo> SlateFonts;

	// Text widths measured on the previous draw (for centre / right alignment).
	TMap<FString, float> WidthCache;

	UPROPERTY()
	TObjectPtr<UFont> FallbackFont;

	float FallbackLineHeight = 0.0f;
};
