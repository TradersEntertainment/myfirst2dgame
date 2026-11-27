// SunturnProbeUi.cpp - the probe's UI draw list (FSunturnProbe::BuildUi).
//
// Everything is expressed in the virtual 1920 x 1080 canvas; the HUD scales it to the window.
// In the real game the core builds this list (layout, animation, localisation); the probe only
// shows that every kind of draw command works: text in the three fonts with letter spacing,
// rectangles, rounded rectangles, lines, arcs, circles.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"

#include "Shell/SunturnProbeSky.h"

#include <cmath>

namespace
{
	FColor Rgba(uint8 R, uint8 G, uint8 B, uint8 A)
	{
		return FColor(R, G, B, A);
	}

	void AddText(TArray<FSunturnUiCmd>& Ui, const FString& Text, float X, float Y, ESunturnFont Font, float SizePx,
		FColor Color, ESunturnAlign Align, float LetterSpacingPx)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Text;
		Cmd.Text = Text;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.Font = Font;
		Cmd.SizePx = SizePx;
		Cmd.Color = Color;
		Cmd.Align = Align;
		Cmd.LetterSpacingPx = LetterSpacingPx;
		Ui.Add(Cmd);
	}

	void AddRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, FColor Color, float Thickness)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Rect;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.W = W;
		Cmd.H = H;
		Cmd.Color = Color;
		Cmd.Thickness = Thickness;
		Ui.Add(Cmd);
	}

	void AddRoundRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, float Radius, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::RoundRect;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.W = W;
		Cmd.H = H;
		Cmd.Radius = Radius;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	void AddLine(TArray<FSunturnUiCmd>& Ui, float X, float Y, float X2, float Y2, float Thickness, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Line;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.X2 = X2;
		Cmd.Y2 = Y2;
		Cmd.Thickness = Thickness;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	void AddArc(TArray<FSunturnUiCmd>& Ui, float Cx, float Cy, float Radius, float A0, float A1, float Thickness, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Arc;
		Cmd.X = Cx;
		Cmd.Y = Cy;
		Cmd.Radius = Radius;
		Cmd.A0 = A0;
		Cmd.A1 = A1;
		Cmd.Thickness = Thickness;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	void AddCircle(TArray<FSunturnUiCmd>& Ui, float Cx, float Cy, float Radius, float Thickness, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Circle;
		Cmd.X = Cx;
		Cmd.Y = Cy;
		Cmd.Radius = Radius;
		Cmd.Thickness = Thickness;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	// A centred panel with one text line per entry.
	void AddNotePanel(TArray<FSunturnUiCmd>& Ui, const TArray<FString>& Lines, float Top, float SizePx)
	{
		if (Lines.Num() == 0)
		{
			return;
		}
		const float LineHeight = SizePx * 1.35f;
		const float Height = LineHeight * float(Lines.Num()) + 36.0f;
		AddRoundRect(Ui, 180.0f, Top, 1560.0f, Height, 22.0f, Rgba(70, 22, 48, 205));
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			AddText(Ui, Lines[Index], 960.0f, Top + 18.0f + LineHeight * float(Index), ESunturnFont::Ui, SizePx,
				Rgba(250, 236, 214, 255), ESunturnAlign::Center, 0.0f);
		}
	}

	FString TwoDigits(int32 Value)
	{
		return (Value < 10) ? FString::Printf(TEXT("0%d"), Value) : FString::Printf(TEXT("%d"), Value);
	}
}

void FSunturnProbe::BuildUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const
{
	const FColor Cream = Rgba(244, 233, 208, 255);
	const FColor PanelDark = Rgba(20, 24, 40, 120);

	// ---- data folder missing: big message, nothing else (TECH_SPEC 9.3 item 1) ----
	if (Info.bDataDirMissing)
	{
		AddNotePanel(Ui, TextDataMissing, 360.0f, 40.0f);
		return;
	}
	if (bDemo)
	{
		BuildDemoUi(Info, Ui);   // the light maquette's own HUD (SunturnProbeDemo.cpp)
		return;
	}
	if (Kf1.bActive)
	{
		BuildKf1Ui(Ui);   // KF1: the letterbox and one caption line (SunturnProbeKf1.cpp)
		if (Info.NoticeLines.Num() > 0)
		{
			AddNotePanel(Ui, Info.NoticeLines, 760.0f, 40.0f);   // the F9 notice
		}
		return;
	}

	// ---- title card: elegant serif, wide letter spacing ----
	AddRoundRect(Ui, 400.0f, 30.0f, 1120.0f, 118.0f, 28.0f, PanelDark);
	AddText(Ui, TextTitle, 960.0f, 42.0f, ESunturnFont::Title, 76.0f, Cream, ESunturnAlign::Center, 14.0f);

	// ---- glyph test in the UI font, a handwritten line in the hand font ----
	AddText(Ui, TextGlyphs, 960.0f, 158.0f, ESunturnFont::Ui, 34.0f, Cream, ESunturnAlign::Center, 0.0f);
	AddText(Ui, TextHandLine, 960.0f, 204.0f, ESunturnFont::Hand, 40.0f, Rgba(240, 217, 168, 255), ESunturnAlign::Center, 0.0f);

	// ---- quality (top right, below the title plate, which ends at y = 148: at y = 22 the line ran
	//      into the plate's right end; the virtual canvas is scaled uniformly, so this holds at
	//      every window size) ----
	FString Quality = FString(TEXT("Kalite / Quality: ")) + Info.QualityText;
	if (Info.bSafeMode)
	{
		Quality += TEXT("  (-SunturnSafe)");
	}
	AddText(Ui, Quality, 1890.0f, 162.0f, ESunturnFont::Ui, 22.0f, Cream, ESunturnAlign::Right, 0.0f);

	// ---- notes: import not run / calibration assets missing (Turkish first, then English) ----
	if (Info.bImportNotRun)
	{
		AddNotePanel(Ui, TextImportMissing, 280.0f, 28.0f);
	}
	else if (Info.MissingCalibration.Num() > 0)
	{
		TArray<FString> Lines = TextCalibrationMissing;
		FString Ids;
		for (int32 Index = 0; Index < Info.MissingCalibration.Num(); ++Index)
		{
			Ids += (Index > 0) ? TEXT(", ") : TEXT("");
			Ids += Info.MissingCalibration[Index];
		}
		Lines.Add(Ids);
		AddNotePanel(Ui, Lines, 280.0f, 28.0f);
	}

	// ---- short-lived notice (F9 report written / failed), below the other notes ----
	if (Info.NoticeLines.Num() > 0)
	{
		AddNotePanel(Ui, Info.NoticeLines, 520.0f, 22.0f);
	}

	AddHourDial(Ui, Hour);

	// ---- colour bars (bottom right) with hex labels ----
	struct FSwatch { uint8 R; uint8 G; uint8 B; const TCHAR* Label; };
	const FSwatch Swatches[6] = {
		{255, 0, 0, TEXT("#FF0000")},
		{0, 255, 0, TEXT("#00FF00")},
		{0, 0, 255, TEXT("#0000FF")},
		{128, 128, 128, TEXT("#808080")},
		{224, 160, 64, TEXT("#E0A040")},
		{40, 60, 120, TEXT("#283C78")},
	};
	const float SwatchW = 108.0f;
	const float SwatchH = 64.0f;
	const float Gap = 12.0f;
	const float StartX = 1920.0f - 40.0f - 6.0f * SwatchW - 5.0f * Gap;
	AddRoundRect(Ui, StartX - 16.0f, 866.0f, 6.0f * SwatchW + 5.0f * Gap + 32.0f, 128.0f, 16.0f, PanelDark);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const float X = StartX + float(Index) * (SwatchW + Gap);
		AddRect(Ui, X, 880.0f, SwatchW, SwatchH, Rgba(Swatches[Index].R, Swatches[Index].G, Swatches[Index].B, 255), 0.0f);
		AddRect(Ui, X, 880.0f, SwatchW, SwatchH, Rgba(30, 30, 34, 255), 2.0f);
		AddText(Ui, Swatches[Index].Label, X + SwatchW * 0.5f, 950.0f, ESunturnFont::Ui, 20.0f, Cream, ESunturnAlign::Center, 0.0f);
	}

	// ---- key help (Turkish first; the last line is English, smaller) ----
	for (int32 Index = 0; Index < TextHelp.Num(); ++Index)
	{
		const bool bLast = (Index == TextHelp.Num() - 1) && TextHelp.Num() > 1;
		AddText(Ui, TextHelp[Index], 380.0f, 952.0f + 30.0f * float(Index), ESunturnFont::Ui, bLast ? 18.0f : 24.0f,
			bLast ? Rgba(244, 233, 208, 190) : Cream, ESunturnAlign::Left, 0.0f);
	}
}

