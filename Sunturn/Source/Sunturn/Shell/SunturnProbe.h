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
#include "Shell/Demo/st_demo_replay.h"   // its replay records (no Unreal headers)
#include "Shell/Demo/st_feel_lab.h"      // the feel lab strip, phase A (no Unreal headers)
#include "Shell/Demo/st_lab_wear.h"      // body stage 2: which figure the lab wears (no Unreal headers)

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
	// Stage 2 (the kit brief): degrees in the play plane, counter-clockwise from +X; non-zero turns the quad so its
	// SizeX runs along that angle (a spark's streak). 0: the quad faces the camera unturned, as before.
	float AngleDeg = 0.0f;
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

// ---- KF1, the first frame of the new look (probe_kf1.json "kf1"; SunturnProbeKf1.cpp) ----
struct FSunturnKf1Camera
{
	FSunturnVecS Pos;
	FSunturnVecS LookAt;
	float VFovDeg = 24.7f;
	float SensorWidthMm = 64.0f;
	float Fstop = 1.4f;
	float FocusM = 21.0f;
	float Letterbox = 0.0f;        // aspect of the visible picture (2.39); 0 = none
};

struct FSunturnKf1
{
	bool bActive = false;
	FSunturnSkyState Sky;                       // the fixed mood, built once at load
	TArray<FSunturnLightState> Lights;          // point and spot lights in candela
	TMap<FString, FSunturnKf1Camera> Cameras;   // "A", "B", ...
	TArray<FSunturnSlotEmission> Emission;      // runtime materials, resolved to asset ids
	FString CameraKey = TEXT("A");
	bool bLookOverride = false;
	FSunturnVecS LookOverride;
	float FovOverride = -1.0f;
	int32 LanternLightIndex = -1;               // the light called "lantern" (its halo is kept small)
	FString Title;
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

	// Pass K: the feel lab's backdrop cards (probe_feel.json "backdrop") join the statics, far to near, each
	// with its emit_card emission; a card whose asset the manifest does not list is skipped with one log line.
	// Call after Load (the manifest must be read).
	// Stage 2 (the kit): also places the kit's static pieces (probe_feel.json "kit") whose meshes the manifest lists,
	// the pale stand-in of every piece it does not list, and tells the lab which moving pieces to draw as meshes; the
	// cards the kit's ground covers are left out when every ground piece is there.
	// Body stage 2: also decides whether the lab wears her body (Data/body.json, read by Load): only when the
	// manifest's "skeletal" mesh loads (the library caches it for the director's SunturnBody); otherwise the lab keeps
	// its capsule figure with pass O's measures.
	void PlaceFeelBackdrop(USunturnAssetLibrary& Library, FSunturnDiagnostics& Diag);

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

	// ---- replay of the scripted play-through (-SunturnDemoReplay=<file>; SunturnProbeDemo.cpp) ----
	// Reads <DataDir>/<FileName> (a plain file name) after Load. False: not loaded (the reason is logged).
	bool LoadDemoReplay(const FString& DataDir, const FString& FileName, FSunturnDiagnostics& Diag);
	bool HasDemoReplay() const { return bReplayLoaded; }
	bool IsDemoReplayStarted() const { return bReplayStarted; }
	bool IsDemoReplayFinished() const { return bReplayFinished; }
	bool DemoReplayPassed() const { return bReplayPassed; }
	// Back to the record's start state (keeping the loaded numbers), draws it into Out and checks the
	// marks at update 0.
	void StartDemoReplay(FSunturnFrame& Out);
	// The recorded input of the next update (false when none is left).
	bool GetDemoReplayNextInput(stdemo::Input& Out) const;
	int32 GetDemoReplayNextUpdate() const { return static_cast<int32>(ReplayDone); }
	// One recorded update with the recorded dt, drawn into Out. bUseInput false: the record's input
	// (the player's is ignored); true (-SunturnDemoReplayKeys): Input, as the player controller read it.
	void StepDemoReplay(const FSunturnInput& Input, bool bUseInput, FSunturnFrame& Out);
	// The marks (indices into the record) reached by the last StartDemoReplay / StepDemoReplay.
	const TArray<int32>& GetDemoReplayMarksHit() const { return ReplayMarksHit; }
	FString GetDemoReplayMarkName(int32 Mark) const;
	// Logs the summary line ("replay finished: ... RESULT OK|FAILED"); true when everything matched.
	bool FinishDemoReplay();

