// SunturnProbe.h - the TEMPORARY driver that stands in for the portable core.
//
// It reads Content/Sunturn/Data/probe.json (a small scene description, proving that plain files
// load from the content folder), simulates a tiny walk + time-of-day scene and produces the
// same kind of per-frame state (FSunturnFrame) that the core's FrameView will provide later:
// static placements, moving props, local lights, sky, camera, ambience and a UI draw list.
//
// When the core arrives, the director stops calling this class; nothing else changes.
// Plain C++ class (holds no UObjects); the director owns it by value.
#pragma once

#include "CoreMinimal.h"

#include "Shell/SunturnFrame.h"
#include "Shell/Demo/st_demo.h"   // the light maquette's portable logic (no Unreal headers)

class FSunturnDiagnostics;
class USunturnAssetLibrary;

// What the probe's UI needs to know about the rest of the shell.
struct FSunturnProbeUiInfo
{
	bool bDataDirMissing = false;      // Content/Sunturn/Data does not exist
	bool bImportNotRun = false;        // gen_manifest.json missing or invalid
	TArray<FString> MissingCalibration;  // calibration asset ids shown as placeholders
	FString QualityText;
	bool bSafeMode = false;
	TArray<FString> NoticeLines;       // short-lived message (F9: where the files were written)
};

// ---- the light maquette (probe_demo.json, "demo": "hour_garden"): what the director draws besides
// the frame. A glow is a camera-facing quad with the glow material (bright tint without it); motes
// are drawn as one instanced group per hour band. ----
struct FSunturnGlowState
{
	int32 Id = 0;
	FSunturnVecS Pos;              // centre of the quad
	float SizeX = 0.1f;            // metres
	float SizeY = 0.1f;
	FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f);   // linear
	float Intensity = 0.0f;        // emissive level; 0 hides it
};

struct FSunturnMoteGroup
{
	FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f);
	float Intensity = 0.0f;
	TArray<FSunturnVecS> Pos;      // centres
	TArray<float> Size;            // diameters, metres
};

// One engine-shape part of a look (probe_demo.json "looks" / "actors").
struct FSunturnDemoPart
{
	FString AssetId;
	FSunturnVecS Pos;              // the shape's base point (the shell lifts centred shapes itself)
	FSunturnVecS Scale = FSunturnVecS(1.0f, 1.0f, 1.0f);
	float YawDeg = 0.0f;
	float PitchDeg = 0.0f;
	float RollDeg = 0.0f;
	FString TintHex;
	uint8 Grow = 0;                // 0 scale with the weight, 1 hang from the top, 2 glow quad
	bool bKneel = false;           // Lale's body parts lower while she kneels
	bool bShadows = true;
};

class FSunturnProbe
{
public:
	FSunturnProbe();

	// Reads <DataDir>/<FileStem>.json, normally probe.json (-SunturnProbeFile= picks another);
	// falls back to a small built-in scene if it is missing or broken.
	// Returns true if the file was read. Bumps the static revision (statics get rebuilt).
	bool Load(const FString& DataDir, const FString& FileStem, FSunturnDiagnostics& Diag);

	// Tells the asset library how big the calibration stand-ins must be.
	void RegisterPlaceholders(USunturnAssetLibrary& Library) const;

	// -SunturnHour=<h> on the command line.
	void SetHour(float NewHour);
	float GetHour() const { return Hour; }
	FString GetStatus() const { return Status; }
	const TArray<FString>& GetCalibrationIds() const { return CalibrationIds; }

	// One simulation step + fills Out (everything except Out.Ui).
	void Update(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out);

	// Appends the probe's UI (title card, glyph test, hour dial, colour bars, help, notes).
	void BuildUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const;

	// Sound ids for UI feedback (may be empty).
	const FString& GetUiSelectSound() const { return UiSelectSound; }

