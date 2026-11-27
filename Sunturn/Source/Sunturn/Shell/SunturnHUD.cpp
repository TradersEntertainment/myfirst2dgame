// SunturnHUD.cpp - see SunturnHUD.h.
#include "Shell/SunturnHUD.h"

#include "CoreMinimal.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"   // FStandaloneCompositeFont
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/Text.h"
#include "Misc/Paths.h"
#include "TextureResource.h"   // FTextureResource must be complete to pass it as const FTexture*
#include "UObject/UObjectGlobals.h"   // Cast<>

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDirector.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnLog.h"
#include "Shell/SunturnPlayerController.h"

#include <cmath>

namespace
{
	const int32 NumFonts = 3;
	const TCHAR* const FontFileNames[NumFonts] = {TEXT("title.ttf"), TEXT("ui.ttf"), TEXT("hand.ttf")};
	const TCHAR* const FontLabels[NumFonts] = {TEXT("title"), TEXT("ui"), TEXT("hand")};
	const float VirtualWidth = 1920.0f;
	const float VirtualHeight = 1080.0f;

	bool IsHighSurrogate(TCHAR C)
	{
		return C >= 0xD800 && C <= 0xDBFF;
	}

	// ---- TTF fonts through Slate, without risking the build ----
	// Drawing a TTF file needs two engine calls that docs/UE_API_FACTS.md marks UNSURE:
	// FSlateFontInfo built from a font-file path, and FCanvasTextItem taking a Slate font.
	// Instead of calling them directly, the compiler is asked whether this engine has them:
	// HasSlateFileFonts() is true when both calls compile and false otherwise. When it is false
	// the Slate branch below is left out, every text uses the engine font, and the F1 overlay /
	// F9 report say so. Either way the project compiles. (FontInfoT is always FSlateFontInfo;
	// it is a template parameter only so the compiler tests the real engine type.)
	// Builds a Slate font from one TTF file. The (path, size) constructor is deprecated since
	// UE 5.6 (Fonts/SlateFontInfo.h); this does what that constructor did inside the engine
	// (LegacySlateFontInfoCache.cpp): wrap the file in a one-font composite font, loaded lazily.
	template <typename FontInfoT>
	FontInfoT MakeFileFontInfo(const FString& Path, float Points)
	{
		return FontInfoT(MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad), Points);
	}

	template <typename FontInfoT>
	constexpr bool HasSlateFileFonts()
	{
		return requires (const FString& Path, float Points, const FVector2D& Pos, const FText& Text, const FLinearColor& Color)
		{
			MakeFileFontInfo<FontInfoT>(Path, Points);
			FCanvasTextItem(Pos, Text, MakeFileFontInfo<FontInfoT>(Path, Points), Color);
		};
	}

	// Draws Text with the TTF at FontPath (Points = Slate points). Returns false when this
	// engine has no Slate file-font API (see above); the caller then uses the engine font.
	template <typename FontInfoT>
	bool DrawSlateText(UCanvas* TargetCanvas, TMap<int32, FontInfoT>& Cache, int32 CacheKey, const FString& FontPath,
		float Points, const FVector2D& Pos, const FString& Text, const FLinearColor& Color, FVector2D& OutSize)
	{
		if constexpr (HasSlateFileFonts<FontInfoT>())
		{
			if (TargetCanvas == nullptr)
			{
				return false;
			}
			const FontInfoT* FontInfo = Cache.Find(CacheKey);
			if (FontInfo == nullptr)
			{
				Cache.Add(CacheKey, MakeFileFontInfo<FontInfoT>(FontPath, Points));
				FontInfo = Cache.Find(CacheKey);
			}
			if (FontInfo == nullptr)
			{
				return false;
			}
			FCanvasTextItem Item(Pos, FText::FromString(Text), *FontInfo, Color);
			Item.BlendMode = SE_BLEND_Translucent;
			TargetCanvas->DrawItem(Item);
			OutSize = Item.DrawnSize;
			return true;
		}
		else
		{
			// Not available in this engine build: nothing to draw here.
			static_cast<void>(TargetCanvas);
			static_cast<void>(Cache);
			static_cast<void>(CacheKey);
			static_cast<void>(FontPath);
			static_cast<void>(Points);
			static_cast<void>(Pos);
			static_cast<void>(Text);
			static_cast<void>(Color);
			static_cast<void>(OutSize);
			return false;
		}
	}

	// Decided once, at compile time, for the engine this project is built with.
	constexpr bool bSlateFileFontsAvailable = HasSlateFileFonts<FSlateFontInfo>();
}