	// ---- the feel lab strip (probe_feel.json, "demo": "feel_lab"; SunturnProbeDemo.cpp) ----
	// The same replay calls above play a feel lab record ("sunturn_feel_replay 1") when the lab runs.
	bool IsFeelLab() const { return bFeelLab; }
	// Feel lab phase B: the stand-in contact sounds of this frame (sound ids; the director plays them).
	const TArray<FString>& GetFeelSounds() const { return FeelSounds; }
	// The recorded input of the next lab step (the -SunturnDemoReplayKeys path; false when none is left).
	bool GetFeelReplayNextInput(stdemo::LabInput& Out) const;
	// Writes the owner's session record now (the director calls it in EndPlay, so a quit keeps the
	// last seconds and a session shorter than 10 s still leaves its file). Does nothing in a replay.
	void FlushFeelSession() { SaveFeelSession(); }
	// Body stage 2: the director could not pose her mesh (SunturnBody::Spawn gave nothing, or the mesh has no pelvis or
	// none of the lab's bones): the lab takes her body off (pass O's measures) and the next frame draws the capsule
	// figure again, as with her asset missing. Does nothing while the lab wears no body.
	void RefuseBody(FSunturnDiagnostics& Diag);

	// q = yaw * pitch * roll in scene space (degrees; TECH_SPEC 3).
	static FSunturnQuatS MakeRotation(float YawDeg, float PitchDeg, float RollDeg);
	// Stage 2: a glow quad (an engine plane pitched -90 degrees to face the camera) turned by AngleDeg in the play
	// plane afterwards (+X toward +Y): roll(AngleDeg) * pitch(-90).
	static FSunturnQuatS MakeGlowRotation(float AngleDeg);

	// ---- KF1 (SunturnProbeKf1.cpp): a fixed frame from probe_kf1.json's "kf1" block ----
	bool IsKf1() const { return Kf1.bActive; }
	// -SunturnCam=<key>: one of kf1.cameras. False: unknown key (the camera stays).
	bool SetKf1Camera(const FString& Key);
	// -SunturnCamLook=x,y,z and -SunturnCamFov=<deg>: aim and zoom the chosen camera (focus follows the aim).
	void SetKf1CameraLook(const FSunturnVecS& LookAt);
	void SetKf1CameraFov(float VFovDeg);
	// Tuning without a rebuild: -SunturnKf1Ev=, -SunturnKf1Sky=, -SunturnKf1SkyLum=, -SunturnKf1Halo=.
	void SetKf1Tuning(const TCHAR* Name, float Value);
	void SetKf1Rayleigh(const FLinearColor& Rayleigh);   // -SunturnKf1Rayleigh=r,g,b (the sky's hue)
	FString DescribeKf1() const;
	// What a still keeps even with -SunturnNoHud: the letterbox bars of a 2.39 camera.
	void AppendFrameOverlay(TArray<FSunturnUiCmd>& Ui) const;

private:
	void LoadKf1(const st::json::Value* Root, FSunturnDiagnostics& Diag);
	void UpdateKf1(FSunturnFrame& Out);
	void BuildKf1Ui(TArray<FSunturnUiCmd>& Ui) const;
	void UseBuiltInScene();
	void SetDefaultTexts();
	void LoadDemo(const st::json::Value* Root, FSunturnDiagnostics& Diag);
	void UpdateDemo(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out);
	void StepDemo(float Dt, const stdemo::Input& In, FSunturnFrame& Out);   // one game update + drawing
	void CheckDemoReplayMarks();
	void LogDemoReplayMismatches();
	void BuildDemoUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const;
	void AddHourDial(TArray<FSunturnUiCmd>& Ui, float DialHour) const;
	void LoadFeelLab(const st::json::Value* Root, FSunturnDiagnostics& Diag);
	void UpdateFeelLab(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out);
	void DrawFeelLab(FSunturnFrame& Out);
	void LogFeelLab();
	void SaveFeelSession();
	bool LoadFeelReplay(const FString& DataDir, const FString& FileName, FSunturnDiagnostics& Diag);
	void NoteFeelReplayMarks();
	void BuildFeelLabUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const;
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
	TMap<FString, FString> DemoPromptsEn;     // the English line under the prompt
	FString DemoClosing;
	FString DemoClosingEn;

