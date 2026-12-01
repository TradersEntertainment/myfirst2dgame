// SunturnProbeFinale.cpp - v1.0 phase 4: the morning in Saatli after all five countries.
//
// When chapter V is done and every country is (CompletedChaptersMask 0x1F), its east gate (or N) does not go to
// chapter I's evening: it goes to Saatli at dawn. The lab stands idle behind it; the sky slides from before dawn to
// sunrise; five lights, one per country, come in from the edges and meet above the town; a card counts the Time
// Memories (n / 10) and Lale's line follows; the credits roll. Esc / Enter skips ahead. At the end the golden curtain
// brings the title back with every country open (free exploration); the progress file remembers "finale_seen".
// Presentation only: the lab's rules, its records and the replays never see any of it.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"

#include "Shell/SunturnLoc.h"

#include <cmath>

namespace
{
	// the timeline (seconds since the finale began)
	const float FinLightsStart = 1.2f;
	const float FinLightsMeet = 7.4f;
	const float FinCardIn = 9.2f;
	const float FinLineIn = 10.8f;
	const float FinCardOut = 16.2f;
	const float FinCreditsStart = 16.8f;
	const float FinCreditsSpeed = 44.0f;     // px per second on the 1920 x 1080 canvas
	const float FinSkyFrom = 5.30f;          // before dawn ...
	const float FinSkyTo = 6.70f;            // ... to a low morning sun
	const float FinSkySeconds = 20.0f;

	const int32 GlowFinLightBase = 1400;     // + light * 8 + trail
	const int32 GlowFinMerge = 1450;
	const int32 GlowFinSun = 1451;
	const int32 LightFinSun = 5310;

	float FinSmooth(float X)
	{
		const float T = FMath::Clamp(X, 0.0f, 1.0f);
		return T * T * (3.0f - 2.0f * T);
	}

	// the five countries' lights: Saatli's lamp amber, Kapadokya's dawn rose, Kyoto's blossom, Prag's gold, the
	// North's green; where each starts (relative to the meeting point above the town)
	struct FFinLight
	{
		FLinearColor Color;
		float Dx;
		float Dy;
		float Dz;
	};
	// (they start off the frame's edges in front of the houses and meet on the town clock's face)
	const FFinLight FinLights[5] = {
		{ FLinearColor(1.00f, 0.62f, 0.22f), -12.0f, -1.2f, -2.6f },
		{ FLinearColor(1.00f, 0.46f, 0.38f), -9.0f, 2.6f, -1.4f },
		{ FLinearColor(1.00f, 0.58f, 0.80f), -2.5f, 3.4f, -0.8f },
		{ FLinearColor(1.00f, 0.84f, 0.36f), 8.0f, 2.4f, -1.4f },
		{ FLinearColor(0.30f, 1.00f, 0.70f), 11.0f, -1.0f, -2.6f },
	};

