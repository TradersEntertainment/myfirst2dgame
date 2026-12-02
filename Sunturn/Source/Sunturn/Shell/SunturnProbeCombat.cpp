// SunturnProbeCombat.cpp - a combat chapter's fight on the screen (the rework of 2026-12-01: docs/design/REWORK_2026_12.md
// 2, 7 - 9, 12, rulings 19 - 36; the integration brief docs/handoff/briefs/rework_integration.md item 6, engineer C).
//
// Every rule lives in the portable lab (Shell/Demo/st_play.h: the loop; st_play_view.h: what to draw); this file only
// draws what the view says and keeps the gear's save:
//   - the fight's parts (foes, keepers, gates, props, projectiles, Lokum, the slash arc and the rings) as static meshes by
//     asset id through the dynamics list, the pattern every moving thing already uses (ids from play_view_dynamic_base);
//     a part whose mesh gen_manifest.json does not list is a GREY BOX of its stand-in size, named once in the log as a
//     stand-in (never a glowing sphere); a missing light effect (the arc, a ring, the crescent) is not drawn at all;
//   - the hit's flash and the elders' and guardians' tint through the scenery's dynamic material instances (ruling 30);
//   - sparks, embers, candles as glow quads (they are light), the fight's lights as point lights;
//   - the HUD of ruling 22 with the HUD's vector and text commands (bars are rectangles): her flames and the sun energy
//     in the top-left row (the lamp pips and the staff's hour under them: SunturnProbeDemo.cpp's header), the keeper's
//     health and gold poise at the bottom centre, the spark count for 3 s after it changes, E's and U's pills, the help
//     strip at the bottom right (only the moment's lines: st_play_view.h PlayHud::help), the forge's page with the
//     menus' pattern (Turkish first, English under it) and the curtain of her light going out (ruling 34: the chapter is
//     kept, no reload); the pause screen's full list of keys;
//   - the fight's sounds mapped onto sounds the catalogue keeps (ruling 32; what is missing: docs/quality/GAP_PLAN.md);
//   - the gear's section of Saved/SunturnProgress.json (8.4) through a temp file and a rename, never in a replay.
// Status: compiles against the stubs (native/mock_compile.sh), unverified in the engine.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnLoc.h"
#include "Shell/SunturnLog.h"
#include "Shell/SunturnSpace.h"

#include "Core/st_gear.h"
#include "Shell/Demo/st_play.h"
#include "Shell/Demo/st_play_view.h"

#include <cmath>

namespace
{
	// ---- UI helpers (the same commands as SunturnProbeDemo.cpp's, which are local to that file) ----
	void CombatText(TArray<FSunturnUiCmd>& Ui, const FString& Text, float X, float Y, ESunturnFont Font, float SizePx, FColor Color,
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

	void CombatRoundRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, float Radius, FColor Color)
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

	void CombatRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, FColor Color)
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

	void CombatCircle(TArray<FSunturnUiCmd>& Ui, float Cx, float Cy, float Radius, float Thickness, FColor Color)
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

	void CombatLine(TArray<FSunturnUiCmd>& Ui, float X, float Y, float X2, float Y2, float Thickness, FColor Color)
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

	void CombatArc(TArray<FSunturnUiCmd>& Ui, float Cx, float Cy, float Radius, float A0, float A1, float Thickness, FColor Color)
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

	uint8 CombatAlpha(float Base, float K)
	{
		return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Base * FMath::Clamp(K, 0.0f, 1.0f)), 0, 255));
	}

	FString CombatUtf8(const std::string& Text)
	{
		return SunturnFiles::Utf8ToString(Text);
	}

	// A text of the lab in the player's language: Turkish, or the English when the player chose English (and it exists).
	FString CombatPick(const std::string& Tr, const std::string& En)
	{
		return (SunturnLoc::IsEnglish() && !En.empty()) ? CombatUtf8(En) : CombatUtf8(Tr);
	}

	// Every asset id the view can emit (design 16): the combat meshes PlaceFeelCombat looks up in the manifest.
	void CombatAssetIds(TArray<FString>& Out)
	{
		Out.Reset();
		const st::FoeKind Kinds[3] = {st::FoeKind::Moth, st::FoeKind::Beetle, st::FoeKind::Crow};
		for (const st::FoeKind Kind : Kinds)
		{
			for (int32 Part = 0; Part < 8; ++Part)
			{
				const std::string_view Id = stdemo::play_foe_part_asset(Kind, Part);
				if (!Id.empty())
				{
					Out.AddUnique(SunturnFiles::Utf8ToString(Id));
				}
			}
		}
		for (int32 Keeper = 1; Keeper <= 5; ++Keeper)
		{
			for (int32 Part = 0; Part < 5; ++Part)
			{
				const std::string_view Id = stdemo::play_keeper_part_asset(Keeper, Part);
				if (!Id.empty())
				{
					Out.AddUnique(SunturnFiles::Utf8ToString(Id));
				}
			}
		}
		const TCHAR* Others[] = {
			TEXT("pk_lokum_tortoise"),
			TEXT("pk_fx_slash_arc"), TEXT("pk_fx_shock_ring"), TEXT("pk_fx_sun_crescent"), TEXT("pk_fx_dust_puff"), TEXT("pk_fx_ember"),
			TEXT("pk_fx_feather"), TEXT("pk_fx_smoke_orb"), TEXT("pk_fx_spanner"), TEXT("pk_fx_saw_wheel"),
			TEXT("pk_prop_arena_gate"), TEXT("pk_prop_pogo_bulb"), TEXT("pk_prop_weight_plate"), TEXT("pk_prop_plate_door"),
			TEXT("pk_prop_gear_platform"), TEXT("pk_prop_crate"), TEXT("pk_prop_barrel"), TEXT("pk_prop_ground_lamp"),
			TEXT("pk_prop_niche"), TEXT("pk_prop_cracked_slab"), TEXT("pk_prop_pendulum_rod")};
		for (const TCHAR* Id : Others)
		{
			Out.AddUnique(FString(Id));
		}
	}

	// A stand-in box's tint (design 12: grey, named a stand-in): toward the part's own tint (an elder, a guardian), and
	// white-gold in a hit's flash. Four steps of each, so the tint material changes only a few times a flash.
	FString CombatStandinTint(const stdemo::PlayPart& P)
	{
		const float Grey = 0.42f;
		const float T = float(FMath::RoundToInt(FMath::Clamp(P.tint, 0.0f, 1.0f) * 4.0f)) / 4.0f;
		const float F = float(FMath::RoundToInt(FMath::Clamp(P.flash, 0.0f, 1.0f) * 4.0f)) / 4.0f;
		float R = FMath::Lerp(Grey, P.tint_r * 0.8f, 0.6f * T);
		float G = FMath::Lerp(Grey, P.tint_g * 0.8f, 0.6f * T);
		float B = FMath::Lerp(Grey, P.tint_b * 0.8f, 0.6f * T);
		R = FMath::Lerp(R, 1.0f, 0.85f * F);
		G = FMath::Lerp(G, 0.90f, 0.85f * F);
		B = FMath::Lerp(B, 0.66f, 0.85f * F);
		return FString::Printf(TEXT("#%02X%02X%02X"), FMath::Clamp(FMath::RoundToInt(R * 255.0f), 0, 255),
			FMath::Clamp(FMath::RoundToInt(G * 255.0f), 0, 255), FMath::Clamp(FMath::RoundToInt(B * 255.0f), 0, 255));
	}

	// The chapter's ability for good (design 10), Turkish first.
	const TCHAR* CombatAbilityName(int32 Ability, bool bEnglish)
	{
		switch (Ability)
		{
		case 1: return bEnglish ? TEXT("the Sun Slam") : TEXT("G\u00FCne\u015F \u00C7ak\u0131lmas\u0131");
		case 2: return bEnglish ? TEXT("the Echo Cut") : TEXT("Yank\u0131 Kesmesi");
		case 3: return bEnglish ? TEXT("05:17 Slow Time") : TEXT("05:17 A\u011F\u0131r \u00C7ekim");
		case 4: return bEnglish ? TEXT("the Sunturn Seal") : TEXT("G\u00FCnd\u00F6nd\u00FC M\u00FChr\u00FC");
		default: return bEnglish ? TEXT("the Ember Dash") : TEXT("Kor At\u0131lmas\u0131");
		}
	}

	FString CombatProgressPath()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SunturnProgress.json"));
	}

	bool CombatReadText(const FString& Path, std::string& Out)
	{
		Out.clear();
		TArray<uint8> Bytes;
		if (!FPaths::FileExists(Path) || !FFileHelper::LoadFileToArray(Bytes, *Path))
		{
			return false;
		}
		Out.assign(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<std::size_t>(Bytes.Num()));
		return true;
	}

	// The repair after the integration's review (finding 9): a gear change waits at most this long for its save, and a
	// failed write waits the first delay, doubling up to the last, before the next try.
	const float CombatGearSaveEvery = 2.0f;
	const float CombatGearRetryFirst = 5.0f;
	const float CombatGearRetryMost = 60.0f;

	// The HUD's colours (the header's: SunturnProbeDemo.cpp BuildFeelLabUi)
	const FColor CombatCream(248, 240, 220, 255);
	const FColor CombatCreamSoft(242, 232, 210, 210);
	const FColor CombatCreamFaint(235, 224, 200, 160);
}