	// ---- KF1 ----
	FSunturnKf1 Kf1;

	// ---- the replay ----
	stdemo::Replay DemoReplay;
	stdemo::ReplayEventCheck DemoReplayEvents;
	bool bReplayLoaded = false;
	bool bReplayStarted = false;
	bool bReplayFinished = false;
	bool bReplayPassed = false;
	uint32 ReplayDone = 0;             // updates applied
	int32 ReplayMarksOk = 0;
	int32 ReplayMarksBad = 0;
	int32 ReplayEventsLogged = 0;      // mismatches already written to the log
	int32 ReplayKeyDiffs = 0;          // keys mode: updates whose levels differed from the record
	FString ReplayFirstBadMark;
	TArray<int32> ReplayMarksHit;

	// ---- the feel lab strip ----
	bool bFeelLab = false;
	bool bFeelOverlay = false;           // F1: the lab's live numbers (beside the diagnostics overlay)
	stdemo::FeelLab FeelLab;
	stdemo::LabWorldView FeelWorld;      // phase B: zone 2 as drawn this frame (filled by DrawFeelLab)
	std::vector<stdemo::LabCard> FeelCards;          // pass K: the street's picture cards (far to near)
	TArray<FSunturnSlotEmission> FeelCardEmission;   // pass K: their emit_card strengths (with the statics)
	bool bFeelBackdrop = false;                      // pass K: a picture stands behind the strip (HUD in cream)
	stdemo::LabKit FeelKit;                          // stage 2: the play line's generated pieces (probe_feel.json "kit")
	std::vector<bool> FeelKitPresent;                // stage 2: per piece, whether the manifest lists its mesh
	stdemo::LabLook FeelLook;                        // pass K2: probe_feel.json "look" over the hour's sky (only with a backdrop)
	TArray<FString> FeelSounds;          // phase B: this frame's stand-in contact clicks (LogFeelLab)
	stdemo::StickShaper FeelStick;       // ACTION 2.2: circular deadzone 0.30, length clamp, blowback filter
	stdemo::HoldToFire FeelBackHold;     // keys_defaults: R held 0.33 s = back to the start (the lab's hands press)
	stdemo::FeelRecorder FeelSession;    // the owner's session, written to Saved/ every 10 s
	bool bFeelRecording = false;
	FString FeelSessionPath;
	float FeelNextSaveAt = 0.0f;
	uint32 FeelSavedSteps = 0xFFFFFFFFu;
	stdemo::FeelRecord FeelReplayRecord;
	stdemo::FeelReplay FeelReplayer;
	int32 FeelMismatchesLogged = 0;
	TMap<FString, FString> FeelTexts;    // probe_feel.json "texts" (Turkish first, *_en English)
	TArray<FString> FeelHelp;
	TMap<FString, FString> FeelLooks;    // probe_feel.json "looks": mannequin tints
	// ---- body stage 2: the figure the lab wears (Data/body.json; decided in PlaceFeelBackdrop) ----
	stdemo::LabWear FeelWear;            // the data file's figure
	bool bFeelWearOk = false;            // body.json read and parsed
	std::string FeelRestText;            // her rest file's text (empty: not read)
	FString FeelBodyAsset;               // her skeletal mesh's id while the lab wears her (empty: the capsules)
	uint32 FeelBodyRevision = 0;         // bumped at every decision (the frame's bone names are written then)
};