	// The credits: one row per line. Kind 0 = gap, 1 = the big title, 2 = a subtitle, 3 = a heading, 4 = a line,
	// 5 = fine print, 6 = the closing words (hand).
	struct FFinRow
	{
		int32 Kind;
		const TCHAR* Tr;
		const TCHAR* En;
	};
	const FFinRow FinRows[] = {
		{ 1, TEXT("G\u00DCND\u00D6ND\u00DC"), TEXT("SUNTURN") },
		{ 2, TEXT("Zaman, kay\u0131p ve b\u0131rakmak \u00FCzerine bir yolculuk"), TEXT("A journey about time, loss and letting go") },
		{ 0, TEXT(""), TEXT("") },
		{ 3, TEXT("Saatli\u2019den Kuzey\u2019e"), TEXT("From Saatli to the North") },
		{ 4, TEXT("Lale"), TEXT("Lale") },
		{ 4, TEXT("Sabri Efendi, an\u0131larda"), TEXT("Sabri Efendi, in memory") },
		{ 4, TEXT("Lokum, kaplumba\u011Fa"), TEXT("Lokum, the tortoise") },
		{ 4, TEXT("Rahmi Usta  \u00B7  H\u0131d\u0131r  \u00B7  Sh\u014Dkei  \u00B7  Marenka  \u00B7  Signe"), TEXT("Rahmi Usta  \u00B7  H\u0131d\u0131r  \u00B7  Sh\u014Dkei  \u00B7  Marenka  \u00B7  Signe") },
		{ 0, TEXT(""), TEXT("") },
		{ 3, TEXT("Be\u015F \u00DClke"), TEXT("Five Countries") },
		{ 4, TEXT("Saatli, Ege K\u0131y\u0131s\u0131  \u00B7  Kapadokya  \u00B7  Kyoto  \u00B7  Prag  \u00B7  Kuzey"), TEXT("Saatli on the Aegean  \u00B7  Cappadocia  \u00B7  Kyoto  \u00B7  Prague  \u00B7  The North") },
		{ 0, TEXT(""), TEXT("") },
		{ 3, TEXT("Yap\u0131m"), TEXT("Made with") },
		{ 4, TEXT("Unreal Engine 5  \u00B7  Lumen"), TEXT("Unreal Engine 5  \u00B7  Lumen") },
		{ 4, TEXT("3B par\u00E7alar Tripo ile \u00FCretildi, Blender ile i\u015Flendi"), TEXT("3D pieces generated with Tripo, finished in Blender") },
		{ 4, TEXT("Sesler ve m\u00FCzik ElevenLabs ile \u00FCretildi, d\u00FCzenlendi"), TEXT("Sound and music generated with ElevenLabs, then edited") },
		{ 4, TEXT("Yaz\u0131 tipleri: Cormorant Garamond, Nunito, Patrick Hand (SIL OFL 1.1)"), TEXT("Typefaces: Cormorant Garamond, Nunito, Patrick Hand (SIL OFL 1.1)") },
		{ 0, TEXT(""), TEXT("") },
		{ 5, TEXT("Unreal Engine, Epic Games, Inc.\u2019in ticari markas\u0131d\u0131r."), TEXT("Unreal Engine is a trademark of Epic Games, Inc.") },
		{ 5, TEXT("Lisans ayr\u0131nt\u0131lar\u0131: oyun klas\u00F6r\u00FCndeki THIRD_PARTY.txt"), TEXT("Licence details: THIRD_PARTY.txt in the game folder") },
		{ 0, TEXT(""), TEXT("") },
		{ 0, TEXT(""), TEXT("") },
		{ 3, TEXT("Oynad\u0131\u011F\u0131n i\u00E7in te\u015Fekk\u00FCrler."), TEXT("Thank you for playing.") },
		{ 6, TEXT("Saatli\u2019de saat yine i\u015Fliyor."), TEXT("In Saatli, the clock is running again.") },
	};
	const int32 FinRowCount = int32(sizeof(FinRows) / sizeof(FinRows[0]));

	float FinRowHeight(int32 Kind)
	{
		switch (Kind)
		{
		case 0: return 54.0f;
		case 1: return 96.0f;
		case 2: return 58.0f;
		case 3: return 62.0f;
		case 5: return 34.0f;
		case 6: return 64.0f;
		default: return 44.0f;
		}
	}

	float FinCreditsHeight()
	{
		float H = 0.0f;
		for (int32 I = 0; I < FinRowCount; ++I)
		{
			H += FinRowHeight(FinRows[I].Kind);
		}
		return H;
	}

	// the credits end when the last row has passed the middle of the screen
	float FinCreditsEnd()
	{
		return FinCreditsStart + (1080.0f - 540.0f + FinCreditsHeight()) / FinCreditsSpeed;
	}