bool FSunturnProbe::IsFeelCombat() const
{
	return bFeelLab && FeelLab.combat() && FeelLab.play().begun();
}

bool FSunturnProbe::IsFeelChapterDone() const
{
	if (IsFeelCombat())
	{
		return FeelLab.play().chapter_end(FeelLab.world());   // ruling 16: the tower lamp lit after the chapter's keeper
	}
	return FeelLab.goal().stage == stdemo::GoalStage::Done;
}

bool FSunturnProbe::IsFeelForgeHere() const
{
	return IsFeelCombat() && FeelPlayView.on && FeelPlayView.hud.prompt.forge && !FeelLab.play().forge_open();
}

// =================================================================================================
// Data and the gear (8.4)
// =================================================================================================
void FSunturnProbe::LoadFeelCombatData(FSunturnDiagnostics& Diag)
{
	// combat.json and gear.json (Content/Sunturn/Data): the fight's and the forge's numbers and words. A file that cannot
	// be read keeps the compiled defaults for it (said in the log). Takes effect at the lab's next start.
	std::string CombatJson;
	std::string GearJson;
	const FString CombatPath = SunturnFiles::DataDir() / TEXT("combat.json");
	const FString GearPath = SunturnFiles::DataDir() / TEXT("gear.json");
	if (!CombatReadText(CombatPath, CombatJson))
	{
		Diag.Warn(FString::Printf(TEXT("combat: could not read %s - the compiled numbers are used"), *CombatPath));
	}
	if (!CombatReadText(GearPath, GearJson))
	{
		Diag.Warn(FString::Printf(TEXT("combat: could not read %s - the compiled forge is used"), *GearPath));
	}
	std::vector<std::string> Messages;
	const bool bOk = FeelLab.set_play_texts(CombatJson, GearJson, Messages);
	for (const std::string& Line : Messages)
	{
		if (bOk)
		{
			Diag.Warn(FString(TEXT("combat: ")) + CombatUtf8(Line));
		}
		else
		{
			Diag.Error(FString(TEXT("combat: ")) + CombatUtf8(Line));
		}
	}
	// (what she owns is read by LoadFeelGearOnce, beside the progress, before anything can write the file)
}

void FSunturnProbe::LoadFeelGearOnce(FSunturnDiagnostics& Diag)
{
	// What she owns: read once a session from the progress file ("gear"), beside the rest of its progress and before
	// anything can write the file (the repair after the integration's review: the first write of a start that skips the
	// title came before this read, and a write without the gear erased it); a broken or missing file is a fresh start,
	// said in one log line. A replay run never reads it (8.4: FeelReplay::begin plays with the record's gear).
	if (bFeelGearLoaded)
	{
		return;
	}
	bFeelGearLoaded = true;
	if (bReplayRequested)
	{
		FeelGear = st::Gear();
		FeelGearDigest = st::gear_digest(FeelGear);
		FeelGearSavedDigest = FeelGearDigest;
		Diag.Info(TEXT("gear: a replay run - the progress file is neither read nor written (the record's gear is played)"));
		return;
	}
	std::string Text;
	ReadFeelProgressText(Text);
	std::vector<std::string> Log;
	st::gear_from_progress_text(Text, FeelGear, Log);
	for (const std::string& Line : Log)
	{
		Diag.Info(FString(TEXT("gear: ")) + CombatUtf8(Line));
	}
	FeelGearDigest = st::gear_digest(FeelGear);
	FeelGearSavedDigest = FeelGearDigest;
	Diag.Info(FString::Printf(TEXT("gear: %d sparks, %d cores, staff %d, vessel %d, shell %d"), FeelGear.wallet.sparks,
		FeelGear.wallet.cores, FeelGear.levels[0], FeelGear.levels[1], FeelGear.levels[2]));
}

bool FSunturnProbe::CanWriteFeelProgress() const
{
	// never in a replay run (asked for on the command line, loaded or playing: 8.4) and never after a test rig was loaded in
	// this session (probe "test_rig": true, the combat test chapter: its chapter I progress and gear are not the owner's)
	return !bReplayRequested && !bReplayStarted && !bReplayLoaded && !bFeelTestRig;
}

bool FSunturnProbe::ReadFeelProgressText(std::string& Out) const
{
	// the file; when a write was cut between the old file's removal and the rename (IFileManager::Move deletes the old file
	// first), only its .tmp is left: read that (the repair after the integration's review, finding 13)
	const FString Path = CombatProgressPath();
	if (CombatReadText(Path, Out))
	{
		return true;
	}
	if (CombatReadText(Path + TEXT(".tmp"), Out))
	{
		UE_LOG(LogSunturn, Warning, TEXT("progress: %s is missing, its .tmp is read (an earlier write was cut before its rename)"), *Path);
		return true;
	}
	return false;
}

void FSunturnProbe::StartFeelCombat(FSunturnDiagnostics& Diag)
{
	// her gear into the lab (a record's replay sets its own when it begins); the help strip and the view start afresh
	FeelLab.set_gear(FeelGear);
	FeelLokumPoseBefore = stdemo::PlayLokumPose::Hidden;
	bFeelBackRequest = false;
	bFeelForgeRequest = false;
	if (FeelLab.combat())
	{
		const stdemo::PlayChapter& Ch = FeelLab.strip().play;
		Diag.Info(FString::Printf(TEXT("combat: a combat chapter (probe %s): %d regions, %d arenas, %d foes, seed %llu"),
			*CombatUtf8(FeelLab.strip().probe), static_cast<int32>(Ch.regions.size()), static_cast<int32>(Ch.arenas.size()),
			static_cast<int32>(Ch.layout.foes.size()), static_cast<unsigned long long>(FeelLab.play().seed())));
	}
}

void FSunturnProbe::PlaceFeelCombat(USunturnAssetLibrary& Library, FSunturnDiagnostics& Diag)
{
	FeelCombatMeshes.Empty();
	FeelStandinLogged.Empty();
	FeelCombatNameKeys.clear();
	FeelCombatNames.Reset();
	TArray<FString> Ids;
	CombatAssetIds(Ids);
	// a breakable's piece named by the chapter's data (the content pass's request: niches and cracked floors of their own)
	for (const st::BreakableSpawn& Spawn : FeelLab.strip().play.layout.breakables)
	{
		if (!Spawn.asset.empty())
		{
			Ids.AddUnique(CombatUtf8(Spawn.asset));
		}
	}
	TArray<FString> Missing;
	for (const FString& Id : Ids)
	{
		if (Library.HasManifestMesh(Id))
		{
			FeelCombatMeshes.Add(Id);
		}
		else
		{
			Missing.Add(Id);
		}
	}
	if (FeelLab.combat())
	{
		Diag.Info(FString::Printf(TEXT("combat: %d of %d combat meshes imported; the others are drawn as grey stand-in boxes (a light effect: not drawn): %s"),
			FeelCombatMeshes.Num(), Ids.Num(), Missing.Num() > 0 ? *FString::Join(Missing, TEXT(", ")) : TEXT("none")));
	}
}

const FString& FSunturnProbe::CombatAssetName(std::string_view Asset)
{
	// one FString per asset id the view emits, made the first time it comes (the repair after the integration's review,
	// finding 13: no conversion per part per frame); a few dozen ids, cleared at each placement
	for (std::size_t I = 0; I < FeelCombatNameKeys.size(); ++I)
	{
		if (FeelCombatNameKeys[I] == Asset && static_cast<int32>(I) < FeelCombatNames.Num())
		{
			return FeelCombatNames[static_cast<int32>(I)];
		}
	}
	FeelCombatNameKeys.push_back(std::string(Asset));
	FeelCombatNames.Add(SunturnFiles::Utf8ToString(Asset));
	return FeelCombatNames[FeelCombatNames.Num() - 1];
}

bool FSunturnProbe::WriteFeelProgressText(const FString& Text, const TCHAR* Why)
{
	if (!CanWriteFeelProgress())
	{
		return false;   // never in a replay run, never after a test rig (8.4; the repair after the integration's review)
	}
	const FString Path = CombatProgressPath();
	const FString TempPath = Path + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(Text, *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogSunturn, Warning, TEXT("progress: could not write %s"), *TempPath);
		return false;
	}
	if (!IFileManager::Get().Move(*Path, *TempPath, true, true))
	{
		UE_LOG(LogSunturn, Warning, TEXT("progress: could not move %s over %s"), *TempPath, *Path);
		return false;
	}
