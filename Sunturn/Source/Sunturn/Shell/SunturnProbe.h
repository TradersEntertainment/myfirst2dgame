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

private:
	void UseBuiltInScene();
	void SetDefaultTexts();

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
};
