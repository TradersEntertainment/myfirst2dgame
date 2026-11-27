// SunturnDiagnostics.cpp - see SunturnDiagnostics.h.
#include "Shell/SunturnDiagnostics.h"

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnAudio.h"
#include "Shell/SunturnLog.h"
#include "Shell/SunturnProbeSky.h"
#include "Shell/SunturnScenery.h"
#include "Shell/SunturnSkyRig.h"

namespace
{
	const int32 RingCapacity = 80;

	// Console variables whose live values go into the report (a wrong ini key shows up here).
	const TCHAR* const ReportedCvars[] = {
		TEXT("r.DynamicGlobalIlluminationMethod"),
		TEXT("r.ReflectionMethod"),
		TEXT("r.Shadow.Virtual.Enable"),
		TEXT("r.GenerateMeshDistanceFields"),
		TEXT("r.AllowStaticLighting"),
		TEXT("r.DefaultFeature.AutoExposure"),
		TEXT("r.DefaultFeature.AutoExposure.Method"),
		TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"),
		TEXT("r.DefaultFeature.MotionBlur"),
		TEXT("r.DefaultFeature.Bloom"),
		TEXT("r.AntiAliasingMethod"),
		TEXT("r.SupportSkyAtmosphere"),
		TEXT("r.VolumetricFog"),
		TEXT("r.VolumetricFog.GridPixelSize"),
		TEXT("r.DepthOfFieldQuality"),
		TEXT("r.ScreenPercentage"),
		TEXT("r.RayTracing"),
		TEXT("r.Lumen.HardwareRayTracing"),
		TEXT("sg.ShadowQuality"),
		TEXT("sg.GlobalIlluminationQuality"),
		TEXT("sg.ReflectionQuality"),
		TEXT("sg.PostProcessQuality"),
		TEXT("sg.EffectsQuality"),
		TEXT("r.VSync"),
		TEXT("t.MaxFPS"),
	};

	FColor OverlayTextColor()
	{
		return FColor(220, 228, 236, 255);
	}

	// Name of the graphics API in use (D3D12, D3D11, Vulkan ...). FApp::GetGraphicsRHI is UNSURE
	// in docs/UE_API_FACTS.md, so the compiler is asked whether it exists (requires); if not,
	// the report points to the engine log instead. AppT is always FApp.
	template <typename AppT>
	FString GraphicsRhiName()
	{
		if constexpr (requires { AppT::GetGraphicsRHI(); })
		{
			const FString Name(AppT::GetGraphicsRHI());
			return Name.IsEmpty() ? FString(TEXT("(empty)")) : Name;
		}
		else
		{
			return FString(TEXT("not available in this engine build - search Saved/Logs/Sunturn.log for \"RHI\""));
		}
	}

	void AddOverlayLine(TArray<FSunturnUiCmd>& Ui, const FString& Text, float Y, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Text;
		Cmd.Text = Text;
		Cmd.X = 44.0f;
		Cmd.Y = Y;
		Cmd.Font = ESunturnFont::Ui;
		Cmd.SizePx = 19.0f;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}
}

FSunturnDiagnostics::FSunturnDiagnostics()
{
	Ring.Reserve(RingCapacity);
}

void FSunturnDiagnostics::Remember(const FString& Prefixed)
{
	if (Ring.Num() < RingCapacity)
	{
		Ring.Add(Prefixed);
	}
	else
	{
		Ring[RingNext] = Prefixed;
		RingNext = (RingNext + 1) % RingCapacity;
	}
}

void FSunturnDiagnostics::GetRecentLines(int32 MaxLines, TArray<FString>& OutLines) const
{
	OutLines.Reset();
	const int32 Count = Ring.Num();
	const int32 First = (Count < RingCapacity) ? 0 : RingNext;   // oldest entry
	const int32 Skip = FMath::Max(0, Count - MaxLines);
	for (int32 I = Skip; I < Count; ++I)
	{
		OutLines.Add(Ring[(First + I) % Count]);
	}
}

void FSunturnDiagnostics::Info(const FString& Line)
{
	UE_LOG(LogSunturn, Log, TEXT("%s"), *Line);
	Remember(FString(TEXT("    ")) + Line);
}

void FSunturnDiagnostics::Warn(const FString& Line)
{
	++WarningCount;
	UE_LOG(LogSunturn, Warning, TEXT("%s"), *Line);
	Remember(FString(TEXT("[W] ")) + Line);
}

void FSunturnDiagnostics::Error(const FString& Line)
{
	++ErrorCount;
	UE_LOG(LogSunturn, Error, TEXT("%s"), *Line);
	Remember(FString(TEXT("[E] ")) + Line);
}