ASunturnHUD::ASunturnHUD()
{
	for (int32 Index = 0; Index < NumFonts; ++Index)
	{
		bFontFileFound[Index] = false;
		bSlateFontFailed[Index] = false;
		LastRequestedPx[Index] = 0.0f;
		LastDrawnHeight[Index] = 0.0f;
	}
}

void ASunturnHUD::InitFonts()
{
	bFontsInitialized = true;
	const FString FontDir = SunturnFiles::DataDir() / TEXT("fonts");
	for (int32 Index = 0; Index < NumFonts; ++Index)
	{
		// Absolute path: Slate loads the TTF itself from disk (works with non-ASCII user names).
		FontPaths[Index] = FPaths::ConvertRelativePathToFull(FontDir / FontFileNames[Index]);
		bFontFileFound[Index] = FPaths::FileExists(FontPaths[Index]);
		if (bFontFileFound[Index])
		{
			UE_LOG(LogSunturn, Log, TEXT("font %s: %s"), FontLabels[Index], *FontPaths[Index]);
		}
		else
		{
			UE_LOG(LogSunturn, Warning, TEXT("font %s missing (%s) - using the engine font"), FontLabels[Index], *FontPaths[Index]);
		}
	}
	// Engine font: always available, has Turkish letters. GEngine is checked, never assumed.
	FallbackFont = (GEngine != nullptr) ? GEngine->GetLargeFont() : nullptr;
	if (FallbackFont == nullptr)
	{
		UE_LOG(LogSunturn, Warning, TEXT("engine fallback font not available"));
	}
}

void ASunturnHUD::GetFontStatus(TArray<FString>& OutLines) const
{
	for (int32 Index = 0; Index < NumFonts; ++Index)
	{
		const TCHAR* Mode = TEXT("engine font (TTF missing)");
		if (bFontFileFound[Index])
		{
			if (!bSlateFileFontsAvailable)
			{
				Mode = TEXT("engine font (this engine build has no Slate font-file API)");
			}
			else
			{
				Mode = bSlateFontFailed[Index] ? TEXT("engine font (TTF drew nothing)") : TEXT("TTF via Slate");
			}
		}
		OutLines.Add(FString::Printf(TEXT("font %s: %s; last text %.0f px em drawn %.0f px tall"),
			FontLabels[Index], Mode, LastRequestedPx[Index], LastDrawnHeight[Index]));
	}
}

void ASunturnHUD::DrawHUD()
{
	Super::DrawHUD();
	if (Canvas == nullptr || Canvas->SizeX <= 0 || Canvas->SizeY <= 0)
	{
		return;
	}
	if (!bFontsInitialized)
	{
		InitFonts();
	}

	// Uniform scale that fits 1920 x 1080 into the window, centred.
	const float SizeX = float(Canvas->SizeX);
	const float SizeY = float(Canvas->SizeY);
	UiScale = FMath::Min(SizeX / VirtualWidth, SizeY / VirtualHeight);
	UiOffsetX = 0.5f * (SizeX - VirtualWidth * UiScale);
	UiOffsetY = 0.5f * (SizeY - VirtualHeight * UiScale);

	ASunturnPlayerController* SunturnController = Cast<ASunturnPlayerController>(GetOwningPlayerController());
	ASunturnDirector* Director = (SunturnController != nullptr) ? SunturnController->GetDirector() : nullptr;
	if (Director == nullptr)
	{
		// The director registers itself on its first tick; until then show a quiet line.
		FVector2D Size;
		DrawRun(TEXT("SUNTURN \u2026"), 1, 28.0f * UiScale, ToScreen(40.0f, 40.0f), FLinearColor(1.0f, 1.0f, 1.0f, 0.8f), Size);
		return;
	}
	if (!bFontStatusSent)
	{
		bFontStatusSent = true;
		TArray<FString> Lines;
		GetFontStatus(Lines);
		for (const FString& Line : Lines)
		{
			Director->GetDiagnostics().Info(Line);
		}
	}
	DrawList(Director->GetUiList(), Director->GetAssetLibrary());
	Director->SetFontStatus(*this);
}

FVector2D ASunturnHUD::ToScreen(float X, float Y) const
{
	return FVector2D(double(UiOffsetX + X * UiScale), double(UiOffsetY + Y * UiScale));
}