#if !UE_BUILD_SHIPPING
	// every write of the owner's progress file, so that a PC round can see who wrote it and with which gear
	UE_LOG(LogSunturn, Log, TEXT("progress written: %s (%s; gear %s)"), *Path, Why,
		bFeelGearLoaded ? TEXT("written") : TEXT("kept as the file had it"));
#endif
	return true;
}

void FSunturnProbe::SaveFeelGear()
{
	if (!CanWriteFeelProgress() || !bFeelGearLoaded)
	{
		return;
	}
	// the file's other members are kept as they are (st::gear_progress_text sets "gear" only)
	std::string Old;
	ReadFeelProgressText(Old);
	const std::string Text = st::gear_progress_text(Old, FeelGear);
	if (WriteFeelProgressText(CombatUtf8(Text), TEXT("the gear")))
	{
		FeelGearSavedDigest = st::gear_digest(FeelGear);
		FeelGearRetryDelay = 0.0f;
		FeelGearSaveAt = TimeSeconds + CombatGearSaveEvery;
		UE_LOG(LogSunturn, Log, TEXT("gear saved: %d sparks, %d cores, %d fragments, staff %d, vessel %d, shell %d"), FeelGear.wallet.sparks,
			FeelGear.wallet.cores, FeelGear.wallet.fragments, FeelGear.levels[0], FeelGear.levels[1], FeelGear.levels[2]);
	}
	else
	{
		// (finding 9) not every frame after a failure: the next try waits 5 s, then 10, 20, 40, 60 at most
		FeelGearRetryDelay = FMath::Clamp(FeelGearRetryDelay * 2.0f, CombatGearRetryFirst, CombatGearRetryMost);
		FeelGearRetryAt = TimeSeconds + FeelGearRetryDelay;
		UE_LOG(LogSunturn, Warning, TEXT("gear: not saved - the next try in %.0f s"), double(FeelGearRetryDelay));
	}
}

void FSunturnProbe::FlushFeelGear()
{
	// a quit (EndPlay, the menu's quit) or the chapter's end: a change still waiting for its save is written now
	if (bFeelGearLoaded && FeelGearDigest != FeelGearSavedDigest && CanWriteFeelProgress())
	{
		SaveFeelGear();
	}
}