void FSunturnDiagnostics::AppendOverlay(const FSunturnDiagContext& Ctx, TArray<FSunturnUiCmd>& Ui) const
{
	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("%.0f fps   UE %s   %s"), Ctx.Fps, *FEngineVersion::Current().ToString(),
		*UGameplayStatics::GetPlatformName()));
	if (Ctx.Frame != nullptr)
	{
		const float Hour = Ctx.Frame->Sky.Hour;
		const int32 Minutes = int32(Hour * 60.0f + 0.5f) % (24 * 60);
		Lines.Add(FString::Printf(TEXT("hour %02d:%02d (%s)   sun %.2f lux (elev %.0f)   moon %.2f lux   exposure bias %.2f"),
			Minutes / 60, Minutes % 60, SunturnProbeSky::MoodName(Hour), Ctx.Frame->Sky.SunLux, Ctx.Frame->Sky.SunElevationDeg,
			Ctx.Frame->Sky.MoonLux, Ctx.Frame->Sky.ExposureBiasEv));
	}
	Lines.Add(FString::Printf(TEXT("quality: %s%s   viewport %dx%d"), *Ctx.QualityText,
		Ctx.bSafeMode ? TEXT("  (safe mode)") : TEXT(""), Ctx.ViewportX, Ctx.ViewportY));
	if (Ctx.Library != nullptr)
	{
		Lines.Add(Ctx.Library->GetManifestSummary());
		const TArray<FString>& Missing = Ctx.Library->GetMissingIds();
		FString MissingText;
		for (int32 Index = 0; Index < Missing.Num() && Index < 8; ++Index)
		{
			MissingText += (Index > 0) ? TEXT(", ") : TEXT("");
			MissingText += Missing[Index];
		}
		if (Missing.Num() > 8)
		{
			MissingText += TEXT(", ...");
		}
		Lines.Add(FString::Printf(TEXT("assets: %d loaded, %d missing %s"), Ctx.Library->GetHits(),
			Ctx.Library->GetMisses(), *MissingText));
	}
	if (Ctx.Scenery != nullptr)
	{
		Lines.Add(FString::Printf(TEXT("scenery: %d static instances in %d groups, %d props, %d lights"),
			Ctx.Scenery->GetStaticInstanceCount(), Ctx.Scenery->GetStaticGroupCount(),
			Ctx.Scenery->GetPropCount(), Ctx.Scenery->GetLightCount()));
	}
	if (Ctx.SkyRig != nullptr)
	{
		Lines.Add(FString::Printf(TEXT("sky: clouds %s, painterly %s, Lumen %s"),
			Ctx.SkyRig->HasClouds() ? TEXT("on") : TEXT("off"),
			Ctx.SkyRig->HasPainterly() ? TEXT("on") : TEXT("off"),
			Ctx.SkyRig->IsLumenEnabled() ? TEXT("on") : TEXT("off")));
	}
	if (Ctx.Audio != nullptr)
	{
		Lines.Add(FString::Printf(TEXT("audio: %d ambience beds playing"), Ctx.Audio->GetPlayingCount()));
	}
	for (const FString& FontLine : Ctx.FontLines)
	{
		Lines.Add(FontLine);
	}
	Lines.Add(Ctx.ProbeStatus);
	Lines.Add(FString::Printf(TEXT("player controller: %s   warnings %d   errors %d"),
		Ctx.bPlayerControllerFound ? TEXT("ok") : TEXT("NOT FOUND"), WarningCount, ErrorCount));
	Lines.Add(FString::Printf(TEXT("F9 -> %s  +  screenshot in %s"), *GetReportPath(), *GetScreenshotDir()));
	TArray<FString> Recent;
	GetRecentLines(8, Recent);
	for (const FString& Line : Recent)
	{
		Lines.Add(Line);
	}

	// A dark panel behind the lines (top left).
	const float LineHeight = 24.0f;
	FSunturnUiCmd Panel;
	Panel.Kind = ESunturnUiKind::RoundRect;
	Panel.X = 28.0f;
	Panel.Y = 28.0f;
	Panel.W = 1180.0f;
	Panel.H = 24.0f + LineHeight * float(Lines.Num());
	Panel.Radius = 12.0f;
	Panel.Color = FColor(10, 12, 20, 200);
	Ui.Add(Panel);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const bool bWarnLine = Lines[Index].StartsWith(TEXT("[W]")) || Lines[Index].StartsWith(TEXT("[E]"));
		AddOverlayLine(Ui, Lines[Index], 40.0f + LineHeight * float(Index), bWarnLine ? FColor(255, 190, 150, 255) : OverlayTextColor());
	}
}