void ASunturnHUD::FillRect(float X, float Y, float W, float H, const FLinearColor& Color)
{
	if (Canvas == nullptr || W <= 0.0f || H <= 0.0f)
	{
		return;
	}
	FCanvasTileItem Tile(FVector2D(double(X), double(Y)), FVector2D(double(W), double(H)), Color);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ASunturnHUD::DrawSegment(const FVector2D& A, const FVector2D& B, float Thickness, const FLinearColor& Color)
{
	if (Canvas == nullptr)
	{
		return;
	}
	FCanvasLineItem Line(A, B);
	Line.LineThickness = FMath::Max(1.0f, Thickness);
	Line.SetColor(Color);
	Line.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Line);
}

void ASunturnHUD::DrawList(const TArray<FSunturnUiCmd>& Cmds, USunturnAssetLibrary* Library)
{
	for (const FSunturnUiCmd& Cmd : Cmds)
	{
		// Colours in the list are sRGB with straight alpha (like the core); the canvas wants
		// linear colours. FLinearColor(FColor) does exactly this conversion.
		const FLinearColor Color(Cmd.Color);
		switch (Cmd.Kind)
		{
		case ESunturnUiKind::Rect:
			DrawRectCmd(Cmd, Color);
			break;
		case ESunturnUiKind::RoundRect:
			DrawRoundRectCmd(Cmd, Color);
			break;
		case ESunturnUiKind::Line:
			DrawSegment(ToScreen(Cmd.X, Cmd.Y), ToScreen(Cmd.X2, Cmd.Y2), Cmd.Thickness * UiScale, Color);
			break;
		case ESunturnUiKind::Arc:
			DrawArcCmd(Cmd, Color, Cmd.A0, Cmd.A1);
			break;
		case ESunturnUiKind::Circle:
			if (Cmd.Thickness > 0.0f)
			{
				DrawArcCmd(Cmd, Color, 0.0f, 360.0f);
			}
			else
			{
				DrawFilledCircle(Cmd, Color);
			}
			break;
		case ESunturnUiKind::Image:
			DrawImageCmd(Cmd, Color, Library);
			break;
		case ESunturnUiKind::Text:
			DrawTextCmd(Cmd, Color);
			break;
		default:
			break;
		}
	}
}

void ASunturnHUD::DrawRectCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color)
{
	const FVector2D TopLeft = ToScreen(Cmd.X, Cmd.Y);
	const float X = float(TopLeft.X);
	const float Y = float(TopLeft.Y);
	const float W = Cmd.W * UiScale;
	const float H = Cmd.H * UiScale;
	if (Cmd.Thickness <= 0.0f)
	{
		FillRect(X, Y, W, H, Color);
		return;
	}
	// Outline: four thin rectangles that do not overlap (overlaps would look darker).
	const float T = FMath::Min(FMath::Max(1.0f, Cmd.Thickness * UiScale), 0.5f * FMath::Min(W, H));
	FillRect(X, Y, W, T, Color);
	FillRect(X, Y + H - T, W, T, Color);
	FillRect(X, Y + T, T, H - 2.0f * T, Color);
	FillRect(X + W - T, Y + T, T, H - 2.0f * T, Color);
}

void ASunturnHUD::DrawRoundRectCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color)
{
	const FVector2D TopLeft = ToScreen(Cmd.X, Cmd.Y);
	const float X = float(TopLeft.X);
	const float Y = float(TopLeft.Y);
	const float W = Cmd.W * UiScale;
	const float H = Cmd.H * UiScale;
	const float Radius = FMath::Min(Cmd.Radius * UiScale, 0.5f * FMath::Min(W, H));
	if (Radius < 1.0f)
	{
		FillRect(X, Y, W, H, Color);
		return;
	}
	// Approximation: the corners are built from horizontal strips (about one pixel tall),
	// each as wide as the rounded shape at that height. Strips never overlap, so translucent
	// panels stay evenly transparent.
	const int32 Rows = FMath::Clamp(int32(std::ceil(Radius)), 1, 48);
	const float RowH = Radius / float(Rows);
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		const float Mid = (float(Row) + 0.5f) * RowH;
		const float Dy = Radius - Mid;
		const float Dx = Radius - std::sqrt(FMath::Max(0.0f, Radius * Radius - Dy * Dy));
		FillRect(X + Dx, Y + float(Row) * RowH, W - 2.0f * Dx, RowH, Color);                // top
		FillRect(X + Dx, Y + H - float(Row + 1) * RowH, W - 2.0f * Dx, RowH, Color);        // bottom
	}
	FillRect(X, Y + Radius, W, H - 2.0f * Radius, Color);                                      // middle
}