// =================================================================================================
// After the lab's steps: sounds, E's talk and room, the bell, a found charm, saving
// =================================================================================================
void FSunturnProbe::UpdateFeelCombat(bool bLive)
{
	if (!IsFeelCombat())
	{
		return;
	}
	auto Cue = [this](const TCHAR* Id, float Volume, float Pitch)
	{
		AddFeelUiCue(Id, Volume, Pitch);
	};
	const stdemo::LabPlay& Play = FeelLab.play();
	const stdemo::PlayStepReport& R = FeelLab.play_frame_report();

	// ---- 1. the fight's sounds (ruling 32: onto sounds the catalogue keeps; what is missing: GAP_PLAN) ----
	FeelSparkSoundCooldown = FMath::Max(0.0f, FeelSparkSoundCooldown - stdemo::lab_step_s);
	const st::CombatEvents& Events = FeelLab.play_frame_events();
	for (int32 I = 0; I < Events.count; ++I)
	{
		const st::CombatEvent& E = Events.items[static_cast<std::size_t>(I)];
		const st::FoeKind Kind = (E.target == st::TargetKind::Foe && E.subject >= 0 && E.subject < Play.world().foe_count)
			? Play.world().foes[static_cast<std::size_t>(E.subject)].kind : st::FoeKind::Moth;
		switch (E.kind)
		{
		case st::CombatEventKind::Hit:
			if (E.target == st::TargetKind::Keeper)
			{
				Cue(TEXT("sfx_cmn_gate_latch"), 0.78f, 0.72f);
			}
			else if (E.target == st::TargetKind::Foe)
			{
				Cue(TEXT("sfx_cmn_pottery_clink"), 0.62f, Kind == st::FoeKind::Beetle ? 0.82f : (Kind == st::FoeKind::Crow ? 1.18f : 1.32f));
			}
			else if (E.target == st::TargetKind::Breakable)
			{
				Cue(TEXT("sfx_cmn_pottery_clink"), 0.70f, 0.74f);
			}
			break;
		case st::CombatEventKind::Blocked:
			Cue(TEXT("sfx_cmn_gate_latch"), 0.85f, 1.25f);
			break;
		case st::CombatEventKind::Parried:
			Cue(TEXT("sfx_cmn_gate_latch"), 0.80f, 1.60f);
			Cue(TEXT("tun_clock_tick"), 0.90f, 1.10f);
			break;
		case st::CombatEventKind::Reflected:
			Cue(TEXT("tun_clock_tick"), 0.80f, 1.30f);
			break;
		case st::CombatEventKind::Bounced:
			Cue(TEXT("tun_wind_gust_1"), 0.50f, 1.40f);
			break;
		case st::CombatEventKind::DashBegan:
			Cue(TEXT("tun_wind_gust_3"), 0.55f, 1.35f);
			break;
		case st::CombatEventKind::DashBurned:
		case st::CombatEventKind::FocusBegan:
			Cue(TEXT("sfx_cmn_candle_catch"), 0.55f, E.kind == st::CombatEventKind::FocusBegan ? 0.80f : 1.10f);
			break;
		case st::CombatEventKind::FocusHealed:
		case st::CombatEventKind::Respawned:
			Cue(TEXT("sfx_cmn_match_strike"), 0.62f, 1.0f);
			break;
		case st::CombatEventKind::WaveCast:
			Cue(TEXT("tun_wind_gust_4"), 0.70f, 0.80f);
			Cue(TEXT("sfx_cmn_candle_catch"), 0.50f, 1.25f);
			break;
		case st::CombatEventKind::SlamLanded:
		case st::CombatEventKind::KeeperPhase:
			Cue(TEXT("tun_clock_tock"), 0.95f, 0.55f);
			break;
		case st::CombatEventKind::EchoSent:
			Cue(TEXT("tun_wind_gust_4"), 0.45f, 1.70f);   // Yanki Kesmesi's echo leaving the finisher (a stand-in sound)
			break;
		case st::CombatEventKind::Hurt:
			Cue(TEXT("tun_clock_tock"), 0.85f, 0.55f);
			break;
		case st::CombatEventKind::GoldenShell:
			Cue(TEXT("tun_bell_lokum_3"), 0.80f, 1.0f);
			break;
		case st::CombatEventKind::LightOut:
			Cue(TEXT("tun_wind_gust_3"), 0.70f, 0.50f);
			UE_LOG(LogSunturn, Log, TEXT("combat: her light went out at x %.2f (she wakes at the last lamp she lit)"), double(E.at.x));
			break;
		case st::CombatEventKind::LampRing:
			Cue(TEXT("tun_wind_gust_1"), 0.50f, 0.90f);
			break;
		case st::CombatEventKind::FoeTell:
			if (Kind == st::FoeKind::Beetle)
			{
				Cue(TEXT("sfx_prg_clockwork_ratchet"), 0.45f, 1.10f);   // the claws' rattle
			}
			break;
		case st::CombatEventKind::FoeAttack:
			Cue(Kind == st::FoeKind::Beetle ? TEXT("sfx_cmn_gate_latch") : TEXT("tun_wind_gust_2"), 0.45f,
				Kind == st::FoeKind::Beetle ? 0.80f : (Kind == st::FoeKind::Crow ? 0.70f : 1.60f));
			break;
		case st::CombatEventKind::FoeArmourBroken:
			Cue(TEXT("sfx_cmn_gate_latch"), 0.90f, 0.60f);
			Cue(TEXT("sfx_cmn_pottery_clink"), 0.60f, 0.90f);
			break;
		case st::CombatEventKind::FoeFlipped:
			Cue(TEXT("sfx_cmn_cart_roll"), 0.50f, 1.0f);
			break;
		case st::CombatEventKind::FoeLampOut:
			Cue(TEXT("tun_wind_gust_2"), 0.50f, 0.60f);
			break;
		case st::CombatEventKind::FoeDied:
			Cue(TEXT("sfx_cmn_pottery_clink"), 0.60f, 0.80f);
			Cue(TEXT("tun_wind_gust_2"), 0.35f, 1.80f);
			break;
		case st::CombatEventKind::KeeperBegan:
		case st::CombatEventKind::GatesRising:
		case st::CombatEventKind::GatesSinking:
			Cue(TEXT("sfx_prg_clockwork_ratchet"), 0.90f, 0.66f);
			Cue(TEXT("sfx_cmn_gate_latch"), 0.70f, 0.60f);
			if (E.kind == st::CombatEventKind::KeeperBegan)
			{
				UE_LOG(LogSunturn, Log, TEXT("combat: a keeper's fight began (the gates rise)"));
			}
			break;
		case st::CombatEventKind::KeeperTell:
			Cue(TEXT("tun_clock_tick"), 0.50f, 0.80f);
			break;
		case st::CombatEventKind::KeeperActive:
			Cue(TEXT("tun_wind_gust_3"), 0.60f, 0.70f);
			break;
		case st::CombatEventKind::KeeperKneel:
			Cue(TEXT("sfx_cmn_gate_latch"), 0.90f, 0.55f);
			break;
		case st::CombatEventKind::KeeperToll:
			Cue(TEXT("tun_clock_tock"), 1.0f, 0.45f);   // the tower bell's toll: a stand-in sound (GAP_PLAN)
			break;
		case st::CombatEventKind::KeeperTeleport:
			Cue(TEXT("tun_wind_gust_4"), 0.60f, 1.50f);
			break;
		case st::CombatEventKind::KeeperDefeated:
			Cue(TEXT("tun_wind_gust_4"), 0.80f, 0.70f);
			Cue(TEXT("sfx_cmn_candle_catch"), 0.60f, 0.90f);
			UE_LOG(LogSunturn, Log, TEXT("combat: a keeper beaten"));
			break;
		case st::CombatEventKind::SparkGathered:
			if (FeelSparkSoundCooldown <= 0.0f)
			{
				FeelSparkSoundCooldown = 0.12f;
				Cue(TEXT("sfx_cmn_pickup"), 0.30f, 1.30f);
			}
			break;
		case st::CombatEventKind::CoreGained:
		case st::CombatEventKind::FragmentGained:
			Cue(TEXT("sfx_prg_gear_click"), 0.80f, 1.0f);
			break;
		case st::CombatEventKind::BreakableBroken:
			Cue(TEXT("sfx_cmn_pottery_clink"), 0.70f, 0.70f);
			break;
		default:
			break;
		}
	}
	if (Events.dropped > 0)
	{
		UE_LOG(LogSunturn, Warning, TEXT("combat: %d fight events of this frame did not fit (sounds only)"), Events.dropped);
	}
	// Lokum (his sounds come from his pose's changes: the view keeps his state)
	const stdemo::PlayLokumPose Pose = FeelPlayView.lokum.pose;
	if (Pose != FeelLokumPoseBefore)
	{
		if (Pose == stdemo::PlayLokumPose::Withdrawn)
		{
			Cue(TEXT("sfx_cmn_shell_hide"), 0.70f, 1.0f);
		}
		else if (Pose == stdemo::PlayLokumPose::Sliding)
		{
			Cue(TEXT("tun_wind_gust_1"), 0.45f, 0.85f);
			Cue(TEXT("tun_bell_lokum_2"), 0.50f, 1.0f);
		}
		else if (Pose == stdemo::PlayLokumPose::OnPlate)
		{
			Cue(TEXT("sfx_prg_gear_click"), 0.70f, 0.90f);
		}
		FeelLokumPoseBefore = Pose;
	}

	// ---- 2. E: the townsperson's talk and a house's small memory room (the shell's screens; live play only) ----
	if (bLive)
	{
		if (R.talk && !bNpcTalkOpen && bFeelNpcPlaced)
		{
			bNpcTalkOpen = true;
			NpcTalkLine = 0;
			bNpcTalkAfter = (CompletedChaptersMask & (1u << uint32(FMath::Clamp(FeelChapter, 1, 5) - 1))) != 0u;
			Cue(TEXT("sfx_cmn_page_turn"), 0.45f, 1.0f);
		}
		if (R.room && R.room_seam >= 0 && R.room_seam < FeelDioramas.Num() && FeelDepthLayer == 0)
		{
			FSunturnDioramaSlot& Dio = FeelDioramas[R.room_seam];
			if (!Dio.bOpen)
			{
				Dio.bOpen = true;
				FeelWhisperText = Dio.SecretWhisperTr;
				FeelWhisperTextEn = Dio.SecretWhisperEn;
				FeelWhisperMax = 6.2f;
				FeelWhisperTimer = 6.2f;
			}
			FeelDepthLayer = 1;
			FeelDepthDioramaIdx = R.room_seam;
			FeelDepthRoomX = FMath::Clamp(FeelLab.body().pos.x, Dio.X - 1.35f, Dio.X + 1.35f);
			FeelDepthRoomVelX = 0.0f;
			FeelDepthRoomFacing = (FeelLab.body().facing < 0) ? -1 : 1;
			Cue(TEXT("sfx_cmn_door_wood"), 0.60f, 1.0f);
		}
	}

	// ---- 3. a region changed: into a memory dungeon through its house (the house stays parted), or back out ----
	// (the house is the seam whose "dungeon" names the region, any of the chapter's: Kyoto's opens from its second)
	if (R.region_to >= 0 && R.region_to != R.region_from)
	{
		const stdemo::PlayRegion& To = Play.region_def(R.region_to);
		Cue(TEXT("sfx_cmn_door_wood"), 0.70f, To.seam.empty() ? 0.90f : 1.0f);
		const int32 House = stdemo::play_dungeon_house(FeelLab.strip().play, R.region_to);
		if (House >= 0 && House < FeelDioramas.Num() && !FeelDioramas[House].bOpen)
		{
			FeelDioramas[House].bOpen = true;
			FeelWhisperText = FeelDioramas[House].SecretWhisperTr;
			FeelWhisperTextEn = FeelDioramas[House].SecretWhisperEn;
			FeelWhisperMax = 6.2f;
			FeelWhisperTimer = 6.2f;
		}
		UE_LOG(LogSunturn, Log, TEXT("combat: she is in region %d (%s), through house %d"), R.region_to, *CombatUtf8(To.id), House);
	}

	// ---- 4. the Memory Bell's gifts, a bell rung too early, a charm found in a niche ----
	if (R.bell_rung >= 0)
	{
		const int32 Ability = static_cast<int32>(Play.region_def(R.bell_rung).bell.ability);
		FeelWhisperText = FString::Printf(TEXT("An\u0131 \u00C7an\u0131 \u00E7ald\u0131 \u2014 %s art\u0131k senin; d\u0131\u015Far\u0131da Zaman K\u00F6pr\u00FCs\u00FC uyand\u0131."),
			CombatAbilityName(Ability, false));
		FeelWhisperTextEn = FString::Printf(TEXT("The Memory Bell rang \u2014 %s is yours for good; outside, the Time Bridge wakes."),
			CombatAbilityName(Ability, true));
		FeelWhisperMax = 6.5f;
		FeelWhisperTimer = 6.5f;
		Cue(TEXT("tun_bell_lokum_1"), 0.95f, 0.50f);
		Cue(TEXT("sfx_prg_clockwork_ratchet"), 0.70f, 0.85f);
		UE_LOG(LogSunturn, Log, TEXT("combat: the Memory Bell of region %d rang: ability %d, the gear changed"), R.bell_rung, Ability);
		// ruling 21: the "n / 10 memories" count stays; the dungeon's bell is the memory of the house that opens it
		// (the seam whose "dungeon" names the region, any house of the chapter), kept at once (never in a replay)
		const int32 House = stdemo::play_dungeon_house(FeelLab.strip().play, R.bell_rung);
		if (bLive && !bReplayStarted && !bReplayLoaded && House >= 0 && House < FeelDioramas.Num())
		{
			const uint32 MemBit = 1u << uint32(FMath::Clamp(FeelChapter - 1, 0, 4) * 2 + FMath::Min(House, 1));
			FeelDioramas[House].bSanctuaryRung = true;
			if ((CollectedMemoriesMask & MemBit) == 0u)
			{
				CollectedMemoriesMask |= MemBit;
				SaveFeelProgress();
				UE_LOG(LogSunturn, Log, TEXT("combat: house %d's memory kept (the dungeon's bell)"), House);
			}
		}
	}
	else if (R.bell_waits >= 0)
	{
		FeelWhisperText = TEXT("\u00C7an sesleniyor ama bir \u015Fey vermiyor \u2014 bu odan\u0131n muhaf\u0131z\u0131 h\u00E2l\u00E2 burada.");
		FeelWhisperTextEn = TEXT("The bell sings but gives nothing \u2014 this room's guardian is still here.");
		FeelWhisperMax = 5.0f;
		FeelWhisperTimer = 5.0f;
	}
	if (R.echo_struck >= 0)
	{
		// an echo button (Kyoto's gong): her echo struck it, what it holds opens for good (a stand-in sound: GAP_PLAN)
		Cue(TEXT("tun_bell_lokum_1"), 0.90f, 0.42f);
		UE_LOG(LogSunturn, Log, TEXT("combat: her echo struck the gong %d (what it holds opens)"), R.echo_struck);
	}
	if (R.charm_found >= 0 && R.charm_found < static_cast<int32>(st::charm_count))
	{
		const st::CharmDef& Charm = Play.gear_tuning().charms[static_cast<std::size_t>(R.charm_found)];
		FeelWhisperText = FString::Printf(TEXT("Gizli ni\u015Fte bir t\u0131ls\u0131m: %s"), *CombatUtf8(Charm.name.tr));
		FeelWhisperTextEn = FString::Printf(TEXT("A charm in a hidden niche: %s"), *CombatUtf8(Charm.name.en));
		FeelWhisperMax = 5.5f;
		FeelWhisperTimer = 5.5f;
		Cue(TEXT("sfx_cmn_pickup"), 0.80f, 0.90f);
	}

	// ---- 5. the forge's page ----
	switch (R.forge_action)
	{
	case st::ForgeAction::Moved: Cue(TEXT("ui_menu_move"), 0.55f, 1.0f); break;
	case st::ForgeAction::Bought: Cue(TEXT("sfx_prg_gear_click"), 0.85f, 1.0f); Cue(TEXT("sfx_cmn_match_strike"), 0.50f, 1.10f); break;
	case st::ForgeAction::Wore: Cue(TEXT("sfx_cmn_putdown"), 0.65f, 1.0f); break;
	case st::ForgeAction::TookOff: Cue(TEXT("sfx_cmn_pickup"), 0.65f, 1.0f); break;
	case st::ForgeAction::Refused: Cue(TEXT("ui_not_yet"), 0.85f, 1.0f); break;
	case st::ForgeAction::Closed: Cue(TEXT("ui_back"), 0.60f, 1.0f); break;
	default: break;
	}
	if (R.forge_opened)
	{
		Cue(TEXT("sfx_cmn_page_turn"), 0.70f, 1.0f);
	}

	// ---- 6. what she owns: the shell's copy follows the lab's at once (a chapter switch carries it); the save (never in a
	// replay run or after a test rig) at most every 2 s, at once at a lamp, the forge, the bell, a charm and a keeper beaten
	// (the chapter's end writes it with the chapters' progress: UpdateFeelLab's SaveFeelProgress, right after this call);
	// after a failed write it waits (the repair after the integration's review, finding 9) ----
	if (bLive && !bReplayStarted && !bReplayLoaded)
	{
		const st::Gear& Now = Play.gear();
		const uint64 NowDigest = st::gear_digest(Now);
		if (NowDigest != FeelGearDigest)
		{
			FeelGear = Now;
			FeelGearDigest = NowDigest;
		}
		if (FeelGearDigest != FeelGearSavedDigest && CanWriteFeelProgress() && TimeSeconds >= FeelGearRetryAt)
		{
			bool bMoment = R.bell_rung >= 0 || R.charm_found >= 0 || R.forge_action == st::ForgeAction::Bought ||
				R.forge_action == st::ForgeAction::Wore || R.forge_action == st::ForgeAction::TookOff;
			for (int32 I = 0; I < Events.count && !bMoment; ++I)
			{
				const st::CombatEventKind Kind = Events.items[static_cast<std::size_t>(I)].kind;
				bMoment = Kind == st::CombatEventKind::Checkpoint || Kind == st::CombatEventKind::KeeperDefeated;
			}
			if (bMoment || TimeSeconds >= FeelGearSaveAt)
			{
				SaveFeelGear();
			}
		}
	}
}

