// SunturnProbeSeams.cpp - v1.0 phase 3: the Time Seams reach into play, one touch per country.
//
// All five countries: a seam's Time Bridge no longer rises when the seam parts; it wakes once the Memory Bell inside
// has been rung (now, or on an earlier visit), so the memory room is the way across (UpdateFeelDioramas).
// II Kapadokya: a warm column rises out of the second gully; airborne inside it she is lifted gently (the lab's
//    set_updraft, live play only) and embers ride it up. Since the integration the columns are the chapter's data, and
//    the shell shows every one that lifts her (content stage 2a: Kizil Ruzgar's arena has two, lit while its fight is on).
// III Kyoto: a struck bell echoes down the street; every unlit lamp glows in the colour of the hour it takes, and
//    blossom falls for a while.
// IV Prag: with both seams open and both Memory Bells rung the two clockworks turn in step and the clock's bell
//    strikes three times in gold.
// V Kuzey: lighting Signe's lamp (the last one, on the point) raises a great aurora that bends west, toward Saatli.
// Presentation and the one lift only: no rule of the strike, the goal or a replay reads anything here.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"

#include "Shell/SunturnLoc.h"
#include "Shell/SunturnLog.h"

#include <cmath>

namespace
{
	// A stable pseudo-random number in [0, 1) for particle I (no state: the same picture every run).
	float SeamHash(int32 I, int32 Salt)
	{
		uint32 X = uint32(I) * 747796405u + uint32(Salt) * 2891336453u + 0x9E3779B9u;
		X ^= X >> 16;
		X *= 0x7FEB352Du;
		X ^= X >> 15;
		X *= 0x846CA68Bu;
		X ^= X >> 16;
		return float(X & 0xFFFFFFu) / 16777216.0f;
	}

	float SeamSmooth(float X)
	{
		const float T = FMath::Clamp(X, 0.0f, 1.0f);
		return T * T * (3.0f - 2.0f * T);
	}

	// The hour-band colours (the same palette as SunturnProbeDemo.cpp's HourBandLinearColor and the lab's lamps).
	FLinearColor SeamBandColor(int32 HourMin)
	{
		const int32 H = (HourMin < 0) ? 0 : ((HourMin / 60) % 24);
		if (H >= 21 || H < 4)
		{
			return FLinearColor(0.12f, 1.00f, 0.62f);
		}
		if (H < 5)
		{
			return FLinearColor(0.62f, 0.30f, 1.00f);
		}
		if (H < 10)
		{
			return FLinearColor(0.10f, 0.85f, 1.00f);
		}
		if (H < 16)
		{
			return FLinearColor(1.00f, 0.90f, 0.14f);
		}
		return FLinearColor(1.00f, 0.36f, 0.05f);
	}

	// II: the column over Kapadokya's second gully (probe_chapter2.json: the void 76.4 .. 79.0, ground -0.46).
	const float UpdraftX0 = 76.3f;
	const float UpdraftX1 = 79.1f;
	const float UpdraftTopY = 2.9f;      // her feet: the lift ends here
	const float UpdraftUpSpeed = 1.7f;   // m/s the lift pulls toward
	const float UpdraftAccel = 30.0f;    // m/s^2 (the fall's gravity is 34: a slow sink, a soft rise near the apex)

	const float BellEchoSeconds = 6.0f;

	// IV: the street bell beside the clockmaker's house (kit prg_bell_2) and the house's facade (its front wall stands
	// at about z 3.1: the facade light sits in front of it, never behind).
	const float PragueBellX = 90.0f;
	const float PragueBellY = 2.78f;
	const float PragueBellZ = 0.20f;
	const float PragueFacadeX = 92.2f;
	const float PragueFacadeY = 4.4f;
	const float PragueFacadeZ = 2.3f;

	// glow ids (the lab's own glows use 100 .. 999) and light ids (5300 +)
	const int32 GlowHeat = 1200;
	const int32 GlowEchoBase = 1220;     // + lamp index (up to 32)
	const int32 GlowPragueBell = 1260;
	const int32 GlowPragueRingBase = 1261;   // + strike (3)
	const int32 GlowAuroraShaft = 1279;
	const int32 GlowAuroraBase = 1280;   // + band * AuroraSegments + segment (3 bands)
	const int32 LightHeat = 5300;
	const int32 LightPrague = 5301;
	const int32 LightPragueFacade = 5303;
	const int32 LightAurora = 5302;
	const int32 AuroraSegments = 24;
	const int32 AuroraBands = 3;
	// every warm column's heat glow (GlowHeat + its index) and warm light (the first LightHeat, the others LightHeatMore +
	// their index): stdemo::play_max_columns at most
	const int32 LightHeatMore = 5320;

