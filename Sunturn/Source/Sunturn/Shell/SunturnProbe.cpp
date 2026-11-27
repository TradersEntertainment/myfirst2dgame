// SunturnProbe.cpp - loading probe.json and the per-frame simulation. UI: SunturnProbeUi.cpp.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnProbeSky.h"
#include "Shell/SunturnSpace.h"

#include <cmath>

namespace
{
	// Deterministic pseudo-random number in [0, 1) from two integers (no global random state).
	float Hash01(uint32 A, uint32 B)
	{
		uint32 X = A * 747796405u + B * 2891336453u + 0x9E3779B9u;
		X ^= X >> 16;
		X *= 0x7FEB352Du;
		X ^= X >> 15;
		X *= 0x846CA68Bu;
		X ^= X >> 16;
		return float(X & 0x00FFFFFFu) / 16777216.0f;
	}

	bool ReadPlacement(const TSharedPtr<FJsonObject>& Obj, FSunturnPlacement& Out)
	{
		Out = FSunturnPlacement();
		Out.AssetId = SunturnFiles::GetString(Obj, TEXT("asset"), FString());
		if (Out.AssetId.IsEmpty())
		{
			return false;
		}
		FSunturnVecS Pos;
		SunturnFiles::GetVec3(Obj, TEXT("pos"), Pos);
		FSunturnVecS Scale(1.0f, 1.0f, 1.0f);
		SunturnFiles::GetVec3(Obj, TEXT("scale"), Scale);
		Out.Xform.Pos = Pos;
		Out.Xform.Rot = SunturnSpace::YawQuat(SunturnFiles::GetNumber(Obj, TEXT("yaw"), 0.0f));
		Out.Xform.Scale = Scale;
		Out.TintHex = SunturnFiles::GetString(Obj, TEXT("tint"), FString());
		Out.bCastShadows = SunturnFiles::GetBool(Obj, TEXT("shadows"), true);
		return true;
	}