// =================================================================================================
// The fight's parts, glows and lights
// =================================================================================================
void FSunturnProbe::DrawFeelCombat(FSunturnFrame& Out)
{
	stdemo::play_view(FeelLab, FeelPlayView);
	const stdemo::PlayView& V = FeelPlayView;
	if (!V.on)
	{
		return;
	}
	if (V.dropped > 0 && FeelCombatDroppedLogged < 20)
	{
		++FeelCombatDroppedLogged;
		UE_LOG(LogSunturn, Warning, TEXT("combat view: %d things did not fit this frame (parts %d, glows %d, lights %d): never a silent cap"),
			V.dropped, V.part_count, V.glow_count, V.light_count);
	}
	const st::CombatData& Data = FeelLab.play().data();
	for (int32 I = 0; I < V.part_count && I < stdemo::play_view_max_parts; ++I)
	{
		const stdemo::PlayPart& P = V.parts[static_cast<std::size_t>(I)];
		if (P.fade <= 0.02f)
		{
			continue;   // gone into light (or not yet gathered)
		}
		const bool bLight = P.role == stdemo::PlayPartRole::Slash || P.role == stdemo::PlayPartRole::Ring;
		const FString& Asset = CombatAssetName(P.asset);
		const FSunturnQuatS Rot(P.rot[0], P.rot[1], P.rot[2], P.rot[3]);
		FSunturnDynamicState State;
		State.Id = stdemo::play_view_dynamic_base + P.id;
		State.bCastShadows = !bLight;
		State.Xform.Rot = Rot;
		if (FeelCombatMeshes.Contains(Asset))
		{
			// the generated piece (or the code-made effect) at its pivot; a part breaking into light shrinks a little and
			// glows out (an opaque mesh cannot fade)
			const float K = bLight ? 1.0f : FMath::Lerp(0.85f, 1.0f, FMath::Clamp(P.fade, 0.0f, 1.0f));
			State.AssetId = Asset;
			State.Xform.Pos = FSunturnVecS(P.pos.x, P.pos.y, P.pos.z);
			State.Xform.Scale = FSunturnVecS(P.scale.x * K, P.scale.y * K, P.scale.z * K);
			if (bLight)
			{
				// the slash arc and the rings: their emit colour (the staff level's, ruling 19) and their fade
				State.bGlowColor = true;
				State.GlowColor = FLinearColor(P.tint_r, P.tint_g, P.tint_b);
				State.Emissive = FMath::Clamp(P.fade, 0.0f, 1.0f);
			}
			else
			{
				State.Flash = FMath::Max(P.flash, 0.8f * (1.0f - FMath::Clamp(P.fade, 0.0f, 1.0f)));
				State.Tint = FLinearColor(P.tint_r, P.tint_g, P.tint_b);
				State.TintAmount = P.tint;
			}
			Out.Dynamics.Add(State);
			continue;
		}
		// not imported: a grey stand-in box of its size about its pivot (design 12), named once in the log; a light
		// effect is not drawn at all (no cheap lights). A piece the chapter's data names (a breakable's "asset") stands in
		// as its kind's prop (P.standin).
		st::Vec3 Lo;
		st::Vec3 Hi;
		const bool bBox = stdemo::play_part_box(Data, P.standin.empty() ? P.asset : P.standin, Lo, Hi);
		if (!FeelStandinLogged.Contains(Asset))
		{
			FeelStandinLogged.Add(Asset);
			UE_LOG(LogSunturn, Log, TEXT("combat: %s is not imported: %s"), *Asset,
				bBox ? TEXT("a grey stand-in box") : TEXT("a light effect, not drawn"));
		}
		if (!bBox)
		{
			continue;
		}
		// the box's bottom middle in the part's frame: the scenery lifts an engine cube by half its height along its own up
		const FSunturnVecS Base(0.5f * (Lo.x + Hi.x) * P.scale.x, Lo.y * P.scale.y, 0.5f * (Lo.z + Hi.z) * P.scale.z);
		const FSunturnVecS Turned = SunturnSpace::Rotate(Rot, Base);
		State.AssetId = TEXT("shape_cube");
		State.Xform.Pos = FSunturnVecS(P.pos.x + Turned.X, P.pos.y + Turned.Y, P.pos.z + Turned.Z);
		State.Xform.Scale = FSunturnVecS(FMath::Max(0.02f, (Hi.x - Lo.x) * P.scale.x), FMath::Max(0.02f, (Hi.y - Lo.y) * P.scale.y),
			FMath::Max(0.02f, (Hi.z - Lo.z) * P.scale.z));
		State.TintHex = CombatStandinTint(P);
		Out.Dynamics.Add(State);
	}
	// light and flame: glow quads (sparks, embers, a tell's light, Lokum's candle) and point lights
	for (int32 I = 0; I < V.glow_count && I < stdemo::play_view_max_glows; ++I)
	{
		const stdemo::PlayGlow& G = V.glows[static_cast<std::size_t>(I)];
		FSunturnGlowState Glow;
		Glow.Id = stdemo::play_view_glow_base + G.id;
		Glow.Pos = FSunturnVecS(G.pos.x, G.pos.y, G.pos.z);
		Glow.SizeX = G.size;
		Glow.SizeY = G.height > 0.0f ? G.height : G.size;
		Glow.Color = FLinearColor(G.r, G.g, G.b);
		Glow.Intensity = G.intensity;
		Glow.AngleDeg = G.angle_deg;
		DemoGlows.Add(Glow);
	}
	for (int32 I = 0; I < V.light_count && I < stdemo::play_view_max_lights; ++I)
	{
		const stdemo::PlayLight& L = V.lights[static_cast<std::size_t>(I)];
		FSunturnLightState Light;
		Light.Id = stdemo::play_view_light_base + L.id;
		Light.Pos = FSunturnVecS(L.pos.x, L.pos.y, L.pos.z);
		Light.Color = FLinearColor(L.r, L.g, L.b);
		Light.IntensityCd = L.candela;
		Light.RadiusM = L.radius;
		Light.SourceRadiusM = 0.05f;
		Light.bShadows = false;
		Out.Lights.Add(Light);
	}
}