void ASunturnHUD::DrawArcCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color, float A0, float A1)
{
	// Angles in degrees, 0 = +x, increasing clockwise on screen (y points down).
	const float Span = A1 - A0;
	const int32 Segments = FMath::Clamp(int32(FMath::Abs(Span) / 4.0f) + 1, 4, 128);
	const float Radius = Cmd.Radius;
	FVector2D Prev = ToScreen(Cmd.X + Radius * std::cos(A0 * 3.14159265f / 180.0f),
		Cmd.Y + Radius * std::sin(A0 * 3.14159265f / 180.0f));
	for (int32 Index = 1; Index <= Segments; ++Index)
	{
		const float A = (A0 + Span * float(Index) / float(Segments)) * 3.14159265f / 180.0f;
		const FVector2D Next = ToScreen(Cmd.X + Radius * std::cos(A), Cmd.Y + Radius * std::sin(A));
		DrawSegment(Prev, Next, Cmd.Thickness * UiScale, Color);
		Prev = Next;
	}
}

void ASunturnHUD::DrawFilledCircle(const FSunturnUiCmd& Cmd, const FLinearColor& Color)
{
	const FVector2D Centre = ToScreen(Cmd.X, Cmd.Y);
	const float Radius = Cmd.Radius * UiScale;
	if (Radius < 0.5f)
	{
		return;
	}
	const int32 Rows = FMath::Clamp(int32(std::ceil(2.0f * Radius)), 2, 128);
	const float RowH = 2.0f * Radius / float(Rows);
	const float Top = float(Centre.Y) - Radius;
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		const float Dy = (float(Row) + 0.5f) * RowH - Radius;
		const float Half = std::sqrt(FMath::Max(0.0f, Radius * Radius - Dy * Dy));
		FillRect(float(Centre.X) - Half, Top + float(Row) * RowH, 2.0f * Half, RowH, Color);
	}
}

void ASunturnHUD::DrawImageCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color, USunturnAssetLibrary* Library)
{
	const FVector2D TopLeft = ToScreen(Cmd.X, Cmd.Y);
	const FVector2D Size(double(Cmd.W * UiScale), double(Cmd.H * UiScale));
	UTexture2D* Texture = (Library != nullptr && !Cmd.ImageId.IsEmpty()) ? Library->ResolveTexture(Cmd.ImageId) : nullptr;
	if (Texture != nullptr && Texture->GetResource() != nullptr && Canvas != nullptr)
	{
		FCanvasTileItem Tile(TopLeft, Texture->GetResource(), Size, Color);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tile);
		return;
	}
	// Missing image: an outlined box with a cross, so the gap is visible.
	FSunturnUiCmd Box = Cmd;
	Box.Thickness = 2.0f;
	const FLinearColor Warn(0.8f, 0.2f, 0.5f, 0.8f);
	DrawRectCmd(Box, Warn);
	DrawSegment(TopLeft, TopLeft + Size, 2.0f, Warn);
}

void ASunturnHUD::DrawTextCmd(const FSunturnUiCmd& Cmd, const FLinearColor& Color)
{
	if (Cmd.Text.IsEmpty())
	{
		return;
	}
	const int32 FontIndex = FMath::Clamp(int32(Cmd.Font), 0, NumFonts - 1);
	const float PixelSize = FMath::Max(1.0f, Cmd.SizePx * UiScale);
	const float Spacing = Cmd.LetterSpacingPx * UiScale;

	// Width for alignment: measured when this exact text was drawn last frame, otherwise an
	// estimate (only the very first frame of a new text can be slightly off).
	const FString CacheKey = FString::Printf(TEXT("%d|%d|%d|"), FontIndex, int32(PixelSize * 10.0f), int32(Spacing * 10.0f)) + Cmd.Text;
	const float* Cached = WidthCache.Find(CacheKey);
	const float Width = (Cached != nullptr) ? *Cached : (0.52f * PixelSize + Spacing) * float(Cmd.Text.Len());

	FVector2D Pos = ToScreen(Cmd.X, Cmd.Y);
	if (Cmd.Align == ESunturnAlign::Center)
	{
		Pos.X -= double(0.5f * Width);
	}
	else if (Cmd.Align == ESunturnAlign::Right)
	{
		Pos.X -= double(Width);
	}

	float DrawnWidth = 0.0f;
	if (FMath::Abs(Spacing) < 0.05f)
	{
		FVector2D Size;
		DrawRun(Cmd.Text, FontIndex, PixelSize, Pos, Color, Size);
		DrawnWidth = float(Size.X);
	}
	else
	{
		// Letter spacing: draw glyph by glyph and add the spacing after each one.
		const TCHAR* Chars = *Cmd.Text;
		const int32 Length = Cmd.Text.Len();
		float PenX = float(Pos.X);
		int32 Index = 0;
		while (Index < Length)
		{
			const int32 Count = (IsHighSurrogate(Chars[Index]) && Index + 1 < Length) ? 2 : 1;
			const FString Glyph(Count, Chars + Index);
			FVector2D Size;
			DrawRun(Glyph, FontIndex, PixelSize, FVector2D(double(PenX), Pos.Y), Color, Size);
			float Advance = float(Size.X);
			if (Advance < 1.0f && Chars[Index] == TEXT(' '))
			{
				Advance = 0.28f * PixelSize;   // a lone space may measure as zero
			}
			PenX += Advance + Spacing;
			Index += Count;
		}
		DrawnWidth = PenX - float(Pos.X) - Spacing;
	}
	if (DrawnWidth > 0.0f)
	{
		if (WidthCache.Num() > 512)
		{
			WidthCache.Empty();   // the clock and the overlay create new strings all the time
		}
		WidthCache.Add(CacheKey, DrawnWidth);
	}
}