	void FinText(TArray<FSunturnUiCmd>& Ui, const FString& Text, float X, float Y, ESunturnFont Font, float SizePx, FColor Color,
		ESunturnAlign Align)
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
		Ui.Add(Cmd);
	}

	void FinRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Rect;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.W = W;
		Cmd.H = H;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	void FinRoundRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, float Radius, FColor Color)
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

	void FinLine(TArray<FSunturnUiCmd>& Ui, float X, float Y, float X2, float Y2, float Thickness, FColor Color)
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

	uint8 FinA(float Alpha)
	{
		return uint8(FMath::Clamp(FMath::RoundToInt(Alpha * 255.0f), 0, 255));
	}

	FColor FinColor(const FLinearColor& C, float Alpha)
	{
		FColor Out = C.ToFColor(true);
		Out.A = FinA(Alpha);
		return Out;
	}
}

bool FSunturnProbe::IsFinaleGate() const
{
	return FeelChapter == 5 && (CompletedChaptersMask & 0x1Fu) == 0x1Fu && FeelLab.goal().stage == stdemo::GoalStage::Done;
}

void FSunturnProbe::StartFeelFinale()
{
	bFinaleActive = true;
	bFinaleLeaving = false;
	FinaleTime = 0.0f;
	FinaleCueStage = 0;
	FinaleMemories = 0;
	for (int32 Bit = 0; Bit < 10; ++Bit)
	{
		if ((CollectedMemoriesMask & (1u << uint32(Bit))) != 0u)
		{
			++FinaleMemories;
		}
	}
	FeelChapterBannerTime = 0.0f;
	FeelWhisperTimer = 0.0f;
	FeelUiMode = 0;
	bNpcTalkOpen = false;
	// the meeting point: the town clock on grandfather's workshop (chapter I's first seam house), just in front of
	// its face; without that house, a little ahead of her at the same height
	if (FeelDioramas.Num() > 0)
	{
		const FSunturnDioramaSlot& House = FeelDioramas[0];
		FinaleMeetX = House.X;
		FinaleMeetY = House.Y + 3.41f;
		FinaleMeetZ = House.Z - House.SeamDepthOffset - 0.30f;
	}
	else
	{
		FinaleMeetX = FeelLab.body().pos.x + 2.0f;
		FinaleMeetY = 2.95f;
		FinaleMeetZ = 3.3f;
	}
}

void FSunturnProbe::LeaveFeelFinale()
{
	if (bFinaleLeaving)
	{
		return;
	}
	bFinaleLeaving = true;
	bFinaleSeen = true;
	SavedLastChapter = 1;
	SaveFeelProgress();
	// the golden curtain closes, chapter I loads fresh and the title comes back over it (free exploration)
	bTitleAfterNextLoad = true;
	bRestartRequested = true;
	TriggerChapterFade(TEXT("probe_feel"));   // chapter I's file (SunturnProbeDemo.cpp's ChapterProbeStem(1))
}

void FSunturnProbe::UpdateFeelFinale(float Dt, const FSunturnInput& Input)
{
	if (!bFinaleActive)
	{
		return;
	}
	FinaleTime += Dt;
	const float End = FinCreditsEnd();

	// skipping: Esc / Enter first jumps to the credits, then ends them (not in the first moments: a held key from
	// the gate would skip it all)
	if (!bFinaleLeaving && FinaleTime > 1.6f && (Input.bMenuEscapePressed || Input.bConfirmPressed))
	{
		if (FinaleTime < FinCreditsStart)
		{
			FinaleTime = FinCreditsStart;
			AddFeelUiCue(TEXT("ui_page_turn"), 0.45f, 0.95f);
		}
		else
		{
			LeaveFeelFinale();
		}
	}

	// the sounds of the morning, each once
	if (FinaleCueStage == 0 && FinaleTime >= FinLightsStart)
	{
		FinaleCueStage = 1;
		AddFeelUiCue(TEXT("tun_chime_glass_g5"), 0.40f, 0.85f);
	}
	if (FinaleCueStage == 1 && FinaleTime >= FinLightsMeet)
	{
		FinaleCueStage = 2;
		AddFeelUiCue(TEXT("tun_bell_bronze_strike_1"), 0.95f, 0.80f);
		AddFeelUiCue(TEXT("tun_lens_caught"), 0.80f, 0.95f);
		AddFeelUiCue(TEXT("tun_chime_glass_c6"), 0.55f, 1.00f);
	}
	if (FinaleCueStage == 2 && FinaleTime >= FinLineIn)
	{
		FinaleCueStage = 3;
		AddFeelUiCue(TEXT("tun_clock_tock"), 0.55f, 0.90f);
	}

	if (!bFinaleLeaving && FinaleTime >= End + 2.5f)
	{
		LeaveFeelFinale();
	}
}

