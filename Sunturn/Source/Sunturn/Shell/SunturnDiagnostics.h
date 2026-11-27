// SunturnDiagnostics.h - logging with a short memory, the F1 overlay text and the F9 report.
//
// Every shell subsystem logs through FSunturnDiagnostics (Info / Warn / Error). Each line goes
// to the normal Unreal log (category LogSunturn) AND into a small ring buffer, so the F1
// overlay and the F9 report can show the most recent lines.
//
// F9 writes <Project>/Saved/SunturnDiagnostics.txt (TECH_SPEC 9.3 item 4): engine version,
// graphics RHI, manifest summary, missing assets, material slot / parameter names, lighting
// state, live console-variable values and the recent log. The director also asks the engine for
// a screenshot (Saved/Screenshots/...). Those two files are enough to diagnose most problems.
//
// This is a plain C++ class (not a UObject). The director owns it by value.
#pragma once

#include "CoreMinimal.h"

#include "Shell/SunturnFrame.h"

class USunturnAssetLibrary;
class USunturnScenery;
class USunturnSkyRig;
class USunturnAudio;

// Everything the overlay and the report look at. Filled by the director right before use;
// the pointers are only read during the call.
struct FSunturnDiagContext
{
	const USunturnAssetLibrary* Library = nullptr;
	const USunturnScenery* Scenery = nullptr;
	const USunturnSkyRig* SkyRig = nullptr;
	const USunturnAudio* Audio = nullptr;
	const FSunturnFrame* Frame = nullptr;
	float Fps = 0.0f;
	FString QualityText;
	bool bSafeMode = false;
	FString DataDir;
	bool bDataDirFound = false;
	FString ProbeStatus;
	TArray<FString> FontLines;      // from the HUD: which fonts loaded and how
	int32 ViewportX = 0;
	int32 ViewportY = 0;
	bool bPlayerControllerFound = false;
	FString DebugKeysNote;          // from the player controller: engine debug keys removed / left
	bool bScreenshotRequested = false;   // F9 also asked the engine for a screenshot
};

class FSunturnDiagnostics
{
public:
	FSunturnDiagnostics();

	// Log one line (also kept for the overlay / report).
	void Info(const FString& Line);
	void Warn(const FString& Line);
	void Error(const FString& Line);

	int32 GetWarningCount() const { return WarningCount; }
	int32 GetErrorCount() const { return ErrorCount; }

	bool IsOverlayOn() const { return bOverlayOn; }
	void ToggleOverlay() { bOverlayOn = !bOverlayOn; }

	// Appends the F1 overlay (a dark panel with text lines) to the UI draw list.
	void AppendOverlay(const FSunturnDiagContext& Ctx, TArray<FSunturnUiCmd>& Ui) const;

	// Writes Saved/SunturnDiagnostics.txt. Returns true on success; OutPath gets the full path.
	bool WriteReport(const FSunturnDiagContext& Ctx, FString& OutPath);

	// Where F9 puts its two files (full paths, for the report, the overlay and the notice).
	static FString GetReportPath();       // <Project>/Saved/SunturnDiagnostics.txt
	static FString GetScreenshotDir();    // <Project>/Saved/Screenshots/<platform>/ (engine's choice)

private:
	void Remember(const FString& Prefixed);
	void GetRecentLines(int32 MaxLines, TArray<FString>& OutLines) const;

	TArray<FString> Ring;      // most recent log lines (fixed capacity, oldest overwritten)
	int32 RingNext = 0;        // where the next line goes once the ring is full
	int32 WarningCount = 0;
	int32 ErrorCount = 0;
	bool bOverlayOn = false;
};