	// ---- the light maquette (SunturnProbeDemo.cpp) ----
	// -SunturnDemo: run the demo even if the probe file does not declare it.
	void SetForceDemo(bool bForce) { bForceDemo = bForce; }
	// -SunturnDemoState=<name>: start (and restart on F5) in an authored state. False: unknown name.
	bool SetDemoState(const FString& Name);
	bool IsDemo() const { return bDemo; }
	const TArray<FSunturnGlowState>& GetDemoGlows() const { return DemoGlows; }
	const TArray<FSunturnMoteGroup>& GetDemoMotes() const { return DemoMotes; }

	// q = yaw * pitch * roll in scene space (degrees; TECH_SPEC 3).
	static FSunturnQuatS MakeRotation(float YawDeg, float PitchDeg, float RollDeg);

private:
	void UseBuiltInScene();
	void SetDefaultTexts();
	void LoadDemo(const st::json::Value* Root, FSunturnDiagnostics& Diag);
	void UpdateDemo(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out);
	void BuildDemoUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const;
	void AddHourDial(TArray<FSunturnUiCmd>& Ui, float DialHour) const;
	void AddDemoPart(const FSunturnDemoPart& Part, int32 Id, const FSunturnVecS& Origin, float PartFacing, float Weight,
		float Kneel, TArray<FSunturnDynamicState>& Out) const;

	// ---- scene description (from probe.json) ----
	TArray<FSunturnPlacement> Statics;
	uint32 StaticRevision = 0;
	TArray<FString> CalibrationIds;
	FString BoardAsset;
	FSunturnXformS BoardXform;
	bool bHasBoard = false;
	TMap<FString, FSunturnVecS> PlaceholderSizes;
	float LanternX = 6.0f;
	float LanternZ = 0.9f;
	float LanternCd = 20.0f;
	float LokumCd = 12.0f;
	FString AmbienceDay;
	FString AmbienceNight;
	FString UiSelectSound;
	FString Status;

	// ---- texts (UTF-8 from probe.json; Turkish first, then English) ----
	FString TextTitle;
	FString TextGlyphs;
	FString TextHandLine;
	TArray<FString> TextHelp;
	TArray<FString> TextImportMissing;
	TArray<FString> TextCalibrationMissing;
	TArray<FString> TextDataMissing;

	// ---- simulation state ----
	float Hour = 6.5f;
	bool bHourInitialized = false;
	float LaleX = -3.0f;
	float LaleVelocity = 0.0f;
	float Facing = 1.0f;
	float WalkPhase = 0.0f;
	float LokumX = -4.2f;
	float CameraX = 0.0f;              // starts on the calibration framing (see Update)
	bool bHasMoved = false;            // false until the first walk input
	float CameraVelocity = 0.0f;
	float LookAhead = 0.0f;
	float Lamp = 0.0f;
	float Daylight = 1.0f;
	float TimeSeconds = 0.0f;
	uint32 AppliedStaticRevision = 0xFFFFFFFFu;

	// ---- the light maquette ----
	bool bDemo = false;
	bool bDemoTurnLogged = false;   // the last sky-turn state written to the log (see UpdateDemo)
	bool bForceDemo = false;
	FString DemoState;                       // the authored state to start in (empty: "start")
	stdemo::Game DemoGame;
	TArray<FSunturnGlowState> DemoGlows;
	TArray<FSunturnMoteGroup> DemoMotes;
	TArray<TArray<FSunturnDemoPart>> DemoLooks;   // [kind * 4 + state]
	TArray<FSunturnDemoPart> DemoLale;
	TArray<FSunturnDemoPart> DemoLokum;
	TArray<FSunturnDemoPart> DemoTaper;
	float GlassLokum = 0.24f;
	float GlassTaper = 0.14f;
	float GlassLamp = 0.44f;
	float GlowWindowScale = 1.0f;
	float GlowGlassScale = 1.0f;
	float GlowMoteScale = 1.0f;
	float ExposureDayEv = 0.0f;
	float ExposureNightEv = 0.0f;
	FString DemoTitle;
	TArray<FString> DemoHelp;
	TArray<FString> DemoGuide;
	TArray<FString> DemoGuideEn;
	TMap<FString, FString> DemoPrompts;
	FString DemoClosing;
	FString DemoClosingEn;
};
