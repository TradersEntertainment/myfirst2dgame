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
#include "Shell/SunturnUserSettings.h"
#include "Shell/Demo/st_demo.h"   // the light maquette's portable logic (no Unreal headers)
#include "Shell/Demo/st_demo_replay.h"   // its replay records (no Unreal headers)
#include "Shell/Demo/st_feel_lab.h"      // the feel lab strip, phase A (no Unreal headers)
#include "Shell/Demo/st_lab_wear.h"      // body stage 2: which figure the lab wears (no Unreal headers)
#include "Shell/Demo/st_play_view.h"     // the rework: what the shell draws of a combat chapter (no Unreal headers)

class FSunturnDiagnostics;
class USunturnAssetLibrary;

struct FSunturnSoundCue
{
	FString Id;
	float Volume = 1.0f;
	float Pitch = 1.0f;
};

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
	// A replay was asked for on the command line (-SunturnDemoReplay; the director says so before the first Load): in this
	// run the owner's progress file is neither written nor read for the gear (8.4), from the first load on (the repair after
	// the integration's review: the first load's write came before the record was read and erased his gear).
	void SetReplayRequested(bool bRequested) { bReplayRequested = bRequested; }

	// ---- the feel lab strip (probe_feel.json, "demo": "feel_lab"; SunturnProbeDemo.cpp) ----
	// The same replay calls above play a feel lab record ("sunturn_feel_replay 1") when the lab runs.
	bool IsFeelLab() const { return bFeelLab; }
	// Feel lab phase B: this frame's gameplay SFX cues (footsteps, jump/double-jump, lamps, bells, wind).
	const TArray<FSunturnSoundCue>& GetFeelSoundCues() const { return FeelSoundCues; }
	// Snaps the lit staff flame glow & point light directly into the live 3D staff lantern cage.
	void SyncStaffTip(const FSunturnVecS& TipS, FSunturnFrame& Frame);
	// Multi-chapter progression: returns true when the player triggers chapter transition (East Portal or N/F6/Atlas).
	bool ConsumeChapterSwitch(FString& OutProbeStem);
	// Menu & Boot flow controls (Title Curtain, Book of Hours, Pause Menu, Clean Menu Quit).
	void SetSkipTitleOnBoot(bool bSkip) { bSkipTitleOnBoot = bSkip; }
	void SetInitialUiMode(int32 Mode) { ForcedInitialUiMode = Mode; }
	void SetDemoDioramaMode(int32 Mode) { ForcedDioramaMode = Mode; }
	void SetForcedLanguage(int32 Language) { ForcedLanguage = Language; }   // -SunturnLang= (non-shipping)
	// v1.0 verification stills (non-shipping switches): -SunturnNpcTalk opens the townsperson's talk as soon as the
	// person stands; -SunturnSeamFx starts each country's Time Seam moment at once; -SunturnFinale=<s> starts the
	// Saatli morning at that many seconds when chapter I loads.
	void SetForcedNpcTalk(bool bForce) { bForcedNpcTalk = bForce; }
	void SetForcedSeamFx(bool bForce) { bForcedSeamFx = bForce; }
	void SetForcedFinaleTime(float Seconds) { ForcedFinaleTime = Seconds; }
	void SetForcedStartX(float X) { ForcedStartX = X; }   // -SunturnStartX=<m>: where she starts (stills)
	bool ConsumeQuitRequest();
	// ---- the AYARLAR (settings) screen, FeelUiMode 4 (SunturnProbeDemo.cpp) ----
	// The player's settings (Saved/SunturnSettings.json). The director applies the sound levels, the window mode
	// and the quality whenever the revision changes; the language is switched by the probe itself.
	const FSunturnUserSettings& GetUserSettings() const { return UserSettings; }
	uint32 GetUserSettingsRevision() const { return UserSettingsRevision; }
	bool HasUserSettingsFile() const { return bUserSettingsFromFile; }
	// The music the scene wants now ("" = none): the title, the chapter's theme, the finale.
	FString GetDesiredMusic() const;
	// The recorded input of the next lab step (the -SunturnDemoReplayKeys path; false when none is left).
	bool GetFeelReplayNextInput(stdemo::LabInput& Out) const;
	// Writes the owner's session record now (the director calls it in EndPlay, so a quit keeps the
	// last seconds and a session shorter than 10 s still leaves its file). Does nothing in a replay.
	// The repair after the integration's review (finding 9): also saves a change of her gear not saved yet (the gear is
	// saved at most every 2 s, a quit keeps the last change).
	void FlushFeelSession()
	{
		SaveFeelSession();
		FlushFeelGear();
	}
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
	void LoadFeelProgress();
	void SaveFeelProgress();
	void TriggerChapterFade(const FString& TargetStem);
	bool SampleFeelGroundY(float X, float& OutY) const;
	void UpdateFeelLokum(float Dt, const FSunturnInput& Input);
	void UpdateFeelStoryAndAmbience(float Dt);
	void DrawFeelLokumAndFx(FSunturnFrame& Out);
	void SetupFeelDioramas();
	void UpdateFeelDioramas(float Dt, const FSunturnInput& Input);
	void DrawFeelDioramasAndScenery(FSunturnFrame& Out);
	void BuildFeelTitleUi(TArray<FSunturnUiCmd>& Ui) const;
	void BuildFeelBookUi(TArray<FSunturnUiCmd>& Ui) const;
	void BuildFeelPauseUi(TArray<FSunturnUiCmd>& Ui) const;
	void BuildFeelSettingsUi(TArray<FSunturnUiCmd>& Ui) const;
	void UpdateFeelSettingsInput(const FSunturnInput& Input);
	void ChangeUserSetting(int32 Row, int32 Step);
	void LoadUserSettingsOnce();
	void ResetSavedProgress();
	void AddFeelUiCue(const TCHAR* Id, float Volume, float Pitch = 1.0f);
	// Remembers the chapter being played as the one the title's "DEVAM ET" offers next time.
	void RememberPlayedChapter();
	// ---- v1.0: one townsperson per country (SunturnProbeNpcs.cpp) ----
	void SetupFeelNpc();
	bool IsNpcNear() const;
	int32 NpcLineCount() const;
	bool UpdateFeelNpcTalk(const FSunturnInput& Input);   // true: the talk used this frame's keys
	void UpdateFeelNpc(float Dt);
	void DrawFeelNpc(FSunturnFrame& Out);
	void BuildFeelNpcUi(TArray<FSunturnUiCmd>& Ui) const;
	// ---- v1.0: the Time Seams in play (SunturnProbeSeams.cpp) ----
	void SetupFeelSeams();
	void UpdateFeelSeams(float Dt);
	void OnFeelBellRung(float X, float Y);
	bool IsSeamGearSync() const;
	void DrawFeelSeams(FSunturnFrame& Out);
	// ---- v1.0: the morning in Saatli after all five countries (SunturnProbeFinale.cpp) ----
	bool IsFinaleGate() const;
	void StartFeelFinale();
	void LeaveFeelFinale();
	void UpdateFeelFinale(float Dt, const FSunturnInput& Input);
	float FeelFinaleSkyHour() const;
	void DrawFeelFinale(FSunturnFrame& Out);
	void BuildFeelFinaleUi(TArray<FSunturnUiCmd>& Ui) const;
	void AddDemoPart(const FSunturnDemoPart& Part, int32 Id, const FSunturnVecS& Origin, float PartFacing, float Weight,
		float Kneel, TArray<FSunturnDynamicState>& Out) const;
	// ---- the rework: a combat chapter's fight on the screen (SunturnProbeCombat.cpp; the integration's engineer C) ----
	bool IsFeelCombat() const;                       // a combat chapter whose fight has begun (the lab's switch is on)
	void LoadFeelCombatData(FSunturnDiagnostics& Diag);   // combat.json and gear.json into the lab; the gear from the file
	void StartFeelCombat(FSunturnDiagnostics& Diag);      // after the lab's init: her gear into the lab, the log
	void PlaceFeelCombat(USunturnAssetLibrary& Library, FSunturnDiagnostics& Diag);   // which combat meshes are imported
	void UpdateFeelCombat(bool bLive);               // after the lab's step(s): sounds, E's talk and room, the bell, saving
	void DrawFeelCombat(FSunturnFrame& Out);         // the fight's parts, glows and lights (stdemo::play_view)
	void BuildFeelCombatHeader(TArray<FSunturnUiCmd>& Ui) const;   // ruling 22: flames and energy; lamps; the staff
	void BuildFeelCombatHud(TArray<FSunturnUiCmd>& Ui) const;      // the keeper's bars, the prompts, the help strip
	void BuildFeelForgeUi(TArray<FSunturnUiCmd>& Ui) const;        // the forge's page (the menus' pattern)
	void BuildFeelCombatCurtain(TArray<FSunturnUiCmd>& Ui) const;  // ruling 34: her light out, the chapter kept
	void BuildFeelPauseHelp(TArray<FSunturnUiCmd>& Ui) const;      // ruling 22: every verb's keys on the pause screen
	void SaveFeelGear();                             // the gear's section of Saved/SunturnProgress.json (never in a replay)
	// The repair after the integration's review (findings 3, 9, 11, 13): the gear is read once a session beside the progress,
	// before anything can write the file (never in a replay run); nothing is written in a replay run or after a test rig
	// was loaded; a gear change is saved at most every 2 s (at once at a lamp, the forge, the bell, a charm, a keeper, the
	// chapter's end) and at a quit; a failed write waits longer each time; every write is logged in non-shipping builds.
	void LoadFeelGearOnce(FSunturnDiagnostics& Diag);
	bool CanWriteFeelProgress() const;
	void FlushFeelGear();                            // a gear change not saved yet: now (a quit, the chapter's end)
	bool ReadFeelProgressText(std::string& Out) const;   // the file, or its .tmp when a crash left only that
	bool WriteFeelProgressText(const FString& Text, const TCHAR* Why);   // the progress file through a temp file and a rename
	const FString& CombatAssetName(std::string_view Asset);   // one FString per asset id the view emits (no per-frame copy)
	bool IsFeelForgeHere() const;                    // U (or Tab) opens the forge's page where she stands
	bool IsFeelChapterDone() const;                  // ruling 16: a combat chapter's tower lamp after its keeper; else every lamp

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
	TArray<FSunturnSoundCue> FeelSoundCues;          // this frame's movement/combat/lamp SFX cues
	int32 FeelStepCycle = 0;                         // cycles cobble footsteps 01..04 + subtle pitch variation
	int32 FeelBellCycle = 0;                         // cycles bronze bell strikes 1..3
	bool bFeelStaffMesh = false;                     // true when pk_staff_r3 is listed in gen_manifest.json
	stdemo::StickShaper FeelStick;       // ACTION 2.2: circular deadzone 0.30, length clamp, blowback filter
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
	// ---- multi-chapter storybook state (I: Saatli, II: Kapadokya, III: Kyoto, IV: Prag) ----
	FString LoadedFileStem;              // tracks active probe file stem (distinguishes F5 reload vs chapter switch)
	bool bForceFeelReinit = false;       // true when Load() switched to a different chapter file
	int32 FeelChapter = 1;               // 1 = Saatli, 2 = Kapadokya, 3 = Kyoto, 4 = Prag
	FString FeelChapterTitle;            // e.g. "I \u00B7 SAATL\u0130 \u2014 DURAN SAAT"
	FString FeelChapterSubtitle;         // e.g. "Ege K\u0131y\u0131s\u0131 \u00B7 Alt\u0131 feneri do\u011Fru saat ate\u015Fleriyle uyand\u0131r"
	FString FeelChapterTitleEn;          // "chapter_title_en" (drawn through SunturnLoc::Pick: empty shows the Turkish one)
	FString FeelChapterSubtitleEn;       // "chapter_subtitle_en"
	FString FeelNextProbeStem;           // e.g. "probe_chapter2"
	float FeelChapterBannerTime = 0.0f;  // countdown (s) for cinematic chapter title banner
	bool bFeelChapterSwitchPending = false;
	FString FeelPendingProbeStem;
	bool bFeelPortalTriggered = false;
	float FeelWalkProgress = 0.0f;       // smoothed 0..1 forward progress along strip
	float FeelWalkDirLight = 0.55f;      // smoothed 0..1 directional walk brightness (+X brightens, -X dims)

	// ---- Title Curtain, Book of Hours (Saat Defteri), Pause Menu & Save Progress ----
	int32 FeelUiMode = 0;                // 0=Playing, 1=Title, 2=Book, 3=Pause, 4=Settings (AYARLAR)
	int32 FeelMenuCursor = 0;
	// ---- the AYARLAR screen ----
	FSunturnUserSettings UserSettings;
	uint32 UserSettingsRevision = 0u;    // bumped at load and at every change (the director applies it)
	bool bUserSettingsLoaded = false;
	bool bUserSettingsFromFile = false;  // the file existed at start (then the window mode and quality apply at start)
	int32 FeelSettingsReturnMode = 1;    // 1 = back to the title, 3 = back to the pause menu
	int32 FeelSettingsCursor = 0;
	int32 FeelSettingsResetStage = 0;    // the progress reset: 0 not asked, 1 and 2 asked; the third Enter resets
	float FeelSettingsNoticeTime = 0.0f; // "progress reset" note on the screen
	// A same-file reload that must start the chapter over (pause "restart", the progress reset); Load() reads it.
	bool bRestartRequested = false;
	bool bTitleAfterNextLoad = false;    // the progress reset ends on a fresh title screen
	int32 ForcedLanguage = -1;           // -SunturnLang=: this run's language without touching the player's file
	bool bSkipTitleOnBoot = false;
	bool bTitleShownOnce = false;
	int32 ForcedInitialUiMode = -1;
	bool bFeelQuitPending = false;
	float FeelFadeAlpha = 0.0f;          // 0=clear, 1=full golden curtain
	int32 FeelFadeDir = 0;               // +1 fading out before chapter switch, -1 revealing new chapter
	FString FeelFadeTargetStem;
	bool bProgressLoaded = false;
	int32 SavedLastChapter = 1;
	uint32 CompletedChaptersMask = 0u;   // bit (chapter-1) set when chapter completed (5 countries: 0x1F)
	uint32 CollectedMemoriesMask = 0u;   // 10 bits: bit ((chapter-1)*2 + dioIdx) set when Zaman Hatirasi collected (0x3FF)
	float BestChapterSeconds[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	bool bChapterCompletedThisRun = false;
	float ChapterPlayTimer = 0.0f;

	// ---- Living Diorama / Zaman Dikisi (2.5D Background Parting, Zaman Koprusu & Frozen Memory Rooms!) ----
	struct FSunturnDioramaSlot
	{
		float X = 0.0f;
		float Y = -0.46f;
		float Z = 4.6f;
		float SeamDepthOffset = 1.05f;   // exact front-wall offset per Tripo hero building so SeamGlow hugs the facade
		float BridgeX0 = 0.0f;
		float BridgeX1 = 0.0f;
		float BridgeY = -0.46f;
		bool bOpen = false;
		float OpenProgress = 0.0f;       // 0 = closed, 1 = fully parted revealing 3D glowing memory room
		bool bBridgeInjected = false;
		bool bSanctuaryRung = false;
		float BridgeLight = 0.0f;        // v1.0: the bridge rises after the Memory Bell (0 .. 1)
		bool bBridgeWakePending = false; // the bridge woke while she was inside: sparks when she steps out
		bool bDungeon = false;           // the integration: its door leads to the chapter's memory dungeon (the lab's region)
		float BellSwingAmp = 0.0f;       // live damped pendulum swing (deg) when Memory Bell is rung
		float BellSwingPhase = 0.0f;
		FString AssetPrefix;             // e.g. "pk_dio_ege" -> _L, _R, _in
		FString TitleTr;                 // e.g. "Dedenin Atolyesi"
		FString HourTagTr;               // e.g. "18:47 \u00B7 Aksam Ruhu"
		FString MemoryTitleTr;           // e.g. "Iki Bardak Cay"
		FString SecretWhisperTr;         // poetic memory discovered when parting / ringing the Memory Bell!
		FString TitleEn;                 // the English twins of the four above (SunturnLoc::Pick at draw time)
		FString HourTagEn;
		FString MemoryTitleEn;
		FString SecretWhisperEn;
	};
	TArray<FSunturnDioramaSlot> FeelDioramas;
	int32 ForcedDioramaMode = 0;         // 0=normal, 1=start parted, 2=start inside Z-depth sanctuary (non-shipping shot)
	int32 FeelDepthLayer = 0;            // 0 = front promenade (z=0), 1 = inside parted 3D background house (z=+4.45m)!
	int32 FeelDepthDioramaIdx = -1;
	float FeelDepthZ = 0.0f;             // smooth 0..4.45m Z transition into background diorama
	float FeelDepthRoomX = 0.0f;
	float FeelDepthRoomVelX = 0.0f;
	int32 FeelDepthRoomFacing = 1;
	float FeelDioramaPulseTime = 0.0f;
	FSunturnVecS FeelDioramaPulsePos;
	bool bFeelLightBridgeMesh = false;
	bool bFeelGearMesh = false;
	bool bFeelBellMesh = false;
	bool bFeelShardMesh = false;
	bool bFeelSeagullMesh = false;
	bool bFeelBalloonMesh = false;
	bool bFeelSwanMesh = false;
	bool bFeelBoatMesh = false;

	// ---- Live 3D Companion Lokum, Saatli Bakery Cat, Story Whispers & Celebration FX ----
	bool bFeelLokumMesh = false;         // pk_lokum_tortoise ready in manifest
	bool bFeelCatMesh = false;           // pk_saatli_cat ready in manifest
	float FeelLokumX = 41.5f;
	float FeelLokumY = -0.46f;
	float FeelLokumVelX = 0.0f;
	float FeelLokumFacing = 1.0f;
	float FeelLokumBobPhase = 0.0f;
	float FeelLokumHintTime = 0.0f;
	float FeelLokumHintTargetX = 0.0f;
	float FeelLokumHintTargetY = 0.0f;
	FLinearColor FeelLokumHintColor = FLinearColor(1.0f, 0.85f, 0.45f);
	FString FeelLokumHintMsg;
	FString FeelLokumHintMsgEn;          // its English twin (both are written together; picked at draw time)
	int32 FeelLokumBellCycle = 0;
	float FeelCatPurrCooldown = 0.0f;
	uint32 FeelWhisperMask = 0u;
	FString FeelWhisperText;
	FString FeelWhisperTextEn;           // its English twin (both are written together; picked at draw time)
	float FeelWhisperTimer = 0.0f;
	float FeelWhisperMax = 5.5f;
	float FeelSparkBurstTime = 0.0f;
	FSunturnVecS FeelSparkBurstPos;
	FLinearColor FeelSparkBurstColor = FLinearColor(1.0f, 0.8f, 0.35f);
	float FeelAmbientLifeTimer = 12.0f;
	int32 FeelAmbientLifeIdx = 0;

	// ---- v1.0: the townsperson (SunturnProbeNpcs.cpp) ----
	bool bFeelNpcMesh = false;           // this chapter's pk_npc_<cc> is in the manifest
	bool bFeelNpcPlaced = false;         // ground found under the spot
	float FeelNpcX = 0.0f;
	float FeelNpcY = -0.46f;
	float FeelNpcYaw = 0.0f;
	bool bNpcTalkOpen = false;
	int32 NpcTalkLine = 0;
	float NpcTalkCooldown = 0.0f;
	bool bNpcTalkAfter = false;          // the chapter has woken: the thank-you lines
	float NpcTalkBox = 0.0f;             // the talk box's fade (0 .. 1)
	float NpcBreathPhase = 0.0f;
	bool bForcedNpcTalk = false;
	// ---- v1.0: the Time Seams in play (SunturnProbeSeams.cpp) ----
	float SeamTime = 0.0f;
	bool bForcedSeamFx = false;
	bool bUpdraftWasIn = false;
	bool bUpdraftWhispered = false;
	bool bFeelColumnsDroppedLogged = false;   // a chapter with more warm columns than the shell shows: logged once
	float FeelBellEchoTime = 0.0f;
	FSunturnVecS FeelBellEchoPos;
	bool bBellEchoWhispered = false;
	bool bPragueChimeDone = false;
	float PragueChimeTime = 0.0f;
	int32 PragueChimeStrikes = 0;
	bool bAuroraOn = false;
	float AuroraTime = 0.0f;
	int32 AuroraLampIdx = -1;
	bool bAuroraLampWasLit = false;
	// ---- v1.0: the Saatli morning (SunturnProbeFinale.cpp) ----
	bool bFinalePending = false;         // the gate was taken: the finale starts when chapter I has loaded
	bool bFinaleActive = false;
	bool bFinaleLeaving = false;         // the curtain is closing toward the title
	bool bFinaleSeen = false;            // progress file "finale_seen"
	float FinaleTime = 0.0f;
	int32 FinaleCueStage = 0;
	int32 FinaleMemories = 0;
	float FinaleMeetX = 0.0f;
	float FinaleMeetY = 5.6f;
	float FinaleMeetZ = 8.0f;
	float ForcedFinaleTime = -1.0f;
	float ForcedStartX = -1.0e9f;        // -SunturnStartX (non-shipping): her start x on this chapter's ground

	// ---- the rework: a combat chapter's fight (SunturnProbeCombat.cpp) ----
	stdemo::PlayView FeelPlayView;       // this frame's view of the fight (parts, glows, lights, the HUD's numbers)
	st::Gear FeelGear;                   // what she owns: the progress file's "gear" (8.4), kept across chapters
	bool bFeelGearLoaded = false;        // read once a session (a broken or missing file: a fresh start, one log line)
	uint64 FeelGearSavedDigest = 0;      // st::gear_digest of what the file holds
	uint64 FeelGearDigest = 0;           // st::gear_digest of FeelGear (the lab's gear, copied when it changes)
	float FeelGearSaveAt = 0.0f;         // a pending change waits for this time (TimeSeconds; at most one save every 2 s)
	float FeelGearRetryAt = 0.0f;        // after a failed write: no new try before this time ...
	float FeelGearRetryDelay = 0.0f;     // ... which doubles from 5 s to at most 60 s (0: the last write worked)
	bool bReplayRequested = false;       // -SunturnDemoReplay was given: this run writes nothing to the progress file
	bool bFeelTestRig = false;           // a test rig was loaded this session (probe "test_rig": true): no progress write
	TSet<FString> FeelCombatMeshes;      // the combat asset ids gen_manifest.json lists (decided in PlaceFeelCombat)
	TSet<FString> FeelStandinLogged;     // the missing ones already named in the log as stand-ins
	std::vector<std::string> FeelCombatNameKeys;   // the asset ids the view has emitted (CombatAssetName) ...
	TArray<FString> FeelCombatNames;                // ... and their FStrings, the same order (cleared at each placement)
	bool bFeelBackRequest = false;       // the pause screen's "Son fenere don" (the next lab step's back / hands press)
	bool bFeelForgeRequest = false;      // Tab where U opens the forge (the next lab step's forge press)
	stdemo::PlayLokumPose FeelLokumPoseBefore = stdemo::PlayLokumPose::Hidden;   // his sounds come from his pose's changes
	int32 FeelCombatDroppedLogged = 0;   // view.dropped already logged (never a silent cap)
	float FeelSparkSoundCooldown = 0.0f; // gathered sparks: one soft pickup at most every 0.12 s
	// ---- the repair after the integration's review (finding 5): a region's own look (the memory dungeon's) ----
	std::vector<stdemo::LabRegionLook> FeelRegionLooks;   // Data/region_looks.json (F5 reads it again)
	TArray<FString> FeelCardAssets;      // the street's backdrop cards' asset ids (hidden while a region's look says so)
};