float FSunturnProbe::FeelFinaleSkyHour() const
{
	return FMath::Lerp(FinSkyFrom, FinSkyTo, FinSmooth(FinaleTime / FinSkySeconds));
}

void FSunturnProbe::DrawFeelFinale(FSunturnFrame& Out)
{
	if (!bFinaleActive)
	{
		return;
	}
	const float T = FinaleTime;
	const float Meet = FinSmooth((T - FinLightsStart) / (FinLightsMeet - FinLightsStart));
	const float Pulse = 0.85f + 0.15f * std::sin(T * 3.1f);

	// ---- the five lights, each with a short trail, spiralling in to the meeting point ----
	if (T >= FinLightsStart && T < FinLightsMeet + 0.35f)
	{
		for (int32 L = 0; L < 5; ++L)
		{
			const FFinLight& Def = FinLights[L];
			for (int32 Trail = 0; Trail < 5; ++Trail)
			{
				const float E = FMath::Clamp(Meet - 0.035f * float(Trail), 0.0f, 1.0f);
				const float Swirl = std::sin(E * PI) * 0.9f;
				const float Side = (L < 2) ? 1.0f : ((L > 2) ? -1.0f : 0.0f);
				const float X = FinaleMeetX + Def.Dx * (1.0f - E) + Side * 0.35f * Swirl;
				const float Y = FinaleMeetY + Def.Dy * (1.0f - E) + Swirl;
				const float Z = FinaleMeetZ + Def.Dz * (1.0f - E);
				FSunturnGlowState G;
				G.Id = GlowFinLightBase + L * 8 + Trail;
				G.Pos = FSunturnVecS(X, Y, Z);
				G.SizeX = (0.95f - 0.15f * float(Trail)) * (1.0f + 0.35f * Swirl);
				G.SizeY = G.SizeX;
				G.Color = Def.Color;
				G.Intensity = (Trail == 0 ? 4.2f : 2.4f / float(Trail + 1)) * Pulse * FinSmooth((T - FinLightsStart) / 0.8f);
				DemoGlows.Add(G);
			}
		}
	}

	// ---- the merge on the clock's face: a flash, then the clock keeps a warm light (it runs again) ----
	const float Since = T - FinLightsMeet;
	if (Since > -0.2f)
	{
		const float Flash = (Since < 0.0f) ? FinSmooth((Since + 0.2f) / 0.2f) : std::exp(-Since * 1.4f);
		FSunturnGlowState Merge;
		Merge.Id = GlowFinMerge;
		Merge.Pos = FSunturnVecS(FinaleMeetX, FinaleMeetY, FinaleMeetZ - 0.05f);
		Merge.SizeX = 1.2f + 5.0f * FinSmooth(Since / 1.8f);
		Merge.SizeY = Merge.SizeX;
		Merge.Color = FLinearColor(1.00f, 0.86f, 0.58f);
		Merge.Intensity = 5.0f * Flash;
		DemoGlows.Add(Merge);

		const float Settle = FinSmooth(Since / 2.5f);
		FSunturnGlowState Face;
		Face.Id = GlowFinSun;
		Face.Pos = FSunturnVecS(FinaleMeetX, FinaleMeetY, FinaleMeetZ);
		Face.SizeX = 1.05f + 0.15f * Settle;
		Face.SizeY = Face.SizeX;
		Face.Color = FLinearColor(1.00f, 0.76f, 0.36f);
		Face.Intensity = 2.6f * Settle * (0.90f + 0.10f * std::sin(T * 1.3f));
		DemoGlows.Add(Face);

		FSunturnLightState Warm;
		Warm.Id = LightFinSun;
		Warm.Pos = FSunturnVecS(FinaleMeetX, FinaleMeetY - 0.2f, FinaleMeetZ - 1.0f);
		Warm.Color = FLinearColor(1.00f, 0.78f, 0.52f);
		Warm.IntensityCd = 90.0f * Flash + 36.0f * Settle;
		Warm.RadiusM = 14.0f;
		Warm.SourceRadiusM = 0.8f;
		Warm.bShadows = false;
		Out.Lights.Add(Warm);

		// the morning brightens once the lights have met
		Out.Sky.ExposureBiasEv += 0.30f * Settle;
	}

	// ---- sparks drifting down from the sun (mote group 2, set up by DrawFeelSeams) ----
	if (Since > 0.0f && DemoMotes.Num() >= 3)
	{
		FSunturnMoteGroup& Sparks = DemoMotes[2];
		Sparks.Color = FLinearColor(1.00f, 0.84f, 0.52f);
		Sparks.Intensity = 6.0f * FinSmooth(Since / 1.5f);
		for (int32 I = 0; I < 40; ++I)
		{
			const float A = float(I) * 2.39996f;
			const float Speed = 0.35f + 0.25f * std::fmod(float(I) * 0.618f, 1.0f);
			const float Age = std::fmod(Since * Speed + 0.13f * float(I), 6.0f);
			const float R = 0.3f + 0.55f * Age;
			Sparks.Pos.Add(FSunturnVecS(FinaleMeetX + R * std::cos(A), FinaleMeetY + 0.5f * R * std::sin(A) - 0.12f * Age * Age,
				FinaleMeetZ - 0.5f));
			Sparks.Size.Add(0.05f * (1.0f - Age / 6.0f) + 0.01f);
		}
	}
}