	// Calls ReadPlacement for every object in an array field.
	void ReadPlacementArray(const TSharedPtr<FJsonObject>& Root, const TCHAR* Field, TArray<FSunturnPlacement>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (!Root.IsValid() || !Root->TryGetArrayField(Field, Items) || Items == nullptr)
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Item : *Items)
		{
			const TSharedPtr<FJsonObject>* Obj = nullptr;
			if (Item.IsValid() && Item->TryGetObject(Obj) && Obj != nullptr)
			{
				FSunturnPlacement Placement;
				if (ReadPlacement(*Obj, Placement))
				{
					Out.Add(Placement);
				}
			}
		}
	}

	// "rows": a line of similar shapes along X at one depth (with a little deterministic variety).
	// "jitter" 0 gives an exact grid, so two rows can be stacked (house + roof, trunk + crown).
	void ExpandRows(const TSharedPtr<FJsonObject>& Root, TArray<FSunturnPlacement>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!Root.IsValid() || !Root->TryGetArrayField(TEXT("rows"), Rows) || Rows == nullptr)
		{
			return;
		}
		uint32 RowIndex = 0;
		for (const TSharedPtr<FJsonValue>& Item : *Rows)
		{
			++RowIndex;
			const TSharedPtr<FJsonObject>* RowObj = nullptr;
			if (!Item.IsValid() || !Item->TryGetObject(RowObj) || RowObj == nullptr)
			{
				continue;
			}
			const TSharedPtr<FJsonObject>& Row = *RowObj;
			const FString Asset = SunturnFiles::GetString(Row, TEXT("asset"), FString());
			const float X0 = SunturnFiles::GetNumber(Row, TEXT("x0"), -30.0f);
			const float X1 = SunturnFiles::GetNumber(Row, TEXT("x1"), 30.0f);
			const float Step = SunturnFiles::GetNumber(Row, TEXT("step"), 5.0f);
			const float Y = SunturnFiles::GetNumber(Row, TEXT("y"), 0.0f);
			const float Z = SunturnFiles::GetNumber(Row, TEXT("z"), 10.0f);
			const float Jitter = FMath::Clamp(SunturnFiles::GetNumber(Row, TEXT("jitter"), 0.2f), 0.0f, 0.9f);
			const float YawJitter = SunturnFiles::GetNumber(Row, TEXT("yaw_jitter"), 20.0f);
			FSunturnVecS Scale(1.0f, 1.0f, 1.0f);
			SunturnFiles::GetVec3(Row, TEXT("scale"), Scale);
			const FString Tint = SunturnFiles::GetString(Row, TEXT("tint"), FString());
			const bool bShadows = SunturnFiles::GetBool(Row, TEXT("shadows"), true);
			if (Asset.IsEmpty() || Step <= 0.01f)
			{
				continue;
			}
			for (int32 I = 0; I < 400; ++I)
			{
				const float BaseX = X0 + Step * float(I);
				if (BaseX > X1)
				{
					break;
				}
				const float R1 = Hash01(RowIndex, uint32(I) * 3u + 0u);
				const float R2 = Hash01(RowIndex, uint32(I) * 3u + 1u);
				const float R3 = Hash01(RowIndex, uint32(I) * 3u + 2u);
				const float Size = 1.0f + Jitter * (2.0f * R1 - 1.0f);
				FSunturnPlacement Placement;
				Placement.AssetId = Asset;
				Placement.Xform.Pos = FSunturnVecS(BaseX + Step * 0.6f * Jitter * (R2 - 0.5f), Y, Z + Step * 0.4f * Jitter * (R3 - 0.5f));
				Placement.Xform.Rot = SunturnSpace::YawQuat(YawJitter * (2.0f * R3 - 1.0f));
				Placement.Xform.Scale = FSunturnVecS(Scale.X * Size, Scale.Y * Size, Scale.Z * Size);
				Placement.TintHex = Tint;
				Placement.bCastShadows = bShadows;
				Out.Add(Placement);
			}
		}
	}

	float MoveToward(float Current, float Target, float MaxStep)
	{
		if (Current < Target)
		{
			return FMath::Min(Current + MaxStep, Target);
		}
		return FMath::Max(Current - MaxStep, Target);
	}

	FSunturnXformS MakeXform(float X, float Y, float Z, const FSunturnVecS& Scale)
	{
		FSunturnXformS Result;
		Result.Pos = FSunturnVecS(X, Y, Z);
		Result.Scale = Scale;
		return Result;
	}

	void AddProp(TArray<FSunturnDynamicState>& Out, int32 Id, const TCHAR* Asset, const FSunturnXformS& Xform,
		const TCHAR* Tint, bool bShadows)
	{
		FSunturnDynamicState State;
		State.Id = Id;
		State.AssetId = Asset;
		State.Xform = Xform;
		State.TintHex = Tint;
		State.bCastShadows = bShadows;
		Out.Add(State);
	}
}

FSunturnProbe::FSunturnProbe()
{
	SetDefaultTexts();
}

void FSunturnProbe::SetDefaultTexts()
{
	// Non-ASCII letters are written as \u escapes so this file stays plain ASCII: the compiler
	// then produces the right characters whatever code page Windows uses.
	TextTitle = TEXT("SUNTURN \u00B7 G\u00DCND\u00D6ND\u00DC");
	TextGlyphs = TEXT("\u011F \u00FC \u015F \u0131 \u00F6 \u00E7 \u0130 \u011E \u00DC \u015E \u00D6 \u00C7 \u00E2 \u00EE \u00FB \u00B7 \u2014 \u2026");
	TextHandLine = TEXT("Dedem kasaban\u0131n saatini kurard\u0131.");
	TextHelp.Reset();
	TextHelp.Add(TEXT("A / D: y\u00FCr\u00FC \u00B7 Shift: acele et"));
	TextHelp.Add(TEXT("Tab + A / D, fare tekeri, LB / RB: saati \u00E7evir"));
	TextHelp.Add(TEXT("F1 bilgi \u00B7 F2 kalite \u00B7 F5 verileri yeniden y\u00FCkle \u00B7 F9 rapor yaz"));
	TextHelp.Add(TEXT("Walk A/D \u00B7 hurry Shift \u00B7 turn time Tab+A/D, wheel, LB/RB \u00B7 F1 info \u00B7 F2 quality \u00B7 F5 reload \u00B7 F9 report"));
	TextImportMissing.Reset();
	TextImportMissing.Add(TEXT("Varl\u0131klar hen\u00FCz i\u00E7e aktar\u0131lmad\u0131. Unreal Editor'\u00FC a\u00E7\u0131n ve Python kurulumunun bitmesini bekleyin."));
	TextImportMissing.Add(TEXT("G\u00FCnl\u00FCk: Saved/Logs/SunturnSetup.log \u2014 \u015Fimdilik pembe yer tutucu kutular g\u00F6steriliyor."));
	TextImportMissing.Add(TEXT("Assets have not been imported yet. Open the Unreal Editor and wait for the Python setup to finish."));
	TextImportMissing.Add(TEXT("Log: Saved/Logs/SunturnSetup.log \u2014 pink placeholder boxes are shown for now."));
	TextCalibrationMissing.Reset();
	TextCalibrationMissing.Add(TEXT("Kalibrasyon varl\u0131klar\u0131 eksik (pembe kutular):"));
	TextCalibrationMissing.Add(TEXT("Calibration assets missing (pink boxes):"));
	TextDataMissing.Reset();
	TextDataMissing.Add(TEXT("Veri klas\u00F6r\u00FC bulunamad\u0131: Content/Sunturn/Data"));
	TextDataMissing.Add(TEXT("Proje eksik kopyalanm\u0131\u015F olabilir. Depoyu yeniden indirin."));
	TextDataMissing.Add(TEXT("Data folder not found: Content/Sunturn/Data"));
	TextDataMissing.Add(TEXT("The project may be incomplete. Download the repository again."));
}