// =================================================================================================
// The HUD (ruling 22)
// =================================================================================================
void FSunturnProbe::BuildFeelCombatHeader(TArray<FSunturnUiCmd>& Ui) const
{
	// the top-left row: her flames (the vessel, 5.1) and the sun energy under them; the spark count beside them for 3 s
	// after it changes. The lamp pips and the staff's hour are the rows under it (SunturnProbeDemo.cpp).
	const stdemo::PlayHud& H = FeelPlayView.hud;
	if (!FeelPlayView.on || !H.shown)
	{
		return;
	}
	const float X0 = 58.0f;
	const float Cy = 46.0f;
	const float Pitch = 30.0f;
	const int32 MaxFlames = FMath::Clamp(H.max_flames, 0, 10);
	if (H.aura)
	{
		// Son Nefes Cani's gold aura behind the row
		CombatRoundRect(Ui, X0 - 22.0f, Cy - 22.0f, Pitch * float(MaxFlames) + 14.0f, 42.0f, 14.0f, FColor(255, 206, 96, 46));
	}
	for (int32 I = 0; I < MaxFlames; ++I)
	{
		const float Cx = X0 + Pitch * float(I);
		if (I < H.flames)
		{
			// a small flame: a soft halo, the body, its narrowing top and a bright core (vector shapes, no glyph)
			CombatCircle(Ui, Cx, Cy, 12.5f, 0.0f, FColor(255, 168, 64, 52));
			CombatCircle(Ui, Cx, Cy + 3.0f, 8.0f, 0.0f, FColor(255, 176, 74, 240));
			CombatCircle(Ui, Cx, Cy - 4.0f, 5.5f, 0.0f, FColor(255, 196, 96, 240));
			CombatCircle(Ui, Cx, Cy - 9.0f, 2.8f, 0.0f, FColor(255, 214, 120, 230));
			CombatCircle(Ui, Cx, Cy + 4.0f, 3.6f, 0.0f, FColor(255, 246, 216, 245));
		}
		else
		{
			CombatCircle(Ui, Cx, Cy + 3.0f, 7.5f, 1.6f, CombatCreamFaint);
			CombatCircle(Ui, Cx, Cy - 5.0f, 3.6f, 1.4f, FColor(235, 224, 200, 110));
		}
	}
	if (H.focus > 0.0f && H.flames < MaxFlames)
	{
		// focus under way: a gold ring closing round the flame it will give back
		const float Cx = X0 + Pitch * float(H.flames);
		CombatArc(Ui, Cx, Cy, 13.5f, -90.0f, -90.0f + 360.0f * FMath::Clamp(H.focus, 0.0f, 1.0f), 2.4f, FColor(255, 214, 120, 235));
	}
	// the sun energy: a slim bar under the flames, ticks at a third and two thirds (the wave's and focus's 33)
	const float BarX = X0 - 14.0f;
	const float BarY = 66.0f;
	const float BarW = 262.0f;
	CombatRoundRect(Ui, BarX, BarY, BarW, 7.0f, 3.5f, FColor(10, 10, 14, 170));
	const float Fill = BarW * FMath::Clamp(H.energy, 0.0f, 1.0f);
	if (Fill > 1.0f)
	{
		CombatRoundRect(Ui, BarX, BarY, Fill, 7.0f, 3.5f, H.energy >= 0.33f ? FColor(255, 222, 150, 235) : FColor(214, 176, 112, 200));
	}
	CombatLine(Ui, BarX + BarW / 3.0f, BarY - 1.0f, BarX + BarW / 3.0f, BarY + 8.0f, 1.0f, FColor(20, 18, 22, 200));
	CombatLine(Ui, BarX + 2.0f * BarW / 3.0f, BarY - 1.0f, BarX + 2.0f * BarW / 3.0f, BarY + 8.0f, 1.0f, FColor(20, 18, 22, 200));
	// the spark count (and the cores and fragments) for 3 s after it changes
	if (H.sparks_shown && H.sparks_alpha > 0.01f)
	{
		const float A = FMath::Clamp(H.sparks_alpha, 0.0f, 1.0f);
		const float Sx = 362.0f;
		CombatCircle(Ui, Sx, Cy, 4.2f, 0.0f, FColor(255, 226, 150, CombatAlpha(240.0f, A)));
		CombatLine(Ui, Sx - 9.0f, Cy, Sx + 9.0f, Cy, 1.2f, FColor(255, 226, 150, CombatAlpha(200.0f, A)));
		CombatLine(Ui, Sx, Cy - 9.0f, Sx, Cy + 9.0f, 1.2f, FColor(255, 226, 150, CombatAlpha(200.0f, A)));
		FString Count = FString::Printf(TEXT("%d"), H.sparks);
		if (H.cores > 0 || H.fragments > 0)
		{
			Count += SunturnLoc::IsEnglish()
				? FString::Printf(TEXT("   \u00B7   %d %s   \u00B7   %d/%d fragments"), H.cores, H.cores == 1 ? TEXT("core") : TEXT("cores"), H.fragments,
					H.fragments_per_core)
				: FString::Printf(TEXT("   \u00B7   %d \u00E7ekirdek   \u00B7   %d/%d par\u00E7a"), H.cores, H.fragments, H.fragments_per_core);
		}
		CombatText(Ui, Count, Sx + 18.0f + 1.5f, Cy - 11.0f + 1.5f, ESunturnFont::Ui, 19.0f, FColor(18, 15, 14, CombatAlpha(175.0f, A)), ESunturnAlign::Left);
		CombatText(Ui, Count, Sx + 18.0f, Cy - 11.0f, ESunturnFont::Ui, 19.0f, FColor(255, 240, 204, CombatAlpha(250.0f, A)), ESunturnAlign::Left);
	}
}