bool FSunturnDiagnostics::WriteReport(const FSunturnDiagContext& Ctx, FString& OutPath)
{
	TArray<FString> Lines;
	Lines.Add(TEXT("SUNTURN DIAGNOSTICS"));
	Lines.Add(FString::Printf(TEXT("written: %s"), *FDateTime::Now().ToString()));
	Lines.Add(FString::Printf(TEXT("engine: %s"), *FEngineVersion::Current().ToString()));
	Lines.Add(FString::Printf(TEXT("graphics RHI: %s"), *GraphicsRhiName<FApp>()));
	Lines.Add(FString::Printf(TEXT("platform: %s   build: %s"), *UGameplayStatics::GetPlatformName(),
		*UKismetSystemLibrary::GetBuildConfiguration()));
	Lines.Add(FString::Printf(TEXT("project dir: %s"), *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())));
	Lines.Add(FString::Printf(TEXT("command line: %s"), FCommandLine::Get()));
	Lines.Add(FString::Printf(TEXT("data dir: %s (%s)"), *FPaths::ConvertRelativePathToFull(Ctx.DataDir),
		Ctx.bDataDirFound ? TEXT("found") : TEXT("MISSING")));
	Lines.Add(FString::Printf(TEXT("fps: %.1f   viewport %dx%d   quality: %s   safe mode: %s"), Ctx.Fps,
		Ctx.ViewportX, Ctx.ViewportY, *Ctx.QualityText, Ctx.bSafeMode ? TEXT("yes") : TEXT("no")));
	Lines.Add(FString::Printf(TEXT("player controller: %s"), Ctx.bPlayerControllerFound ? TEXT("ok") : TEXT("NOT FOUND")));
	Lines.Add(Ctx.DebugKeysNote.IsEmpty() ? FString(TEXT("engine debug keys: not checked yet")) : Ctx.DebugKeysNote);
	Lines.Add(Ctx.bScreenshotRequested
		? FString::Printf(TEXT("screenshot: requested together with this report - the newest ScreenShot*.png in %s"), *GetScreenshotDir())
		: FString(TEXT("screenshot: not requested")));
	Lines.Add(Ctx.ProbeStatus);

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("== fonts =="));
	for (const FString& FontLine : Ctx.FontLines)
	{
		Lines.Add(FontLine);
	}

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("== assets (manifest, slots, material parameters) =="));
	if (Ctx.Library != nullptr)
	{
		Ctx.Library->DescribeForReport(Lines);
	}

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("== scenery =="));
	if (Ctx.Scenery != nullptr)
	{
		Lines.Add(FString::Printf(TEXT("%d static instances in %d groups, %d props, %d local lights"),
			Ctx.Scenery->GetStaticInstanceCount(), Ctx.Scenery->GetStaticGroupCount(),
			Ctx.Scenery->GetPropCount(), Ctx.Scenery->GetLightCount()));
	}

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("== lighting state =="));
	if (Ctx.SkyRig != nullptr)
	{
		Ctx.SkyRig->DescribeForReport(Lines);
	}
	if (Ctx.Frame != nullptr)
	{
		const FSunturnCameraState& Cam = Ctx.Frame->Camera;
		Lines.Add(FString::Printf(TEXT("camera S pos (%.2f, %.2f, %.2f) target (%.2f, %.2f, %.2f) vfov %.2f focus %.2f m f/%.1f sensor %.0f mm"),
			Cam.Pos.X, Cam.Pos.Y, Cam.Pos.Z, Cam.Target.X, Cam.Target.Y, Cam.Target.Z, Cam.FovVDeg,
			Cam.FocusDistanceM, Cam.ApertureFstop, Cam.SensorWidthMm));
		for (const FSunturnLightState& Light : Ctx.Frame->Lights)
		{
			Lines.Add(FString::Printf(TEXT("light %d: %s at S (%.2f, %.2f, %.2f) %.2f cd radius %.1f m"),
				Light.Id, Light.bSpot ? TEXT("spot") : TEXT("point"), Light.Pos.X, Light.Pos.Y, Light.Pos.Z,
				Light.IntensityCd, Light.RadiusM));
		}
	}
	if (Ctx.Audio != nullptr)
	{
		Lines.Add(FString::Printf(TEXT("audio: %d ambience beds playing"), Ctx.Audio->GetPlayingCount()));
	}

	Lines.Add(TEXT(""));
	Lines.Add(TEXT("== console variables (live values) =="));
	for (const TCHAR* Name : ReportedCvars)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		Lines.Add(FString::Printf(TEXT("%s = %s"), Name, Variable != nullptr ? *Variable->GetString() : TEXT("(not found)")));
	}

	Lines.Add(TEXT(""));
	Lines.Add(FString::Printf(TEXT("== recent log (%d warnings, %d errors) =="), WarningCount, ErrorCount));
	TArray<FString> Recent;
	GetRecentLines(RingCapacity, Recent);
	for (const FString& Line : Recent)
	{
		Lines.Add(Line);
	}

	FString Text;
	for (const FString& Line : Lines)
	{
		Text += Line;
		Text += TEXT("\r\n");   // Windows line endings: opens cleanly in Notepad
	}

	const FString SavedDir = FPaths::ProjectSavedDir();
	IFileManager::Get().MakeDirectory(*SavedDir, true);
	OutPath = GetReportPath();
	const bool bOk = FFileHelper::SaveStringToFile(Text, *OutPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	if (bOk)
	{
		Info(FString::Printf(TEXT("diagnostics written: %s"), *OutPath));
	}
	else
	{
		Error(FString::Printf(TEXT("could not write %s"), *OutPath));
	}
	return bOk;
}

FString FSunturnDiagnostics::GetReportPath()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SunturnDiagnostics.txt"));
}

FString FSunturnDiagnostics::GetScreenshotDir()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
}