void FSunturnProbe::UseBuiltInScene()
{
	// Minimal scene used when probe.json is missing or broken: ground, path, calibration set.
	FSunturnPlacement Ground;
	Ground.AssetId = TEXT("shape_plane");
	Ground.Xform.Pos = FSunturnVecS(0.0f, 0.0f, 200.0f);
	Ground.Xform.Scale = FSunturnVecS(800.0f, 1.0f, 460.0f);
	Ground.TintHex = TEXT("#7A8A55");
	Ground.bCastShadows = false;
	Statics.Add(Ground);

	FSunturnPlacement Path;
	Path.AssetId = TEXT("shape_cube");
	Path.Xform.Pos = FSunturnVecS(0.0f, 0.0f, 0.0f);
	Path.Xform.Scale = FSunturnVecS(120.0f, 0.02f, 1.6f);
	Path.TintHex = TEXT("#C9A97A");
	Path.bCastShadows = false;
	Statics.Add(Path);

	FSunturnPlacement Axes;
	Axes.AssetId = TEXT("cal_axes");
	Axes.Xform.Pos = FSunturnVecS(-2.5f, 0.0f, 0.0f);
	Statics.Add(Axes);

	const float Depths[5] = {-3.0f, 0.0f, 4.0f, 12.0f, 40.0f};
	for (int32 I = 0; I < 5; ++I)
	{
		FSunturnPlacement Cube;
		Cube.AssetId = TEXT("cal_cube");
		Cube.Xform.Pos = FSunturnVecS(2.5f, 0.0f, Depths[I]);
		Statics.Add(Cube);
	}

	BoardAsset = TEXT("cal_board");
	BoardXform = FSunturnXformS();
	BoardXform.Pos = FSunturnVecS(0.0f, 0.0f, 3.0f);
	bHasBoard = true;

	PlaceholderSizes.Add(TEXT("cal_board"), FSunturnVecS(2.0f, 2.09f, 0.4f));
	PlaceholderSizes.Add(TEXT("cal_axes"), FSunturnVecS(1.05f, 1.05f, 1.05f));
	PlaceholderSizes.Add(TEXT("cal_cube"), FSunturnVecS(0.5f, 0.5f, 0.5f));
	CalibrationIds.Add(TEXT("cal_board"));
	CalibrationIds.Add(TEXT("cal_axes"));
	CalibrationIds.Add(TEXT("cal_cube"));
}