void FSunturnProbe::BuildFeelFinaleUi(TArray<FSunturnUiCmd>& Ui) const
{
	const float T = FinaleTime;
	const bool bEn = SunturnLoc::IsEnglish();

	// ---- the card: n / 10 Time Memories, then her line (left of centre: the clock stays in view on the right) ----
	const float CardA = FinSmooth((T - FinCardIn) / 1.0f) * (1.0f - FinSmooth((T - FinCardOut) / 0.8f));
	if (CardA > 0.01f)
	{
		const float Cx = 540.0f;
		const float Cy = 300.0f;
		FinRoundRect(Ui, Cx - 400.0f, Cy, 800.0f, 330.0f, 26.0f, FColor(16, 14, 20, FinA(0.62f * CardA)));
		FinText(Ui, bEn ? FString(TEXT("SAATLI \u00B7 MORNING")) : FString(TEXT("SAATL\u0130 \u00B7 SABAH")), Cx, Cy + 26.0f, ESunturnFont::Ui,
			17.0f, FColor(228, 190, 114, FinA(0.95f * CardA)), ESunturnAlign::Center);
		FinText(Ui, FString::Printf(TEXT("%d / 10"), FinaleMemories), Cx, Cy + 60.0f, ESunturnFont::Ui, 58.0f,
			FColor(255, 236, 190, FinA(CardA)), ESunturnAlign::Center);
		FinText(Ui, bEn ? FString(TEXT("Time Memories")) : FString(TEXT("Zaman Hat\u0131ras\u0131")), Cx, Cy + 142.0f, ESunturnFont::Title, 30.0f,
			FColor(246, 232, 204, FinA(CardA)), ESunturnAlign::Center);
		// ten pips, two per country in its colour, filled when kept
		for (int32 Bit = 0; Bit < 10; ++Bit)
		{
			const bool bKept = (CollectedMemoriesMask & (1u << uint32(Bit))) != 0u;
			const FLinearColor& C = FinLights[Bit / 2].Color;
			const float Px = Cx - 207.0f + float(Bit) * 46.0f + ((Bit % 2 == 1) ? -6.0f : 0.0f);
			FinRoundRect(Ui, Px - 13.0f, Cy + 198.0f, 26.0f, 26.0f, 13.0f, bKept ? FinColor(C, 0.95f * CardA) : FColor(60, 56, 60, FinA(0.55f * CardA)));
		}
		FinLine(Ui, Cx - 290.0f, Cy + 246.0f, Cx + 290.0f, Cy + 246.0f, 1.4f, FColor(228, 190, 114, FinA(0.6f * CardA)));
		const float LineA = CardA * FinSmooth((T - FinLineIn) / 1.2f);
		FinText(Ui, bEn ? FString(TEXT("\u201CThis morning, I wound the town clock.\u201D"))
						: FString(TEXT("\u201CBu sabah kasaban\u0131n saatini ben kurdum.\u201D")),
			Cx, Cy + 262.0f, ESunturnFont::Hand, 34.0f, FColor(255, 232, 168, FinA(LineA)), ESunturnAlign::Center);
	}

	// ---- the credits roll ----
	if (T >= FinCreditsStart - 1.0f)
	{
		const float Shade = FinSmooth((T - FinCreditsStart + 1.0f) / 1.5f);
		FinRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(14, 12, 16, FinA(0.56f * Shade)));
		float Y = 1080.0f - (T - FinCreditsStart) * FinCreditsSpeed;
		for (int32 I = 0; I < FinRowCount; ++I)
		{
			const FFinRow& Row = FinRows[I];
			const float H = FinRowHeight(Row.Kind);
			if (Row.Kind != 0 && Y > -120.0f && Y < 1120.0f)
			{
				// rows fade in at the bottom and out at the top
				const float Edge = FMath::Min(FinSmooth((1060.0f - Y) / 140.0f), FinSmooth((Y + 40.0f) / 160.0f));
				const FString Text = bEn ? FString(Row.En) : FString(Row.Tr);
				switch (Row.Kind)
				{
				case 1:
					FinText(Ui, Text, 960.0f, Y, ESunturnFont::Title, 72.0f, FColor(255, 230, 170, FinA(Edge)), ESunturnAlign::Center);
					break;
				case 2:
					FinText(Ui, Text, 960.0f, Y + 6.0f, ESunturnFont::Title, 28.0f, FColor(240, 226, 200, FinA(0.9f * Edge)), ESunturnAlign::Center);
					break;
				case 3:
					FinText(Ui, Text, 960.0f, Y + 10.0f, ESunturnFont::Title, 34.0f, FColor(232, 196, 122, FinA(Edge)), ESunturnAlign::Center);
					break;
				case 5:
					FinText(Ui, Text, 960.0f, Y, ESunturnFont::Ui, 16.0f, FColor(214, 204, 186, FinA(0.75f * Edge)), ESunturnAlign::Center);
					break;
				case 6:
					FinText(Ui, Text, 960.0f, Y + 6.0f, ESunturnFont::Hand, 36.0f, FColor(255, 232, 168, FinA(Edge)), ESunturnAlign::Center);
					break;
				default:
					FinText(Ui, Text, 960.0f, Y, ESunturnFont::Ui, 22.0f, FColor(244, 236, 220, FinA(0.95f * Edge)), ESunturnAlign::Center);
					break;
				}
			}
			Y += H;
		}
	}

	// ---- the quiet skip hint ----
	if (T > 2.0f && !bFinaleLeaving)
	{
		const FString Hint = bEn ? FString(TEXT("Esc / Enter  \u00B7  Skip")) : FString(TEXT("Esc / Enter  \u00B7  Ge\u00E7"));
		FinText(Ui, Hint, 1860.0f, 1032.0f, ESunturnFont::Ui, 15.0f, FColor(230, 220, 200, 120), ESunturnAlign::Right);
	}

	// ---- the golden curtain (the same as the lab's own, drawn here because the finale owns the screen) ----
	if (FeelFadeAlpha > 0.01f)
	{
		FinRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(26, 20, 16, FinA(FeelFadeAlpha)));
	}
}