// The hour dial (bottom left): a brass arc, the sun by day, the moon by night.
void FSunturnProbe::AddHourDial(TArray<FSunturnUiCmd>& Ui, float DialHour) const
{
	const FColor Cream = Rgba(244, 233, 208, 255);
	const FColor Brass = Rgba(216, 180, 106, 255);
	const FColor PanelDark = Rgba(20, 24, 40, 120);
	const float Cx = 190.0f;
	const float Cy = 905.0f;
	const float DialRadius = 100.0f;
	AddCircle(Ui, Cx, Cy - 20.0f, 140.0f, 0.0f, PanelDark);
	AddLine(Ui, Cx - 122.0f, Cy, Cx + 122.0f, Cy, 2.0f, Rgba(216, 180, 106, 160));
	AddArc(Ui, Cx, Cy, DialRadius, 180.0f, 360.0f, 3.0f, Brass);
	for (int32 Tick = 0; Tick <= 4; ++Tick)
	{
		// ticks every 3 hours from 06 to 18
		const float A = (180.0f + 45.0f * float(Tick)) * 3.14159265f / 180.0f;
		AddLine(Ui, Cx + (DialRadius - 9.0f) * std::cos(A), Cy + (DialRadius - 9.0f) * std::sin(A),
			Cx + (DialRadius + 9.0f) * std::cos(A), Cy + (DialRadius + 9.0f) * std::sin(A), 2.0f, Brass);
	}
	const bool bDay = DialHour >= 6.0f && DialHour < 18.0f;
	const float Along = bDay ? (DialHour - 6.0f) / 12.0f : std::fmod(DialHour + 6.0f, 24.0f) / 12.0f;   // 0..1 across the arc
	const float DotAngle = (180.0f + 180.0f * FMath::Clamp(Along, 0.0f, 1.0f)) * 3.14159265f / 180.0f;
	const float DotX = Cx + DialRadius * std::cos(DotAngle);
	const float DotY = Cy + DialRadius * std::sin(DotAngle);
	if (bDay)
	{
		AddCircle(Ui, DotX, DotY, 13.0f, 0.0f, Rgba(240, 176, 64, 255));
		AddCircle(Ui, DotX, DotY, 19.0f, 2.0f, Rgba(240, 176, 64, 150));
	}
	else
	{
		AddCircle(Ui, DotX, DotY, 11.0f, 0.0f, Rgba(220, 230, 255, 255));
	}
	const int32 Minutes = int32(DialHour * 60.0f + 0.5f) % (24 * 60);
	const FString Clock = TwoDigits(Minutes / 60) + TEXT(":") + TwoDigits(Minutes % 60);
	AddText(Ui, Clock, Cx, Cy - 60.0f, ESunturnFont::Ui, 36.0f, Cream, ESunturnAlign::Center, 1.0f);
	AddText(Ui, FString(SunturnProbeSky::MoodNameTr(DialHour)), Cx, Cy + 16.0f, ESunturnFont::Hand, 26.0f, Brass, ESunturnAlign::Center, 0.0f);
}