	// The warm columns to show: every column that lifts her now (stdemo::play_warm_columns: the chapter's, and the keeper's
	// arena's while its fight is on), and with bWithLive, in a Kapadokya file without a column of its own, v1.0's over the
	// second gully. Dropped: the columns past the cap (the caller logs them).
	int32 SeamWarmColumns(const stdemo::FeelLab& Lab, bool bWithLive, std::array<stdemo::PlayColumn, stdemo::play_max_columns>& Out,
		int32& Dropped)
	{
		int32 Count = stdemo::play_warm_columns(Lab, Out, Dropped);
		if (bWithLive && Lab.strip().play.updrafts.empty())
		{
			if (Count < stdemo::play_max_columns)
			{
				stdemo::PlayColumn& Live = Out[std::size_t(Count)];
				Live.column.x0 = UpdraftX0;
				Live.column.x1 = UpdraftX1;
				Live.column.top_y = UpdraftTopY;
				Live.column.up_speed = UpdraftUpSpeed;
				Live.column.accel = UpdraftAccel;
				Live.arena = false;
				++Count;
			}
			else
			{
				++Dropped;
			}
		}
		return Count;
	}
}

void FSunturnProbe::SetupFeelSeams()
{
	SeamTime = 0.0f;
	bUpdraftWasIn = false;
	bUpdraftWhispered = false;
	bFeelColumnsDroppedLogged = false;
	FeelBellEchoTime = 0.0f;
	bBellEchoWhispered = false;
	bPragueChimeDone = false;
	PragueChimeTime = 0.0f;
	PragueChimeStrikes = 0;
	bAuroraOn = false;
	AuroraTime = 0.0f;
	AuroraLampIdx = -1;
	bAuroraLampWasLit = false;
	FeelLab.set_updraft(false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	if (FeelChapter == 5)
	{
		// Signe's lamp: the last lamp on the strip (kzy_8, out on the point)
		float BestX = -1.0e9f;
		const std::vector<st::StrikeLamp>& Lamps = FeelLab.world().lamps;
		for (int32 I = 0; I < int32(Lamps.size()); ++I)
		{
			if (!Lamps[std::size_t(I)].lokum && Lamps[std::size_t(I)].flame.x > BestX)
			{
				BestX = Lamps[std::size_t(I)].flame.x;
				AuroraLampIdx = I;
			}
		}
		bAuroraLampWasLit = (AuroraLampIdx >= 0) && Lamps[std::size_t(AuroraLampIdx)].lit;
	}
	if (bForcedSeamFx)
	{
		// non-shipping stills (-SunturnSeamFx): each country's moment already under way
		if (FeelChapter == 3)
		{
			FeelBellEchoTime = BellEchoSeconds - 2.2f;
			FeelBellEchoPos = FSunturnVecS(63.6f, 2.32f, 0.0f);
			bBellEchoWhispered = true;
		}
	}
}

void FSunturnProbe::OnFeelBellRung(float X, float Y)
{
	if (FeelChapter != 3)
	{
		return;
	}
	const bool bFresh = FeelBellEchoTime <= 0.0f;
	FeelBellEchoTime = BellEchoSeconds;
	FeelBellEchoPos = FSunturnVecS(X, Y, 0.0f);
	if (bFresh)
	{
		AddFeelUiCue(TEXT("tun_wind_gust_1"), 0.42f, 0.90f);   // ruling 32: the incense and glass chimes are retired
	}
	if (!bBellEchoWhispered)
	{
		bBellEchoWhispered = true;
		FeelWhisperText = TEXT("\u00C7an\u0131n yank\u0131s\u0131 soka\u011Fa yay\u0131ld\u0131 \u2014 her fener bekledi\u011Fi saatin rengiyle parl\u0131yor.");
		FeelWhisperTextEn = TEXT("The bell's echo runs down the street \u2014 each lamp glows the colour of the hour it waits for.");
		FeelWhisperMax = 6.0f;
		FeelWhisperTimer = 6.0f;
	}
}

void FSunturnProbe::UpdateFeelSeams(float Dt)
{
	SeamTime += Dt;

	// ---- II: the warm columns. Ruling 28 (the integration): a chapter that carries its columns in its data
	// ("updrafts": stdemo::PlayChapter::updrafts; a keeper's arena's, content stage 2a: Kizil Ruzgar's two) has the lab
	// step them, live and in a replay alike, recorded and in the digest; the shell only shows every one that lifts her
	// now (stdemo::play_warm_columns: its gust, its whisper, its shimmer). A Kapadokya file without one keeps v1.0's live
	// column (never in a replay: the lab then steps exactly as it was recorded).
	const bool bDataColumn = !FeelLab.strip().play.updrafts.empty();
	const bool bLiveColumn = (FeelChapter == 2) && !bDataColumn && !bReplayStarted && !bReplayLoaded && FeelUiMode == 0 && FeelDepthLayer == 0
		&& !bFinaleActive && !bNpcTalkOpen;
	FeelLab.set_updraft(bLiveColumn, UpdraftX0, UpdraftX1, UpdraftTopY, UpdraftUpSpeed, UpdraftAccel);
	std::array<stdemo::PlayColumn, stdemo::play_max_columns> Columns;
	int32 ColumnsDropped = 0;
	const int32 ColumnCount = SeamWarmColumns(FeelLab, bLiveColumn, Columns, ColumnsDropped);
	if (ColumnsDropped > 0 && !bFeelColumnsDroppedLogged)
	{
		bFeelColumnsDroppedLogged = true;
		UE_LOG(LogSunturn, Warning, TEXT("seams: %d warm columns past the %d the shell shows (never a silent cap)"), ColumnsDropped,
			stdemo::play_max_columns);
	}
	if (ColumnCount > 0 && FeelUiMode == 0 && FeelDepthLayer == 0 && !bFinaleActive)
	{
		const float Bx = FeelLab.body().pos.x;
		const float By = FeelLab.body().pos.y;
		bool bIn = false;
		for (int32 I = 0; I < ColumnCount; ++I)
		{
			const st::ArenaUpdraft& C = Columns[std::size_t(I)].column;
			bIn = bIn || (FeelLab.body().phase == st::BodyPhase::Airborne && Bx > C.x0 && Bx < C.x1 && By < C.top_y);
		}
		if (bIn && !bUpdraftWasIn)
		{
			AddFeelUiCue(TEXT("tun_wind_gust_2"), 0.62f, 0.78f);
			if (!bUpdraftWhispered && FeelChapter == 2)
			{
				bUpdraftWhispered = true;
				FeelWhisperText = TEXT("Vadiden \u0131l\u0131k bir hava y\u00FCkseliyor \u2014 H\u0131d\u0131r'\u0131n balonlar\u0131n\u0131 kald\u0131ran sabah r\u00FCzg\u00E2r\u0131.");
				FeelWhisperTextEn = TEXT("Warm air rises from the valley \u2014 the morning wind that lifted H\u0131d\u0131r's balloons.");
				FeelWhisperMax = 5.5f;
				FeelWhisperTimer = 5.5f;
			}
		}
		bUpdraftWasIn = bIn;
	}
	else
	{
		bUpdraftWasIn = false;
	}

	// ---- III: the echo fades (a -SunturnSeamFx still holds it at full) ----
	FeelBellEchoTime = FMath::Max(0.0f, FeelBellEchoTime - Dt);
	if (bForcedSeamFx && FeelChapter == 3)
	{
		FeelBellEchoTime = FMath::Max(FeelBellEchoTime, 3.4f);
	}

	// ---- IV: both clockworks in step -> the golden bell (once per visit, out on the street) ----
	if (FeelChapter == 4 && FeelDioramas.Num() >= 2)
	{
		const bool bBoth = FeelDioramas[0].bOpen && FeelDioramas[1].bOpen
			&& FeelDioramas[0].bSanctuaryRung && FeelDioramas[1].bSanctuaryRung;
		if (!bPragueChimeDone && (bBoth || bForcedSeamFx) && FeelDepthLayer == 0)
		{
			bPragueChimeDone = true;
			PragueChimeTime = bForcedSeamFx ? 2.0f : 0.0f;
			PragueChimeStrikes = 0;
			FeelWhisperText = TEXT("\u0130ki di\u015Fli ayn\u0131 saate oturdu \u2014 astronomik saat alt\u0131n \u00E7an\u0131n\u0131 \u00E7al\u0131yor.");
			FeelWhisperTextEn = TEXT("The two clockworks fall into step \u2014 the astronomical clock strikes its golden bell.");
			FeelWhisperMax = 6.5f;
			FeelWhisperTimer = 6.5f;
			AddFeelUiCue(TEXT("sfx_prg_clockwork_ratchet"), 0.80f, 0.86f);
		}
		if (bPragueChimeDone)
		{
			PragueChimeTime += Dt;
			static const float StrikeAt[3] = { 0.5f, 1.7f, 2.9f };
			while (PragueChimeStrikes < 3 && PragueChimeTime >= StrikeAt[PragueChimeStrikes])
			{
				AddFeelUiCue(TEXT("tun_bell_lokum_4"), 0.95f, 0.40f + 0.03f * float(PragueChimeStrikes));
				++PragueChimeStrikes;
			}
		}
	}

	// ---- V: Signe's lamp -> the aurora (stays for the visit) ----
	if (FeelChapter == 5 && AuroraLampIdx >= 0)
	{
		const std::vector<st::StrikeLamp>& Lamps = FeelLab.world().lamps;
		const bool bLit = AuroraLampIdx < int32(Lamps.size()) && Lamps[std::size_t(AuroraLampIdx)].lit;
		if (!bAuroraOn && ((bLit && !bAuroraLampWasLit) || bForcedSeamFx))
		{
			bAuroraOn = true;
			AuroraTime = bForcedSeamFx ? 6.0f : 0.0f;
			AddFeelUiCue(TEXT("tun_wind_gust_4"), 0.70f, 0.70f);
			FeelWhisperText = TEXT("Signe'nin feneri yand\u0131 \u2014 kuzey \u0131\u015F\u0131klar\u0131 bat\u0131ya, Saatli'ye do\u011Fru e\u011Filiyor.");
			FeelWhisperTextEn = TEXT("Signe's lamp is lit \u2014 the northern lights bend west, toward Saatli.");
			FeelWhisperMax = 6.5f;
			FeelWhisperTimer = 6.5f;
		}
		bAuroraLampWasLit = bLit;
		if (bAuroraOn)
		{
			AuroraTime += Dt;
		}
	}
}

bool FSunturnProbe::IsSeamGearSync() const
{
	return FeelChapter == 4 && bPragueChimeDone;
}

void FSunturnProbe::DrawFeelSeams(FSunturnFrame& Out)
{
	// Three mote groups every frame in the lab (0 embers, 1 blossom, 2 the finale's sparks): the director keeps one
	// instanced group per index and clears a group sent empty, so the count stays fixed.
	DemoMotes.SetNum(3);
	for (FSunturnMoteGroup& Group : DemoMotes)
	{
		Group.Pos.Reset();
		Group.Size.Reset();
		Group.Intensity = 0.0f;
	}
	const float CamX = FeelLab.camera().target.x;
	const float CamY = FeelLab.camera().target.y;

	// ---- II: embers riding each warm column, a faint heat shimmer, a low warm light at its foot ----
	// (every column that lifts her now, read from the data: the chapter's, the keeper's arena's while its fight is on,
	// ruling 28 and content stage 2a; in a Kapadokya file without one, v1.0's. Placed from the column's top, where her lift
	// ends: v1.0's gully column, top 2.9 m, keeps its old picture)
	std::array<stdemo::PlayColumn, stdemo::play_max_columns> Columns;
	int32 ColumnsDropped = 0;
	const int32 ColumnCount = SeamWarmColumns(FeelLab, FeelChapter == 2, Columns, ColumnsDropped);
	for (int32 K = 0; K < ColumnCount && !bFinaleActive; ++K)
	{
		const st::ArenaUpdraft& C = Columns[std::size_t(K)].column;
		const float Cx = 0.5f * (C.x0 + C.x1);
		if (FMath::Abs(CamX - Cx) >= 24.0f)
		{
			continue;
		}
		const float Top = C.top_y;
		FSunturnMoteGroup& Embers = DemoMotes[0];
		Embers.Color = FLinearColor(1.00f, 0.46f, 0.12f);
		Embers.Intensity = 16.0f;
		for (int32 I = 0; I < 46; ++I)
		{
			const int32 Seed = I + 97 * K;
			const float Life = 3.0f + 1.8f * SeamHash(Seed, 1);
			const float Phase = std::fmod(SeamTime / Life + SeamHash(Seed, 2), 1.0f);
			const float Y = Top - 4.8f + Phase * 6.6f;
			const float Sway = 0.20f * std::sin(SeamTime * (1.2f + SeamHash(Seed, 3)) + 6.2832f * SeamHash(Seed, 4));
			const float X = FMath::Lerp(C.x0 + 0.15f, C.x1 - 0.15f, SeamHash(Seed, 5)) + Sway;
			const float Z = FMath::Lerp(-0.45f, 0.85f, SeamHash(Seed, 6));
			const float Fade = std::sin(Phase * PI);
			Embers.Pos.Add(FSunturnVecS(X, Y, Z));
			Embers.Size.Add((0.050f + 0.045f * SeamHash(Seed, 7)) * (0.35f + 0.65f * Fade));
		}
		FSunturnGlowState Heat;
		Heat.Id = GlowHeat + K;
		Heat.Pos = FSunturnVecS(Cx, Top - 2.0f, 0.45f);
		Heat.SizeX = 2.6f;
		Heat.SizeY = 6.0f;
		Heat.Color = FLinearColor(1.00f, 0.52f, 0.22f);
		Heat.Intensity = 0.42f + 0.08f * std::sin(SeamTime * 1.7f + 1.3f * float(K));
		DemoGlows.Add(Heat);

		FSunturnLightState Warm;
		Warm.Id = (K == 0) ? LightHeat : LightHeatMore + K;
		Warm.Pos = FSunturnVecS(Cx, Top - 4.0f, -0.2f);
		Warm.Color = FLinearColor(1.00f, 0.60f, 0.30f);
		Warm.IntensityCd = 14.0f + 2.5f * std::sin(SeamTime * 2.3f + 0.9f * float(K));
		Warm.RadiusM = 6.0f;
		Warm.SourceRadiusM = 0.8f;
		Warm.bShadows = false;
		Out.Lights.Add(Warm);
	}

	// ---- III: the echo - each unlit lamp in the colour of the hour it takes; blossom falls ----
	if (FeelChapter == 3 && FeelBellEchoTime > 0.0f && !bFinaleActive)
	{
		const float Since = BellEchoSeconds - FeelBellEchoTime;
		const float Env = SeamSmooth(Since / 0.6f) * SeamSmooth(FeelBellEchoTime / 1.6f);
		const float LampZ = FeelLab.strip().collision.plane_z + stdemo::zone2_z - 0.10f;
		const std::vector<st::StrikeLamp>& Lamps = FeelLab.world().lamps;
		for (int32 I = 0; I < int32(Lamps.size()) && I < 32; ++I)
		{
			const st::StrikeLamp& L = Lamps[std::size_t(I)];
			if (L.lokum || L.lit || L.takes_from_min < 0 || L.takes_to_min < 0)
			{
				continue;
			}
			const int32 Span = (L.takes_to_min - L.takes_from_min + 1440) % 1440;
			const int32 Mid = (L.takes_from_min + Span / 2) % 1440;
			// the ring travels outward from the bell at about 9 m/s
			const float Reach = FMath::Clamp((Since * 9.0f - FMath::Abs(L.flame.x - FeelBellEchoPos.X)) / 1.2f, 0.0f, 1.0f);
			if (Reach <= 0.0f)
			{
				continue;
			}
			FSunturnGlowState Halo;
			Halo.Id = GlowEchoBase + I;
			Halo.Pos = FSunturnVecS(L.flame.x, L.flame.y, LampZ);
			Halo.SizeX = 0.95f;
			Halo.SizeY = 0.95f;
			Halo.Color = SeamBandColor(Mid);
			Halo.Intensity = 3.2f * Env * Reach * (0.80f + 0.20f * std::sin(SeamTime * 5.0f + float(I)));
			DemoGlows.Add(Halo);
		}
		FSunturnMoteGroup& Petals = DemoMotes[1];
		Petals.Color = FLinearColor(1.00f, 0.42f, 0.62f);
		Petals.Intensity = 0.85f * Env;
		for (int32 I = 0; I < 72; ++I)
		{
			const float Fall = 0.75f + 0.45f * SeamHash(I, 11);                    // m/s
			const float Height = 7.0f;
			const float Y = CamY + 5.5f - std::fmod(Since * Fall + Height * SeamHash(I, 12), Height);
			const float X = CamX - 11.0f + 22.0f * SeamHash(I, 13) + 0.45f * std::sin(Since * (0.9f + SeamHash(I, 14)) + 6.2832f * SeamHash(I, 15));
			const float Z = FMath::Lerp(-1.2f, 3.2f, SeamHash(I, 16));
			Petals.Pos.Add(FSunturnVecS(X, Y, Z));
			Petals.Size.Add(0.030f + 0.022f * SeamHash(I, 17));
		}
	}

	// ---- IV: the golden bell - the street bell beside the house and a ring of gold over its roof ----
	if (FeelChapter == 4 && bPragueChimeDone && !bFinaleActive)
	{
		// each strike: a bright swell that settles into a steady glow
		float Swell = 0.0f;
		static const float StrikeAt[3] = { 0.5f, 1.7f, 2.9f };
		for (int32 S = 0; S < 3; ++S)
		{
			const float Dt = PragueChimeTime - StrikeAt[S];
			if (Dt >= 0.0f)
			{
				Swell = FMath::Max(Swell, std::exp(-Dt * 1.6f));
			}
		}
		const float Steady = SeamSmooth(PragueChimeTime / 3.0f);
		const float Breathe = 0.88f + 0.12f * std::sin(SeamTime * 2.2f);
		FSunturnGlowState Bell;
		Bell.Id = GlowPragueBell;
		Bell.Pos = FSunturnVecS(PragueBellX, PragueBellY, PragueBellZ);
		Bell.SizeX = 1.5f + 1.2f * Swell;
		Bell.SizeY = Bell.SizeX;
		Bell.Color = FLinearColor(1.00f, 0.60f, 0.10f);   // a deep gold: the pink evening washes a paler one to white
		Bell.Intensity = 4.2f * Steady * Breathe + 6.0f * Swell;
		DemoGlows.Add(Bell);

		// one golden ring per strike, opening outward from the bell
		for (int32 S = 0; S < 3; ++S)
		{
			const float RingT = PragueChimeTime - StrikeAt[S];
			if (RingT > 0.0f && RingT < 2.6f)
			{
				FSunturnGlowState Ring;
				Ring.Id = GlowPragueRingBase + S;
				Ring.Pos = FSunturnVecS(PragueBellX, PragueBellY, PragueBellZ - 0.05f);
				Ring.SizeX = 1.6f + RingT * 8.5f;
				Ring.SizeY = Ring.SizeX;
				Ring.Color = FLinearColor(1.00f, 0.68f, 0.18f);
				Ring.Intensity = 2.2f * (1.0f - RingT / 2.6f);
				DemoGlows.Add(Ring);
			}
		}

		FSunturnLightState Gold;
		Gold.Id = LightPrague;
		Gold.Pos = FSunturnVecS(PragueBellX + 0.4f, PragueBellY + 0.3f, PragueBellZ - 0.8f);
		Gold.Color = FLinearColor(1.00f, 0.76f, 0.34f);
		Gold.IntensityCd = 22.0f * Steady + 60.0f * Swell;
		Gold.RadiusM = 10.0f;
		Gold.SourceRadiusM = 0.5f;
		Gold.bShadows = false;
		Out.Lights.Add(Gold);

		// the clockmaker's house takes the gold on its face
		FSunturnLightState Facade;
		Facade.Id = LightPragueFacade;
		Facade.Pos = FSunturnVecS(PragueFacadeX, PragueFacadeY, PragueFacadeZ);
		Facade.Color = FLinearColor(1.00f, 0.78f, 0.40f);
		Facade.IntensityCd = 26.0f * Steady + 50.0f * Swell;
		Facade.RadiusM = 7.5f;
		Facade.SourceRadiusM = 1.2f;
		Facade.bShadows = false;
		Out.Lights.Add(Facade);
	}

	// ---- V: the aurora - from Signe's lamp up into the sky, bending west toward Saatli ----
	if (FeelChapter == 5 && bAuroraOn && AuroraLampIdx >= 0 && AuroraLampIdx < int32(FeelLab.world().lamps.size()) && !bFinaleActive)
	{
		const st::StrikeLamp& L = FeelLab.world().lamps[std::size_t(AuroraLampIdx)];
		const float BaseX = L.flame.x;
		const float BaseY = L.flame.y;
		const float Rise = SeamSmooth(AuroraTime / 3.5f);
		// three bands of the curtain, a little apart in height and depth, all bending west toward Saatli
		for (int32 Band = 0; Band < AuroraBands; ++Band)
		{
			const float Lift = 0.9f * float(Band);
			const float Deep = 1.6f * float(Band);
			const float Spread = 1.0f + 0.18f * float(Band);
			auto At = [BaseX, BaseY, Lift, Deep, Spread](float U, float& X, float& Y, float& Z)
			{
				X = BaseX - 15.0f * Spread * std::pow(U, 1.6f);
				Y = BaseY + 0.4f + Lift * U + 7.8f * (1.0f - (1.0f - U) * (1.0f - U));
				Z = 0.5f + Deep * U + 13.0f * U;
			};
			for (int32 S = 0; S < AuroraSegments; ++S)
			{
				const float U0 = float(S) / float(AuroraSegments);
				const float U1 = float(S + 1) / float(AuroraSegments);
				if (U0 > Rise)
				{
					break;
				}
				float X0, Y0, Z0, X1, Y1, Z1;
				At(U0, X0, Y0, Z0);
				At(U1, X1, Y1, Z1);
				const float Dx = X1 - X0;
				const float Dy = Y1 - Y0;
				const float Wave = 0.66f + 0.34f * std::sin(SeamTime * (1.6f + 0.3f * float(Band)) - U0 * 9.0f + 1.9f * float(Band));
				const float Tip = SeamSmooth((Rise - U0) * 6.0f);
				FSunturnGlowState Seg;
				Seg.Id = GlowAuroraBase + Band * AuroraSegments + S;
				Seg.Pos = FSunturnVecS(0.5f * (X0 + X1), 0.5f * (Y0 + Y1), 0.5f * (Z0 + Z1));
				Seg.SizeX = 1.5f * std::sqrt(Dx * Dx + Dy * Dy) + 0.5f;
				Seg.SizeY = FMath::Lerp(1.0f, 6.5f, U0) * (Band == 0 ? 1.0f : 0.7f);
				Seg.AngleDeg = std::atan2(Dy, Dx) * 57.29578f;
				// saturated green low, violet high: the teal northern sky must not swallow it
				Seg.Color = FLinearColor(FMath::Lerp(0.08f, 0.70f, U0), FMath::Lerp(1.00f, 0.26f, U0), FMath::Lerp(0.40f, 1.00f, U0));
				Seg.Intensity = (Band == 0 ? 5.0f : 3.2f) * Wave * Tip;
				DemoGlows.Add(Seg);
			}
		}
		FSunturnGlowState Shaft;
		Shaft.Id = GlowAuroraShaft;
		Shaft.Pos = FSunturnVecS(BaseX, BaseY + 4.0f, 0.45f);
		Shaft.SizeX = 1.0f;
		Shaft.SizeY = 8.5f;
		Shaft.Color = FLinearColor(0.20f, 1.00f, 0.58f);
		Shaft.Intensity = 3.4f * Rise * (0.85f + 0.15f * std::sin(SeamTime * 2.6f));
		DemoGlows.Add(Shaft);

		FSunturnLightState Green;
		Green.Id = LightAurora;
		Green.Pos = FSunturnVecS(BaseX - 1.0f, BaseY + 2.5f, -0.6f);
		Green.Color = FLinearColor(0.40f, 1.00f, 0.74f);
		Green.IntensityCd = 26.0f * Rise;
		Green.RadiusM = 14.0f;
		Green.SourceRadiusM = 1.0f;
		Green.bShadows = false;
		Out.Lights.Add(Green);

		// the sky takes a little of the green
		Out.Sky.SkyLightTint = FMath::Lerp(Out.Sky.SkyLightTint, FLinearColor(0.62f, 1.00f, 0.86f), 0.22f * Rise);
		Out.Sky.ExposureBiasEv += 0.12f * Rise;
	}
}