bool FSunturnProbe::Load(const FString& DataDir, FSunturnDiagnostics& Diag)
{
	++StaticRevision;
	Statics.Reset();
	CalibrationIds.Reset();
	PlaceholderSizes.Empty();
	bHasBoard = false;
	SetDefaultTexts();

	const FString ProbePath = DataDir / TEXT("probe.json");
	TSharedPtr<FJsonObject> Root;
	FString Error;
	if (!SunturnFiles::LoadJsonObject(ProbePath, Root, Error))
	{
		Diag.Warn(FString::Printf(TEXT("probe.json %s - using the small built-in scene"), *Error));
		UseBuiltInScene();
		Status = FString::Printf(TEXT("probe.json %s (built-in scene)"), *Error);
		return false;
	}

	// ---- texts ----
	const TSharedPtr<FJsonObject>* Texts = nullptr;
	if (Root->TryGetObjectField(TEXT("texts"), Texts) && Texts != nullptr && Texts->IsValid())
	{
		TextTitle = SunturnFiles::GetString(*Texts, TEXT("title"), TextTitle);
		TextGlyphs = SunturnFiles::GetString(*Texts, TEXT("glyphs"), TextGlyphs);
		TextHandLine = SunturnFiles::GetString(*Texts, TEXT("hand_line"), TextHandLine);
		TArray<FString> Lines;
		SunturnFiles::GetStringArray(*Texts, TEXT("help"), Lines);
		if (Lines.Num() > 0) { TextHelp = Lines; }
		SunturnFiles::GetStringArray(*Texts, TEXT("import_missing"), Lines);
		if (Lines.Num() > 0) { TextImportMissing = Lines; }
		SunturnFiles::GetStringArray(*Texts, TEXT("calibration_missing"), Lines);
		if (Lines.Num() > 0) { TextCalibrationMissing = Lines; }
	}

	// ---- placeholder sizes: "placeholders": { "cal_board": [2, 2.09, 0.4] } ----
	const TSharedPtr<FJsonObject>* Sizes = nullptr;
	if (Root->TryGetObjectField(TEXT("placeholders"), Sizes) && Sizes != nullptr && Sizes->IsValid())
	{
		for (const auto& Pair : (*Sizes)->Values)
		{
			FSunturnVecS Size;
			if (SunturnFiles::GetVec3(*Sizes, *Pair.Key, Size))
			{
				PlaceholderSizes.Add(Pair.Key, Size);
			}
		}
	}

	// ---- statics and rows ----
	ReadPlacementArray(Root, TEXT("statics"), Statics);
	ExpandRows(Root, Statics);
	for (const FSunturnPlacement& Placement : Statics)
	{
		if (Placement.AssetId.StartsWith(TEXT("cal_")) && !CalibrationIds.Contains(Placement.AssetId))
		{
			CalibrationIds.Add(Placement.AssetId);
		}
	}

	// ---- the calibration board is a moving prop (to test emissive control) ----
	const TSharedPtr<FJsonObject>* Board = nullptr;
	if (Root->TryGetObjectField(TEXT("board"), Board) && Board != nullptr && Board->IsValid())
	{
		FSunturnPlacement BoardPlacement;
		if (ReadPlacement(*Board, BoardPlacement))
		{
			BoardAsset = BoardPlacement.AssetId;
			BoardXform = BoardPlacement.Xform;
			bHasBoard = true;
			if (!CalibrationIds.Contains(BoardAsset))
			{
				CalibrationIds.Add(BoardAsset);
			}
		}
	}

	// ---- lights, sounds, start hour ----
	const TSharedPtr<FJsonObject>* Lantern = nullptr;
	if (Root->TryGetObjectField(TEXT("lantern"), Lantern) && Lantern != nullptr && Lantern->IsValid())
	{
		LanternX = SunturnFiles::GetNumber(*Lantern, TEXT("x"), LanternX);
		LanternZ = SunturnFiles::GetNumber(*Lantern, TEXT("z"), LanternZ);
		LanternCd = SunturnFiles::GetNumber(*Lantern, TEXT("cd"), LanternCd);
	}
	LokumCd = SunturnFiles::GetNumber(Root, TEXT("lokum_light_cd"), LokumCd);
	const TSharedPtr<FJsonObject>* Ambience = nullptr;
	if (Root->TryGetObjectField(TEXT("ambience"), Ambience) && Ambience != nullptr && Ambience->IsValid())
	{
		AmbienceDay = SunturnFiles::GetString(*Ambience, TEXT("day"), FString());
		AmbienceNight = SunturnFiles::GetString(*Ambience, TEXT("night"), FString());
	}
	const TSharedPtr<FJsonObject>* UiSounds = nullptr;
	if (Root->TryGetObjectField(TEXT("ui_sounds"), UiSounds) && UiSounds != nullptr && UiSounds->IsValid())
	{
		UiSelectSound = SunturnFiles::GetString(*UiSounds, TEXT("select"), FString());
	}
	// The start hour applies only once (F5 keeps the current hour; -SunturnHour= wins).
	double StartHour = 0.0;
	if (!bHourInitialized && Root->TryGetNumberField(TEXT("start_hour"), StartHour))
	{
		SetHour(static_cast<float>(StartHour));
	}

	Status = FString::Printf(TEXT("probe.json: %d static placements, %d calibration ids"), Statics.Num(), CalibrationIds.Num());
	Diag.Info(Status);
	return true;
}