void FSunturnProbe::BuildFeelCombatHud(TArray<FSunturnUiCmd>& Ui) const
{
	const stdemo::PlayHud& H = FeelPlayView.hud;
	if (!FeelPlayView.on || !H.shown)
	{
		return;
	}
	const bool bEn = SunturnLoc::IsEnglish();

	// ---- the keeper's (or a guardian's) bars at the bottom centre while its fight is on ----
	if (H.keeper)
	{
		const float Px = 576.0f;
		const float Py = 914.0f;
		const float Pw = 768.0f;
		CombatRoundRect(Ui, Px, Py, Pw, 104.0f, 18.0f, FColor(14, 12, 18, 170));
		const FString NameTr = SunturnFiles::Utf8ToString(H.keeper_name_tr);
		const FString NameEn = SunturnFiles::Utf8ToString(H.keeper_name_en);
		CombatText(Ui, bEn && !NameEn.IsEmpty() ? NameEn : NameTr, 960.0f, Py + 10.0f, ESunturnFont::Title, 23.0f, FColor(240, 220, 182, 250),
			ESunturnAlign::Center);
		if (!bEn && !NameEn.IsEmpty())
		{
			CombatText(Ui, NameEn, 960.0f, Py + 38.0f, ESunturnFont::Ui, 13.5f, CombatCreamFaint, ESunturnAlign::Center);
		}
		const float BarX = Px + 44.0f;
		const float BarW = Pw - 88.0f;
		const float HealthY = Py + 60.0f;
		CombatRoundRect(Ui, BarX, HealthY, BarW, 12.0f, 6.0f, FColor(8, 8, 10, 210));
		const float HealthW = BarW * FMath::Clamp(H.keeper_health, 0.0f, 1.0f);
		if (HealthW > 1.0f)
		{
			CombatRoundRect(Ui, BarX, HealthY, HealthW, 12.0f, 6.0f, FColor(212, 112, 74, 240));
		}
		const float PoiseY = HealthY + 18.0f;
		CombatRoundRect(Ui, BarX, PoiseY, BarW, 6.0f, 3.0f, FColor(8, 8, 10, 200));
		const float PoiseW = BarW * FMath::Clamp(H.keeper_poise, 0.0f, 1.0f);
		if (PoiseW > 1.0f)
		{
			CombatRoundRect(Ui, BarX, PoiseY, PoiseW, 6.0f, 3.0f, H.keeper_kneeling ? FColor(255, 238, 170, 250) : FColor(236, 190, 92, 240));
		}
	}

	// ---- E's pill (only while E would act: she stands, her light not out) and U's (the forge here) ----
	if (FeelUiMode == 0 && !bReplayStarted && !FeelLab.play().forge_open() && H.fade < 0.05f)
	{
		float Sx = 0.0f;
		float Sy = 0.0f;
		const bool bShown = FeelLab.project(H.prompt.at, Sx, Sy) && Sx > 120.0f && Sx < 1800.0f && Sy > 150.0f && Sy < 960.0f;
		FString Pill;
		const std::vector<stdemo::PlaySeam>& Seams = FeelLab.strip().play.seams;
		const int32 Subject = H.prompt.subject;
		const FString SeamTitle = (Subject >= 0 && Subject < static_cast<int32>(Seams.size()))
			? CombatPick(Seams[static_cast<std::size_t>(Subject)].title.tr, Seams[static_cast<std::size_t>(Subject)].title.en) : FString();
		switch (H.prompt.interact)
		{
		case stdemo::PlayInteract::Talk:
		{
			const stdemo::PlayTownsperson& T = FeelLab.strip().play.townsperson;
			Pill = FString::Printf(TEXT("[E]  %s  \u00B7  %s"), SunturnLoc::Tx(TEXT("Konu\u015F"), TEXT("Talk")), *CombatPick(T.name.tr, T.name.en));
			break;
		}
		case stdemo::PlayInteract::Enter:
			Pill = FString::Printf(TEXT("[E]  %s  \u00B7  %s"), SunturnLoc::Tx(TEXT("Zaman Diki\u015Finden Gir"), TEXT("Go through the Time Seam")), *SeamTitle);
			break;
		case stdemo::PlayInteract::Room:
			Pill = FString::Printf(TEXT("[E]  %s  \u00B7  %s"), SunturnLoc::Tx(TEXT("An\u0131 Odas\u0131na Gir"), TEXT("Enter the Memory Room")), *SeamTitle);
			break;
		case stdemo::PlayInteract::Leave:
			Pill = FString::Printf(TEXT("[E]  %s"), SunturnLoc::Tx(TEXT("Kap\u0131dan \u00C7\u0131k"), TEXT("Go out through the door")));
			break;
		case stdemo::PlayInteract::Ring:
			Pill = FString::Printf(TEXT("[E]  %s"), SunturnLoc::Tx(TEXT("An\u0131 \u00C7an\u0131n\u0131 \u00C7al"), TEXT("Ring the Memory Bell")));
			break;
		default:
			break;
		}
		float PillY = Sy;
		if (bShown && !Pill.IsEmpty())
		{
			const float W = FMath::Clamp(float(Pill.Len()) * 9.4f + 44.0f, 220.0f, 620.0f);
			CombatRoundRect(Ui, Sx - 0.5f * W, Sy - 20.0f, W, 34.0f, 13.0f, FColor(22, 18, 16, 214));
			CombatText(Ui, Pill, Sx, Sy - 12.0f, ESunturnFont::Ui, 16.5f, FColor(255, 228, 146, 255), ESunturnAlign::Center);
			PillY = Sy + 42.0f;
		}
		if (bShown && H.prompt.forge)
		{
			const FString Forge = FString::Printf(TEXT("[U]  %s"), SunturnLoc::Tx(TEXT("At\u00F6lye"), TEXT("The Forge")));
			const float W = FMath::Clamp(float(Forge.Len()) * 9.4f + 44.0f, 170.0f, 420.0f);
			CombatRoundRect(Ui, Sx - 0.5f * W, PillY - 20.0f, W, 34.0f, 13.0f, FColor(30, 22, 14, 210));
			CombatText(Ui, Forge, Sx, PillY - 12.0f, ESunturnFont::Ui, 16.0f, FColor(255, 214, 150, 255), ESunturnAlign::Center);
		}
	}

	// ---- the help strip (the director's ruling): only the moment's lines, small, at the bottom right ----
	if (FeelUiMode == 0 && H.help_count > 0)
	{
		const int32 Count = FMath::Clamp(H.help_count, 0, stdemo::play_view_max_help);
		float Widest = 0.0f;
		float MostAlpha = 0.0f;
		TArray<FString> Lines;
		for (int32 I = 0; I < Count; ++I)
		{
			const stdemo::PlayHelpLine& L = H.help[static_cast<std::size_t>(I)];
			// "keys  tr <middle dot> en" (the director's example: "Shift  atil <middle dot> dash")
			const FString Line = SunturnFiles::Utf8ToString(L.keys) + TEXT("  ") + SunturnFiles::Utf8ToString(L.tr) + TEXT(" \u00B7 ") +
				SunturnFiles::Utf8ToString(L.en);
			Lines.Add(Line);
			Widest = FMath::Max(Widest, float(Line.Len()) * 8.2f);
			MostAlpha = FMath::Max(MostAlpha, L.alpha);
		}
		const float Right = 1892.0f;
		const float Pitch = 25.0f;
		const float Bottom = 1046.0f;
		const float Top = Bottom - Pitch * float(Count);
		if (MostAlpha > 0.01f)
		{
			CombatRoundRect(Ui, Right - Widest - 26.0f, Top - 8.0f, Widest + 40.0f, Pitch * float(Count) + 12.0f, 10.0f,
				FColor(14, 13, 18, CombatAlpha(118.0f, MostAlpha)));
		}
		for (int32 I = 0; I < Count; ++I)
		{
			const float A = FMath::Clamp(H.help[static_cast<std::size_t>(I)].alpha, 0.0f, 1.0f);
			const float Y = Top + Pitch * float(I);
			CombatText(Ui, Lines[I], Right + 1.2f, Y + 1.2f, ESunturnFont::Ui, 15.0f, FColor(18, 15, 14, CombatAlpha(160.0f, A)), ESunturnAlign::Right);
			CombatText(Ui, Lines[I], Right, Y, ESunturnFont::Ui, 15.0f, FColor(244, 234, 212, CombatAlpha(232.0f, A)), ESunturnAlign::Right);
		}
	}
}

void FSunturnProbe::BuildFeelCombatCurtain(TArray<FSunturnUiCmd>& Ui) const
{
	// ruling 34: her light goes out - she kneels, the screen fades, she wakes at the last lamp she lit; the chapter is kept
	// (the lab places her: nothing is loaded again)
	if (!FeelPlayView.on || FeelPlayView.hud.fade <= 0.01f)
	{
		return;
	}
	const float A = FMath::Clamp(FeelPlayView.hud.fade, 0.0f, 1.0f);
	CombatRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(12, 9, 11, CombatAlpha(255.0f, A)));
	if (A > 0.6f)
	{
		const float T = (A - 0.6f) / 0.4f;
		CombatText(Ui, SunturnLoc::Tx(TEXT("I\u015F\u0131\u011F\u0131n s\u00F6nd\u00FC\u2026 son yakt\u0131\u011F\u0131n fenerde uyan\u0131yorsun."),
				TEXT("Your light went out\u2026 you wake at the last lamp you lit.")),
			960.0f, 520.0f, ESunturnFont::Hand, 26.0f, FColor(236, 214, 178, CombatAlpha(200.0f, T)), ESunturnAlign::Center);
	}
}