void ASunturnHUD::DrawRun(const FString& Text, int32 FontIndex, float PixelSize, const FVector2D& Pos,
	const FLinearColor& Color, FVector2D& OutSize)
{
	OutSize = FVector2D(0.0, 0.0);
	const int32 Font = FMath::Clamp(FontIndex, 0, NumFonts - 1);
	bool bDrawn = false;
	if (bFontFileFound[Font] && !bSlateFontFailed[Font])
	{
		bDrawn = DrawSlateRun(Text, Font, PixelSize, Pos, Color, OutSize);
		// A font file that loads but renders nothing (corrupt, unsupported) -> engine font.
		if (bDrawn && OutSize.X <= 0.0 && OutSize.Y <= 0.0 && !Text.Equals(TEXT(" ")))
		{
			bSlateFontFailed[Font] = true;
			UE_LOG(LogSunturn, Warning, TEXT("font %s drew nothing - switching to the engine font"), FontLabels[Font]);
			bDrawn = false;
		}
	}
	if (!bDrawn)
	{
		DrawFallbackRun(Text, PixelSize, Pos, Color, OutSize);
	}
	LastRequestedPx[Font] = PixelSize;
	if (OutSize.Y > 0.0)
	{
		LastDrawnHeight[Font] = float(OutSize.Y);
	}
}

// The only function that uses Slate fonts. The engine calls themselves are in DrawSlateText
// above, which compiles on every engine version (it falls back to "not available").
bool ASunturnHUD::DrawSlateRun(const FString& Text, int32 FontIndex, float PixelSize, const FVector2D& Pos,
	const FLinearColor& Color, FVector2D& OutSize)
{
	if (Canvas == nullptr)
	{
		return false;
	}
	// Slate font sizes are points at 96 DPI: pixels = points * 96 / 72, so points = px * 0.75.
	// Rounded to whole points so the font cache keeps only a few sizes.
	const int32 Points = FMath::Clamp(int32(PixelSize * 0.75f + 0.5f), 4, 400);
	const int32 Key = FontIndex * 1000 + Points;
	return DrawSlateText<FSlateFontInfo>(Canvas.Get(), SlateFonts, Key, FontPaths[FontIndex], float(Points), Pos, Text,
		Color, OutSize);
}

void ASunturnHUD::DrawFallbackRun(const FString& Text, float PixelSize, const FVector2D& Pos,
	const FLinearColor& Color, FVector2D& OutSize)
{
	UFont* Font = FallbackFont.Get();
	if (Font == nullptr || Canvas == nullptr)
	{
		return;
	}
	if (FallbackLineHeight <= 0.0f)
	{
		// Measure the engine font once (needs a valid Canvas, i.e. inside DrawHUD).
		float MeasuredW = 0.0f;
		float MeasuredH = 0.0f;
		GetTextSize(TEXT("Hg"), MeasuredW, MeasuredH, Font, 1.0f);
		FallbackLineHeight = (MeasuredH > 1.0f) ? MeasuredH : 24.0f;
	}
	// A line is about 1.2 em tall: scale the engine font to the requested em size.
	const float FontScale = (PixelSize * 1.2f) / FallbackLineHeight;
	FCanvasTextItem Item(Pos, FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(double(FontScale), double(FontScale));
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
	OutSize = Item.DrawnSize;
}