void FSunturnProbe::RegisterPlaceholders(USunturnAssetLibrary& Library) const
{
	for (const auto& Pair : PlaceholderSizes)
	{
		Library.SetPlaceholderSize(Pair.Key, Pair.Value);
	}
}

void FSunturnProbe::SetHour(float NewHour)
{
	float H = std::fmod(NewHour, 24.0f);
	if (H < 0.0f)
	{
		H += 24.0f;
	}
	Hour = H;
	bHourInitialized = true;
}

void FSunturnProbe::Update(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out)
{
	const float Dt = FMath::Clamp(DeltaSeconds, 0.0f, 0.1f);
	TimeSeconds += Dt;

	// ---- time of day: Tab + A/D, LB/RB (2 hours per second) or mouse wheel (15 min a notch) ----
	float NewHour = Hour + Input.TurnAxis * 2.0f * Dt + Input.TurnNotches * 0.25f;
	NewHour = std::fmod(NewHour, 24.0f);
	if (NewHour < 0.0f)
	{
		NewHour += 24.0f;
	}
	Hour = NewHour;

	// ---- Lale walks along X (not while the astrolabe is raised) ----
	const float Move = Input.bAstrolabe ? 0.0f : Input.MoveX;
	const float MaxSpeed = Input.bHurry ? 4.6f : 2.4f;   // GAME_BIBLE: walk 2.4 m/s, hurry 4.6 m/s
	LaleVelocity = MoveToward(LaleVelocity, Move * MaxSpeed, 12.0f * Dt);
	LaleX += LaleVelocity * Dt;
	if (LaleX < -45.0f || LaleX > 45.0f)
	{
		LaleX = FMath::Clamp(LaleX, -45.0f, 45.0f);
		LaleVelocity = 0.0f;
	}
	if (FMath::Abs(Move) > 0.1f)
	{
		Facing = (Move > 0.0f) ? 1.0f : -1.0f;
	}
	WalkPhase += FMath::Abs(LaleVelocity) * Dt * 1.6f;
	const float Bob = 0.035f * FMath::Abs(std::sin(WalkPhase * 3.14159265f)) * FMath::Min(1.0f, FMath::Abs(LaleVelocity) / 2.4f);

	// ---- Lokum follows with lag (he is slow) ----
	const float LokumTarget = LaleX - Facing * 1.1f;
	LokumX += FMath::Clamp((LokumTarget - LokumX) * 1.5f, -1.8f, 1.8f) * Dt;

	// ---- camera: critically damped follow with look-ahead (TECH_SPEC 8) ----
	LookAhead = MoveToward(LookAhead, Facing * 1.4f, 1.5f * Dt);
	const float CameraTarget = LaleX + LookAhead;
	const float Omega = 2.5f;
	const int32 Substeps = 4;
	const float SubDt = Dt / float(Substeps);
	for (int32 Step = 0; Step < Substeps; ++Step)
	{
		const float Accel = Omega * Omega * (CameraTarget - CameraX) - 2.0f * Omega * CameraVelocity;
		CameraVelocity += Accel * SubDt;
		CameraX += CameraVelocity * SubDt;
	}

	// ---- sky ----
	SunturnProbeSky::Evaluate(Hour, Out.Sky, Lamp, Daylight);

	// ---- camera state: 16 m from the play plane, 2.6 m high, looking 1.6 m above the path ----
	Out.Camera.Pos = FSunturnVecS(CameraX, 2.6f, -16.0f);
	Out.Camera.Target = FSunturnVecS(CameraX, 1.6f, 0.0f);
	Out.Camera.FovVDeg = 24.7f;
	Out.Camera.FocusDistanceM = std::sqrt(16.0f * 16.0f + 1.0f * 1.0f);
	Out.Camera.ApertureFstop = 2.8f;
	Out.Camera.SensorWidthMm = 64.0f;

	// ---- statics: only handed over when they changed ----
	if (AppliedStaticRevision != StaticRevision)
	{
		Out.Statics = Statics;
		Out.StaticRevision = StaticRevision;
		AppliedStaticRevision = StaticRevision;
	}

	// ---- moving props (stand-ins built from engine shapes) ----
	Out.Dynamics.Reset();
	// Lale, 1.25 m: indigo body, olive head, straw hat with a marigold band.
	AddProp(Out.Dynamics, 1, TEXT("shape_cylinder"), MakeXform(LaleX, Bob, 0.0f, FSunturnVecS(0.46f, 0.80f, 0.36f)), TEXT("#283C78"), true);
	AddProp(Out.Dynamics, 2, TEXT("shape_sphere"), MakeXform(LaleX, 0.78f + Bob, 0.0f, FSunturnVecS(0.40f, 0.40f, 0.40f)), TEXT("#B98A63"), true);
	AddProp(Out.Dynamics, 3, TEXT("shape_cylinder"), MakeXform(LaleX, 1.16f + Bob, 0.0f, FSunturnVecS(0.74f, 0.05f, 0.74f)), TEXT("#D9B66A"), true);
	AddProp(Out.Dynamics, 8, TEXT("shape_cylinder"), MakeXform(LaleX, 1.10f + Bob, 0.0f, FSunturnVecS(0.44f, 0.06f, 0.44f)), TEXT("#E0A040"), true);
	// Lokum, 0.38 m tortoise with his candle lantern.
	AddProp(Out.Dynamics, 4, TEXT("shape_sphere"), MakeXform(LokumX, 0.0f, 0.35f, FSunturnVecS(0.38f, 0.20f, 0.30f)), TEXT("#8C7A3C"), true);
	AddProp(Out.Dynamics, 7, TEXT("shape_cube"), MakeXform(LokumX, 0.19f, 0.35f, FSunturnVecS(0.07f, 0.10f, 0.07f)), TEXT("#F2D27A"), false);
	// Lantern post.
	AddProp(Out.Dynamics, 5, TEXT("shape_cylinder"), MakeXform(LanternX, 0.0f, LanternZ, FSunturnVecS(0.12f, 2.2f, 0.12f)), TEXT("#3A3026"), true);
	AddProp(Out.Dynamics, 6, TEXT("shape_cube"), MakeXform(LanternX, 2.2f, LanternZ, FSunturnVecS(0.24f, 0.30f, 0.24f)), TEXT("#F5E3B0"), false);
	// Calibration board: its emit_test patch brightens at night (tests emissive control).
	if (bHasBoard)
	{
		FSunturnDynamicState Board;
		Board.Id = 10;
		Board.AssetId = BoardAsset;
		Board.Xform = BoardXform;
		Board.Emissive = 0.3f + 0.7f * Lamp;
		Out.Dynamics.Add(Board);
	}

	// ---- local lights (candela) ----
	Out.Lights.Reset();
	FSunturnLightState Candle;
	Candle.Id = 1;
	Candle.Pos = FSunturnVecS(LokumX, 0.42f, 0.35f);
	Candle.Color = FLinearColor(1.0f, 0.62f, 0.32f);
	Candle.IntensityCd = LokumCd * (0.92f + 0.08f * std::sin(TimeSeconds * 13.0f) * std::sin(TimeSeconds * 7.3f));
	Candle.RadiusM = 6.0f;
	Candle.SourceRadiusM = 0.02f;
	Candle.bShadows = true;
	Out.Lights.Add(Candle);

	FSunturnLightState LanternLight;
	LanternLight.Id = 2;
	LanternLight.Pos = FSunturnVecS(LanternX, 2.1f, LanternZ);
	LanternLight.Color = FLinearColor(1.0f, 0.7f, 0.42f);
	LanternLight.IntensityCd = LanternCd * Lamp;   // fades in at dusk, out at dawn
	LanternLight.RadiusM = 10.0f;
	LanternLight.SourceRadiusM = 0.05f;
	LanternLight.bShadows = true;
	Out.Lights.Add(LanternLight);

	// ---- ambience beds follow the daylight ----
	Out.Ambience.Reset();
	if (!AmbienceDay.IsEmpty())
	{
		FSunturnAmbience Bed;
		Bed.SoundId = AmbienceDay;
		Bed.Gain = 0.6f * Daylight;
		Out.Ambience.Add(Bed);
	}
	if (!AmbienceNight.IsEmpty())
	{
		FSunturnAmbience Bed;
		Bed.SoundId = AmbienceNight;
		Bed.Gain = 0.6f * (1.0f - Daylight);
		Out.Ambience.Add(Bed);
	}
}