// =================================================================================================
// The forge's page (8.2): the menus' pattern, Turkish first and English under it
// =================================================================================================
void FSunturnProbe::BuildFeelForgeUi(TArray<FSunturnUiCmd>& Ui) const
{
	if (!IsFeelCombat() || !FeelLab.play().forge_open())
	{
		return;
	}
	std::vector<stdemo::PlayLine> Lines;
	stdemo::play_forge_lines(FeelLab.play().forge(), Lines);
	if (Lines.empty())
	{
		return;
	}
	// the page's parts: the title, the wallet, the slots, the rows (each with its details), the selected row's reason, the
	// keys line
	struct FForgeRowLines
	{
		const stdemo::PlayLine* Name = nullptr;
		TArray<const stdemo::PlayLine*> Details;
		bool bSelected = false;
	};
	const stdemo::PlayLine* Title = nullptr;
	const stdemo::PlayLine* Wallet = nullptr;
	const stdemo::PlayLine* Slots = nullptr;
	const stdemo::PlayLine* Reason = nullptr;
	const stdemo::PlayLine* Keys = nullptr;
	TArray<FForgeRowLines> Rows;
	for (const stdemo::PlayLine& L : Lines)
	{
		switch (L.role)
		{
		case stdemo::PlayLineRole::Title: Title = &L; break;
		case stdemo::PlayLineRole::Wallet: Wallet = &L; break;
		case stdemo::PlayLineRole::Slots: Slots = &L; break;
		case stdemo::PlayLineRole::Row:
		case stdemo::PlayLineRole::RowSelected:
		{
			FForgeRowLines Row;
			Row.Name = &L;
			Row.bSelected = L.role == stdemo::PlayLineRole::RowSelected;
			Rows.Add(Row);
			break;
		}
		case stdemo::PlayLineRole::Detail:
			if (Rows.Num() > 0)
			{
				Rows[Rows.Num() - 1].Details.Add(&L);
			}
			break;
		case stdemo::PlayLineRole::Reason: Reason = &L; break;
		case stdemo::PlayLineRole::Help: Keys = &L; break;
		default: break;
		}
	}
	// Turkish first, English under it (an English-only page fills the English line alone)
	auto FirstLine = [](const stdemo::PlayLine* L) -> FString
	{
		if (L == nullptr)
		{
			return FString();
		}
		return L->tr.empty() ? SunturnFiles::Utf8ToString(L->en) : SunturnFiles::Utf8ToString(L->tr);
	};
	auto SecondLine = [](const stdemo::PlayLine* L) -> FString
	{
		if (L == nullptr || L->tr.empty())
		{
			return FString();
		}
		return SunturnFiles::Utf8ToString(L->en);
	};

	CombatRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(10, 9, 14, 150));
	const float Px = 300.0f;
	const float Py = 96.0f;
	const float Pw = 1320.0f;
	const float Ph = 888.0f;
	CombatRoundRect(Ui, Px, Py, Pw, Ph, 26.0f, FColor(20, 17, 24, 236));
	CombatText(Ui, FirstLine(Title), 960.0f, Py + 26.0f, ESunturnFont::Title, 34.0f, FColor(252, 236, 200, 255), ESunturnAlign::Center);
	CombatText(Ui, SecondLine(Title), 960.0f, Py + 70.0f, ESunturnFont::Ui, 16.0f, CombatCreamFaint, ESunturnAlign::Center);
	CombatLine(Ui, Px + 60.0f, Py + 100.0f, Px + Pw - 60.0f, Py + 100.0f, 1.5f, FColor(228, 190, 114, 180));
	CombatText(Ui, FirstLine(Wallet), Px + 60.0f, Py + 114.0f, ESunturnFont::Ui, 19.0f, FColor(255, 226, 160, 250), ESunturnAlign::Left);
	CombatText(Ui, SecondLine(Wallet), Px + 60.0f, Py + 140.0f, ESunturnFont::Ui, 14.0f, CombatCreamFaint, ESunturnAlign::Left);
	CombatText(Ui, FirstLine(Slots), Px + Pw - 60.0f, Py + 114.0f, ESunturnFont::Ui, 19.0f, CombatCreamSoft, ESunturnAlign::Right);
	CombatText(Ui, SecondLine(Slots), Px + Pw - 60.0f, Py + 140.0f, ESunturnFont::Ui, 14.0f, CombatCreamFaint, ESunturnAlign::Right);

	// the rows (left column): the name, Turkish over English; the selected one marked; one that cannot act greyed
	const float ListX = Px + 56.0f;
	const float ListW = 560.0f;
	const float RowTop = Py + 182.0f;
	const float RowPitch = 56.0f;
	const FForgeRowLines* Selected = nullptr;
	for (int32 I = 0; I < Rows.Num(); ++I)
	{
		const FForgeRowLines& Row = Rows[I];
		const float Ry = RowTop + RowPitch * float(I);
		const bool bCan = Row.Name != nullptr && Row.Name->can_act;
		if (Row.bSelected)
		{
			Selected = &Row;
			CombatRoundRect(Ui, ListX - 14.0f, Ry - 6.0f, ListW, RowPitch - 6.0f, 12.0f, FColor(228, 190, 114, 52));
			CombatCircle(Ui, ListX + 2.0f, Ry + 16.0f, 5.0f, 0.0f, FColor(232, 192, 114, 245));
		}
		const FColor NameColor = Row.bSelected ? FColor(255, 232, 174, 255) : (bCan ? FColor(240, 228, 204, 230) : FColor(176, 166, 150, 190));
		CombatText(Ui, FirstLine(Row.Name), ListX + 20.0f, Ry, ESunturnFont::Ui, Row.bSelected ? 20.0f : 18.5f, NameColor, ESunturnAlign::Left);
		CombatText(Ui, SecondLine(Row.Name), ListX + 20.0f, Ry + 24.0f, ESunturnFont::Ui, 13.0f, FColor(NameColor.R, NameColor.G, NameColor.B, 150),
			ESunturnAlign::Left);
	}
	// the selected row's details (right column): its sentence, its level and price, what the next level brings (or a
	// charm's state), then what is missing in one line
	const float DetailX = Px + 676.0f;
	CombatLine(Ui, DetailX - 28.0f, RowTop - 4.0f, DetailX - 28.0f, RowTop + RowPitch * float(FMath::Max(Rows.Num(), 1)) - 10.0f, 1.0f,
		FColor(228, 190, 114, 90));
	if (Selected != nullptr)
	{
		float Dy = RowTop;
		CombatText(Ui, FirstLine(Selected->Name), DetailX, Dy, ESunturnFont::Title, 26.0f, FColor(252, 232, 190, 255), ESunturnAlign::Left);
		CombatText(Ui, SecondLine(Selected->Name), DetailX, Dy + 34.0f, ESunturnFont::Ui, 14.0f, CombatCreamFaint, ESunturnAlign::Left);
		Dy += 70.0f;
		for (const stdemo::PlayLine* D : Selected->Details)
		{
			CombatText(Ui, FirstLine(D), DetailX, Dy, ESunturnFont::Ui, 18.5f, D->can_act ? CombatCream : CombatCreamSoft, ESunturnAlign::Left);
			CombatText(Ui, SecondLine(D), DetailX, Dy + 24.0f, ESunturnFont::Ui, 13.5f, CombatCreamFaint, ESunturnAlign::Left);
			Dy += 58.0f;
		}
		if (Reason != nullptr)
		{
			CombatRoundRect(Ui, DetailX - 12.0f, Dy + 4.0f, 600.0f, 62.0f, 12.0f, FColor(70, 30, 26, 150));
			CombatText(Ui, FirstLine(Reason), DetailX, Dy + 10.0f, ESunturnFont::Ui, 17.5f, FColor(255, 206, 170, 250), ESunturnAlign::Left);
			CombatText(Ui, SecondLine(Reason), DetailX, Dy + 36.0f, ESunturnFont::Ui, 13.5f, FColor(240, 196, 168, 200), ESunturnAlign::Left);
		}
	}
	// the keys line
	CombatLine(Ui, Px + 60.0f, Py + Ph - 74.0f, Px + Pw - 60.0f, Py + Ph - 74.0f, 1.0f, FColor(228, 190, 114, 120));
	CombatText(Ui, FirstLine(Keys), 960.0f, Py + Ph - 62.0f, ESunturnFont::Ui, 15.5f, FColor(226, 212, 186, 220), ESunturnAlign::Center);
	CombatText(Ui, SecondLine(Keys), 960.0f, Py + Ph - 38.0f, ESunturnFont::Ui, 13.0f, CombatCreamFaint, ESunturnAlign::Center);
}

// =================================================================================================
// The pause screen's list of keys (ruling 22: every verb, Turkish first and English under it)
// =================================================================================================
void FSunturnProbe::BuildFeelPauseHelp(TArray<FSunturnUiCmd>& Ui) const
{
	std::vector<stdemo::PlayLine> Lines;
	stdemo::play_help_lines(Lines);
	if (Lines.empty())
	{
		return;
	}
	const float Px = 1290.0f;
	const float Py = 230.0f;
	const float Pw = 580.0f;
	const float Pitch = 44.0f;
	const float Ph = 90.0f + Pitch * float(Lines.size());
	CombatRoundRect(Ui, Px, Py, Pw, Ph, 22.0f, FColor(20, 18, 26, 222));
	CombatText(Ui, SunturnLoc::Tx(TEXT("TU\u015ELAR"), TEXT("KEYS")), Px + Pw * 0.5f, Py + 22.0f, ESunturnFont::Title, 24.0f, FColor(252, 242, 218, 255),
		ESunturnAlign::Center);
	CombatLine(Ui, Px + 40.0f, Py + 62.0f, Px + Pw - 40.0f, Py + 62.0f, 1.2f, FColor(228, 190, 114, 160));
	for (std::size_t I = 0; I < Lines.size(); ++I)
	{
		const float Y = Py + 76.0f + Pitch * float(I);
		const bool bEn = SunturnLoc::IsEnglish();
		const FString First = CombatUtf8(bEn && !Lines[I].en.empty() ? Lines[I].en : Lines[I].tr);
		CombatText(Ui, First, Px + 34.0f, Y, ESunturnFont::Ui, 16.0f, CombatCream, ESunturnAlign::Left);
		if (!bEn && !Lines[I].en.empty())
		{
			CombatText(Ui, CombatUtf8(Lines[I].en), Px + 34.0f, Y + 20.0f, ESunturnFont::Ui, 12.5f, CombatCreamFaint, ESunturnAlign::Left);
		}
	}
}
