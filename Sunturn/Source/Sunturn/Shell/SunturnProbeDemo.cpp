// SunturnProbeDemo.cpp - the light maquette ("Saat Bahcesi") inside the probe: it loads the demo's
// configuration and looks from probe_demo.json, feeds the input to the portable game
// (Shell/Demo/st_demo.h, tested natively in native/demo), steps it and maps its plain output frame
// onto what the shell already draws: placements with tint and visibility, point lights, glow quads
// and motes (the director draws those two), and the HUD's draw list.
//
// No rule of the game is decided here: every "if" below is about drawing.
// Brief: docs/handoff/briefs/demo1_hour_garden.md. Status: compiles against the stubs, unverified.
// The replay of the scripted play-through (-SunturnDemoReplay=<file>, brief demo1_replay.md) feeds
// the game the recorded updates instead of the player's input and checks itself against the record.
// The feel lab strip (probe_feel.json, "demo": "feel_lab"; brief docs/handoff/briefs/feel_lab.md,
// phase A) runs through the same entry points: its portable logic is Shell/Demo/st_feel_lab.h
// (natively tested in native/demo); this file only feeds it and draws what it says.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"
#include "Containers/StringConv.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnBody.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnLoc.h"
#include "Shell/SunturnLog.h"
#include "Shell/SunturnProbeSky.h"
#include "Shell/SunturnSpace.h"

#include "Core/st_json.h"
#include "Shell/Demo/st_demo.h"
#include "Shell/Demo/st_demo_replay.h"
#include "Shell/Demo/st_feel_lab.h"
#include "Shell/Demo/st_lab_wear.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace
{
	const int32 MaxStatesPerKind = 4;

	FLinearColor ToLinear(const st::Color& C)
	{
		return FLinearColor(C.r, C.g, C.b, 1.0f);
	}

	FSunturnVecS ToS(const st::Vec3& V)
	{
		return FSunturnVecS(V.x, V.y, V.z);
	}

	// Pass K2: the frame's sky colours to and from the portable look (stdemo::apply_lab_look).
	stdemo::LabLookRgb ToLook(const FLinearColor& C)
	{
		stdemo::LabLookRgb R;
		R.r = C.R;
		R.g = C.G;
		R.b = C.B;
		return R;
	}

	FLinearColor FromLook(const stdemo::LabLookRgb& C)
	{
		return FLinearColor(C.r, C.g, C.b);
	}

	// Pass K2 (and the repair after the integration's review: the sun and the visible sky too): the part of the frame's sky
	// state a look touches, to and from the portable fields (field assignments only: the rig applies them as before).
	stdemo::LabSkyFields SkyFieldsOf(const FSunturnSkyState& Sky)
	{
		stdemo::LabSkyFields Look;
		Look.fog_density = Sky.FogDensity;
		Look.fog_color = ToLook(Sky.FogColor);
		Look.sky_light_intensity = Sky.SkyLightIntensity;
		Look.sky_light_tint = ToLook(Sky.SkyLightTint);
		Look.exposure_bias_ev = Sky.ExposureBiasEv;
		Look.grade_temperature_k = Sky.GradeTemperatureK;
		Look.grade_tint = Sky.GradeTint;
		Look.grade_saturation = Sky.GradeSaturation;
		Look.grade_contrast = Sky.GradeContrast;
		Look.grade_gain = ToLook(Sky.GradeGain);
		Look.grade_shadow_tint = ToLook(Sky.GradeShadowTint);
		Look.grade_highlight_tint = ToLook(Sky.GradeHighlightTint);
		Look.moon_lux = Sky.MoonLux;
		Look.moon_color = ToLook(Sky.MoonColor);
		Look.moon_elevation_deg = Sky.MoonElevationDeg;
		Look.moon_dir = st::Vec3{Sky.MoonDir.X, Sky.MoonDir.Y, Sky.MoonDir.Z};
		Look.sun_lux = Sky.SunLux;
		Look.sun_disc_scale = Sky.SunDiscScale;
		Look.sun_elevation_deg = Sky.SunElevationDeg;
		Look.sun_dir = st::Vec3{Sky.SunDir.X, Sky.SunDir.Y, Sky.SunDir.Z};
		Look.sky_luminance = Sky.SkyLuminanceFactor.R;
		return Look;
	}

	void SetSkyFields(const stdemo::LabSkyFields& Look, FSunturnSkyState& Sky)
	{
		Sky.FogDensity = Look.fog_density;
		Sky.FogColor = FromLook(Look.fog_color);
		Sky.SkyLightIntensity = Look.sky_light_intensity;
		Sky.SkyLightTint = FromLook(Look.sky_light_tint);
		Sky.ExposureBiasEv = Look.exposure_bias_ev;
		Sky.GradeTemperatureK = Look.grade_temperature_k;
		Sky.GradeTint = Look.grade_tint;
		Sky.GradeSaturation = Look.grade_saturation;
		Sky.GradeContrast = Look.grade_contrast;
		Sky.GradeGain = FromLook(Look.grade_gain);
		Sky.GradeShadowTint = FromLook(Look.grade_shadow_tint);
		Sky.GradeHighlightTint = FromLook(Look.grade_highlight_tint);
		Sky.MoonLux = Look.moon_lux;
		Sky.MoonColor = FromLook(Look.moon_color);
		Sky.MoonElevationDeg = Look.moon_elevation_deg;
		Sky.MoonDir = ToS(Look.moon_dir);
		Sky.SunLux = Look.sun_lux;
		Sky.SunDiscScale = Look.sun_disc_scale;
		Sky.SunElevationDeg = Look.sun_elevation_deg;
		Sky.SunDir = ToS(Look.sun_dir);
		Sky.SkyLuminanceFactor = FLinearColor(Look.sky_luminance, Look.sky_luminance, Look.sky_luminance);
	}

	FSunturnQuatS Mul(const FSunturnQuatS& A, const FSunturnQuatS& B)
	{
		return FSunturnQuatS(
			A.W * B.X + A.X * B.W + A.Y * B.Z - A.Z * B.Y,
			A.W * B.Y - A.X * B.Z + A.Y * B.W + A.Z * B.X,
			A.W * B.Z + A.X * B.Y - A.Y * B.X + A.Z * B.W,
			A.W * B.W - A.X * B.X - A.Y * B.Y - A.Z * B.Z);
	}

	// One part of probe_demo.json "looks" / "actors" (the same shape as a static placement).
	bool ReadDemoPart(const st::json::Value* Obj, FSunturnDemoPart& Out)
	{
		Out = FSunturnDemoPart();
		Out.AssetId = SunturnFiles::GetString(Obj, "asset", FString());
		if (Out.AssetId.IsEmpty())
		{
			return false;
		}
		SunturnFiles::GetVec3(Obj, "pos", Out.Pos);
		SunturnFiles::GetVec3(Obj, "scale", Out.Scale);
		Out.YawDeg = SunturnFiles::GetNumber(Obj, "yaw", 0.0f);
		Out.PitchDeg = SunturnFiles::GetNumber(Obj, "pitch", 0.0f);
		Out.RollDeg = SunturnFiles::GetNumber(Obj, "roll", 0.0f);
		Out.TintHex = SunturnFiles::GetString(Obj, "tint", FString());
		const FString Grow = SunturnFiles::GetString(Obj, "grow", FString(TEXT("scale")));
		Out.Grow = Grow == TEXT("hang") ? uint8(1) : (Grow == TEXT("glow") ? uint8(2) : uint8(0));
		Out.bKneel = SunturnFiles::GetBool(Obj, "kneel", false);
		Out.bShadows = SunturnFiles::GetBool(Obj, "shadows", true);
		return true;
	}

	void ReadDemoParts(const st::json::Value* Array, TArray<FSunturnDemoPart>& Out)
	{
		Out.Reset();
		if (Array == nullptr || !Array->is_array())
		{
			return;
		}
		for (std::size_t Index = 0; Index < Array->size(); ++Index)
		{
			FSunturnDemoPart Part;
			if (ReadDemoPart(&Array->at(Index), Part))
			{
				Out.Add(Part);
			}
		}
	}

	// ---- UI helpers (virtual 1920 x 1080 canvas; the same commands as SunturnProbeUi.cpp) ----
	void UiText(TArray<FSunturnUiCmd>& Ui, const FString& Text, float X, float Y, ESunturnFont Font, float SizePx,
		FColor Color, ESunturnAlign Align)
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

	void UiRoundRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, float Radius, FColor Color)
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

	void UiRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, FColor Color)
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

	void UiCircle(TArray<FSunturnUiCmd>& Ui, float Cx, float Cy, float Radius, float Thickness, FColor Color)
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

	void UiLine(TArray<FSunturnUiCmd>& Ui, float X, float Y, float X2, float Y2, float Thickness, FColor Color)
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

	// The player's levels as the portable game reads them (the same mapping for play and for the
	// -SunturnDemoReplayKeys path).
	stdemo::Input ToDemoInput(const FSunturnInput& Input)
	{
		stdemo::Input In;
		In.move_x = Input.MoveX;
		In.hurry = Input.bHurry;
		In.astrolabe = Input.bAstrolabe;
		In.turn_axis = Input.TurnAxis;
		In.turn_notches = Input.TurnNotches;
		In.interact = Input.bInteract;
		In.companion = Input.bCompanion;
		return In;
	}

	bool SameDemoInput(const stdemo::Input& A, const stdemo::Input& B)
	{
		return A.move_x == B.move_x && A.hurry == B.hurry && A.astrolabe == B.astrolabe && A.turn_axis == B.turn_axis &&
			A.turn_notches == B.turn_notches && A.interact == B.interact && A.companion == B.companion;
	}

	FString DemoInputText(const stdemo::Input& In)
	{
		return FString::Printf(TEXT("move %.4f turn %.4f notches %.2f%s%s%s%s"), double(In.move_x), double(In.turn_axis),
			double(In.turn_notches), In.hurry ? TEXT(" H") : TEXT(""), In.astrolabe ? TEXT(" A") : TEXT(""),
			In.interact ? TEXT(" E") : TEXT(""), In.companion ? TEXT(" Q") : TEXT(""));
	}

	// ---- the feel lab (ACTION 2.2): the pending input as the lab reads it, and the shell's keys ----
	// ShapedStickX: the stick after stdemo::StickShaper (ACTION 2.2), 0 when the stick is not read.
	// The rework (REWORK_2026_12.md 2, rulings 5, 6, 23, 35): W is "up", F focus, R the wave, Q Lokum, U the forge. bCombat: a
	// combat chapter, where E (and the pad's D-pad up) is the lab's interact (its hands) and the pause screen's "Son fenere
	// don" is its back to the last lamp; elsewhere that pause row is the old back to where the session began (the lab's
	// hands). bForgeOpen: the forge's page is open and reads W / S or the arrows, Enter or a left click, Esc or a right
	// click (or pad B, Tab) as its own keys. bBack, bForge: the shell's requests of this frame (the pause row; Tab where U
	// opens the forge).
	stdemo::LabInput FeelToLabInput(const FSunturnInput& Input, float ShapedStickX, bool bCombat, bool bForgeOpen, bool bBack, bool bForge)
	{
		stdemo::LabInput In;
		In.move = stdemo::lab_move(Input.LabKeysX, ShapedStickX);
		In.walk = Input.bPadWalk;   // rework 15.6: the right trigger walks (and the pad below 0.6 deflection); Shift dashes
		In.dash_pressed = Input.bDashPressed;
		In.down = Input.bDown || (bForgeOpen && Input.bNavDownPressed);
		In.jump_held = Input.bJumpHeld;
		In.jump_pressed = Input.bJumpPressed;
		In.strike_held = Input.bStrikeHeld;
		In.strike_pressed = Input.bStrikePressed || (bForgeOpen && Input.bConfirmPressed);
		In.cap_held = Input.bCapHeld;
		In.cap_pressed = Input.bCapPressed || (bForgeOpen && (Input.bMenuEscapePressed || Input.bPadBackPressed || Input.bBookPressed));
		const bool bInteract = bCombat && !bForgeOpen && Input.bDioramaPressed;
		In.hands_pressed = Input.bHandsPressed || bInteract || (!bCombat && bBack);
		In.hands_held = Input.bHandsHeld || In.hands_pressed;
		In.pad = Input.bActionGamepad;
		In.stick_x = Input.LabStickX;   // R5: the raw pad stick (0 in keys mode); a format-3 record keeps it at each strike press
		In.stick_y = Input.LabStickY;
		In.up_held = Input.bUpHeld;
		In.up_pressed = Input.bUpPressed || (bForgeOpen && Input.bNavUpPressed);
		In.focus_held = bCombat && Input.bFocusHeld;
		In.wave_pressed = bCombat && !bForgeOpen && Input.bWavePressed;
		In.lokum_pressed = bCombat && !bForgeOpen && Input.bLokumCallPressed;
		In.forge_pressed = bCombat && (Input.bForgePressed || bForge);
		In.back_pressed = bCombat && bBack;
		return In;
	}

	stdemo::LabFrameKeys FeelToLabKeys(const FSunturnInput& Input)
	{
		stdemo::LabFrameKeys Keys;
		Keys.preset = Input.PresetPressed;
		Keys.page_toggle = Input.bToggleRumblePage;
		Keys.nav_left = Input.bNavLeftPressed;
		Keys.nav_right = Input.bNavRightPressed;
		Keys.nav_up = Input.bNavUpPressed;
		Keys.nav_down = Input.bNavDownPressed;
		Keys.confirm = Input.bConfirmPressed;
		return Keys;
	}

	bool FeelSameInput(const stdemo::LabInput& A, const stdemo::LabInput& B)
	{
		return A.move == B.move && A.walk == B.walk && A.down == B.down && A.jump_held == B.jump_held &&
			A.jump_pressed == B.jump_pressed && A.strike_held == B.strike_held && A.strike_pressed == B.strike_pressed &&
			A.cap_held == B.cap_held && A.cap_pressed == B.cap_pressed && A.hands_held == B.hands_held &&
			A.hands_pressed == B.hands_pressed && A.up_held == B.up_held && A.up_pressed == B.up_pressed &&
			A.dash_pressed == B.dash_pressed && A.focus_held == B.focus_held && A.wave_pressed == B.wave_pressed &&
			A.lokum_pressed == B.lokum_pressed && A.forge_pressed == B.forge_pressed && A.back_pressed == B.back_pressed;
	}

	FString FeelInputText(const stdemo::LabInput& In)
	{
		return FString::Printf(TEXT("move %.4f%s%s%s%s%s%s%s%s%s%s"), double(In.move), In.walk ? TEXT(" walk") : TEXT(""),
			In.down ? TEXT(" down") : TEXT(""), In.jump_pressed ? TEXT(" J") : TEXT(""), In.jump_held ? TEXT(" j") : TEXT(""),
			In.strike_pressed ? TEXT(" S") : TEXT(""), In.strike_held ? TEXT(" s") : TEXT(""), In.cap_pressed ? TEXT(" C") : TEXT(""),
			In.cap_held ? TEXT(" c") : TEXT(""), In.hands_pressed ? TEXT(" H") : TEXT(""), In.hands_held ? TEXT(" h") : TEXT(""));
	}

	const TCHAR* FeelShapeAsset(stdemo::LabShape Shape)
	{
		switch (Shape)
		{
		case stdemo::LabShape::Cylinder: return TEXT("shape_cylinder");
		case stdemo::LabShape::Sphere:   return TEXT("shape_sphere");
		default:                         return TEXT("shape_cube");
		}
	}

	const TCHAR* FeelTintKey(stdemo::LabTint Tint)
	{
		switch (Tint)
		{
		case stdemo::LabTint::BodyFar: return TEXT("body_far");
		case stdemo::LabTint::Coat:    return TEXT("coat");
		case stdemo::LabTint::Pole:    return TEXT("pole");
		case stdemo::LabTint::Brass:   return TEXT("brass");
		case stdemo::LabTint::Chalk:   return TEXT("chalk");    // phase B: zone 2's moving parts
		case stdemo::LabTint::Iron:    return TEXT("iron");
		case stdemo::LabTint::Glass:   return TEXT("glass");
		case stdemo::LabTint::Polish:  return TEXT("polish");
		case stdemo::LabTint::Pigeon:  return TEXT("pigeon");
		case stdemo::LabTint::Dark:    return TEXT("dark");     // pass L: the living body's hair and boots
		case stdemo::LabTint::Scarf:   return TEXT("scarf");    // pass L: her scarf
		default:                       return TEXT("body");
		}
	}

	FString ReplayEventText(const stdemo::ReplayEvent& Ev)
	{
		return SunturnFiles::Utf8ToString(stdemo::replay_event_text(Ev));
	}

	FString HexText(std::uint64_t Value)
	{
		return SunturnFiles::Utf8ToString(stdemo::replay_hex(Value));
	}

	// A linear band colour as an sRGB UI colour.
	FColor UiColor(const st::Color& Linear, uint8 Alpha)
	{
		FColor C = ToLinear(Linear).ToFColor(true);
		C.A = Alpha;
		return C;
	}

	// Exact matching jewel-tone hour-band colours (matches st_feel_lab.cpp hour_colour) so world lamps,
	// HUD lamp pips, live staff fire pill, and world-space hour labels share one unmistakable palette!
	FLinearColor HourBandLinearColor(int32 HourMin)
	{
		const int32 H = (HourMin < 0) ? 0 : ((HourMin / 60) % 24);
		if (H >= 21 || H < 4)
		{
			return FLinearColor(0.12f, 1.00f, 0.62f);   // Gece Yesili (21:00-03:59)
		}
		if (H < 5)
		{
			return FLinearColor(0.62f, 0.30f, 1.00f);   // Safak Oncesi Moru (04:00-04:59)
		}
		if (H < 10)
		{
			return FLinearColor(0.10f, 0.85f, 1.00f);   // Sabah Mavisi (05:00-09:59)
		}
		if (H < 16)
		{
			return FLinearColor(1.00f, 0.90f, 0.14f);   // Ogle Altini (10:00-15:59)
		}
		return FLinearColor(1.00f, 0.36f, 0.05f);       // Aksam Kehribari (16:00-20:59)
	}

	FColor HourBandUiColor(int32 HourMin, uint8 Alpha)
	{
		FColor C = HourBandLinearColor(HourMin).ToFColor(true);
		C.A = Alpha;
		return C;
	}

	FString HourBandNameTr(int32 HourMin)
	{
		const int32 H = (HourMin < 0) ? 0 : ((HourMin / 60) % 24);
		if (H >= 21 || H < 4)
		{
			return TEXT("Gece Ye\u015Fili");
		}
		if (H < 5)
		{
			return TEXT("\u015Eafak Moru");
		}
		if (H < 10)
		{
			return TEXT("Sabah Mavisi");
		}
		if (H < 16)
		{
			return TEXT("\u00D6\u011Fle Alt\u0131n\u0131");
		}
		return TEXT("Ak\u015Fam Ate\u015Fi");
	}

	FString HourBandNameEn(int32 HourMin)
	{
		const int32 H = (HourMin < 0) ? 0 : ((HourMin / 60) % 24);
		if (H >= 21 || H < 4)
		{
			return TEXT("Night Green");
		}
		if (H < 5)
		{
			return TEXT("Dawn Violet");
		}
		if (H < 10)
		{
			return TEXT("Morning Blue");
		}
		if (H < 16)
		{
			return TEXT("Noon Gold");
		}
		return TEXT("Evening Amber");
	}

	// The band's name in the player's language (SunturnLoc).
	FString HourBandName(int32 HourMin)
	{
		return SunturnLoc::IsEnglish() ? HourBandNameEn(HourMin) : HourBandNameTr(HourMin);
	}

	FString FormatHourMin(int32 HourMin)
	{
		const int32 M = FMath::Max(0, HourMin) % (24 * 60);
		return FString::Printf(TEXT("%02d:%02d"), M / 60, M % 60);
	}

	const TCHAR* ChapterProbeStem(int32 ChapterNum)
	{
		switch (ChapterNum)
		{
		case 2: return TEXT("probe_chapter2");
		case 3: return TEXT("probe_chapter3");
		case 4: return TEXT("probe_chapter4");
		case 5: return TEXT("probe_chapter5");
		default: return TEXT("probe_feel");
		}
	}

	// The chapter's short name in the player's language (SunturnLoc).
	const TCHAR* ChapterShortName(int32 ChapterNum)
	{
		switch (ChapterNum)
		{
		case 2: return SunturnLoc::Tx(TEXT("II \u00B7 KAPADOKYA"), TEXT("II \u00B7 CAPPADOCIA"));
		case 3: return SunturnLoc::Tx(TEXT("III \u00B7 KYOTO"), TEXT("III \u00B7 KYOTO"));
		case 4: return SunturnLoc::Tx(TEXT("IV \u00B7 PRAG"), TEXT("IV \u00B7 PRAGUE"));
		case 5: return SunturnLoc::Tx(TEXT("V \u00B7 KUZEY"), TEXT("V \u00B7 THE NORTH"));
		default: return SunturnLoc::Tx(TEXT("I \u00B7 SAATL\u0130"), TEXT("I \u00B7 SAATLI"));
		}
	}

	const TCHAR* ChapterFullTitleTr(int32 ChapterNum)
	{
		switch (ChapterNum)
		{
		case 2: return TEXT("II \u00B7 KAPADOKYA \u2014 BALONLARIN VAD\u0130S\u0130");
		case 3: return TEXT("III \u00B7 KYOTO \u2014 B\u0130N KAPI");
		case 4: return TEXT("IV \u00B7 PRAG \u2014 SU VE SAAT \u015EEHR\u0130");
		case 5: return TEXT("V \u00B7 KUZEY \u2014 KUZEY I\u015EIKLARI FENER\u0130");
		default: return TEXT("I \u00B7 SAATL\u0130 \u2014 DURAN SAAT");
		}
	}

	const TCHAR* ChapterFullTitleEn(int32 ChapterNum)
	{
		switch (ChapterNum)
		{
		case 2: return TEXT("II \u00B7 CAPPADOCIA \u2014 BALLOON VALLEY");
		case 3: return TEXT("III \u00B7 KYOTO \u2014 A THOUSAND GATES");
		case 4: return TEXT("IV \u00B7 PRAGUE \u2014 WATER AND CLOCKS");
		case 5: return TEXT("V \u00B7 THE NORTH \u2014 AURORA LIGHTHOUSE");
		default: return TEXT("I \u00B7 SAATLI \u2014 THE STOPPED CLOCK");
		}
	}

	// The chapter's full title in the player's language (SunturnLoc).
	const TCHAR* ChapterFullTitle(int32 ChapterNum)
	{
		return SunturnLoc::IsEnglish() ? ChapterFullTitleEn(ChapterNum) : ChapterFullTitleTr(ChapterNum);
	}

	FColor ChapterJewelColor(int32 ChapterNum, uint8 Alpha = 255)
	{
		switch (ChapterNum)
		{
		case 2: return FColor(186, 128, 255, Alpha); // Cappadocia pre-dawn violet
		case 3: return FColor(62, 236, 162, Alpha);  // Kyoto emerald spirit fire
		case 4: return FColor(92, 214, 255, Alpha);  // Prague twilight sky-blue
		case 5: return FColor(74, 246, 224, Alpha);  // Kuzey Aurora Borealis teal
		default: return FColor(255, 168, 72, Alpha); // Saatli warm amber
		}
	}

	FString FormatBestSec(float Sec)
	{
		if (Sec <= 0.1f)
		{
			return TEXT("\u2014");
		}
		const int32 Total = FMath::RoundToInt(Sec);
		return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
	}

	// The angle (degrees, screen: 0 = +x, clockwise) of an hour on the dial's rim: 06 left, 12 top,
	// 18 right, 00 bottom - the same path the dial's sun takes.
	float RimAngleRad(float Hour)
	{
		return (180.0f + (Hour - 6.0f) * 15.0f) * 3.14159265f / 180.0f;
	}
}

FSunturnQuatS FSunturnProbe::MakeRotation(float YawDeg, float PitchDeg, float RollDeg)
{
	const float HalfPitch = 0.5f * PitchDeg * 3.14159265f / 180.0f;
	const float HalfRoll = 0.5f * RollDeg * 3.14159265f / 180.0f;
	const FSunturnQuatS Pitch(std::sin(HalfPitch), 0.0f, 0.0f, std::cos(HalfPitch));   // +Y toward +Z
	const FSunturnQuatS Roll(0.0f, 0.0f, std::sin(HalfRoll), std::cos(HalfRoll));      // +X toward +Y
	return Mul(Mul(SunturnSpace::YawQuat(YawDeg), Pitch), Roll);
}

FSunturnQuatS FSunturnProbe::MakeGlowRotation(float AngleDeg)
{
	// Stage 2: the camera-facing quad (pitched -90 degrees), then turned about the view axis: +X toward +Y.
	const float HalfRoll = 0.5f * AngleDeg * 3.14159265f / 180.0f;
	const FSunturnQuatS Roll(0.0f, 0.0f, std::sin(HalfRoll), std::cos(HalfRoll));
	return Mul(Roll, MakeRotation(0.0f, -90.0f, 0.0f));
}

bool FSunturnProbe::SetDemoState(const FString& Name)
{
	const std::string Utf8(TCHAR_TO_UTF8(*Name));
	if (!stdemo::Game::is_state_name(Utf8))
	{
		return false;
	}
	DemoState = Name;
	if (bDemo)
	{
		DemoGame.set_state(Utf8);
	}
	return true;
}

void FSunturnProbe::LoadDemo(const st::json::Value* Root, FSunturnDiagnostics& Diag)
{
	const FString DemoKey = SunturnFiles::GetString(Root, "demo", FString());
	if (DemoKey == TEXT("feel_lab"))
	{
		LoadFeelLab(Root, Diag);   // the feel lab strip (below)
		return;
	}
	bFeelLab = false;
	if (DemoKey != TEXT("hour_garden") && !bForceDemo)
	{
		return;
	}
	const bool bWasDemo = bDemo;
	bDemo = true;

	// ---- the logic's numbers ("garden"; defaults compiled in) ----
	stdemo::Config Config = stdemo::default_config();
	if (const st::json::Value* Garden = SunturnFiles::GetObjectField(Root, "garden"))
	{
		std::vector<std::string> Warnings;
		stdemo::read_config(*Garden, Config, Warnings);
		for (const std::string& Line : Warnings)
		{
			Diag.Warn(FString(TEXT("probe_demo garden: ")) + SunturnFiles::Utf8ToString(Line));
		}
	}
	// F5 keeps the game going with the new numbers; the first load starts it.
	if (bWasDemo)
	{
		DemoGame.set_config(Config);
	}
	else
	{
		DemoGame.init(Config);
	}
	if (!DemoState.IsEmpty())
	{
		DemoGame.set_state(std::string(TCHAR_TO_UTF8(*DemoState)));   // stills restart their state on F5
	}

	// ---- looks of the things (per kind and state) and the actors ----
	DemoLooks.Reset();
	DemoLooks.SetNum(stdemo::kinds_per_cottage * MaxStatesPerKind);
	if (const st::json::Value* Looks = SunturnFiles::GetObjectField(Root, "looks"))
	{
		for (int32 Kind = 0; Kind < stdemo::kinds_per_cottage; ++Kind)
		{
			const std::string Name(stdemo::kind_name(static_cast<stdemo::ThingKind>(Kind)));
			const st::json::Value* States = SunturnFiles::GetArrayField(Looks, Name.c_str());
			if (States == nullptr)
			{
				Diag.Warn(FString(TEXT("probe_demo looks: no entry for ")) + SunturnFiles::Utf8ToString(Name));
				continue;
			}
			for (std::size_t State = 0; State < States->size() && State < std::size_t(MaxStatesPerKind); ++State)
			{
				ReadDemoParts(&States->at(State), DemoLooks[Kind * MaxStatesPerKind + int32(State)]);
			}
		}
	}
	const st::json::Value* Actors = SunturnFiles::GetObjectField(Root, "actors");
	ReadDemoParts(SunturnFiles::GetArrayField(Actors, "lale"), DemoLale);
	ReadDemoParts(SunturnFiles::GetArrayField(Actors, "lokum"), DemoLokum);
	ReadDemoParts(SunturnFiles::GetArrayField(Actors, "taper"), DemoTaper);
	const st::json::Value* Glass = SunturnFiles::GetObjectField(Actors, "glass");
	GlassLokum = SunturnFiles::GetNumber(Glass, "lokum", 0.24f);
	GlassTaper = SunturnFiles::GetNumber(Glass, "taper", 0.14f);
	GlassLamp = SunturnFiles::GetNumber(Glass, "lamp", 0.44f);
	const st::json::Value* Glow = SunturnFiles::GetObjectField(Root, "glow");
	GlowWindowScale = SunturnFiles::GetNumber(Glow, "window_scale", 1.0f);
	GlowGlassScale = SunturnFiles::GetNumber(Glow, "glass_scale", 1.0f);
	GlowMoteScale = SunturnFiles::GetNumber(Glow, "mote_scale", 1.0f);
	ExposureDayEv = SunturnFiles::GetNumber(Glow, "exposure_ev_day", 0.0f);
	ExposureNightEv = SunturnFiles::GetNumber(Glow, "exposure_ev_night", 0.8f);   // PC round 8 measured 0.8

	// ---- words (Turkish first; plain ASCII fallbacks so a broken file still says something) ----
	const st::json::Value* Texts = SunturnFiles::GetObjectField(Root, "texts");
	DemoTitle = SunturnFiles::GetString(Texts, "title", FString(TEXT("Saat Bahcesi - isik maketi")));
	DemoHelp.Reset();
	SunturnFiles::GetStringArray(Texts, "help", DemoHelp);
	DemoGuide.Reset();
	SunturnFiles::GetStringArray(Texts, "guide", DemoGuide);
	DemoGuideEn.Reset();
	SunturnFiles::GetStringArray(Texts, "guide_en", DemoGuideEn);
	DemoClosing = SunturnFiles::GetString(Texts, "closing", FString(TEXT("Ates, yakildigi saati unutmaz.")));
	DemoClosingEn = SunturnFiles::GetString(Texts, "closing_en", FString(TEXT("Fire does not forget the hour it was lit.")));
	DemoPrompts.Empty();
	DemoPromptsEn.Empty();
	const char* const PromptFields[2] = {"prompts", "prompts_en"};
	for (int32 Field = 0; Field < 2; ++Field)
	{
		TMap<FString, FString>& Target = (Field == 0) ? DemoPrompts : DemoPromptsEn;
		if (const st::json::Value* Prompts = SunturnFiles::GetObjectField(Texts, PromptFields[Field]))
		{
			for (std::size_t Index = 0; Index < Prompts->size(); ++Index)
			{
				const st::json::Member& Item = Prompts->member(Index);
				if (Item.value.is_string())
				{
					Target.Add(SunturnFiles::Utf8ToString(Item.key), SunturnFiles::Utf8ToString(Item.value.as_string()));
				}
			}
		}
	}

	DemoMotes.Reset();
	DemoMotes.SetNum(stdemo::band_count);
	Status += FString::Printf(TEXT("; light maquette (hour_garden), state %s"),
		DemoState.IsEmpty() ? TEXT("start") : *DemoState);
}

void FSunturnProbe::AddDemoPart(const FSunturnDemoPart& Part, int32 Id, const FSunturnVecS& Origin, float PartFacing,
	float Weight, float Kneel, TArray<FSunturnDynamicState>& Out) const
{
	if (Weight <= 0.01f || Part.Grow == 2)
	{
		return;   // invisible, or a glow quad (drawn by the director)
	}
	const float Mirror = (PartFacing < 0.0f) ? -1.0f : 1.0f;
	FSunturnDynamicState State;
	State.Id = Id;
	State.AssetId = Part.AssetId;
	State.TintHex = Part.TintHex;
	State.bCastShadows = Part.bShadows;
	FSunturnVecS Pos(Origin.X + Mirror * Part.Pos.X, Origin.Y + Part.Pos.Y, Origin.Z + Part.Pos.Z);
	FSunturnVecS Scale = Part.Scale;
	if (Part.bKneel && Kneel > 0.0f)
	{
		const float Lower = 1.0f - 0.35f * Kneel;
		Pos.Y = Origin.Y + Part.Pos.Y * Lower;
		Scale.Y *= Lower;
	}
	if (Part.Grow == 1)
	{
		// Hang from the top: the bottom rises as the weight falls.
		Pos.Y += Scale.Y * (1.0f - Weight);
		Scale.Y *= Weight;
	}
	else
	{
		Scale = FSunturnVecS(Scale.X * Weight, Scale.Y * Weight, Scale.Z * Weight);
	}
	State.Xform.Pos = Pos;
	State.Xform.Scale = Scale;
	State.Xform.Rot = MakeRotation(Mirror * Part.YawDeg, Part.PitchDeg, Mirror * Part.RollDeg);
	Out.Add(State);
}

void FSunturnProbe::UpdateDemo(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out)
{
	if (bFeelLab)
	{
		UpdateFeelLab(DeltaSeconds, Input, Out);
		return;
	}
	// ---- 1. input -> the game (levels; the game finds taps, holds and edges itself) ----
	StepDemo(FMath::Clamp(DeltaSeconds, 0.0f, 0.25f), ToDemoInput(Input), Out);
}

void FSunturnProbe::StepDemo(float Dt, const stdemo::Input& In, FSunturnFrame& Out)
{
	DemoGame.update(Dt, In);
	const stdemo::Frame& F = DemoGame.frame();
	Hour = F.sky_hour;
	TimeSeconds += Dt;

	// One log line per accepted player action (Saved/Logs/Sunturn.log, "LogSunturn: demo ..."), so a
	// report from the owner can be matched to what the rig really did. Read-only; the game is untouched.
	for (int32 Index = 0; Index < F.event_count && Index < stdemo::max_events; ++Index)
	{
		const stdemo::Event& Ev = F.events[static_cast<std::size_t>(Index)];
		const TCHAR* What = nullptr;
		switch (Ev.kind)
		{
		case stdemo::EventKind::Kindled:       What = TEXT("kindled"); break;
		case stdemo::EventKind::PutOut:        What = TEXT("put out"); break;
		case stdemo::EventKind::TaperTaken:    What = TEXT("taper taken"); break;
		case stdemo::EventKind::TaperReturned: What = TEXT("taper returned"); break;
		case stdemo::EventKind::LokumStays:    What = TEXT("Lokum stays (Q)"); break;
		case stdemo::EventKind::LokumComes:    What = TEXT("Lokum comes (Q)"); break;
		case stdemo::EventKind::GuideDone:     What = TEXT("guide item done"); break;
		case stdemo::EventKind::GuideComplete: What = TEXT("guide complete"); break;
		default: break;   // Bloom / ThingChanged: consequences, not actions
		}
		if (What != nullptr)
		{
			UE_LOG(LogSunturn, Log, TEXT("demo %.1fs: %s (flame %d, index %d, hour %.2f)"), TimeSeconds, What,
				Ev.flame, Ev.index, double(Ev.hour));
		}
	}
	// Turning the sky (Tab + A/D, wheel, LB/RB): one line when it starts and one when it stops.
	const bool bTurningNow = FMath::Abs(In.turn_axis) > 0.01f || FMath::Abs(In.turn_notches) > 0.0f;
	if (bTurningNow != bDemoTurnLogged)
	{
		bDemoTurnLogged = bTurningNow;
		UE_LOG(LogSunturn, Log, TEXT("demo %.1fs: sky turn %s at %.2f h"), TimeSeconds, bTurningNow ? TEXT("starts") : TEXT("stops"),
			double(F.sky_hour));
	}

	// ---- 2. sky (the probe's own day table) with the demo's exposure offsets ----
	SunturnProbeSky::Evaluate(F.sky_hour, Out.Sky, Lamp, Daylight);
	Out.Sky.ExposureBiasEv += FMath::Lerp(ExposureNightEv, ExposureDayEv, Daylight);

	// ---- 3. camera ----
	Out.Camera.Pos = ToS(F.camera.pos);
	Out.Camera.Target = ToS(F.camera.target);
	Out.Camera.FovVDeg = F.camera.fov_v;
	Out.Camera.FocusDistanceM = F.camera.focus_m;
	Out.Camera.ApertureFstop = F.camera.fstop;
	Out.Camera.SensorWidthMm = 300.0f;

	// ---- 4. statics only when they changed ----
	if (AppliedStaticRevision != StaticRevision)
	{
		Out.Statics = Statics;
		Out.StaticRevision = StaticRevision;
		AppliedStaticRevision = StaticRevision;
	}

	// ---- 5. things of the place: each state's parts, scaled by the state's smoothed weight ----
	Out.Dynamics.Reset();
	DemoGlows.Reset();
	for (int32 Index = 0; Index < stdemo::thing_count; ++Index)
	{
		const stdemo::ThingView& T = F.things[std::size_t(Index)];
		const int32 Kind = int32(T.kind);
		const float CottageX = DemoGame.config().cottage_x[std::size_t(T.cottage)];
		const FSunturnVecS Origin(CottageX, 0.0f, 0.0f);
		for (int32 State = 0; State < T.state_count && State < MaxStatesPerKind; ++State)
		{
			const float Weight = T.weight[std::size_t(State)];
			const TArray<FSunturnDemoPart>& Parts = DemoLooks[Kind * MaxStatesPerKind + State];
			for (int32 P = 0; P < Parts.Num() && P < 16; ++P)
			{
				const int32 Id = 1000 + Index * 64 + State * 16 + P;
				const FSunturnDemoPart& Part = Parts[P];
				if (Part.Grow == 2)
				{
					// A lit window: a glow quad, colour and level from the logic.
					FSunturnGlowState Glow;
					Glow.Id = Id;
					Glow.Pos = FSunturnVecS(CottageX + Part.Pos.X, Part.Pos.Y, Part.Pos.Z);
					Glow.SizeX = Part.Scale.X;
					Glow.SizeY = Part.Scale.Z;   // a plane pitched -90 degrees: its Z is the height
					Glow.Color = ToLinear(T.color);
					Glow.Intensity = T.emissive * GlowWindowScale;
					DemoGlows.Add(Glow);
					continue;
				}
				AddDemoPart(Part, Id, Origin, 1.0f, Weight, 0.0f, Out.Dynamics);
			}
		}
	}

	// ---- 6. Lale, the taper, Lokum ----
	const FSunturnVecS LalePos = ToS(F.lale_pos);
	for (int32 P = 0; P < DemoLale.Num(); ++P)
	{
		AddDemoPart(DemoLale[P], 100 + P, LalePos, F.lale_facing, 1.0f, F.lale_kneel, Out.Dynamics);
	}
	if (F.taper != stdemo::TaperState::InTin)
	{
		for (int32 P = 0; P < DemoTaper.Num(); ++P)
		{
			AddDemoPart(DemoTaper[P], 140 + P, LalePos, F.lale_facing, 1.0f, F.lale_kneel, Out.Dynamics);
		}
	}
	const FSunturnVecS LokumPos = ToS(F.lokum_pos);
	for (int32 P = 0; P < DemoLokum.Num(); ++P)
	{
		AddDemoPart(DemoLokum[P], 160 + P, LokumPos, F.lokum_facing, 1.0f, 0.0f, Out.Dynamics);
	}

	// ---- 7. flames: glass (band colour, R7.2), a small candle-warm core, the pool light ----
	Out.Lights.Reset();
	const stdemo::Config& Config = DemoGame.config();
	for (int32 Index = 0; Index < stdemo::flame_count; ++Index)
	{
		const stdemo::FlameView& Fl = F.flames[std::size_t(Index)];
		if (!Fl.exists || !Fl.lit)
		{
			continue;
		}
		const float GlassSize = (Index == 0) ? GlassLokum : (Index == 1 ? GlassTaper : GlassLamp);
		FSunturnGlowState Glass;
		Glass.Id = 500 + Index;
		Glass.Pos = FSunturnVecS(Fl.point.x, Fl.point.y, Fl.point.z - 0.06f);
		Glass.SizeX = GlassSize * Fl.bloom;
		Glass.SizeY = GlassSize * Fl.bloom;
		Glass.Color = ToLinear(Fl.band_color);
		Glass.Intensity = Fl.glass_emissive * GlowGlassScale;
		DemoGlows.Add(Glass);
		FSunturnGlowState Core;
		Core.Id = 520 + Index;
		Core.Pos = FSunturnVecS(Fl.point.x, Fl.point.y, Fl.point.z - 0.08f);
		Core.SizeX = 0.07f * Fl.bloom;
		Core.SizeY = 0.11f * Fl.bloom;
		Core.Color = ToLinear(Config.candle_warm);
		Core.Intensity = 2.0f * Fl.glass_emissive * GlowGlassScale;
		DemoGlows.Add(Core);

		FSunturnLightState Light;
		Light.Id = 5000 + Index;
		Light.Pos = ToS(Fl.point);
		Light.Color = ToLinear(Fl.light_color);
		Light.IntensityCd = Fl.candela;
		Light.RadiusM = Fl.light_radius;
		Light.SourceRadiusM = 0.02f;
		Light.bShadows = Fl.shadows;   // the logic caps these at three
		Out.Lights.Add(Light);
	}

	// ---- 8. motes, grouped by band (one instanced group each) ----
	for (int32 Band = 0; Band < DemoMotes.Num(); ++Band)
	{
		FSunturnMoteGroup& Group = DemoMotes[Band];
		Group.Pos.Reset();
		Group.Size.Reset();
		Group.Intensity = 0.0f;
		Group.Color = ToLinear(Config.band_color[std::size_t(Band)]);
	}
	for (int32 Index = 0; Index < F.mote_count; ++Index)
	{
		const stdemo::MoteView& M = F.motes[std::size_t(Index)];
		if (!DemoMotes.IsValidIndex(M.band))
		{
			continue;
		}
		FSunturnMoteGroup& Group = DemoMotes[M.band];
		Group.Pos.Add(ToS(M.pos));
		Group.Size.Add(M.scale);
		Group.Intensity = FMath::Max(Group.Intensity, M.intensity * GlowMoteScale);
	}

	// ---- 9. ambience beds follow the daylight (as in the probe) ----
	Out.Ambience.Reset();
	if (!AmbienceDay.IsEmpty())
	{
		FSunturnAmbience Bed;
		Bed.SoundId = AmbienceDay;
		Bed.Gain = 0.5f * Daylight;
		Out.Ambience.Add(Bed);
	}
	if (!AmbienceNight.IsEmpty())
	{
		FSunturnAmbience Bed;
		Bed.SoundId = AmbienceNight;
		Bed.Gain = 0.5f * (1.0f - Daylight);
		Out.Ambience.Add(Bed);
	}
}

// ------------------------------------------------------------------------------------------------
// Replay of the scripted play-through (-SunturnDemoReplay=<file>): one recorded update per call with
// the recorded dt, checked against the record's marks, events and digests (Shell/Demo/st_demo_replay.h).
// ------------------------------------------------------------------------------------------------
bool FSunturnProbe::LoadDemoReplay(const FString& DataDir, const FString& FileName, FSunturnDiagnostics& Diag)
{
	bReplayLoaded = false;
	bReplayStarted = false;
	bReplayFinished = false;
	if (bFeelLab)
	{
		return LoadFeelReplay(DataDir, FileName, Diag);
	}
	if (!bDemo)
	{
		Diag.Error(FString::Printf(TEXT("replay: %s needs the light maquette (probe_demo.json); not started"), *FileName));
		return false;
	}
	const FString Path = DataDir / FileName;
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		Diag.Error(FString::Printf(TEXT("replay: could not read %s"), *Path));
		return false;
	}
	const std::string_view Text(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<std::size_t>(Bytes.Num()));
	stdemo::ReplayError Error;
	if (!stdemo::parse_replay(Text, DemoReplay, Error))
	{
		Diag.Error(FString::Printf(TEXT("replay: %s line %d: %s"), *FileName, static_cast<int32>(Error.line),
			*SunturnFiles::Utf8ToString(Error.message)));
		return false;
	}
	bReplayLoaded = true;
	Diag.Info(FString::Printf(TEXT("replay: %s loaded: %d updates, %d marks, %d events, start state %s"), *FileName,
		static_cast<int32>(DemoReplay.update_count), static_cast<int32>(DemoReplay.marks.size()),
		static_cast<int32>(DemoReplay.events.size()), *SunturnFiles::Utf8ToString(DemoReplay.start_state)));
	return true;
}

void FSunturnProbe::StartDemoReplay(FSunturnFrame& Out)
{
	if (!bReplayLoaded)
	{
		return;
	}
	bReplayStarted = true;
	bReplayFinished = false;
	ReplayDone = 0;
	ReplayMarksOk = 0;
	ReplayMarksBad = 0;
	ReplayFirstBadMark = FString();
	ReplayEventsLogged = 0;
	ReplayKeyDiffs = 0;
	if (bFeelLab)
	{
		std::string Why;
		FeelMismatchesLogged = 0;
		if (!FeelReplayer.begin(FeelReplayRecord, FeelLab, stdemo::lab_engine_tolerance, Why))
		{
			UE_LOG(LogSunturn, Error, TEXT("replay: %s"), *SunturnFiles::Utf8ToString(Why));
			bReplayFinished = true;
			return;
		}
		TimeSeconds = 0.0f;
		UE_LOG(LogSunturn, Log, TEXT("replay started: %d updates (feel lab steps of 1/120 s), %d marks (one recorded step per rendered frame)"),
			static_cast<int32>(FeelReplayRecord.step_count), static_cast<int32>(FeelReplayRecord.marks.size()));
		DrawFeelLab(Out);
		NoteFeelReplayMarks();
		if (FeelReplayRecord.step_count == 0)
		{
			bReplayFinished = true;
		}
		return;
	}
	DemoReplayEvents.reset(DemoReplay, stdemo::replay_engine_hour_tolerance);
	// The record's start with the numbers already loaded (probe_demo.json "garden").
	DemoGame.set_state(DemoReplay.start_state);
	TimeSeconds = 0.0f;
	UE_LOG(LogSunturn, Log, TEXT("replay started: %d updates, %d marks (one recorded update per rendered frame, recorded dt)"),
		static_cast<int32>(DemoReplay.update_count), static_cast<int32>(DemoReplay.marks.size()));
	// A zero step draws the start without advancing it (the game takes no fixed step for dt 0).
	StepDemo(0.0f, stdemo::Input(), Out);
	CheckDemoReplayMarks();
	if (DemoReplay.update_count == 0)
	{
		bReplayFinished = true;
	}
}

bool FSunturnProbe::GetDemoReplayNextInput(stdemo::Input& Out) const
{
	float Dt = 0.0f;
	return bReplayStarted && !bReplayFinished && DemoReplay.input_at(ReplayDone, Dt, Out);
}

void FSunturnProbe::StepDemoReplay(const FSunturnInput& Input, bool bUseInput, FSunturnFrame& Out)
{
	ReplayMarksHit.Reset();
	if (!bReplayStarted || bReplayFinished)
	{
		return;
	}
	if (bFeelLab)
	{
		stdemo::LabInput Recorded;
		if (!FeelReplayer.next_input(Recorded))
		{
			bReplayFinished = true;
			return;
		}
		if (bUseInput)
		{
			// -SunturnDemoReplayKeys: the levels came through the player controller; say where they differ.
			const stdemo::LabInput In = FeelToLabInput(Input, 0.0f, FeelLab.combat(), false, false, false);   // keys mode: no stick
			if (!FeelSameInput(In, Recorded))
			{
				++ReplayKeyDiffs;
				if (ReplayKeyDiffs <= 8)
				{
					UE_LOG(LogSunturn, Warning, TEXT("replay keys: update %d got [%s], the record has [%s]"), static_cast<int32>(ReplayDone),
						*FeelInputText(In), *FeelInputText(Recorded));
				}
			}
			FeelReplayer.step(FeelLab, &In);
		}
		else
		{
			FeelReplayer.step(FeelLab, nullptr);
		}
		TimeSeconds += stdemo::lab_step_s;
		UpdateFeelCombat(false);   // the rework: the fight's sounds and words (a replay never saves, never opens a screen)
		LogFeelLab();
		DrawFeelLab(Out);
		while (FeelMismatchesLogged < FeelReplayer.mismatch_lines())
		{
			UE_LOG(LogSunturn, Warning, TEXT("replay event MISMATCH %s"), *SunturnFiles::Utf8ToString(FeelReplayer.mismatch_line(FeelMismatchesLogged)));
			++FeelMismatchesLogged;
		}
		ReplayDone = FeelReplayer.done();
		NoteFeelReplayMarks();
		if (FeelReplayer.finished())
		{
			bReplayFinished = true;
		}
		return;
	}
	float Dt = 0.0f;
	stdemo::Input Recorded;
	if (!DemoReplay.input_at(ReplayDone, Dt, Recorded))
	{
		bReplayFinished = true;
		return;
	}
	stdemo::Input In = Recorded;
	if (bUseInput)
	{
		// -SunturnDemoReplayKeys: the levels came through the player controller; say where they differ.
		In = ToDemoInput(Input);
		if (!SameDemoInput(In, Recorded))
		{
			++ReplayKeyDiffs;
			if (ReplayKeyDiffs <= 8)
			{
				UE_LOG(LogSunturn, Warning, TEXT("replay keys: update %d got [%s], the record has [%s]"), static_cast<int32>(ReplayDone),
					*DemoInputText(In), *DemoInputText(Recorded));
			}
		}
	}
	StepDemo(Dt, In, Out);
	DemoReplayEvents.compare_update(ReplayDone, DemoGame.frame());
	LogDemoReplayMismatches();
	++ReplayDone;
	CheckDemoReplayMarks();
	if (ReplayDone >= DemoReplay.update_count)
	{
		bReplayFinished = true;
	}
}

void FSunturnProbe::CheckDemoReplayMarks()
{
	ReplayMarksHit.Reset();
	int32 Mark = DemoReplay.first_mark_at(ReplayDone);
	if (Mark < 0)
	{
		return;
	}
	const std::uint64_t Digest = stdemo::replay_digest(DemoGame);
	for (; Mark < static_cast<int32>(DemoReplay.marks.size()) && DemoReplay.marks[std::size_t(Mark)].at == ReplayDone; ++Mark)
	{
		const stdemo::ReplayMark& M = DemoReplay.marks[std::size_t(Mark)];
		const bool bOk = M.digest == Digest;
		const FString Name = SunturnFiles::Utf8ToString(M.name);
		if (bOk)
		{
			++ReplayMarksOk;
		}
		else
		{
			++ReplayMarksBad;
			if (ReplayFirstBadMark.IsEmpty())
			{
				ReplayFirstBadMark = Name;
			}
		}
		UE_LOG(LogSunturn, Log, TEXT("replay mark %s digest %s expected %s %s (after %d updates)"), *Name, *HexText(Digest),
			*HexText(M.digest), bOk ? TEXT("OK") : TEXT("MISMATCH"), static_cast<int32>(ReplayDone));
		ReplayMarksHit.Add(Mark);
	}
}

void FSunturnProbe::LogDemoReplayMismatches()
{
	while (ReplayEventsLogged < DemoReplayEvents.stored())
	{
		const stdemo::ReplayMismatch& M = DemoReplayEvents.mismatch_at(ReplayEventsLogged);
		const FString Expected = M.has_expected ? ReplayEventText(M.expected) : FString(TEXT("nothing"));
		const FString Got = M.has_got ? ReplayEventText(M.got) : FString(TEXT("nothing"));
		UE_LOG(LogSunturn, Warning, TEXT("replay event MISMATCH at update %d (expected event #%d): expected %s, got %s"),
			static_cast<int32>(M.update), static_cast<int32>(M.expected_index), *Expected, *Got);
		++ReplayEventsLogged;
	}
}

FString FSunturnProbe::GetDemoReplayMarkName(int32 Mark) const
{
	if (bFeelLab)
	{
		if (Mark < 0 || Mark >= static_cast<int32>(FeelReplayRecord.marks.size()))
		{
			return FString();
		}
		return SunturnFiles::Utf8ToString(FeelReplayRecord.marks[std::size_t(Mark)].name);
	}
	if (Mark < 0 || Mark >= static_cast<int32>(DemoReplay.marks.size()))
	{
		return FString();
	}
	return SunturnFiles::Utf8ToString(DemoReplay.marks[std::size_t(Mark)].name);
}

bool FSunturnProbe::FinishDemoReplay()
{
	if (bFeelLab)
	{
		const bool bAllOk = FeelReplayer.finish(FeelLab);
		while (FeelMismatchesLogged < FeelReplayer.mismatch_lines())
		{
			UE_LOG(LogSunturn, Warning, TEXT("replay event MISMATCH %s"), *SunturnFiles::Utf8ToString(FeelReplayer.mismatch_line(FeelMismatchesLogged)));
			++FeelMismatchesLogged;
		}
		if (FeelReplayer.event_mismatches() > FeelReplayer.mismatch_lines())
		{
			UE_LOG(LogSunturn, Warning, TEXT("replay: %d more mismatching events not listed"),
				static_cast<int32>(FeelReplayer.event_mismatches() - FeelReplayer.mismatch_lines()));
		}
		if (!ReplayFirstBadMark.IsEmpty())
		{
			UE_LOG(LogSunturn, Warning, TEXT("replay: the first mismatching mark is %s"), *ReplayFirstBadMark);
		}
		if (ReplayKeyDiffs > 0)
		{
			UE_LOG(LogSunturn, Warning, TEXT("replay keys: %d updates got other levels than the record"), static_cast<int32>(ReplayKeyDiffs));
		}
		const std::uint64_t LabDigest = stdemo::lab_digest(FeelLab);
		UE_LOG(LogSunturn, Log, TEXT("replay marks: %d OK, %d MISMATCH; event mismatches: %d"), static_cast<int32>(FeelReplayer.marks_ok()),
			static_cast<int32>(FeelReplayer.marks_bad()), static_cast<int32>(FeelReplayer.event_mismatches()));
		UE_LOG(LogSunturn, Log, TEXT("replay finished: %d updates, %d marks, events %d/%d matched, digest %s expected %s RESULT %s"),
			static_cast<int32>(FeelReplayer.done()), static_cast<int32>(FeelReplayRecord.marks.size()), static_cast<int32>(FeelReplayer.events_matched()),
			static_cast<int32>(FeelReplayer.events_expected()), *HexText(LabDigest), *HexText(FeelReplayRecord.final_digest),
			bAllOk ? TEXT("OK") : TEXT("FAILED"));
		{
			std::string Measures;
			stdemo::append_measures(Measures, FeelLab.measures());
			std::size_t Begin = 0;
			while (Begin < Measures.size())
			{
				std::size_t End = Measures.find('\n', Begin);
				if (End == std::string::npos)
				{
					End = Measures.size();
				}
				UE_LOG(LogSunturn, Log, TEXT("replay %s"), *SunturnFiles::Utf8ToString(std::string_view(Measures).substr(Begin, End - Begin)));
				Begin = End + 1;
			}
		}
		bReplayPassed = bAllOk;
		bReplayFinished = true;
		return bAllOk;
	}
	DemoReplayEvents.finish();
	LogDemoReplayMismatches();
	if (DemoReplayEvents.mismatch_count() > DemoReplayEvents.stored())
	{
		UE_LOG(LogSunturn, Warning, TEXT("replay: %d more mismatching events not listed"),
			static_cast<int32>(DemoReplayEvents.mismatch_count() - DemoReplayEvents.stored()));
	}
	const std::uint64_t Digest = stdemo::replay_digest(DemoGame);
	const bool bDigestOk = ReplayDone == DemoReplay.update_count && Digest == DemoReplay.final_digest;
	const bool bOk = bDigestOk && ReplayMarksBad == 0 && DemoReplayEvents.mismatch_count() == 0;
	if (!ReplayFirstBadMark.IsEmpty())
	{
		UE_LOG(LogSunturn, Warning, TEXT("replay: the first mismatching mark is %s"), *ReplayFirstBadMark);
	}
	if (ReplayKeyDiffs > 0)
	{
		UE_LOG(LogSunturn, Warning, TEXT("replay keys: %d updates got other levels than the record"), static_cast<int32>(ReplayKeyDiffs));
	}
	UE_LOG(LogSunturn, Log, TEXT("replay marks: %d OK, %d MISMATCH; event mismatches: %d"), static_cast<int32>(ReplayMarksOk),
		static_cast<int32>(ReplayMarksBad), static_cast<int32>(DemoReplayEvents.mismatch_count()));
	UE_LOG(LogSunturn, Log, TEXT("replay finished: %d updates, %d marks, events %d/%d matched, digest %s expected %s RESULT %s"),
		static_cast<int32>(ReplayDone), static_cast<int32>(DemoReplay.marks.size()), static_cast<int32>(DemoReplayEvents.matched()),
		static_cast<int32>(DemoReplayEvents.expected_total()), *HexText(Digest), *HexText(DemoReplay.final_digest),
		bOk ? TEXT("OK") : TEXT("FAILED"));
	bReplayPassed = bOk;
	bReplayFinished = true;
	return bOk;
}

void FSunturnProbe::BuildDemoUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const
{
	if (bFeelLab)
	{
		BuildFeelLabUi(Info, Ui);
		return;
	}
	const stdemo::Frame& F = DemoGame.frame();
	const FColor Cream(244, 233, 208, 255);
	const FColor CreamFaint(244, 233, 208, 150);
	const FColor Brass(216, 180, 106, 255);
	const FColor Panel(20, 22, 30, 120);

	// ---- title (top left), the guide under it ----
	UiText(Ui, DemoTitle, 48.0f, 30.0f, ESunturnFont::Title, 34.0f, Cream, ESunturnAlign::Left);
	const int32 Shown = FMath::Clamp(int32(F.guide_shown), 0, stdemo::guide_count);
	if (Shown > 0 && DemoGuide.Num() > 0)
	{
		UiRoundRect(Ui, 32.0f, 84.0f, 620.0f, 18.0f + 56.0f * float(Shown), 14.0f, Panel);
	}
	for (int32 Item = 0; Item < Shown && Item < DemoGuide.Num(); ++Item)
	{
		const float Y = 96.0f + 56.0f * float(Item);
		const bool bDone = F.guide[std::size_t(Item)];
		UiCircle(Ui, 62.0f, Y + 17.0f, 9.0f, bDone ? 0.0f : 2.0f, Brass);
		UiText(Ui, DemoGuide[Item], 86.0f, Y, ESunturnFont::Ui, 26.0f, bDone ? CreamFaint : Cream, ESunturnAlign::Left);
		if (DemoGuideEn.IsValidIndex(Item))
		{
			UiText(Ui, DemoGuideEn[Item], 86.0f, Y + 31.0f, ESunturnFont::Ui, 16.0f, CreamFaint, ESunturnAlign::Left);
		}
	}

	// ---- the closing line, once all four are done ----
	if (F.guide_complete)
	{
		UiText(Ui, DemoClosing, 960.0f, 170.0f, ESunturnFont::Hand, 46.0f, Cream, ESunturnAlign::Center);
		UiText(Ui, DemoClosingEn, 960.0f, 228.0f, ESunturnFont::Ui, 20.0f, CreamFaint, ESunturnAlign::Center);
	}

	// ---- notices (F9) as in the probe ----
	if (Info.NoticeLines.Num() > 0)
	{
		const float Top = 520.0f;
		UiRoundRect(Ui, 180.0f, Top, 1560.0f, 30.0f * float(Info.NoticeLines.Num()) + 36.0f, 22.0f, FColor(70, 22, 48, 205));
		for (int32 Index = 0; Index < Info.NoticeLines.Num(); ++Index)
		{
			UiText(Ui, Info.NoticeLines[Index], 960.0f, Top + 18.0f + 30.0f * float(Index), ESunturnFont::Ui, 22.0f, Cream,
				ESunturnAlign::Center);
		}
	}

	// ---- the dial as it is, plus a faint 24 h rim with the sky's tick and Lokum's flame mark ----
	AddHourDial(Ui, F.sky_hour);
	const float Cx = 190.0f;
	const float Cy = 905.0f;
	const float Rim = 126.0f;
	UiCircle(Ui, Cx, Cy, Rim, 1.5f, FColor(216, 180, 106, 90));
	{
		const float A = RimAngleRad(F.sky_hour);
		UiLine(Ui, Cx + (Rim - 7.0f) * std::cos(A), Cy + (Rim - 7.0f) * std::sin(A), Cx + (Rim + 7.0f) * std::cos(A),
			Cy + (Rim + 7.0f) * std::sin(A), 2.5f, Brass);
	}
	const stdemo::FlameView& Lokum = F.flames[0];
	if (Lokum.serial > 0)
	{
		// The flame mark stays at his flame's hour while the sky turns (MECHANIC 2.1); hollow when out.
		const float A = RimAngleRad(Lokum.hour);
		const float Mx = Cx + Rim * std::cos(A);
		const float My = Cy + Rim * std::sin(A);
		const FColor Mark = UiColor(Lokum.band_color, 255);
		if (Lokum.lit)
		{
			UiCircle(Ui, Mx, My + 2.0f, 7.0f, 0.0f, Mark);
			UiLine(Ui, Mx - 5.0f, My, Mx, My - 13.0f, 3.0f, Mark);   // a small flame tip
			UiLine(Ui, Mx + 5.0f, My, Mx, My - 13.0f, 3.0f, Mark);
		}
		else
		{
			UiCircle(Ui, Mx, My + 2.0f, 7.0f, 2.0f, Mark);
		}
	}

	// ---- the prompt row (bottom centre): what E, a held E and Q would do now ----
	// stdemo::prompt_layout sizes the panel to its words and wraps a row that would not fit (PC round 8:
	// three prompts overflowed the fixed 800 px panel). Turkish first; the English words under them.
	FString PromptTr[stdemo::prompt_max];
	FString PromptEnWords[stdemo::prompt_max];
	int32 PromptCount = 0;
	auto AddPrompt = [this, &PromptTr, &PromptEnWords, &PromptCount](stdemo::Prompt Id)
	{
		if (Id == stdemo::Prompt::None || PromptCount >= stdemo::prompt_max)
		{
			return;
		}
		const FString Key = SunturnFiles::Utf8ToString(stdemo::prompt_name(Id));
		const FString* Words = DemoPrompts.Find(Key);
		const FString* WordsEn = DemoPromptsEn.Find(Key);
		PromptTr[PromptCount] = (Words != nullptr) ? *Words : Key;
		PromptEnWords[PromptCount] = (WordsEn != nullptr) ? *WordsEn : FString();
		++PromptCount;
	};
	AddPrompt(F.prompt_tap);
	AddPrompt(F.prompt_hold);
	AddPrompt(F.prompt_q);
	if (PromptCount > 0)
	{
		std::array<std::int32_t, stdemo::prompt_max> TrChars = {};
		std::array<std::int32_t, stdemo::prompt_max> EnChars = {};
		for (int32 Index = 0; Index < PromptCount; ++Index)
		{
			TrChars[std::size_t(Index)] = PromptTr[Index].Len();
			EnChars[std::size_t(Index)] = PromptEnWords[Index].Len();
		}
		const stdemo::PromptLayout Layout = stdemo::prompt_layout(TrChars, EnChars, PromptCount);
		UiRoundRect(Ui, Layout.panel_x, Layout.panel_y, Layout.panel_w, Layout.panel_h, 16.0f, Panel);
		for (int32 Row = 0; Row < Layout.rows; ++Row)
		{
			FString Line;
			FString LineEn;
			for (int32 Index = 0; Index < PromptCount; ++Index)
			{
				if (Layout.row_of[std::size_t(Index)] != Row)
				{
					continue;
				}
				Line += Line.IsEmpty() ? FString() : FString(TEXT("     "));
				Line += PromptTr[Index];
				if (!PromptEnWords[Index].IsEmpty())
				{
					LineEn += LineEn.IsEmpty() ? FString() : FString(TEXT("   \u00B7   "));
					LineEn += PromptEnWords[Index];
				}
			}
			UiText(Ui, Line, 960.0f, Layout.text_y[std::size_t(Row)], ESunturnFont::Ui, stdemo::prompt_em_tr, Cream, ESunturnAlign::Center);
			if (!LineEn.IsEmpty())
			{
				UiText(Ui, LineEn, 960.0f, Layout.text_en_y[std::size_t(Row)], ESunturnFont::Ui, stdemo::prompt_em_en, CreamFaint,
					ESunturnAlign::Center);
			}
		}
	}
	if (F.hold_progress > 0.0f)
	{
		UiRect(Ui, 760.0f, 910.0f, 400.0f * F.hold_progress, 4.0f, Brass);
	}

	// ---- the help panel (bottom right, Turkish first) ----
	if (DemoHelp.Num() > 0)
	{
		const float W = 920.0f;
		const float X = 1920.0f - 32.0f - W;
		const float Top = 1080.0f - 32.0f - 26.0f * float(DemoHelp.Num()) - 20.0f;
		UiRoundRect(Ui, X, Top, W, 26.0f * float(DemoHelp.Num()) + 20.0f, 14.0f, Panel);
		for (int32 Index = 0; Index < DemoHelp.Num(); ++Index)
		{
			const bool bLast = (Index == DemoHelp.Num() - 1) && DemoHelp.Num() > 1;
			UiText(Ui, DemoHelp[Index], X + 16.0f, Top + 10.0f + 26.0f * float(Index), ESunturnFont::Ui, bLast ? 13.0f : 17.0f,
				bLast ? CreamFaint : Cream, ESunturnAlign::Left);
		}
	}
}

// ------------------------------------------------------------------------------------------------
// The feel lab strip (probe_feel.json, "demo": "feel_lab"; brief docs/handoff/briefs/feel_lab.md,
// phase A). The portable lab (Shell/Demo/st_feel_lab.h) owns the body, the poses, the camera, the
// rumble page and the records; this part loads its files, feeds it the pending input, draws its
// mannequin and HUD with the shapes and commands the garden already uses, writes the owner's session
// record to Saved/ every 10 s, and plays records through the replay entry points above.
// ------------------------------------------------------------------------------------------------
void FSunturnProbe::LoadFeelLab(const st::json::Value* Root, FSunturnDiagnostics& Diag)
{
	const bool bFirst = !bFeelLab || bForceFeelReinit;
	bForceFeelReinit = false;
	bDemo = true;
	bFeelLab = true;

	// The repair after the integration's review (findings 3, 9, 11): a chapter changing hands first saves a gear change
	// still waiting (the chapter it leaves is the owner's: before a test rig can stop the writes); a test rig (probe
	// "test_rig": true, the combat test chapter) writes nothing to the owner's progress file, and nor does the rest of the
	// session; the gear is read beside the progress, before anything can write the file.
	if (bFirst)
	{
		FlushFeelGear();
	}
	if (SunturnFiles::GetBool(Root, "test_rig", false) && !bFeelTestRig)
	{
		bFeelTestRig = true;
		Diag.Info(TEXT("progress: a test rig (\"test_rig\": true) - nothing is written to Saved/SunturnProgress.json in this session"));
	}
	// Chapter metadata (5 countries: I Saatli, II Kapadokya, III Kyoto, IV Prag, V Kuzey)
	if (!bProgressLoaded)
	{
		LoadFeelProgress();
	}
	LoadFeelGearOnce(Diag);
	if (!bUserSettingsLoaded)
	{
		LoadUserSettingsOnce();
	}
	FeelChapter = FMath::Clamp(FMath::RoundToInt(SunturnFiles::GetNumber(Root, "chapter", 1.0f)), 1, 5);
	FeelChapterTitle = SunturnFiles::GetString(Root, "chapter_title", ChapterFullTitleTr(FeelChapter));
	FeelChapterTitleEn = SunturnFiles::GetString(Root, "chapter_title_en", ChapterFullTitleEn(FeelChapter));
	FeelChapterSubtitleEn = SunturnFiles::GetString(Root, "chapter_subtitle_en",
		(FeelChapter == 2) ? TEXT("Anatolian Dawn \u00B7 Part the fairy chimneys, light the balloon plateau") :
		(FeelChapter == 3) ? TEXT("Japan \u00B7 Part the temple gates, wake the mountain with emerald and amber fire") :
		(FeelChapter == 4) ? TEXT("Europe \u00B7 Part the canal palazzos, unite the fire of four clocks") :
		(FeelChapter == 5) ? TEXT("North Sea \u00B7 Part the boathouses, light Signe's lighthouse under the northern lights") :
		TEXT("Aegean Coast \u00B7 Part the houses, open the hidden rooms and wake the six lamps"));
	FeelChapterSubtitle = SunturnFiles::GetString(Root, "chapter_subtitle",
		(FeelChapter == 2) ? TEXT("Anadolu \u015Eafa\u011F\u0131 \u00B7 Peribacalar\u0131n\u0131 yar, balon platosunu ayd\u0131nlat") :
		(FeelChapter == 3) ? TEXT("Japonya \u00B7 Tap\u0131nak kap\u0131lar\u0131n\u0131 yar, z\u00FCmr\u00FCt ve kehribar ate\u015Flerle da\u011F\u0131 uyand\u0131r") :
		(FeelChapter == 4) ? TEXT("Avrupa \u00B7 Kanal palazzolar\u0131n\u0131 yar, d\u00F6rt saatin ate\u015Fini birle\u015Ftir") :
		(FeelChapter == 5) ? TEXT("Kuzey Denizi \u00B7 Kay\u0131khaneleri yar, kuzey \u0131\u015F\u0131klar\u0131 alt\u0131nda Signe'nin fenerini yak") :
		TEXT("Ege K\u0131y\u0131s\u0131 \u00B7 Evleri yar, gizli odalar\u0131 a\u00E7 ve alt\u0131 feneri uyand\u0131r"));
	FeelNextProbeStem = SunturnFiles::GetString(Root, "next_chapter", ChapterProbeStem((FeelChapter % 5) + 1));
	if (bFirst)
	{
		FeelChapterBannerTime = 4.6f;
		bFeelChapterSwitchPending = false;
		bFeelPortalTriggered = false;
		FeelWalkProgress = 0.0f;
		FeelWalkDirLight = 0.55f;
		bChapterCompletedThisRun = false;
		ChapterPlayTimer = 0.0f;
		FeelWhisperMask = 0u;
		FeelWhisperTimer = 0.0f;
		FeelWhisperText.Reset();
		FeelWhisperTextEn.Reset();
		FeelLokumHintTime = 0.0f;
		FeelSparkBurstTime = 0.0f;
		FeelAmbientLifeTimer = 10.5f;
		FeelCatPurrCooldown = 0.0f;
		// Reveal smoothly after chapter transition fade
		if (FeelFadeAlpha > 0.05f)
		{
			FeelFadeDir = -1;
		}
		// Show the living Studio-Ghibli Title Curtain once on clean game launch (bypassed for screenshots/replays)
		if (!bTitleShownOnce)
		{
			bTitleShownOnce = true;
			if (ForcedInitialUiMode >= 0)
			{
				FeelUiMode = ForcedInitialUiMode;
				FeelMenuCursor = 0;
			}
			else if (!bSkipTitleOnBoot && !bReplayLoaded)
			{
				FeelUiMode = 1; // Title Curtain
				FeelMenuCursor = 0;
			}
			else
			{
				FeelUiMode = 0; // Direct gameplay
			}
		}
		else if (bTitleAfterNextLoad)
		{
			FeelUiMode = 1;   // after the progress reset: a fresh title screen
			FeelMenuCursor = 0;
		}
		else
		{
			FeelUiMode = 0;
		}
		bTitleAfterNextLoad = false;
		// The chapter counts as the last one played only once play starts in it: on the boot load the title
		// screen comes first and its "DEVAM ET" must still offer the chapter of the previous session.
		if (FeelUiMode != 1)
		{
			RememberPlayedChapter();
		}
	}

	// ---- the strip and the camera (probe_feel.json "collision" and "lab") ----
	stdemo::Strip Strip;
	stdemo::LabCameraParams Camera;
	std::vector<std::string> Messages;
	const bool bStripOk = Root != nullptr && stdemo::read_probe_feel_value(*Root, Strip, Camera, Messages);
	for (const std::string& Line : Messages)
	{
		if (bStripOk)
		{
			Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
		}
		else
		{
			Diag.Error(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
		}
	}
	if (!bStripOk)
	{
		Diag.Error(TEXT("feel lab: probe_feel.json has errors - the compiled-in strip and camera are used"));
	}
	// The rework (ruling 33): a combat chapter's records name the probe they were made on by its stem (the packaged game
	// loads chapter I as probe.json: probe_feel.json staged under that name)
	{
		const FString Stem = (LoadedFileStem.IsEmpty() || LoadedFileStem == TEXT("probe")) ? FString(ChapterProbeStem(FeelChapter)) : LoadedFileStem;
		Strip.probe = std::string(TCHAR_TO_UTF8(*Stem));
	}

	// ---- feel.json: every tunable of the body (st_feel.h); F5 reads it again ----
	const FString FeelPath = SunturnFiles::DataDir() / TEXT("feel.json");
	std::string FeelText;
	TArray<uint8> Bytes;
	if (FFileHelper::LoadFileToArray(Bytes, *FeelPath))
	{
		FeelText.assign(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<std::size_t>(Bytes.Num()));
	}
	else
	{
		Diag.Error(FString::Printf(TEXT("feel lab: could not read %s - the compiled-in numbers are used and keys 1-5 do nothing"), *FeelPath));
	}

	if (bFirst)
	{
		DemoGame.init(stdemo::default_config());   // unused by the lab; keeps SetHour safe
		st::Feel Feel = st::feel_defaults();
		st::FeelReport Report;
		if (!FeelText.empty() && !st::parse_feel(FeelText, stdemo::lab_start_choices, Feel, Report))   // the blind choices 1 + 4 (= the base values)
		{
			for (const std::string& Line : Report.errors)
			{
				Diag.Error(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
			}
			Feel = st::feel_defaults();
		}
		for (const std::string& Line : Report.warnings)
		{
			Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
		}
		// -SunturnFeelPhase=A (Hisset.bat A): rounds 0 and A on this build: zone 1's start and the strike
		// layer off (a format-1 session record, as phase A wrote). Otherwise phase B: a session begins at
		// zone 2's west end, 0.7 m before the first lamp post (E returns there).
		FString FeelPhaseText;
		const bool bFeelPhaseA = FParse::Value(FCommandLine::Get(), TEXT("SunturnFeelPhase="), FeelPhaseText) &&
			(FeelPhaseText == TEXT("A") || FeelPhaseText == TEXT("a"));
		if (bFeelPhaseA)
		{
			FeelLab.set_strike_layer(false);
			Diag.Info(TEXT("feel lab: -SunturnFeelPhase=A - zone 1's start, the strike layer off (rounds 0 and A)"));
		}
		else
		{
			Strip.start = Strip.start_b;
		}
#if !UE_BUILD_SHIPPING
		if (ForcedStartX > -1.0e8f)
		{
			// -SunturnStartX=<m> (non-shipping stills): she starts on the safe ground under that x
			float BestY = -1.0e9f;
			for (const st::CollisionSegment& Seg : Strip.collision.segments)
			{
				const float X0 = FMath::Min(Seg.a.x, Seg.b.x);
				const float X1 = FMath::Max(Seg.a.x, Seg.b.x);
				if (Seg.kind != st::SegmentKind::Ground || !Seg.safe || ForcedStartX < X0 || ForcedStartX > X1 || X1 - X0 < 1.0e-4f)
				{
					continue;
				}
				const float T = (ForcedStartX - Seg.a.x) / (Seg.b.x - Seg.a.x);
				BestY = FMath::Max(BestY, Seg.a.y + T * (Seg.b.y - Seg.a.y));
			}
			if (BestY > -1.0e8f)
			{
				Strip.start = st::Vec2{ForcedStartX, BestY};
			}
		}
#endif
		LoadFeelCombatData(Diag);   // the rework: combat.json and gear.json before the lab's start; her gear from the file
		FeelLab.init(Strip, Feel, FeelText);
		FeelLab.set_camera_params(Camera);
		StartFeelCombat(Diag);
		SetupFeelDioramas();
		// Seat Lokum gracefully beside Lale at chapter spawn!
		FeelLokumX = FeelLab.body().pos.x - 1.25f;
		if (!SampleFeelGroundY(FeelLokumX, FeelLokumY))
		{
			FeelLokumX = FeelLab.body().pos.x - 0.65f;
			if (!SampleFeelGroundY(FeelLokumX, FeelLokumY))
			{
				FeelLokumX = FeelLab.body().pos.x;
				FeelLokumY = FeelLab.body().pos.y;
			}
		}
		FeelLokumVelX = 0.0f;
		FeelLokumFacing = 1.0f;
		FeelLokumBobPhase = 0.0f;
		// v1.0: the townsperson, each country's Time Seam moment, and the Saatli morning when the gate led here
		SetupFeelNpc();
		SetupFeelSeams();
		bFinaleActive = false;
		bFinaleLeaving = false;
		if (bFinalePending || (ForcedFinaleTime >= 0.0f && FeelChapter == 1))
		{
			bFinalePending = false;
			StartFeelFinale();
			if (ForcedFinaleTime >= 0.0f)
			{
				FinaleTime = ForcedFinaleTime;
				ForcedFinaleTime = -1.0f;
			}
		}
		// The owner's session record (replayed natively by native/demo feel_tool replay <file>).
		const FString Session = FDateTime::Now().ToString();
		FeelSessionPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString::Printf(TEXT("SunturnFeel_%s.txt"), *Session));
		FeelSession.begin(FeelLab, std::string(TCHAR_TO_UTF8(*Session)));
		FeelLab.set_recorder(&FeelSession, true);
		FeelLab.mark("session_start");
		bFeelRecording = true;
		FeelNextSaveAt = 10.0f;
		FeelSavedSteps = 0xFFFFFFFFu;
		Diag.Info(FString::Printf(TEXT("feel lab: feel.json %s, the session record is written every 10 s to %s"),
			*HexText(FeelLab.feel_hash()), *FeelSessionPath));
	}
	else
	{
		// F5: the strip's numbers and the camera again; feel.json again with the preset kept. The body
		// stays where it is. A bad feel.json changes nothing (the lab keeps the old numbers).
		std::string Why;
		if (!stdemo::collision_equal(Strip.collision, stdemo::default_strip().collision, Why))
		{
			Diag.Warn(FString::Printf(TEXT("feel lab: probe_feel.json's collision differs from the compiled strip (%s): this session's record will not replay"),
				*SunturnFiles::Utf8ToString(Why)));
		}
		if (stdemo::strike_world_hash(Strip.world) != stdemo::strike_world_hash(stdemo::default_strip().world))
		{
			Diag.Warn(TEXT("feel lab: probe_feel.json's \"strike\" differs from the compiled zone 2: it applies at the next start, and this session's record will not replay"));
		}
		FeelLab.set_strip(Strip);
		FeelLab.set_camera_params(Camera);
		if (!FeelText.empty())
		{
			st::FeelReport Report;
			if (FeelLab.reload_feel(FeelText, Report))
			{
				Diag.Info(FString::Printf(TEXT("F5: feel.json reloaded (%s)"), *HexText(FeelLab.feel_hash())));
			}
			else
			{
				for (const std::string& Line : Report.errors)
				{
					Diag.Error(FString(TEXT("F5: feel.json NOT applied (the old numbers stay): ")) + SunturnFiles::Utf8ToString(Line));
				}
			}
		}
		SaveFeelSession();
	}

	// ---- words (Turkish first; *_en lines under them) and the mannequin's tints ----
	FeelTexts.Empty();
	FeelHelp.Reset();
	if (const st::json::Value* Texts = SunturnFiles::GetObjectField(Root, "texts"))
	{
		for (std::size_t Index = 0; Index < Texts->size(); ++Index)
		{
			const st::json::Member& Item = Texts->member(Index);
			if (Item.value.is_string())
			{
				FeelTexts.Add(SunturnFiles::Utf8ToString(Item.key), SunturnFiles::Utf8ToString(Item.value.as_string()));
			}
		}
		SunturnFiles::GetStringArray(Texts, "help", FeelHelp);
	}
	FeelLooks.Empty();
	if (const st::json::Value* Looks = SunturnFiles::GetObjectField(Root, "looks"))
	{
		for (std::size_t Index = 0; Index < Looks->size(); ++Index)
		{
			const st::json::Member& Item = Looks->member(Index);
			if (Item.value.is_string())
			{
				FeelLooks.Add(SunturnFiles::Utf8ToString(Item.key), SunturnFiles::Utf8ToString(Item.value.as_string()));
			}
		}
	}
	// ---- pass K: the street's picture cards (placed by PlaceFeelBackdrop once the manifest is read) ----
	FeelCards.clear();
	FeelCardEmission.Reset();
	float GoalEndHour = stdemo::lab_goal_dusk_hour;
	std::vector<std::string> CardMessages;
	if (Root != nullptr)
	{
		stdemo::read_probe_feel_backdrop(*Root, FeelCards, GoalEndHour, CardMessages);
	}
	for (const std::string& Line : CardMessages)
	{
		Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
	}
	FeelLab.set_goal_end_hour(GoalEndHour);
	bFeelBackdrop = !FeelCards.empty();
	// ---- stage 2: the play line's generated pieces (placed and handed to the lab by PlaceFeelBackdrop) ----
	FeelKit = stdemo::LabKit();
	FeelKitPresent.clear();
	std::vector<std::string> KitMessages;
	if (Root != nullptr)
	{
		stdemo::read_probe_feel_kit(*Root, FeelLab.world(), FeelKit, KitMessages);
	}
	for (const std::string& Line : KitMessages)
	{
		Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
	}
	// ---- body stage 2: which figure the lab wears (Data/body.json and her rest file; decided by PlaceFeelBackdrop once
	// the manifest is read: the lab wears her only when the engine has her mesh) ----
	FeelWear = stdemo::LabWear();
	FeelRestText.clear();
	bFeelWearOk = false;
	const FString WearPath = SunturnFiles::DataDir() / TEXT("body.json");
	if (FPaths::FileExists(WearPath))
	{
		TArray<uint8> WearBytes;
		std::vector<std::string> WearMessages;
		if (FFileHelper::LoadFileToArray(WearBytes, *WearPath))
		{
			const std::string_view WearText(reinterpret_cast<const char*>(WearBytes.GetData()), static_cast<std::size_t>(WearBytes.Num()));
			bFeelWearOk = stdemo::parse_lab_wear(WearText, FeelWear, WearMessages);
		}
		for (const std::string& Line : WearMessages)
		{
			Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
		}
		const FString RestPath = SunturnFiles::DataDir() / SunturnFiles::Utf8ToString(FeelWear.rest);
		TArray<uint8> RestBytes;
		if (bFeelWearOk && FPaths::FileExists(RestPath) && FFileHelper::LoadFileToArray(RestBytes, *RestPath))
		{
			FeelRestText.assign(reinterpret_cast<const char*>(RestBytes.GetData()), static_cast<std::size_t>(RestBytes.Num()));
		}
		Diag.Info(FString::Printf(TEXT("feel lab: body.json names %s (asset %s, rest file %s: %d bytes)"), *SunturnFiles::Utf8ToString(FeelWear.tag),
			*SunturnFiles::Utf8ToString(FeelWear.asset), *RestPath, static_cast<int32>(FeelRestText.size())));
	}
	// ---- pass K2: the street's look over the hour's sky (read only with a backdrop; F5 reloads it) ----
	FeelLook = stdemo::LabLook();
	std::vector<std::string> LookMessages;
	if (Root != nullptr)
	{
		stdemo::read_probe_feel_look(*Root, bFeelBackdrop, FeelLook, LookMessages);
	}
	for (const std::string& Line : LookMessages)
	{
		Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
	}
	// ---- the repair after the integration's review (finding 5): a region's own look (Data/region_looks.json: the memory
	// dungeon's dark gold, design 10), read with the street's on every load (F5 too) ----
	FeelRegionLooks.clear();
	const FString RegionLooksPath = SunturnFiles::DataDir() / TEXT("region_looks.json");
	TArray<uint8> RegionLookBytes;
	if (FPaths::FileExists(RegionLooksPath) && FFileHelper::LoadFileToArray(RegionLookBytes, *RegionLooksPath))
	{
		std::vector<std::string> RegionLookMessages;
		const std::string_view RegionLookText(reinterpret_cast<const char*>(RegionLookBytes.GetData()), static_cast<std::size_t>(RegionLookBytes.Num()));
		const int32 RegionLookCount = stdemo::read_region_looks(RegionLookText, FeelRegionLooks, RegionLookMessages);
		for (const std::string& Line : RegionLookMessages)
		{
			Diag.Warn(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
		}
		Diag.Info(FString::Printf(TEXT("feel lab: region_looks.json: %d region look(s)"), RegionLookCount));
	}
	else
	{
		Diag.Warn(FString::Printf(TEXT("feel lab: %s not read - a region of its own look (a memory dungeon) keeps the street's"), *RegionLooksPath));
	}
	DemoGlows.Reset();
	DemoMotes.Reset();
	Status += TEXT("; feel lab strip (phases A and B)");
}

void FSunturnProbe::PlaceFeelBackdrop(USunturnAssetLibrary& Library, FSunturnDiagnostics& Diag)
{
	FeelCardEmission.Reset();
	FeelCardAssets.Reset();
	if (!bFeelLab)
	{
		return;
	}
	// ---- stage 2: the kit. A piece whose mesh the manifest lists is drawn (a static here, a moving part by the lab);
	// one it does not list draws its pale stand-in (never nothing) ----
	FeelKitPresent.clear();
	for (const stdemo::LabKitPiece& Piece : FeelKit.pieces)
	{
		FeelKitPresent.push_back(Library.HasManifestMesh(SunturnFiles::Utf8ToString(Piece.asset)));
	}
	std::vector<stdemo::LabStatic> KitStatics;
	std::vector<std::string> KitLines;
	bool bGroundComplete = false;
	stdemo::kit_frame_statics(FeelKit, &FeelKitPresent, KitStatics, bGroundComplete, KitLines);
	FeelLab.set_kit(FeelKit, FeelKitPresent);
	for (const stdemo::LabStatic& Piece : KitStatics)
	{
		FSunturnPlacement Placement;
		Placement.AssetId = SunturnFiles::Utf8ToString(Piece.asset);
		Placement.Xform.Pos = ToS(Piece.pos);
		Placement.Xform.Scale = ToS(Piece.scale);
		Placement.TintHex = SunturnFiles::Utf8ToString(Piece.tint);
		Placement.bCastShadows = Piece.shadows;
		Statics.Add(Placement);
	}
	if (!FeelKit.empty())
	{
		for (const std::string& Line : KitLines)
		{
			Diag.Info(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
		}
		Diag.Info(FString::Printf(TEXT("feel lab: kit: %d moving pieces drawn as meshes by the lab"), static_cast<int32>(FeelLab.kit_parts_drawn())));
	}
	// ---- body stage 2: the lab wears her body only when the engine has her mesh (the manifest's "skeletal" path
	// loads); otherwise no body, pass O's measures, the capsule figure as before ----
	const FString BodyAsset = SunturnFiles::Utf8ToString(FeelWear.asset);
	const bool bBodyMesh = bFeelWearOk && Library.ResolveSkeletal(BodyAsset) != nullptr;
	std::vector<std::string> WearLines;
	const bool bWorn = stdemo::lab_wear_body(FeelLab, bFeelWearOk, FeelWear, FeelRestText, bBodyMesh, WearLines);
	for (const std::string& Line : WearLines)
	{
		Diag.Info(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
	}
	FeelBodyAsset = bWorn ? BodyAsset : FString();
	++FeelBodyRevision;
	bFeelStaffMesh = Library.HasManifestMesh(TEXT("pk_staff_r3"));
	bFeelLokumMesh = Library.HasManifestMesh(TEXT("pk_lokum_tortoise"));
	bFeelCatMesh = Library.HasManifestMesh(TEXT("pk_saatli_cat"));
	{
		// v1.0: this country's townsperson (SourceAssets/meshes/tripo_npcs; SunturnProbeNpcs.cpp places it). The integration:
		// who stands there is the chapter's data ("townsperson", stdemo::PlayTownsperson), no longer a table of the shell.
		const stdemo::PlayTownsperson& Person = FeelLab.strip().play.townsperson;
		bFeelNpcMesh = Person.present && Library.HasManifestMesh(SunturnFiles::Utf8ToString(Person.asset));
	}
	PlaceFeelCombat(Library, Diag);   // the rework: which of the fight's meshes are imported (the others: grey stand-ins)
	bFeelLightBridgeMesh = Library.HasManifestMesh(TEXT("pk_light_bridge"));
	bFeelGearMesh = Library.HasManifestMesh(TEXT("pk_dio_gear"));
	bFeelBellMesh = Library.HasManifestMesh(TEXT("pk_dio_bell"));
	bFeelShardMesh = Library.HasManifestMesh(TEXT("pk_memory_shard"));
	bFeelSeagullMesh = Library.HasManifestMesh(TEXT("pk_ege_seagull"));
	bFeelBalloonMesh = Library.HasManifestMesh(TEXT("pk_kap_balloon"));
	bFeelSwanMesh = Library.HasManifestMesh(TEXT("pk_prg_swan"));
	bFeelBoatMesh = Library.HasManifestMesh(TEXT("pk_prg_boat"));
	Diag.Info(FString::Printf(TEXT("feel lab: 3D clock staff %s, Lokum %s, Cat %s, LightBridge %s, InteriorProps %d, LivingScenery %d"),
		bFeelStaffMesh ? TEXT("ready") : TEXT("missing"),
		bFeelLokumMesh ? TEXT("ready") : TEXT("missing"),
		bFeelCatMesh ? TEXT("ready") : TEXT("missing"),
		bFeelLightBridgeMesh ? TEXT("ready") : TEXT("missing"),
		(bFeelGearMesh ? 1 : 0) + (bFeelBellMesh ? 1 : 0) + (bFeelShardMesh ? 1 : 0),
		(bFeelSeagullMesh ? 1 : 0) + (bFeelBalloonMesh ? 1 : 0) + (bFeelSwanMesh ? 1 : 0) + (bFeelBoatMesh ? 1 : 0)));
	if (FeelCards.empty())
	{
		return;
	}
	const std::vector<stdemo::LabCard> ShownCards = stdemo::cards_not_covered(FeelCards, FeelKit, bGroundComplete);
	std::vector<bool> Present;
	for (const stdemo::LabCard& Card : ShownCards)
	{
		Present.push_back(Library.HasManifestMesh(SunturnFiles::Utf8ToString(Card.asset)));
	}
	std::vector<stdemo::LabStatic> CardStatics;
	std::vector<std::string> Skipped;
	stdemo::backdrop_frame_statics(ShownCards, &Present, CardStatics, Skipped);
	for (const std::string& Line : Skipped)
	{
		Diag.Info(FString(TEXT("feel lab: ")) + SunturnFiles::Utf8ToString(Line));
	}
	// Aerial-perspective backdrop harmonization: tint & soften painted card luminance into each country's real air
	const FLinearColor AerialCardTint =
		(FeelChapter == 1) ? FLinearColor(0.95f, 0.92f, 0.87f) :
		(FeelChapter == 2) ? FLinearColor(0.94f, 0.88f, 0.91f) :
		(FeelChapter == 3) ? FLinearColor(0.96f, 0.94f, 0.88f) :
		(FeelChapter == 4) ? FLinearColor(0.91f, 0.85f, 0.89f) :
		                     FLinearColor(0.87f, 0.94f, 0.98f);
	for (const stdemo::LabStatic& Card : CardStatics)
	{
		FSunturnPlacement Placement;
		Placement.AssetId = SunturnFiles::Utf8ToString(Card.asset);
		Placement.Xform.Pos = ToS(Card.pos);
		Placement.Xform.Scale = ToS(Card.scale);   // the rework (ruling 4): a card's scale for the wider camera, as the kit's pieces do
		Placement.bCastShadows = Card.shadows;
		Statics.Add(Placement);
		FeelCardAssets.AddUnique(Placement.AssetId);   // hidden inside a region of its own look (finding 5)
		FSunturnSlotEmission Emission;
		Emission.AssetId = Placement.AssetId;
		Emission.Slot = SunturnFiles::Utf8ToString(Card.slot);
		Emission.Color = AerialCardTint;
		Emission.Nits = Card.nits * 0.92f;
		FeelCardEmission.Add(Emission);
	}
	Diag.Info(FString::Printf(TEXT("feel lab: %d backdrop cards behind the strip, %d skipped (goal end hour %.2f)"),
		static_cast<int32>(CardStatics.size()), static_cast<int32>(Skipped.size()), double(FeelLab.goal_end_hour())));
}

bool FSunturnProbe::ConsumeChapterSwitch(FString& OutProbeStem)
{
	if (!bFeelChapterSwitchPending || FeelPendingProbeStem.IsEmpty())
	{
		return false;
	}
	OutProbeStem = FeelPendingProbeStem;
	bFeelChapterSwitchPending = false;
	FeelPendingProbeStem.Reset();
	return true;
}

bool FSunturnProbe::ConsumeQuitRequest()
{
	if (!bFeelQuitPending)
	{
		return false;
	}
	bFeelQuitPending = false;
	return true;
}

void FSunturnProbe::TriggerChapterFade(const FString& TargetStem)
{
	if (TargetStem.IsEmpty() || FeelFadeDir == 1)
	{
		return;
	}
	FeelFadeTargetStem = TargetStem;
	FeelFadeDir = 1;
	FeelUiMode = 0;
}

void FSunturnProbe::UpdateFeelLab(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out)
{
	const float Dt = FMath::Clamp(DeltaSeconds, 0.0f, 0.25f);
	FeelSoundCues.Reset();
	FeelSettingsNoticeTime = FMath::Max(0.0f, FeelSettingsNoticeTime - Dt);
	auto PushUiCue = [this](const TCHAR* Id, float Vol = 0.72f, float Pitch = 1.0f)
	{
		if (FeelSoundCues.Num() < 12)
		{
			FSunturnSoundCue C;
			C.Id = Id;
			C.Volume = Vol;
			C.Pitch = Pitch;
			FeelSoundCues.Add(C);
		}
	};

	if (Input.bToggleOverlay)
	{
		bFeelOverlay = !bFeelOverlay;
	}

	// ---- Golden cross-chapter fade curtain ----
	if (FeelFadeDir == 1)
	{
		FeelFadeAlpha = FMath::Min(1.0f, FeelFadeAlpha + Dt * 2.4f);
		if (FeelFadeAlpha >= 0.99f && !FeelFadeTargetStem.IsEmpty())
		{
			bFeelChapterSwitchPending = true;
			FeelPendingProbeStem = FeelFadeTargetStem;
			FeelFadeTargetStem.Reset();
			FeelFadeDir = -1;
		}
	}
	else if (FeelFadeDir == -1)
	{
		FeelFadeAlpha = FMath::Max(0.0f, FeelFadeAlpha - Dt * 1.65f);
		if (FeelFadeAlpha <= 0.01f)
		{
			FeelFadeAlpha = 0.0f;
			FeelFadeDir = 0;
		}
	}

	// ---- Menu / Overlay State Machine (0=Playing, 1=Title, 2=Book of Hours, 3=Pause) ----
	// a screen used this frame's keys (a menu, the talk's last line, a small memory room): the lab must not see them
	bool bScreenUsedKeys = FeelUiMode != 0;
	if (!bReplayStarted && FeelFadeDir != 1)
	{
		// Enter or a jump (Space, pad A) confirms (W is "up" only since the rework, ruling 5: a jump edge never comes with a
		// navigation edge any more; the guard stays for a pad whose A and D-pad come together). Esc, the pad's Menu or its B
		// go back.
		const bool bNavEdge = Input.bNavUpPressed || Input.bNavDownPressed;
		const bool bMenuConfirm = Input.bConfirmPressed || (Input.bJumpPressed && !bNavEdge);
		const bool bMenuBack = Input.bMenuEscapePressed || Input.bPadBackPressed;
		if (FeelUiMode == 1) // Living Studio-Ghibli Title Curtain
		{
			const int32 TitleRows = 5;   // play, book, next country, settings, quit
			if (Input.bNavUpPressed)
			{
				FeelMenuCursor = (FeelMenuCursor + TitleRows - 1) % TitleRows;
				PushUiCue(TEXT("ui_menu_move"), 0.55f, 1.0f);
			}
			else if (Input.bNavDownPressed)
			{
				FeelMenuCursor = (FeelMenuCursor + 1) % TitleRows;
				PushUiCue(TEXT("ui_menu_move"), 0.55f, 1.0f);
			}
			else if (Input.bBookPressed)
			{
				FeelUiMode = 2;
				PushUiCue(TEXT("sfx_cmn_page_turn"), 0.72f, 1.0f);
			}
			else if (Input.MenuChapterChoice >= 1 && Input.MenuChapterChoice <= 5)
			{
				PushUiCue(TEXT("ui_select"), 0.75f, 1.0f);
				if (Input.MenuChapterChoice == FeelChapter)
				{
					FeelUiMode = 0;
					FeelChapterBannerTime = 4.6f;
					RememberPlayedChapter();
				}
				else
				{
					TriggerChapterFade(ChapterProbeStem(Input.MenuChapterChoice));
				}
			}
			else if (bMenuConfirm)
			{
				PushUiCue(TEXT("ui_select"), 0.78f, 1.0f);
				if (FeelMenuCursor == 0)
				{
					// Play / Continue saved chapter
					if (SavedLastChapter >= 1 && SavedLastChapter <= 5 && SavedLastChapter != FeelChapter)
					{
						TriggerChapterFade(ChapterProbeStem(SavedLastChapter));
					}
					else
					{
						FeelUiMode = 0;
						FeelChapterBannerTime = 4.6f;
						RememberPlayedChapter();
					}
				}
				else if (FeelMenuCursor == 1)
				{
					FeelUiMode = 2; // Open Book of Hours & World Atlas
					PushUiCue(TEXT("sfx_cmn_page_turn"), 0.75f, 1.0f);
				}
				else if (FeelMenuCursor == 2)
				{
					TriggerChapterFade(ChapterProbeStem((FeelChapter % 5) + 1));
				}
				else if (FeelMenuCursor == 3)
				{
					FeelUiMode = 4;   // AYARLAR
					FeelSettingsReturnMode = 1;
					FeelSettingsCursor = 0;
					FeelSettingsResetStage = 0;
				}
				else
				{
					bFeelQuitPending = true;
				}
			}
			else if (bMenuBack)
			{
				FeelUiMode = 0;
				FeelChapterBannerTime = 4.6f;
				RememberPlayedChapter();
				PushUiCue(TEXT("ui_select"), 0.65f, 1.0f);
			}
		}
		else if (FeelUiMode == 4) // AYARLAR (settings), opened from the title or the pause menu
		{
			UpdateFeelSettingsInput(Input);
		}
		else if (FeelUiMode == 2) // Book of Hours (Saat Defteri & World Atlas)
		{
			if (Input.bBookPressed || bMenuBack)
			{
				FeelUiMode = 0;
				PushUiCue(TEXT("sfx_cmn_page_turn"), 0.70f, 0.94f);
			}
			else if (Input.MenuChapterChoice >= 1 && Input.MenuChapterChoice <= 5)
			{
				PushUiCue(TEXT("ui_select"), 0.75f, 1.0f);
				if (Input.MenuChapterChoice == FeelChapter)
				{
					FeelUiMode = 0;
				}
				else
				{
					TriggerChapterFade(ChapterProbeStem(Input.MenuChapterChoice));
				}
			}
		}
		else if (FeelUiMode == 3) // Pause Menu
		{
			const int32 PauseRows = 8;   // resume, back to the last lamp, book, next, restart, title, settings, quit
			if (Input.bNavUpPressed)
			{
				FeelMenuCursor = (FeelMenuCursor + PauseRows - 1) % PauseRows;
				PushUiCue(TEXT("ui_menu_move"), 0.55f, 1.0f);
			}
			else if (Input.bNavDownPressed)
			{
				FeelMenuCursor = (FeelMenuCursor + 1) % PauseRows;
				PushUiCue(TEXT("ui_menu_move"), 0.55f, 1.0f);
			}
			else if (bMenuBack)
			{
				FeelUiMode = 0;
				PushUiCue(TEXT("ui_back"), 0.65f, 1.0f);
			}
			else if (Input.bBookPressed)
			{
				FeelUiMode = 2;
				PushUiCue(TEXT("sfx_cmn_page_turn"), 0.72f, 1.0f);
			}
			else if (Input.MenuChapterChoice >= 1 && Input.MenuChapterChoice <= 5)
			{
				PushUiCue(TEXT("ui_select"), 0.75f, 1.0f);
				if (Input.MenuChapterChoice == FeelChapter)
				{
					FeelUiMode = 0;
				}
				else
				{
					TriggerChapterFade(ChapterProbeStem(Input.MenuChapterChoice));
				}
			}
			else if (bMenuConfirm)
			{
				PushUiCue(TEXT("ui_select"), 0.75f, 1.0f);
				if (FeelMenuCursor == 0)
				{
					FeelUiMode = 0;
				}
				else if (FeelMenuCursor == 1)
				{
					// "Son fenere don" (design 2: the lab's back to the start moved here): a combat chapter places her at the
					// last lamp she lit; elsewhere where the session began (the lab's hands). The next lab step reads it.
					FeelUiMode = 0;
					bFeelBackRequest = true;
				}
				else if (FeelMenuCursor == 2)
				{
					FeelUiMode = 2;
					PushUiCue(TEXT("sfx_cmn_page_turn"), 0.72f, 1.0f);
				}
				else if (FeelMenuCursor == 3)
				{
					TriggerChapterFade(ChapterProbeStem((FeelChapter % 5) + 1));
				}
				else if (FeelMenuCursor == 4)
				{
					FeelUiMode = 0;
					bRestartRequested = true;   // the same file again, but from its start (Load() reads it)
					TriggerChapterFade(ChapterProbeStem(FeelChapter));
				}
				else if (FeelMenuCursor == 5)
				{
					FeelUiMode = 1;
					FeelMenuCursor = 0;
				}
				else if (FeelMenuCursor == 6)
				{
					FeelUiMode = 4;   // AYARLAR
					FeelSettingsReturnMode = 3;
					FeelSettingsCursor = 0;
					FeelSettingsResetStage = 0;
				}
				else
				{
					bFeelQuitPending = true;
				}
			}
		}
		else // Playing (FeelUiMode == 0)
		{
			if (bFinaleActive)
			{
				// the Saatli morning owns the keys (UpdateFeelFinale: Esc / Enter skip ahead)
			}
			else if (IsFeelCombat() && FeelLab.play().forge_open())
			{
				// the forge's page owns the keys (FeelToLabInput hands W / S, Enter, Esc, Tab and pad B to the lab's page)
			}
			else if (UpdateFeelNpcTalk(Input))
			{
				// the townsperson's talk used this frame's keys (E / Enter / Space next line, Esc closes)
				bScreenUsedKeys = true;
			}
			else if (Input.bMenuEscapePressed)
			{
				FeelUiMode = 3;
				FeelMenuCursor = 0;
				PushUiCue(TEXT("ui_back"), 0.65f, 1.05f);
			}
			else if (Input.bBookPressed && IsFeelForgeHere())
			{
				bFeelForgeRequest = true;   // design 2: Tab at a lit lamp or the townsperson opens the forge's page
			}
			else if (Input.bBookPressed)
			{
				FeelUiMode = 2;
				PushUiCue(TEXT("sfx_cmn_page_turn"), 0.75f, 1.0f);
			}
			else if (Input.bSwitchChapter)
			{
				PushUiCue(TEXT("ui_select"), 0.68f, 1.0f);
				bFinalePending = IsFinaleGate();   // v1.0: chapter V done with all five: the morning in Saatli
				TriggerChapterFade(ChapterProbeStem((FeelChapter % 5) + 1));
			}
		}
	}

	// The player's language for the lab's own words (the lamp hint pill); after the menus, so a change made on the
	// AYARLAR screen this frame shows on this frame. Presentation only: no step, digest or record reads it.
	FeelLab.set_language(SunturnLoc::GetLanguage());

	// v1.0: the townsperson's talk and the Saatli morning hold the lab like a menu does
	const bool bGameplayPaused = (FeelUiMode != 0) || (FeelFadeDir == 1) || bNpcTalkOpen || bFinaleActive;
	// Ruling 23: every screen stops the fight (the title, the book, the pause and settings screens, the townsperson's talk,
	// the finale, a small memory room and the chapter's fade; the forge's page holds it by itself and her light going out
	// is the fight's own curtain). The lab records it as M on each step of the frame; a replay carries its own.
	FeelLab.set_screen(!bReplayStarted && (bGameplayPaused || FeelDepthLayer == 1));
	const bool bCombat = IsFeelCombat();
	if (bGameplayPaused)
	{
		// Keep the world alive and breathing gently behind Title / Book / Pause (idle input only)
		const FSunturnInput Idle;
		UpdateFeelSeams(Dt);   // first: it switches the warm column off before the lab steps
		FeelLab.update(Dt, FeelToLabInput(Idle, 0.0f, bCombat, false, false, false), FeelToLabKeys(Idle));
		TimeSeconds += Dt;
		UpdateFeelLokum(Dt, Idle);
		UpdateFeelDioramas(Dt, Idle);
		UpdateFeelNpc(Dt);
		UpdateFeelFinale(Dt, Input);
		DrawFeelLab(Out);
		Out.Rumble.Low = 0.0f;
		Out.Rumble.High = 0.0f;
		return;
	}

	// Update Living Diorama parting, Golden Light-Bridges, and Z-Depth Sanctuary stepping!
	// (a frame that began inside a small memory room used its keys there: E or S leaves the room, never the street's E)
	bScreenUsedKeys = bScreenUsedKeys || FeelDepthLayer == 1;
	UpdateFeelDioramas(Dt, Input);
	UpdateFeelSeams(Dt);   // v1.0: before the lab steps (Kapadokya's warm column is set here)
	UpdateFeelNpc(Dt);

	const float StickX = FeelStick.shape(Input.LabStickX, Input.LabStickY, Dt);
	const bool bForgeOpen = bCombat && FeelLab.play().forge_open();
	if (FeelDepthLayer == 1)
	{
		// While exploring inside a parted 3D background house, hold front-plane physics safely idle!
		const FSunturnInput Idle;
		FeelLab.update(Dt, FeelToLabInput(Idle, 0.0f, bCombat, false, false, false), FeelToLabKeys(Idle));
	}
	else
	{
		FSunturnInput LabKeysIn = Input;
		if (bScreenUsedKeys)
		{
			// the keys that closed a screen this frame are not the play's (one E, one meaning)
			LabKeysIn.bDioramaPressed = false;
			LabKeysIn.bConfirmPressed = false;
			LabKeysIn.bJumpPressed = false;
			LabKeysIn.bMenuEscapePressed = false;
			LabKeysIn.bPadBackPressed = false;
		}
		FeelLab.update(Dt, FeelToLabInput(LabKeysIn, StickX, bCombat, bForgeOpen, bFeelBackRequest, bFeelForgeRequest), FeelToLabKeys(LabKeysIn));
		bFeelBackRequest = false;
		bFeelForgeRequest = false;
	}
	UpdateFeelCombat(true);   // the rework: the fight's sounds, E's talk and room, the bell, a found charm, the gear's save
	TimeSeconds += Dt;
	ChapterPlayTimer += Dt;
	FeelChapterBannerTime = FMath::Max(0.0f, FeelChapterBannerTime - Dt);

	// Track chapter completion & save progress permanently to Saved/SunturnProgress.json (5 countries)!
	// (ruling 16: a combat chapter ends at its tower lamp after its keeper; the others when every lamp burns)
	if (!bReplayStarted && !bChapterCompletedThisRun && IsFeelChapterDone())
	{
		bChapterCompletedThisRun = true;
		const int32 ChIdx = FMath::Clamp(FeelChapter - 1, 0, 4);
		CompletedChaptersMask |= (1u << uint32(ChIdx));
		if (BestChapterSeconds[ChIdx] <= 0.1f || ChapterPlayTimer < BestChapterSeconds[ChIdx])
		{
			BestChapterSeconds[ChIdx] = ChapterPlayTimer;
		}
		SaveFeelProgress();
	}

	// Progressive walk illumination: advancing forward (+X) illuminates the lane and exposure;
	// retreating backward (-X) dims smoothly back into moody shadow.
	{
		const float MinX = FeelLab.strip().camera_x_lo;
		const float MaxX = FMath::Max(MinX + 20.0f, FeelLab.strip().camera_x_hi);
		const float RawProg = FMath::Clamp((FeelLab.body().pos.x - MinX) / (MaxX - MinX), 0.0f, 1.0f);
		FeelWalkProgress = FMath::FInterpTo(FeelWalkProgress, RawProg, Dt, 2.2f);
		const float Vx = FeelLab.body().vel.x;
		const float TargetDir = (Vx > 0.35f) ? 1.0f : ((Vx < -0.35f) ? 0.10f : FMath::Lerp(0.32f, 0.88f, RawProg));
		FeelWalkDirLight = FMath::FInterpTo(FeelWalkDirLight, TargetDir, Dt, 1.9f);
	}

	// Automatic East Chapter Portal transition across ALL 4 countries (I -> II -> III -> IV -> I)!
	// The gate is the strip's (stdemo::play_gate_point: lab.strip.gate, else the rightmost low safe floor; the old x < 160 m
	// limit is gone): she reaches it within 1.35 m in x and 2.5 m in height.
	st::Vec2 GatePoint;
	if (!bReplayStarted && !bFeelPortalTriggered && IsFeelChapterDone() && !FeelNextProbeStem.IsEmpty() && FeelLab.gate_point(GatePoint))
	{
		if (FeelLab.body().pos.x >= GatePoint.x - 1.35f && FMath::Abs(FeelLab.body().pos.y - GatePoint.y) < 2.5f)
		{
			bFeelPortalTriggered = true;
			bFinalePending = IsFinaleGate();   // v1.0: chapter V's gate with all five done leads to the Saatli morning
			TriggerChapterFade(FeelNextProbeStem);
		}
	}

	LogFeelLab();
	UpdateFeelLokum(Dt, Input);
	UpdateFeelStoryAndAmbience(Dt);
	DrawFeelLab(Out);
	// Two motor levels this frame: the rumble test page's while it is open (phase 0), otherwise the
	// feedback mixer's (phase B: st::feedback_take_frame, ACTION 6.1). The shell decides nothing about them.
	Out.Rumble.Low = FeelLab.rumble().low;
	Out.Rumble.High = FeelLab.rumble().high;
	if (bFeelRecording && TimeSeconds >= FeelNextSaveAt)
	{
		FeelNextSaveAt = TimeSeconds + 10.0f;
		SaveFeelSession();
	}
}

void FSunturnProbe::LogFeelLab()
{
	auto AddCue = [this](const TCHAR* Id, float Volume, float Pitch)
	{
		if (FeelSoundCues.Num() < 12)
		{
			FSunturnSoundCue Cue;
			Cue.Id = Id;
			Cue.Volume = Volume;
			Cue.Pitch = Pitch;
			FeelSoundCues.Add(Cue);
		}
	};

	// Ruling 32: only sounds the audio catalogue keeps (docs/audio/TRIAGE.md). Retired and unwired here: every footstep
	// (a child's boots), the hop and the landing, the bronze street bells and the small bells' chain of notes, the glass and
	// incense chimes, the lens swells, the reward chime. A struck bell is Lokum's small bell an octave down until the theme's
	// bells come; what is missing is listed in docs/quality/GAP_PLAN.md.
	static const TCHAR* StruckBells[3] = {
		TEXT("tun_bell_lokum_4"),
		TEXT("tun_bell_lokum_5"),
		TEXT("tun_bell_lokum_6")
	};

	for (int32 Index = 0; Index < FeelLab.event_count(); ++Index)
	{
		const stdemo::LabEvent& Ev = FeelLab.event_at(Index);
		switch (Ev.e.kind)
		{
		case st::BodyEventKind::Footstep:
			++FeelStepCycle;
			continue;   // no footstep sound until her own foley exists (GAP_PLAN); and no log line for every step
		case st::BodyEventKind::TookOff:
		{
			const st::TakeoffKind Tk = static_cast<st::TakeoffKind>(Ev.e.detail);
			if (Tk == st::TakeoffKind::DoubleJump)
			{
				AddCue(TEXT("tun_wind_gust_1"), 0.88f, 1.28f);
			}
			else if (Tk == st::TakeoffKind::Jump || Tk == st::TakeoffKind::CoyoteJump)
			{
				AddCue(TEXT("tun_wind_gust_2"), 0.30f, 1.28f);
			}
			break;
		}
		case st::BodyEventKind::Landed:
		{
			const st::LandingClass Lc = static_cast<st::LandingClass>(Ev.e.detail);
			if (Lc == st::LandingClass::Roll)
			{
				AddCue(TEXT("tun_wind_gust_2"), 0.42f, 1.22f);
			}
			break;
		}
		case st::BodyEventKind::VoidCut:
			AddCue(TEXT("tun_wind_gust_3"), 0.85f, 0.70f);
			break;
		default:
			break;
		}
		UE_LOG(LogSunturn, Log, TEXT("lab %.2fs: %s"), double(Ev.step) / 120.0, *SunturnFiles::Utf8ToString(stdemo::lab_event_text(Ev)));
	}
	// Phase B: every strike event -> real tactile SFX (gas lamps, bronze bells, clockwork latches, wind swooshes)
	for (int32 Index = 0; Index < FeelLab.strike_event_count(); ++Index)
	{
		const stdemo::LabStrikeEvent& Ev = FeelLab.strike_event_at(Index);
		UE_LOG(LogSunturn, Log, TEXT("lab %.2fs: %s"), double(Ev.step) / 120.0,
			*SunturnFiles::Utf8ToString(stdemo::lab_strike_event_text(Ev, FeelLab.world())));
		switch (Ev.e.kind)
		{
		case st::StrikeEventKind::Contact:
			switch (Ev.e.contact)
			{
			case st::StrikeContact::FlameGives:
			{
				// the flame catches (the held gas-lamp ignite's catalogue replacement, TRIAGE 5); a longer breath lights it
				// a little higher
				const float Rise = 0.04f * float(FMath::Clamp(static_cast<int32>(FeelLab.breath().links), 0, 7));
				AddCue(TEXT("sfx_cmn_candle_catch"), 0.88f, 1.0f + Rise);
				// Trigger rising celebratory jewel spark fountain at the newly kindled lamp!
				FeelSparkBurstTime = 1.45f;
				FeelSparkBurstPos = FSunturnVecS(Ev.e.at.x, Ev.e.at.y, FeelLab.strip().collision.plane_z + stdemo::zone2_z - 0.08f);
				FeelSparkBurstColor = HourBandLinearColor(Ev.e.hour_min >= 0 ? Ev.e.hour_min : FeelLab.strike().pole.hour_min);
				break;
			}
			case st::StrikeContact::PoleTakesCopy:
			case st::StrikeContact::PoleTakesFromYounger:
				AddCue(TEXT("sfx_cmn_match_strike"), 0.75f, 1.02f);
				AddCue(TEXT("sfx_cmn_candle_catch"), 0.84f, 1.04f);
				break;
			case st::StrikeContact::Bell:
				AddCue(StruckBells[FeelBellCycle % 3], 0.95f, 0.55f);
				++FeelBellCycle;
				OnFeelBellRung(Ev.e.at.x, Ev.e.at.y);   // v1.0: Kyoto's echo
				break;
			case st::StrikeContact::Iron:
				AddCue(TEXT("sfx_cmn_gate_latch"), 0.70f, 1.10f);
				break;
			case st::StrikeContact::DryTock:
				AddCue(TEXT("tun_clock_tock"), 0.72f, 1.05f);
				break;
			case st::StrikeContact::Refused:
				AddCue(TEXT("ui_not_yet"), 0.90f, 0.96f);
				AddCue(TEXT("tun_clock_tock"), 0.75f, 0.82f);
				break;
			default:
				break;
			}
			break;
		case st::StrikeEventKind::Refuse:
			AddCue(TEXT("ui_not_yet"), 0.90f, 0.96f);
			AddCue(TEXT("tun_clock_tock"), 0.75f, 0.82f);
			break;
		case st::StrikeEventKind::Whiff:
			AddCue(TEXT("tun_wind_gust_2"), 0.48f, 1.50f);
			break;
		case st::StrikeEventKind::PlantLatch:
			AddCue(TEXT("sfx_prg_gear_click"), 0.68f, 1.0f);
			break;
		case st::StrikeEventKind::PlantResolve:
			AddCue(TEXT("sfx_cmn_lever"), 0.78f, Ev.e.perfect ? 1.18f : 1.08f);
			break;
		case st::StrikeEventKind::VaultPlant:
			AddCue(TEXT("sfx_prg_clockwork_ratchet"), 0.75f, 1.05f);
			break;
		case st::StrikeEventKind::VaultRelease:
			AddCue(TEXT("tun_wind_gust_1"), 0.75f, Ev.e.perfect ? 1.40f : 1.30f);
			break;
		case st::StrikeEventKind::Cap:
			AddCue(TEXT("sfx_kzy_shutter_clack"), 0.75f, 1.02f);
			break;
		case st::StrikeEventKind::PutOut:
			AddCue(TEXT("tun_wind_gust_2"), 0.55f, 0.60f);
			break;
		case st::StrikeEventKind::CheckSwing:
			AddCue(TEXT("sfx_cmn_pigeon_flurry"), 0.82f, 1.0f);
			break;
		default:
			break;
		}
	}
	if (const stdemo::LabGoalEvent* GoalEv = FeelLab.goal_event())
	{
		if (GoalEv->done)
		{
			AddCue(TEXT("tun_clock_tock"), 0.90f, 0.80f);
			AddCue(TEXT("tun_wind_gust_4"), 0.60f, 1.0f);
		}
	}
	for (int32 Index = 0; Index < FeelLab.cue_count(); ++Index)
	{
		UE_LOG(LogSunturn, Log, TEXT("lab feedback: %s"), *SunturnFiles::Utf8ToString(stdemo::lab_cue_text(FeelLab.cue_at(Index), FeelLab.world())));
	}
	if (FeelLab.page_item_changed())
	{
		UE_LOG(LogSunturn, Log, TEXT("rumble page: %s"), *SunturnFiles::Utf8ToString(FeelLab.page().playing_name()));
	}
	// What the pad really received: a pulse lasts whole frames (round 0 reads these "delivered" lines).
	const stdemo::RumbleMotor Motors[2] = {stdemo::RumbleMotor::Low, stdemo::RumbleMotor::High};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (FeelLab.page().pulse_ended(Motors[Index]))
		{
			const stdemo::RumbleDelivered& Pulse = FeelLab.page().last_delivered(Motors[Index]);
			UE_LOG(LogSunturn, Log, TEXT("rumble page: delivered %s %.1f ms (%d frames) at %.0f fps, item %d"),
				Index == 0 ? TEXT("low") : TEXT("high"), double(Pulse.us) / 1000.0, static_cast<int32>(Pulse.frames),
				Pulse.us > 0 ? double(Pulse.frames) * 1000000.0 / double(Pulse.us) : 0.0,
				static_cast<int32>(FeelLab.page().current_item() + 1));
		}
	}
	if (FeelLab.camera_switched())
	{
		UE_LOG(LogSunturn, Log, TEXT("lab: camera %.0f m"), double(FeelLab.camera().distance));
	}
}

void FSunturnProbe::SaveFeelSession()
{
	if (!bFeelRecording || bReplayRequested || FeelSessionPath.IsEmpty() || FeelSavedSteps == FeelSession.step_count())
	{
		return;   // (a replay run writes nothing of the owner's: the repair after the integration's review)
	}
	const std::string Text = FeelSession.text(stdemo::lab_digest(FeelLab));
	if (FFileHelper::SaveStringToFile(SunturnFiles::Utf8ToString(Text), *FeelSessionPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		FeelSavedSteps = FeelSession.step_count();
	}
	else
	{
		UE_LOG(LogSunturn, Warning, TEXT("feel lab: could not write the session record %s"), *FeelSessionPath);
		bFeelRecording = false;
	}
}

void FSunturnProbe::RefuseBody(FSunturnDiagnostics& Diag)
{
	if (FeelBodyAsset.IsEmpty())
	{
		return;
	}
	std::string Unused;
	FeelLab.set_body(nullptr, Unused);   // as lab_wear_body does when her mesh is missing: no body, pass O's measures
	Diag.Warn(FString::Printf(TEXT("feel lab: body: %s not posable, the capsule figure (pass O's measures)"), *FeelBodyAsset));
	FeelBodyAsset = FString();
	++FeelBodyRevision;
}

void FSunturnProbe::DrawFeelLab(FSunturnFrame& Out)
{
	// ---- sky (the probe's own day table at the file's start hour; pass J-2: slid to dusk when every lamp burns;
	// v1.0: the Saatli morning slides from before dawn to sunrise instead) ----
	SunturnProbeSky::Evaluate(bFinaleActive ? FeelFinaleSkyHour() : FeelLab.goal_sky_hour(Hour), Out.Sky, Lamp, Daylight);
	// Pass K2: probe_feel.json "look" over the hour (fog, grade, the moon light as the play plane's key);
	// absent fields keep the hour's values. Field assignments only: the rig applies them as before.
	if (bFeelBackdrop && FeelLook.any())
	{
		stdemo::LabSkyFields Look = SkyFieldsOf(Out.Sky);
		stdemo::apply_lab_look(FeelLook, Look);
		SetSkyFields(Look, Out.Sky);
	}
	// Progressive walk exposure & sky light modulation: moving east illuminates the street; retreating dims it back.
	{
		const float WalkBright = 0.62f * FeelWalkProgress + 0.38f * FeelWalkDirLight;
		Out.Sky.ExposureBiasEv += FMath::Lerp(-0.22f, +0.30f, WalkBright);
		Out.Sky.SkyLightIntensity *= FMath::Lerp(0.84f, 1.22f, WalkBright);
	}
	// Distance-gated aerial perspective fog: starts cleanly behind the 3D Tripo hero buildings (z=4.6m)
	// so Lale and the foreground stay crisp while painted backdrops (z=17.8m+) breathe through real atmospheric air!
	{
		const float CamDistToPlane = FMath::Max(8.0f, -FeelLab.camera().pos.z);
		Out.Sky.FogStartM = CamDistToPlane + 7.0f;
		const float MinAerialFog = (FeelChapter == 3) ? 0.0042f : 0.0085f;
		Out.Sky.FogDensity = FMath::Max(Out.Sky.FogDensity, MinAerialFog);
		Out.Sky.FogHeightFalloff = FMath::Min(Out.Sky.FogHeightFalloff, 0.14f);
	}
	// ---- the region's own look (the repair after the integration's review, finding 5; design 10: the memory dungeon's
	// dark gold, region_looks.json): drawn over the street's sky as computed above, eased by the lab over 0.6 s at the door
	// (no sun, no sky, no moon key, a warm dark haze and grade: her own light and the lamps' carry the scene); the street's
	// backdrop cards hidden while she is inside (the camera cuts at the door) ----
	const stdemo::LabLook* RegionLook = stdemo::find_region_look(FeelRegionLooks, FeelLab.region_look());
	const float RegionWeight = (RegionLook != nullptr) ? FeelLab.region_look_weight() : 0.0f;
	if (RegionWeight > 0.0f)
	{
		const stdemo::LabSkyFields Street = SkyFieldsOf(Out.Sky);
		stdemo::LabSkyFields Own = Street;
		stdemo::apply_lab_look(*RegionLook, Own);
		SetSkyFields(stdemo::blend_lab_sky(Street, Own, RegionWeight), Out.Sky);
	}
	if (RegionLook != nullptr && FeelLab.region_look_on() && RegionLook->has_cards && !RegionLook->cards)
	{
		// copied at the door, not every frame: the list is the chapter's own, changed only with the chapter (left from the street)
		if (Out.HiddenStaticAssets.Num() != FeelCardAssets.Num())
		{
			Out.HiddenStaticAssets = FeelCardAssets;
		}
	}
	else
	{
		Out.HiddenStaticAssets.Reset();
	}

	// ---- camera (Multi-Plane Studio-Ghibli Lens DOF + smooth dolly into parted Zaman Dikisi memory rooms!) ----
	const stdemo::LabCameraView& Cam = FeelLab.camera();
	Out.Camera.Pos = ToS(Cam.pos);
	Out.Camera.Target = ToS(Cam.target);
	Out.Camera.FovVDeg = Cam.fov_v;
	if (FeelDepthZ > 0.02f && FeelDepthDioramaIdx >= 0 && FeelDepthDioramaIdx < FeelDioramas.Num())
	{
		const FSunturnDioramaSlot& Dio = FeelDioramas[FeelDepthDioramaIdx];
		const float Alpha = FMath::Clamp(FeelDepthZ / 4.45f, 0.0f, 1.0f);
		const float Smooth = Alpha * Alpha * (3.0f - 2.0f * Alpha);
		Out.Camera.Pos.X = FMath::Lerp(Out.Camera.Pos.X, Dio.X, Smooth * 0.85f);
		Out.Camera.Pos.Y = FMath::Lerp(Out.Camera.Pos.Y, Dio.Y + 2.35f, Smooth * 0.85f);
		Out.Camera.Pos.Z = FMath::Lerp(Out.Camera.Pos.Z, Out.Camera.Pos.Z + 4.2f, Smooth);
		Out.Camera.Target.X = FMath::Lerp(Out.Camera.Target.X, FMath::Lerp(Dio.X, FeelDepthRoomX, 0.45f), Smooth * 0.85f);
		Out.Camera.Target.Y = FMath::Lerp(Out.Camera.Target.Y, Dio.Y + 2.15f, Smooth * 0.85f);
		Out.Camera.Target.Z = FMath::Lerp(Out.Camera.Target.Z, Dio.Z + 0.6f, Smooth);
		Out.Camera.FocusDistanceM = FMath::Max(4.0f, Out.Camera.Target.Z - Out.Camera.Pos.Z);
		Out.Camera.ApertureFstop = FMath::Lerp(0.85f, 1.35f, Smooth);
		Out.Camera.SensorWidthMm = FMath::Lerp(128.0f, 92.0f, Smooth);
	}
	else
	{
		const float CamDist = FMath::Max(8.0f, Out.Camera.Target.Z - Out.Camera.Pos.Z);
		Out.Camera.FocusDistanceM = CamDist + 0.90f;   // Lale (z=0) & Tripo facades (z=3.8) both crisp!
		Out.Camera.ApertureFstop = 0.85f;
		Out.Camera.SensorWidthMm = FMath::Clamp(CamDist * 8.4f, 108.0f, 140.0f);   // Lush painterly bokeh on z=17.8m cards
	}

	// ---- the strip: statics (probe_feel.json "statics") only when they changed ----
	if (AppliedStaticRevision != StaticRevision)
	{
		Out.Statics = Statics;
		Out.StaticEmission = FeelCardEmission;   // pass K: the cards' emit_card strengths
		Out.StaticRevision = StaticRevision;
		AppliedStaticRevision = StaticRevision;
	}

	// ---- the mannequin: Tier 0 blocked poses and the coat tail, as engine shapes ----
	// (body stage 2: when her 3D body AND 3D clock staff are active, skip all primitive capsule/stick parts!)
	FeelLab.world_view(FeelWorld);
	const bool bBodyShown = FeelWorld.body.count > 0 && !FeelBodyAsset.IsEmpty();
	const bool bStaffShown = bBodyShown && bFeelStaffMesh && FeelWorld.body.staff_shown;
	Out.Dynamics.Reset();
	const stdemo::LabPose& Pose = FeelLab.pose();
	if (!bStaffShown)
	{
		for (int32 Index = 0; Index < Pose.count && Index < stdemo::lab_max_parts; ++Index)
		{
			const stdemo::LabPart& Part = Pose.parts[std::size_t(Index)];
			if (bBodyShown && !stdemo::lab_part_drawn_with_body(Part))
			{
				continue;
			}
			FSunturnDynamicState State;
			State.Id = 100 + Part.id;
			State.AssetId = FeelShapeAsset(Part.shape);
			const FString* Tint = FeelLooks.Find(FString(FeelTintKey(Part.tint)));
			State.TintHex = (Tint != nullptr) ? *Tint : FString(TEXT("#F4F0E9"));
			State.bCastShadows = true;
			State.Xform.Pos = ToS(Part.base);
			State.Xform.Scale = FSunturnVecS(Part.size.x, Part.size.y, Part.size.z);
			State.Xform.Rot = MakeRotation(0.0f, 0.0f, Part.roll_deg);
			Out.Dynamics.Add(State);
		}
	}
	Out.Lights.Reset();
	// Country-specific ambient soundscapes (I Saatli, II Kapadokya, III Kyoto, IV Prag) + live staff lantern flame loop.
	Out.Ambience.Reset();
	auto AddBed = [&Out](const TCHAR* SoundId, float Gain)
	{
		FSunturnAmbience Bed;
		Bed.SoundId = SoundId;
		Bed.Gain = Gain;
		Out.Ambience.Add(Bed);
	};
	// Ruling 32: only beds the audio catalogue keeps (docs/audio/TRIAGE.md: every journey place and the storybook beds are
	// retired; the held dawn chorus gives way to the town's hush, the held evening city to nothing). One bed for every
	// country until each has its own (docs/quality/GAP_PLAN.md). The street's beds fade out with the street's look inside
	// a region of its own (a memory dungeon; the repair after the integration's review): its own bed is a gap of GAP_PLAN.
	const float StreetBeds = 1.0f - RegionWeight;
	AddBed(TEXT("amb_pro_town_hush"), (FeelChapter == 1 ? 0.24f : 0.20f) * StreetBeds);
	if (FeelChapter == 1)
	{
		AddBed(TEXT("amb_pro_crickets"), 0.14f * StreetBeds);
	}
	else if (FeelChapter == 3)
	{
		AddBed(TEXT("loop_cmn_stream"), 0.10f * StreetBeds);
	}
	else if (FeelChapter == 4)
	{
		AddBed(TEXT("loop_cmn_fountain"), 0.08f * StreetBeds);
	}
	AddBed(TEXT("loop_cmn_lantern_flame"), FeelLab.strike().pole.lit ? 0.18f : 0.0f);
	DemoGlows.Reset();

	// ---- phase B: zone 2's moving parts (lanterns, the bell, the signs swing; the pigeon), its light
	// (flames in their hour's colour, the glints of A9.3, the 2-frame flash of 6.5) and the lamps' lights;
	// the same shapes, glow quads and point lights the garden already draws (FeelWorld: filled above) ----
	for (int32 Index = 0; Index < FeelWorld.part_count && Index < stdemo::lab_max_world_parts; ++Index)
	{
		const stdemo::LabPart& Part = FeelWorld.parts[std::size_t(Index)];
		FSunturnDynamicState State;
		State.Id = 300 + Part.id;
		if (Part.kit >= 0)
		{
			// Stage 2: a generated piece (the lab draws it only when the manifest lists its mesh): its own lit
			// material (no tint), unit scale, its origin (a hanging part's pivot, a post's foot) at base, turned by roll.
			if (static_cast<std::size_t>(Part.kit) >= FeelKit.pieces.size())
			{
				continue;
			}
			State.AssetId = SunturnFiles::Utf8ToString(FeelKit.pieces[std::size_t(Part.kit)].asset);
			State.TintHex = FString();
			State.bCastShadows = true;
			State.Xform.Pos = ToS(Part.base);
			State.Xform.Scale = FSunturnVecS(1.0f, 1.0f, 1.0f);
			State.Xform.Rot = MakeRotation(0.0f, 0.0f, Part.roll_deg);
			Out.Dynamics.Add(State);
			continue;
		}
		State.AssetId = FeelShapeAsset(Part.shape);
		const FString* Tint = FeelLooks.Find(FString(FeelTintKey(Part.tint)));
		State.TintHex = (Tint != nullptr) ? *Tint : FString(TEXT("#ECE7DD"));
		State.bCastShadows = true;
		State.Xform.Pos = ToS(Part.base);
		State.Xform.Scale = FSunturnVecS(Part.size.x, Part.size.y, Part.size.z);
		State.Xform.Rot = MakeRotation(0.0f, 0.0f, Part.roll_deg);
		Out.Dynamics.Add(State);
	}
	int32 PoleGlowIdx = 0;
	for (int32 Index = 0; Index < FeelWorld.glow_count && Index < stdemo::lab_max_glows; ++Index)
	{
		const stdemo::LabGlow& G = FeelWorld.glows[std::size_t(Index)];
		FSunturnGlowState Glow;
		Glow.Id = (G.kind == stdemo::LabGlowKind::PoleFlame) ? (690 + PoleGlowIdx++) : (600 + G.id);
		Glow.Pos = ToS(G.pos);
		Glow.SizeX = G.size;
		Glow.SizeY = G.height > 0.0f ? G.height : G.size;   // pass O: a line of light on the lane (the director's one line)
		Glow.Color = FLinearColor(G.r, G.g, G.b);
		Glow.Intensity = G.intensity;
		Glow.AngleDeg = G.angle_deg;   // stage 2: a spark's streak (0: the square of before)
		DemoGlows.Add(Glow);
	}
	for (int32 Index = 0; Index < FeelWorld.light_count && Index < stdemo::lab_max_lights; ++Index)
	{
		const stdemo::LabLight& L = FeelWorld.lights[std::size_t(Index)];
		FSunturnLightState Light;
		Light.Id = (L.radius < 1.5f) ? 5185 : (5100 + L.id);
		Light.Pos = ToS(L.pos);
		Light.Color = FLinearColor(L.r, L.g, L.b);
		Light.IntensityCd = L.candela;
		Light.RadiusM = L.radius;
		Light.SourceRadiusM = 0.02f;
		Light.bShadows = false;
		Out.Lights.Add(Light);
	}
	// Dedicated soft front/rim key light following Lale so her teal coat, face, and brass pauldrons gleam naturally in dusk.
	// The rework draws her at her picture scale (SunturnBody::PictureScale, 0.78): the lights that follow her are lowered
	// with her, measured from her feet (the lab's figure may still stand at her full size): the key 0.55 m above her
	// pelvis (0.86 m at her full size), 0.35 ahead and 1.40 toward the camera, all x the scale; the path light's height.
	const float HerScale = SunturnBody::PictureScale();
	if (bBodyShown)
	{
		FSunturnLightState HeroLight;
		HeroLight.Id = 5190;
		const float FaceSign = FeelLab.body().facing < 0 ? -1.0f : 1.0f;
		HeroLight.Pos = FSunturnVecS(
			FeelWorld.body.pelvis.x + FaceSign * 0.35f * HerScale,
			FeelLab.body().pos.y + (0.86f + 0.55f) * HerScale,
			FeelWorld.body.pelvis.z - 1.40f * HerScale);
		HeroLight.Color = FLinearColor(0.98f, 0.92f, 0.84f);
		HeroLight.IntensityCd = 3.2f;
		HeroLight.RadiusM = 3.6f;
		HeroLight.SourceRadiusM = 0.30f;
		HeroLight.bShadows = false;
		HeroLight.VolumetricScattering = 0.0f;
		Out.Lights.Add(HeroLight);

		// Living pathway companion light: expands warmly ahead when advancing (+X), dims into calm shadow when retreating (-X).
		FSunturnLightState PathLight;
		PathLight.Id = 5192;
		PathLight.Pos = FSunturnVecS(
			FeelLab.body().pos.x + FaceSign * 1.45f,
			FeelLab.body().pos.y + 1.15f * HerScale,
			FeelLab.strip().collision.plane_z - 1.15f);
		PathLight.Color = (FeelChapter == 2)
			? FLinearColor(1.00f, 0.78f, 0.60f)
			: (FeelChapter == 3)
				? FLinearColor(0.86f, 1.00f, 0.72f)
				: (FeelChapter == 4)
					? FLinearColor(1.00f, 0.80f, 0.86f)
					: (FeelChapter == 5)
						? FLinearColor(0.56f, 1.00f, 0.92f)
						: FLinearColor(1.00f, 0.86f, 0.58f);
		if (FeelLab.strike().pole.lit)
		{
			PathLight.Color = FMath::Lerp(PathLight.Color, HourBandLinearColor(FeelLab.strike().pole.hour_min), 0.45f);
		}
		PathLight.IntensityCd = FMath::Lerp(1.0f, 7.2f, FeelWalkDirLight);
		PathLight.RadiusM = FMath::Lerp(3.5f, 7.2f, FeelWalkDirLight);
		PathLight.SourceRadiusM = 0.45f;
		PathLight.bShadows = false;
		PathLight.VolumetricScattering = 0.20f;
		Out.Lights.Add(PathLight);
	}
	DrawFeelLokumAndFx(Out);
	DrawFeelCombat(Out);   // the rework: a combat chapter's fight (parts, glows, lights; SunturnProbeCombat.cpp)
	DrawFeelDioramasAndScenery(Out);
	DrawFeelNpc(Out);      // v1.0: the townsperson
	DrawFeelSeams(Out);    // v1.0: each country's Time Seam moment (also sets up the lab's mote groups)
	DrawFeelFinale(Out);   // v1.0: the Saatli morning

	// ---- body stage 2: her pose for the director's SunturnBody (with smooth Z-depth stepping into parted houses!) ----
	Out.Body.bShown = bBodyShown;
	Out.Body.bStaffShown = bStaffShown;
	Out.Body.bStaffLeftHand = FeelWorld.body.staff_left_hand;
	Out.Body.bStaffRightHand = FeelWorld.body.staff_right_hand;
	Out.Body.StaffAssetId = bStaffShown ? FString(TEXT("pk_staff_r3")) : FString();
	Out.Body.StaffDir = ToS(FeelWorld.body.staff_dir);
	{
		const st::BodyMotion& BM = FeelLab.body();
		const st::StrikeState& ST = FeelLab.strike();
		const float DepthAlpha = FMath::Clamp(FeelDepthZ / 4.45f, 0.0f, 1.0f);
		float BodyX = BM.pos.x;
		float BodyY = BM.pos.y;
		if (DepthAlpha > 0.01f && FeelDepthDioramaIdx >= 0 && FeelDepthDioramaIdx < FeelDioramas.Num())
		{
			const FSunturnDioramaSlot& Dio = FeelDioramas[FeelDepthDioramaIdx];
			BodyX = FMath::Lerp(BM.pos.x, FeelDepthRoomX, DepthAlpha);
			BodyY = FMath::Lerp(BM.pos.y, Dio.Y + 0.28f, DepthAlpha);
		}
		Out.Body.FeetPos = FSunturnVecS(BodyX, BodyY, FeelLab.strip().collision.plane_z + FeelDepthZ);
		Out.Body.SpeedX = (FeelDepthLayer == 1) ? FMath::Abs(FeelDepthRoomVelX) : FMath::Abs(BM.vel.x);
		Out.Body.VelY = (FeelDepthLayer == 1) ? 0.0f : BM.vel.y;
		Out.Body.RunSpeed = FMath::Max(1.0f, FeelLab.tuning().p.run_speed);
		Out.Body.Facing = (FeelDepthLayer == 1) ? FeelDepthRoomFacing : ((BM.facing < 0) ? -1 : 1);
		Out.Body.bGrounded = (FeelDepthLayer == 1) ? true : (BM.phase == st::BodyPhase::Grounded);
		Out.Body.bMantling = (FeelDepthLayer == 1) ? false : (BM.phase == st::BodyPhase::Mantle);
		Out.Body.bRolling = (FeelDepthLayer == 1) ? false : (BM.phase == st::BodyPhase::Roll);
		Out.Body.bVoidFalling = (FeelDepthLayer == 1) ? false : (BM.phase == st::BodyPhase::VoidCut);
		Out.Body.DoubleJumpSteps = (FeelDepthLayer == 1) ? 0 : BM.double_jump_steps;
		Out.Body.bLandingRecovery = (FeelDepthLayer == 1) ? false : (BM.recovery_left > 0);
		Out.Body.bHardLanding = (FeelDepthLayer == 1) ? false : (BM.recovery_class != st::LandingClass::Light);
		Out.Body.bStriking = (ST.phase == st::StrikePhase::Sweep);
		Out.Body.StrikeStep = ST.phase_steps;
		Out.Body.bPlantOrVault = (FeelDepthLayer == 1) ? false : (ST.phase == st::StrikePhase::Plant || ST.phase == st::StrikePhase::Vault);
		// Keep Lale's warm rim key light following her smoothly into the parted Z-depth sanctuary!
		if (FeelDepthZ > 0.02f)
		{
			for (FSunturnLightState& Lt : Out.Lights)
			{
				if (Lt.Id == 5190)
				{
					Lt.Pos = FSunturnVecS(BodyX, BodyY + 1.35f * HerScale, FeelLab.strip().collision.plane_z + FeelDepthZ - 1.35f * HerScale);
					Lt.IntensityCd = 5.2f;
				}
			}
		}
	}
	if (Out.Body.NamesRevision != FeelBodyRevision)
	{
		Out.Body.NamesRevision = FeelBodyRevision;
		Out.Body.AssetId = FeelBodyAsset;
		Out.Body.BoneNames.Reset();
		for (const std::string& Name : FeelLab.body_bone_names())
		{
			Out.Body.BoneNames.Add(SunturnFiles::Utf8ToString(Name));
		}
	}
	Out.Body.Deltas.Reset();
	if (bBodyShown)
	{
		Out.Body.Pelvis = ToS(FeelWorld.body.pelvis);
		for (int32 Index = 0; Index < FeelWorld.body.count && Index < stdemo::lab_body_max_bones; ++Index)
		{
			const std::array<float, 4>& D = FeelWorld.body.delta[std::size_t(Index)];
			Out.Body.Deltas.Add(FSunturnQuatS(D[1], D[2], D[3], D[0]));   // the lab's w, x, y, z -> x, y, z, w
		}
	}
}

void FSunturnProbe::SyncStaffTip(const FSunturnVecS& TipS, FSunturnFrame& Frame)
{
	for (FSunturnGlowState& Glow : DemoGlows)
	{
		if (Glow.Id == 690 || Glow.Id == 691)
		{
			Glow.Pos = FSunturnVecS(TipS.X, TipS.Y, TipS.Z - (Glow.Id == 691 ? 0.03f : 0.02f));
		}
	}
	for (FSunturnLightState& Light : Frame.Lights)
	{
		if (Light.Id == 5185)
		{
			Light.Pos = FSunturnVecS(TipS.X, TipS.Y, TipS.Z - 0.12f);
		}
	}
}

bool FSunturnProbe::LoadFeelReplay(const FString& DataDir, const FString& FileName, FSunturnDiagnostics& Diag)
{
	const FString Path = DataDir / FileName;
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		Diag.Error(FString::Printf(TEXT("replay: could not read %s"), *Path));
		return false;
	}
	const std::string_view Text(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<std::size_t>(Bytes.Num()));
	stdemo::ReplayError Error;
	if (!stdemo::parse_feel_record(Text, FeelReplayRecord, Error))
	{
		Diag.Error(FString::Printf(TEXT("replay: %s line %d: %s"), *FileName, static_cast<int32>(Error.line),
			*SunturnFiles::Utf8ToString(Error.message)));
		return false;
	}
	// A replay drives the lab: no session record is written meanwhile.
	FeelLab.set_recorder(nullptr, false);
	bFeelRecording = false;
	bReplayLoaded = true;
	Diag.Info(FString::Printf(TEXT("replay: %s loaded (feel lab record, session %s): %d steps, %d marks, %d events, %d retunes"), *FileName,
		*SunturnFiles::Utf8ToString(FeelReplayRecord.session), static_cast<int32>(FeelReplayRecord.step_count),
		static_cast<int32>(FeelReplayRecord.marks.size()), static_cast<int32>(FeelReplayRecord.events.size()),
		static_cast<int32>(FeelReplayRecord.retunes.size())));
	return true;
}

void FSunturnProbe::NoteFeelReplayMarks()
{
	ReplayMarksHit.Reset();
	for (int32 Index = 0; Index < FeelReplayer.marks_hit_count(); ++Index)
	{
		const int32 Mark = FeelReplayer.mark_hit(Index);
		const bool bOk = FeelReplayer.mark_hit_ok(Index);
		const FString Name = SunturnFiles::Utf8ToString(FeelReplayRecord.marks[std::size_t(Mark)].name);
		if (bOk)
		{
			++ReplayMarksOk;
		}
		else
		{
			++ReplayMarksBad;
			if (ReplayFirstBadMark.IsEmpty())
			{
				ReplayFirstBadMark = Name;
			}
		}
		UE_LOG(LogSunturn, Log, TEXT("replay mark %s digest %s expected %s %s (after %d updates)"), *Name,
			*HexText(FeelReplayer.mark_hit_digest(Index)), *HexText(FeelReplayRecord.marks[std::size_t(Mark)].digest),
			bOk ? TEXT("OK") : TEXT("MISMATCH"), static_cast<int32>(FeelReplayer.done()));
		ReplayMarksHit.Add(Mark);
	}
}

bool FSunturnProbe::GetFeelReplayNextInput(stdemo::LabInput& Out) const
{
	return bFeelLab && bReplayStarted && !bReplayFinished && FeelReplayer.next_input(Out);
}

void FSunturnProbe::BuildFeelLabUi(const FSunturnProbeUiInfo& Info, TArray<FSunturnUiCmd>& Ui) const
{
	if (bFinaleActive && FeelUiMode == 0)
	{
		BuildFeelFinaleUi(Ui);   // v1.0: the Saatli morning owns the screen (it draws the curtain itself)
		return;
	}
	if (FeelUiMode == 1 || (FeelUiMode == 4 && FeelSettingsReturnMode == 1))
	{
		BuildFeelTitleUi(Ui);
		if (FeelUiMode == 4)
		{
			BuildFeelSettingsUi(Ui);   // AYARLAR opened from the title: over the title's picture
		}
		if (FeelFadeAlpha > 0.01f)
		{
			UiRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(28, 22, 18, static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FeelFadeAlpha * 255.0f), 0, 255))));
		}
		return;
	}
	const bool bGoalDone = FeelLab.goal().stage == stdemo::GoalStage::Done;
	const FColor Cream(248, 240, 220, 255);
	const FColor CreamSoft(242, 232, 210, 210);
	const FColor CreamFaint(235, 224, 200, 160);
	const FColor ShadowText(18, 15, 14, 175);
	const FColor Brass(228, 190, 114, 240);
	const FColor BrassSoft(228, 190, 114, 145);
	const FColor Panel(18, 19, 26, 148);
	const FColor PillBg(16, 17, 24, 178);
	auto Word = [this](const TCHAR* Key) -> FString
	{
		if (SunturnLoc::IsEnglish())
		{
			const FString* FoundEn = FeelTexts.Find(FString(Key) + TEXT("_en"));   // "texts": "<key>_en" (none: the Turkish one)
			if (FoundEn != nullptr && !FoundEn->IsEmpty())
			{
				return *FoundEn;
			}
		}
		const FString* Found = FeelTexts.Find(FString(Key));
		return (Found != nullptr) ? *Found : FString();
	};
	auto ShadowedText = [&Ui, &ShadowText](const FString& Text, float X, float Y, ESunturnFont Font, float SizePx,
		FColor Color, ESunturnAlign Align)
	{
		UiText(Ui, Text, X + 1.5f, Y + 1.5f, Font, SizePx, ShadowText, Align);
		UiText(Ui, Text, X, Y, Font, SizePx, Color, Align);
	};

	// ---- 1. Studio-Ghibli Minimalist Top-Left Header (Lantern Emblem + Chapter Title + Brass Rule + Color Pips) ----
	{
		// Ruling 22 (a combat chapter): her flames and the energy bar take the top-left row (SunturnProbeCombat.cpp); the
		// lamp pips and the staff's hour move to the rows under them; the chapter's title is the banner's and the pause
		// screen's. Nothing overlaps.
		const bool bCombatHud = IsFeelCombat() && FeelPlayView.on;
		// Soft translucent readability plate behind the corner title (fits both Saatli and Kapadokya titles cleanly)
		UiRoundRect(Ui, 26.0f, 20.0f, 650.0f, bCombatHud ? 156.0f : 128.0f, 16.0f, FColor(16, 15, 22, 148));
		const bool bPoleLit = FeelLab.strike().pole.lit;
		if (bCombatHud)
		{
			BuildFeelCombatHeader(Ui);
		}
		else
		{
			// Stylized hand-crafted brass lantern emblem (left of title, inspired by IX THE WATER CITY / XI THOUSAND GATES)
			const float Lx = 58.0f;
			const float Ly = 54.0f;
			const FColor EmblemGlow = bPoleLit ? HourBandUiColor(FeelLab.strike().pole.hour_min, 240) : FColor(255, 212, 130, 215);
			UiCircle(Ui, Lx, Ly, 18.0f, 2.0f, Brass);
			UiCircle(Ui, Lx, Ly + 1.0f, 11.0f, 0.0f, FColor(EmblemGlow.R, EmblemGlow.G, EmblemGlow.B, 95));
			UiCircle(Ui, Lx, Ly + 1.0f, 5.5f, 0.0f, EmblemGlow);
			UiLine(Ui, Lx - 9.0f, Ly - 19.0f, Lx + 9.0f, Ly - 19.0f, 2.2f, Brass);
			UiLine(Ui, Lx - 10.0f, Ly + 19.0f, Lx + 10.0f, Ly + 19.0f, 2.2f, Brass);

			// Poetic Roman-numeral chapter title + delicate brass hairline rule
			ShadowedText(SunturnLoc::Pick(FeelChapterTitle, FeelChapterTitleEn), 90.0f, 32.0f, ESunturnFont::Title, 27.0f, Cream, ESunturnAlign::Left);
			UiLine(Ui, 90.0f, 67.0f, 646.0f, 67.0f, 1.5f, BrassSoft);
			UiCircle(Ui, 652.0f, 67.0f, 3.0f, 0.0f, Brass);
		}

		// Color-coded lamp progress pips (one glowing orb per lamp in its exact jewel hour-band color!)
		const std::vector<st::StrikeLamp>& Lamps = FeelLab.world().lamps;
		float PipX = bCombatHud ? 58.0f : 98.0f;
		const float PipY = bCombatHud ? 102.0f : 86.0f;
		int32 CountedIdx = 0;
		for (const st::StrikeLamp& L : Lamps)
		{
			if (!stdemo::goal_lamp_counts(L))
			{
				continue;
			}
			const float Cx = PipX + float(CountedIdx) * 28.0f;
			if (L.lit)
			{
				const FColor Col = HourBandUiColor(L.hour_min, 255);
				UiCircle(Ui, Cx, PipY, 10.0f, 0.0f, FColor(Col.R, Col.G, Col.B, 85));
				UiCircle(Ui, Cx, PipY, 6.8f, 0.0f, Col);
				UiCircle(Ui, Cx, PipY, 2.4f, 0.0f, FColor(255, 252, 240, 235));
			}
			else if (L.takes_from_min >= 0)
			{
				const FColor TargetCol = HourBandUiColor(L.takes_from_min, 255);
				UiCircle(Ui, Cx, PipY, 8.5f, 0.0f, FColor(TargetCol.R, TargetCol.G, TargetCol.B, 55));
				UiCircle(Ui, Cx, PipY, 6.8f, 2.2f, TargetCol);
			}
			else
			{
				UiCircle(Ui, Cx, PipY, 6.4f, 1.8f, FColor(228, 212, 180, 155));
			}
			++CountedIdx;
		}
		const float CountTextX = PipX + float(FMath::Max(1, CountedIdx)) * 28.0f + 10.0f;
		int32 CollectedMemCount = 0;
		for (int32 Bit = 0; Bit < 10; ++Bit)
		{
			if ((CollectedMemoriesMask & (1u << uint32(Bit))) != 0u) { ++CollectedMemCount; }
		}
		const FString CountStr = SunturnLoc::IsEnglish()
			? FString::Printf(TEXT("%d / %d Lamps  \u00B7  %d / 10 Memories"), FeelLab.goal().lit, FeelLab.goal().total, CollectedMemCount)
			: FString::Printf(TEXT("%d / %d Fener  \u00B7  %d / 10 Hat\u0131ra"), FeelLab.goal().lit, FeelLab.goal().total, CollectedMemCount);
		ShadowedText(CountStr, CountTextX, PipY - 11.0f, ESunturnFont::Ui, 16.5f, CreamSoft, ESunturnAlign::Left);

		// Live Staff Fire Pill directly underneath the lamp pips
		const float StaffY = bCombatHud ? 130.0f : 114.0f;
		const float StaffX = bCombatHud ? 58.0f : 98.0f;
		if (bPoleLit)
		{
			const int32 PoleMin = FeelLab.strike().pole.hour_min;
			const FColor PoleCol = HourBandUiColor(PoleMin, 255);
			UiCircle(Ui, StaffX, StaffY + 9.0f, 9.0f, 0.0f, FColor(PoleCol.R, PoleCol.G, PoleCol.B, 90));
			UiCircle(Ui, StaffX, StaffY + 9.0f, 5.5f, 0.0f, PoleCol);
			const FString StaffStr = SunturnLoc::IsEnglish()
				? FString::Printf(TEXT("Staff: %s \u00B7 %s"), *FormatHourMin(PoleMin), *HourBandNameEn(PoleMin))
				: FString::Printf(TEXT("Asa: %s \u00B7 %s"), *FormatHourMin(PoleMin), *HourBandNameTr(PoleMin));
			ShadowedText(StaffStr, StaffX + 18.0f, StaffY - 1.0f, ESunturnFont::Ui, 18.0f, PoleCol, ESunturnAlign::Left);
		}
		else
		{
			UiCircle(Ui, StaffX, StaffY + 9.0f, 5.5f, 1.8f, CreamFaint);
			ShadowedText(SunturnLoc::Tx(TEXT("Asa: S\u00F6n\u00FCk \u00B7 Yanan bir fenere vurup ate\u015F al"),
				TEXT("Staff: Unlit \u00B7 Strike a lit lamp to take its flame")), StaffX + 18.0f, StaffY - 1.0f,
				ESunturnFont::Ui, 17.0f, CreamFaint, ESunturnAlign::Left);
		}
	}

	// ---- 2. World-Space Floating Hour Badges over nearby lamps (unmistakable puzzle readability!) ----
	{
		const float PlayerX = FeelLab.body().pos.x;
		const float PlaneZ = FeelLab.strip().collision.plane_z + stdemo::zone2_z;
		const std::vector<st::StrikeLamp>& Lamps = FeelLab.world().lamps;
		for (std::size_t Li = 0; Li < Lamps.size(); ++Li)
		{
			const st::StrikeLamp& L = Lamps[Li];
			if (FMath::Abs(L.flame.x - PlayerX) > 12.5f)
			{
				continue;
			}
			// Show label on all lit lamps (showing their exact hour & color) AND on unlit hour-locked lamps!
			const bool bShowLit = L.lit && (FMath::Abs(L.flame.x - PlayerX) <= 10.5f || L.takes_from_min >= 0 || Li == 0 || Li == 3 || Li == 6);
			const bool bShowReq = !L.lit && L.takes_from_min >= 0;
			if (!bShowLit && !bShowReq)
			{
				continue;
			}
			float Sx = 0.0f;
			float Sy = 0.0f;
			if (!FeelLab.project(st::Vec3{L.flame.x, L.flame.y + 0.62f, PlaneZ}, Sx, Sy))
			{
				continue;
			}
			if (Sx < 110.0f || Sx > 1810.0f || Sy < 130.0f || Sy > 980.0f)
			{
				continue;
			}
			if (bShowLit)
			{
				const FColor Col = HourBandUiColor(L.hour_min, 255);
				const FString Label = FString::Printf(TEXT("%s \u00B7 %s"), *FormatHourMin(L.hour_min), *HourBandName(L.hour_min));
				// The English band names run longer ("18:30 \u00B7 Evening Amber" met the dot and the pill's edge at 166 px):
				// in English the pill grows with its label; the Turkish pill keeps its width.
				const float Pw = SunturnLoc::IsEnglish() ? FMath::Max(166.0f, float(Label.Len()) * 7.4f + 44.0f) : 166.0f;
				UiRoundRect(Ui, Sx - 0.5f * Pw, Sy - 26.0f, Pw, 28.0f, 12.0f, FColor(16, 17, 24, 155));
				UiCircle(Ui, Sx - 0.5f * Pw + 16.0f, Sy - 12.0f, 5.0f, 0.0f, Col);
				UiText(Ui, Label, Sx + 8.0f, Sy - 21.0f, ESunturnFont::Ui, 14.0f, Col, ESunturnAlign::Center);
			}
			else
			{
				const FColor ReqCol = HourBandUiColor(L.takes_from_min, 255);
				const FString Label = SunturnLoc::IsEnglish()
					? FString::Printf(TEXT("Needs %s"), *HourBandNameEn(L.takes_from_min))
					: FString::Printf(TEXT("%s \u0130ster"), *HourBandNameTr(L.takes_from_min));
				const float Pw = 178.0f;
				UiRoundRect(Ui, Sx - 0.5f * Pw, Sy - 26.0f, Pw, 28.0f, 12.0f, FColor(16, 17, 24, 178));
				UiCircle(Ui, Sx - 0.5f * Pw + 16.0f, Sy - 12.0f, 5.2f, 2.0f, ReqCol);
				UiText(Ui, Label, Sx + 8.0f, Sy - 21.0f, ESunturnFont::Ui, 14.0f, ReqCol, ESunturnAlign::Center);
			}
		}

		// Refusal / stand-near contextual hint pill right over the relevant lamp
		std::string HintText;
		st::Vec3 HintAt;
		float HintX = 0.0f;
		float HintY = 0.0f;
		if (FeelLab.goal_hint(HintText, HintAt) && FeelLab.project(HintAt, HintX, HintY))
		{
			const FString HintStr = SunturnFiles::Utf8ToString(HintText);
			const float W = FMath::Clamp(float(HintStr.Len()) * 9.5f + 36.0f, 220.0f, 540.0f);
			UiRoundRect(Ui, HintX - 0.5f * W, HintY - 72.0f, W, 34.0f, 14.0f, FColor(34, 18, 22, 215));
			UiText(Ui, HintStr, HintX, HintY - 64.0f, ESunturnFont::Ui, 16.0f, FColor(255, 222, 160, 255), ESunturnAlign::Center);
		}

		// Living Diorama Interactive World-Space Badges ([E] Evin Kalbini Yar / [E] Derinlik Odasina Gir!)
		// (in a combat chapter E's one pill is the lab's prompt: SunturnProbeCombat.cpp BuildFeelCombatHud)
		if (FeelUiMode == 0 && !bReplayStarted && !IsFeelCombat())
		{
			for (int32 Di = 0; Di < FeelDioramas.Num(); ++Di)
			{
				const FSunturnDioramaSlot& Dio = FeelDioramas[Di];
				const float RefX = (FeelDepthLayer == 1 && FeelDepthDioramaIdx == Di) ? FeelDepthRoomX : PlayerX;
				if (FMath::Abs(Dio.X - RefX) > 6.5f)
				{
					continue;
				}
				float Dx = 0.0f;
				float Dy = 0.0f;
				if (!FeelLab.project(st::Vec3{Dio.X, Dio.Y + 2.05f, Dio.Z - 0.6f}, Dx, Dy))
				{
					continue;
				}
				if (Dx < 140.0f || Dx > 1780.0f || Dy < 130.0f || Dy > 940.0f)
				{
					continue;
				}
				const bool bInRange = FMath::Abs(Dio.X - RefX) <= 3.85f;
				const int32 MemBitIdx = FMath::Clamp(FeelChapter - 1, 0, 4) * 2 + Di;
				const bool bMemCollected = (CollectedMemoriesMask & (1u << uint32(MemBitIdx))) != 0u;
				FString Badge;
				FColor BgCol(22, 18, 16, bInRange ? 218 : 148);
				FColor TxtCol = bInRange ? FColor(255, 228, 146, 255) : FColor(238, 218, 178, 195);
				const bool bEn = SunturnLoc::IsEnglish();
				if (!Dio.bOpen)
				{
					Badge = bEn
						? FString::Printf(TEXT("[E]  Open the Time Seam \u00B7 %s"), *SunturnLoc::Pick(Dio.TitleTr, Dio.TitleEn))
						: FString::Printf(TEXT("[E]  Zaman Diki\u015Fini Arala \u00B7 %s"), *Dio.TitleTr);
				}
				else if (FeelDepthLayer == 1 && FeelDepthDioramaIdx == Di)
				{
					if (bEn)
					{
						Badge = bMemCollected
							? FString::Printf(TEXT("[E / S]  Back to the Present  \u00B7  Memory Kept: %s"), *SunturnLoc::Pick(Dio.MemoryTitleTr, Dio.MemoryTitleEn))
							: TEXT("[E / S]  Back to the Present  \u00B7  Left-Click: Ring the Memory Bell");
					}
					else
					{
						Badge = bMemCollected
							? FString::Printf(TEXT("[E / S]  Bug\u00FCne D\u00F6n  \u00B7  Hat\u0131ra Al\u0131nd\u0131: %s"), *Dio.MemoryTitleTr)
							: TEXT("[E / S]  Bug\u00FCne D\u00F6n  \u00B7  Sol T\u0131k: Hat\u0131ra \u00C7an\u0131n\u0131 \u00C7al");
					}
					BgCol = FColor(34, 24, 16, 228);
				}
				else if (!Dio.bSanctuaryRung)
				{
					// v1.0: the bridge waits for this room's bell
					Badge = bEn
						? FString(TEXT("[E]  Enter the Memory Room  \u00b7  its bell wakes the bridge"))
						: FString(TEXT("[E]  An\u0131 Odas\u0131na Gir  \u00b7  \u00e7an\u0131 k\u00f6pr\u00fcy\u00fc uyand\u0131r\u0131r"));
					BgCol = FColor(24, 30, 26, bInRange ? 218 : 148);
					TxtCol = FColor(168, 248, 212, 255);
				}
				else
				{
					Badge = bEn
						? FString::Printf(TEXT("[E]  Enter the Memory Room  (%s)"), *SunturnLoc::Pick(Dio.HourTagTr, Dio.HourTagEn))
						: FString::Printf(TEXT("[E]  An\u0131 Odas\u0131na Gir  (%s)"), *Dio.HourTagTr);
					BgCol = FColor(24, 30, 26, bInRange ? 218 : 148);
					TxtCol = FColor(168, 248, 212, 255);
				}
				const float Pw = FMath::Clamp(float(Badge.Len()) * 9.4f + 46.0f, 250.0f, 590.0f);
				UiRoundRect(Ui, Dx - 0.5f * Pw, Dy - 22.0f, Pw, 34.0f, 14.0f, BgCol);
				UiCircle(Ui, Dx - 0.5f * Pw + 18.0f, Dy - 5.0f, 5.5f, 0.0f, TxtCol);
				UiText(Ui, Badge, Dx + 8.0f, Dy - 14.0f, ESunturnFont::Ui, 15.0f, TxtCol, ESunturnAlign::Center);
			}
		}
	}

	// ---- 3. Top-Right Minimalist Chapter Switcher, Book Shortcut & Clock ----
	{
		UiRoundRect(Ui, 1594.0f, 22.0f, 302.0f, (FeelLab.goal().clock_steps > 0) ? 84.0f : 60.0f, 12.0f, FColor(16, 15, 22, 134));
		float RightY = 30.0f;
		if (bReplayStarted && !bReplayFinished)
		{
			ShadowedText(Word(TEXT("replay")), 1882.0f, RightY, ESunturnFont::Ui, 17.0f, Cream, ESunturnAlign::Right);
			RightY += 26.0f;
		}
		const int32 NextCh = (FeelChapter % 5) + 1;
		const FString SwitchLabel = FString::Printf(TEXT("N \u00B7 %s"), ChapterShortName(NextCh));
		ShadowedText(SwitchLabel, 1882.0f, RightY, ESunturnFont::Ui, 15.0f, CreamSoft, ESunturnAlign::Right);
		RightY += 24.0f;
		ShadowedText(SunturnLoc::Tx(TEXT("Tab \u00B7 SAAT DEFTER\u0130  \u00B7  Q \u00B7 LOKUM"), TEXT("Tab \u00B7 BOOK OF HOURS  \u00B7  Q \u00B7 LOKUM")),
			1882.0f, RightY, ESunturnFont::Ui, 13.5f, Brass, ESunturnAlign::Right);
		RightY += 22.0f;
		if (FeelLab.goal().clock_steps > 0)
		{
			const FString ClockStr = SunturnFiles::Utf8ToString(stdemo::goal_clock_text(FeelLab.goal().clock_steps));
			ShadowedText(ClockStr, 1882.0f, RightY, ESunturnFont::Ui, 15.0f, CreamSoft, ESunturnAlign::Right);
		}
	}

	// ---- 4. Cinematic Chapter Intro Banner (smoothly fades out over the first 4.6 s) ----
	if (FeelChapterBannerTime > 0.05f && !bGoalDone && !bReplayStarted && FeelUiMode == 0)
	{
		const float FadeIn = FMath::Clamp((4.6f - FeelChapterBannerTime) / 0.6f, 0.0f, 1.0f);
		const float FadeOut = FMath::Clamp(FeelChapterBannerTime / 1.2f, 0.0f, 1.0f);
		const float Alpha = FMath::Min(FadeIn, FadeOut);
		const uint8 TextA = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(250.0f * Alpha), 0, 255));
		const uint8 SubA = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(215.0f * Alpha), 0, 255));
		const uint8 BgA = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(115.0f * Alpha), 0, 255));
		const uint8 RuleA = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(195.0f * Alpha), 0, 255));

		UiRoundRect(Ui, 520.0f, 162.0f, 880.0f, 114.0f, 20.0f, FColor(16, 15, 22, BgA));
		UiText(Ui, SunturnLoc::Pick(FeelChapterTitle, FeelChapterTitleEn), 960.0f, 180.0f, ESunturnFont::Title, 34.0f, FColor(250, 240, 214, TextA), ESunturnAlign::Center);
		UiLine(Ui, 640.0f, 226.0f, 1280.0f, 226.0f, 1.6f, FColor(228, 190, 114, RuleA));
		UiText(Ui, SunturnLoc::Pick(FeelChapterSubtitle, FeelChapterSubtitleEn), 960.0f, 236.0f, ESunturnFont::Ui, 19.0f, FColor(238, 226, 200, SubA), ESunturnAlign::Center);
	}

	// ---- 5. Chapter Completion Celebration & East Portal Prompt (all 5 countries + Grand Epilogue!) ----
	if (bGoalDone && FeelUiMode == 0)
	{
		const bool bAllFiveDone = (CompletedChaptersMask & 0x1Fu) == 0x1Fu;
		UiRoundRect(Ui, 430.0f, 154.0f, 1060.0f, bAllFiveDone ? 142.0f : 112.0f, 20.0f, FColor(18, 17, 26, 192));
		const FString DoneTitle =
			(FeelChapter == 1) ? SunturnLoc::Tx(TEXT("I \u00B7 SAATL\u0130 UYANDI \u2014 KASABANIN SAAT\u0130 YEN\u0130DEN Y\u00DCR\u00DCYOR"),
				TEXT("I \u00B7 SAATLI WAKES \u2014 THE TOWN CLOCK RUNS AGAIN")) :
			(FeelChapter == 2) ? SunturnLoc::Tx(TEXT("II \u00B7 KAPADOKYA UYANDI \u2014 BALONLAR \u015EAFAKLA Y\u00DCKSEL\u0130YOR"),
				TEXT("II \u00B7 CAPPADOCIA WAKES \u2014 THE BALLOONS RISE AT DAWN")) :
			(FeelChapter == 3) ? SunturnLoc::Tx(TEXT("III \u00B7 KYOTO UYANDI \u2014 B\u0130N KAPI ALTIN I\u015EIKLA DOLDU"),
				TEXT("III \u00B7 KYOTO WAKES \u2014 GOLDEN LIGHT FILLS THE THOUSAND GATES")) :
			(FeelChapter == 4) ? SunturnLoc::Tx(TEXT("IV \u00B7 PRAG UYANDI \u2014 ASTRONOM\u0130K SAAT D\u00D6RT ATE\u015E\u0130 B\u0130RLE\u015ET\u0130RD\u0130"),
				TEXT("IV \u00B7 PRAGUE WAKES \u2014 THE ASTRONOMICAL CLOCK JOINS FOUR FIRES")) :
			SunturnLoc::Tx(TEXT("V \u00B7 KUZEY UYANDI \u2014 KUZEY I\u015EIKLARI S\u0130GNE'N\u0130N FENER\u0130YLE PARLIYOR"),
				TEXT("V \u00B7 THE NORTH WAKES \u2014 SIGNE'S LIGHT JOINS THE NORTHERN LIGHTS"));
		const int32 NextCh = (FeelChapter % 5) + 1;
		const FString DoneSub = IsFinaleGate()
			? FString(SunturnLoc::Tx(TEXT("Do\u011Fudaki Alt\u0131n Kap\u0131 seni Saatli'deki sabaha g\u00F6t\u00FCr\u00FCr  \u00B7  veya N tu\u015Funa bas"),
				TEXT("The Golden Gate in the east leads to the morning in Saatli  \u00B7  or press N")))
			: SunturnLoc::IsEnglish()
			? FString::Printf(TEXT("Go through the Golden Gate in the east to %s  \u00B7  or press N"), ChapterShortName(NextCh))
			: FString::Printf(TEXT("Do\u011Fudaki Alt\u0131n Kap\u0131dan %s b\u00F6l\u00FCm\u00FCne ge\u00E7  \u00B7  veya N tu\u015Funa bas"), ChapterShortName(NextCh));
		ShadowedText(DoneTitle, 960.0f, 170.0f, ESunturnFont::Title, 24.0f, FColor(255, 224, 146, 255), ESunturnAlign::Center);
		UiLine(Ui, 600.0f, 209.0f, 1320.0f, 209.0f, 1.5f, Brass);
		ShadowedText(DoneSub, 960.0f, 219.0f, ESunturnFont::Ui, 18.0f, Cream, ESunturnAlign::Center);
		if (bAllFiveDone)
		{
			ShadowedText(SunturnLoc::Tx(TEXT("\u201CBu sabah kasaban\u0131n saatini ben kurdum.\u201D  \u2014  5/5 \u00DClke Merce\u011Fi Tamamland\u0131"),
					TEXT("\u201CThis morning, I wound the town clock.\u201D  \u2014  5/5 Country Lenses Complete")),
				960.0f, 254.0f, ESunturnFont::Hand, 24.0f, FColor(255, 232, 168, 255), ESunturnAlign::Center);
		}
	}

	// ---- 5b. Lokum Hint Bubble & Poetic Story Whisper Ribbon (bottom center, non-intrusive!) ----
	if (FeelUiMode == 0 && !bReplayStarted)
	{
		const FString& LokumHint = SunturnLoc::Pick(FeelLokumHintMsg, FeelLokumHintMsgEn);
		const FString& Whisper = SunturnLoc::Pick(FeelWhisperText, FeelWhisperTextEn);
		if (FeelLokumHintTime > 0.05f && !LokumHint.IsEmpty())
		{
			const float Alpha = FMath::Clamp(FMath::Min((4.5f - FeelLokumHintTime) / 0.35f, FeelLokumHintTime / 0.85f), 0.0f, 1.0f);
			const uint8 BgA = static_cast<uint8>(FMath::RoundToInt(178.0f * Alpha));
			const uint8 TxA = static_cast<uint8>(FMath::RoundToInt(248.0f * Alpha));
			const float W = FMath::Clamp(float(LokumHint.Len()) * 10.0f + 56.0f, 340.0f, 820.0f);
			UiRoundRect(Ui, 960.0f - 0.5f * W, 904.0f, W, 38.0f, 16.0f, FColor(26, 22, 18, BgA));
			UiCircle(Ui, 960.0f - 0.5f * W + 22.0f, 923.0f, 5.5f, 0.0f, FColor(255, 212, 118, TxA));
			UiText(Ui, LokumHint, 960.0f + 8.0f, 913.0f, ESunturnFont::Ui, 17.0f, FColor(255, 238, 198, TxA), ESunturnAlign::Center);
		}
		else if (FeelWhisperTimer > 0.05f && !Whisper.IsEmpty())
		{
			const float ElapsedW = FeelWhisperMax - FeelWhisperTimer;
			const float Alpha = FMath::Clamp(FMath::Min(ElapsedW / 0.65f, FeelWhisperTimer / 1.15f), 0.0f, 1.0f);
			const uint8 BgA = static_cast<uint8>(FMath::RoundToInt(148.0f * Alpha));
			const uint8 TxA = static_cast<uint8>(FMath::RoundToInt(248.0f * Alpha));
			const float W = FMath::Clamp(float(Whisper.Len()) * 11.2f + 64.0f, 420.0f, 1080.0f);
			// above the keeper's bars while its fight is on (ruling 22: nothing overlaps)
			const float WhisperY = (IsFeelCombat() && FeelPlayView.hud.keeper) ? 852.0f : 948.0f;
			UiRoundRect(Ui, 960.0f - 0.5f * W, WhisperY, W, 46.0f, 18.0f, FColor(16, 15, 22, BgA));
			UiText(Ui, Whisper, 960.0f, WhisperY + 8.0f, ESunturnFont::Hand, 24.0f, FColor(250, 238, 208, TxA), ESunturnAlign::Center);
		}
	}

	// ---- "setting chosen" for a second after keys 1-5 ----
	if (FeelLab.preset_flash())
	{
		UiRoundRect(Ui, 760.0f, 110.0f, 400.0f, 56.0f, 14.0f, PillBg);
		UiText(Ui, Word(TEXT("preset_changed")), 960.0f, 122.0f, ESunturnFont::Ui, 22.0f, Cream, ESunturnAlign::Center);
	}

	// ---- the rumble test page (phase 0) ----
	if (FeelLab.page().is_open())
	{
		std::vector<std::string> Lines;
		FeelLab.page().text_lines(Lines);
		const float H = 36.0f + 26.0f * float(Lines.size());
		UiRoundRect(Ui, 420.0f, 180.0f, 1080.0f, H, 18.0f, Panel);
		for (std::size_t Index = 0; Index < Lines.size(); ++Index)
		{
			const bool bTurkish = (Index % 2) == 0;
			UiText(Ui, SunturnFiles::Utf8ToString(Lines[Index]), 450.0f, 198.0f + 26.0f * float(Index), ESunturnFont::Ui, bTurkish ? 20.0f : 15.0f,
				bTurkish ? Cream : CreamFaint, ESunturnAlign::Left);
		}
	}

	// ---- F1: live debug overlay ----
	if (bFeelOverlay)
	{
		std::vector<std::string> State;
		std::vector<std::string> Tunables;
		FeelLab.overlay_lines(State, Tunables);
		const float X = 1232.0f;
		const float W = 672.0f;
		const float Rows = float((Tunables.size() + 2) / 3);
		const float H = 28.0f + 17.0f * float(State.size()) + 12.0f + 15.0f * Rows;
		UiRoundRect(Ui, X, 100.0f, W, H, 12.0f, Panel);
		for (std::size_t Index = 0; Index < State.size(); ++Index)
		{
			UiText(Ui, SunturnFiles::Utf8ToString(State[Index]), X + 12.0f, 112.0f + 17.0f * float(Index), ESunturnFont::Ui, 13.0f, Cream,
				ESunturnAlign::Left);
		}
		const float TopT = 112.0f + 17.0f * float(State.size()) + 12.0f;
		const std::size_t PerColumn = (Tunables.size() + 2) / 3;
		for (std::size_t Index = 0; Index < Tunables.size(); ++Index)
		{
			const std::size_t Column = (PerColumn > 0) ? Index / PerColumn : 0;
			const std::size_t Row = (PerColumn > 0) ? Index % PerColumn : Index;
			UiText(Ui, SunturnFiles::Utf8ToString(Tunables[Index]), X + 12.0f + 220.0f * float(Column), TopT + 15.0f * float(Row), ESunturnFont::Ui,
				12.0f, CreamFaint, ESunturnAlign::Left);
		}
		st::Vec2 Lo;
		st::Vec2 Hi;
		st::body_box(FeelLab.body(), FeelLab.tuning(), Lo, Hi);
		const float Z = FeelLab.strip().collision.plane_z;
		const st::Vec3 Corners[4] = {st::Vec3{Lo.x, Lo.y, Z}, st::Vec3{Hi.x, Lo.y, Z}, st::Vec3{Hi.x, Hi.y, Z}, st::Vec3{Lo.x, Hi.y, Z}};
		float Sx[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float Sy[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		bool bAll = true;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			bAll = FeelLab.project(Corners[Index], Sx[Index], Sy[Index]) && bAll;
		}
		if (bAll)
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const int32 Next = (Index + 1) % 4;
				UiLine(Ui, Sx[Index], Sy[Index], Sx[Next], Sy[Next], 2.0f, Brass);
			}
		}
	}

	// ---- notices (F9) ----
	if (Info.NoticeLines.Num() > 0)
	{
		const float Top = 520.0f;
		UiRoundRect(Ui, 180.0f, Top, 1560.0f, 30.0f * float(Info.NoticeLines.Num()) + 36.0f, 22.0f, FColor(70, 22, 48, 205));
		for (int32 Index = 0; Index < Info.NoticeLines.Num(); ++Index)
		{
			UiText(Ui, Info.NoticeLines[Index], 960.0f, Top + 18.0f + 30.0f * float(Index), ESunturnFont::Ui, 22.0f, Cream, ESunturnAlign::Center);
		}
	}

	// ---- 6. Compact Whisper-Thin Controls Strip (bottom right, 1 clean line including E Zaman Dikisi!) ----
	// A combat chapter draws the help strip of the moment instead (the director's ruling: SunturnProbeCombat.cpp), and its
	// HUD: the keeper's bars, the pills of E and U, the forge's page, the curtain of her light going out.
	if (IsFeelCombat())
	{
		BuildFeelCombatHud(Ui);
	}
	else if (FeelUiMode == 0)
	{
		const FString CompactControls = SunturnLoc::Tx(
			TEXT("A/D Ko\u015F  \u00B7  Bo\u015Fluk Z\u0131pla  \u00B7  Shift At\u0131l  \u00B7  E Zaman Diki\u015Fi / An\u0131 Odas\u0131  \u00B7  Sol T\u0131k Vur  \u00B7  Sa\u011F T\u0131k Kapa  \u00B7  Q Lokum  \u00B7  Tab Defter  \u00B7  N \u00DClke"),
			TEXT("A/D Run  \u00B7  Space Jump  \u00B7  Shift Dash  \u00B7  E Time Seam / Memory Room  \u00B7  Left-Click Strike  \u00B7  Right-Click Snuff  \u00B7  Q Lokum  \u00B7  Tab Book  \u00B7  N Country"));
		const float W = 1360.0f;
		const float X = 1920.0f - 28.0f - W;
		const float Y = 1080.0f - 54.0f;
		UiRoundRect(Ui, X, Y, W, 34.0f, 12.0f, FColor(16, 16, 22, 126));
		UiText(Ui, CompactControls, X + 0.5f * W, Y + 8.0f, ESunturnFont::Ui, 14.5f, CreamSoft, ESunturnAlign::Center);
	}

	// ---- v1.0: the townsperson's "[E] Talk" pill and the talk box (over the strip, under the menus) ----
	if (FeelUiMode == 0)
	{
		BuildFeelNpcUi(Ui);
	}

	// ---- the rework: the forge's page (a modal of the play) and the curtain of her light going out (ruling 34) ----
	if (FeelUiMode == 0)
	{
		BuildFeelForgeUi(Ui);
	}
	BuildFeelCombatCurtain(Ui);

	// ---- 7. Modal Overlays (Book of Hours / Pause Menu) & Golden Transition Curtain ----
	if (FeelUiMode == 2)
	{
		BuildFeelBookUi(Ui);
	}
	else if (FeelUiMode == 3)
	{
		BuildFeelPauseUi(Ui);
		if (IsFeelCombat())
		{
			BuildFeelPauseHelp(Ui);   // ruling 22: every verb's keys on the pause screen
		}
	}
	else if (FeelUiMode == 4)
	{
		BuildFeelSettingsUi(Ui);   // AYARLAR opened from the pause menu
	}
	if (FeelFadeAlpha > 0.01f)
	{
		const uint8 FadeA = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(FeelFadeAlpha * 255.0f), 0, 255));
		UiRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(26, 20, 16, FadeA));
	}
}

// =================================================================================================
// Persistent Save Progress (Saved/SunturnProgress.json)
// =================================================================================================
void FSunturnProbe::LoadFeelProgress()
{
	bProgressLoaded = true;
	if (bReplayRequested)
	{
		return;   // a replay run neither reads nor writes the owner's progress (8.4): its pictures never depend on his saves
	}
	const FString SavePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SunturnProgress.json"));
	// (the repair after the integration's review, finding 13) a write cut between the old file's removal and the rename
	// leaves only the .tmp: that is the file then
	const FString TempPath = SavePath + TEXT(".tmp");
	const FString ReadPath = (!FPaths::FileExists(SavePath) && FPaths::FileExists(TempPath)) ? TempPath : SavePath;
	st::json::Value Root;
	FString Err;
	if (!SunturnFiles::LoadJsonFile(ReadPath, Root, Err) || !Root.is_object())
	{
		return;
	}
	SavedLastChapter = FMath::Clamp(FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "last_chapter", 1.0f)), 1, 5);
	CompletedChaptersMask = static_cast<uint32>(FMath::Max(0, FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "completed_mask", 0.0f))));
	CollectedMemoriesMask = static_cast<uint32>(FMath::Max(0, FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "memories_mask", 0.0f))));
	bFinaleSeen = SunturnFiles::GetNumber(&Root, "finale_seen", 0.0f) > 0.5f;
	if (const st::json::Value* BestArr = SunturnFiles::GetArrayField(&Root, "best_sec"))
	{
		for (int32 I = 0; I < 5 && std::size_t(I) < BestArr->size(); ++I)
		{
			if (BestArr->at(std::size_t(I)).is_number())
			{
				BestChapterSeconds[I] = FMath::Max(0.0f, BestArr->at(std::size_t(I)).as_float(0.0f));
			}
		}
	}
}

void FSunturnProbe::SaveFeelProgress()
{
	if (!CanWriteFeelProgress())
	{
		return;   // never in a replay run, never after a test rig (8.4; the repair after the integration's review)
	}
	const FString Json = FString::Printf(
		TEXT("{\n  \"last_chapter\": %d,\n  \"completed_mask\": %u,\n  \"memories_mask\": %u,\n  \"finale_seen\": %d,\n  \"best_sec\": [%.1f, %.1f, %.1f, %.1f, %.1f]\n}\n"),
		FMath::Clamp(SavedLastChapter, 1, 5),
		CompletedChaptersMask,
		CollectedMemoriesMask,
		bFinaleSeen ? 1 : 0,
		double(BestChapterSeconds[0]), double(BestChapterSeconds[1]),
		double(BestChapterSeconds[2]), double(BestChapterSeconds[3]),
		double(BestChapterSeconds[4]));
	// The rework (8.4): the file also keeps her gear ("gear": st::gear_progress_text keeps every other member as it is);
	// written through a temp file and a rename (SunturnProbeCombat.cpp WriteFeelProgressText), never in a replay. The
	// repair after the integration's review (finding 3): a write before the gear was read keeps the gear the file had
	// (st::gear_progress_keep), never a file without it.
	std::string Old;
	if (!bFeelGearLoaded)
	{
		ReadFeelProgressText(Old);
	}
	const std::string Fresh(TCHAR_TO_UTF8(*Json));
	const std::string WithGear = bFeelGearLoaded ? st::gear_progress_text(Fresh, FeelGear) : st::gear_progress_keep(Fresh, Old);
	if (WriteFeelProgressText(SunturnFiles::Utf8ToString(WithGear), TEXT("the chapters' progress")) && bFeelGearLoaded)
	{
		FeelGearSavedDigest = st::gear_digest(FeelGear);
	}
}

// =================================================================================================
// Live 3D Companion LOKUM (Tortoise with Brass Shell Lantern & Guiding Firefly Hint System)
// =================================================================================================
bool FSunturnProbe::SampleFeelGroundY(float X, float& OutY) const
{
	bool bFound = false;
	float BestY = -1.0e9f;
	for (const st::CollisionSegment& Seg : FeelLab.strip().collision.segments)
	{
		if (Seg.kind != st::SegmentKind::Ground || !Seg.safe)
		{
			continue;
		}
		const float X0 = FMath::Min(Seg.a.x, Seg.b.x);
		const float X1 = FMath::Max(Seg.a.x, Seg.b.x);
		if (X >= X0 - 0.02f && X <= X1 + 0.02f)
		{
			const float Span = FMath::Max(X1 - X0, 0.001f);
			const float U = FMath::Clamp((X - X0) / Span, 0.0f, 1.0f);
			const float Y0 = (Seg.a.x <= Seg.b.x) ? Seg.a.y : Seg.b.y;
			const float Y1 = (Seg.a.x <= Seg.b.x) ? Seg.b.y : Seg.a.y;
			const float Y = FMath::Lerp(Y0, Y1, U);
			if (!bFound || Y > BestY)
			{
				BestY = Y;
				bFound = true;
			}
		}
	}
	if (bFound)
	{
		OutY = BestY;
	}
	return bFound;
}

void FSunturnProbe::UpdateFeelLokum(float Dt, const FSunturnInput& Input)
{
	FeelLokumHintTime = FMath::Max(0.0f, FeelLokumHintTime - Dt);
	FeelSparkBurstTime = FMath::Max(0.0f, FeelSparkBurstTime - Dt);
	if (IsFeelCombat())
	{
		// ruling 13: in a combat chapter Lokum is the lab's (st_lokum: he follows, Q sends his shell); the view draws him
		FeelLokumHintTime = 0.0f;
		return;
	}

	const st::BodyMotion& BM = FeelLab.body();
	const float LaleXNow = BM.pos.x;
	const float LaleFace = (BM.facing < 0) ? -1.0f : 1.0f;
	const float DesiredX = LaleXNow - LaleFace * 1.32f;
	const float Delta = DesiredX - FeelLokumX;

	// If Lale leaped across a chasm and landed safely far ahead, Lokum gracefully catches up with a gentle bell chime!
	if (BM.phase == st::BodyPhase::Grounded && FMath::Abs(LaleXNow - FeelLokumX) > 4.4f)
	{
		float CatchX = LaleXNow - LaleFace * 1.15f;
		float CatchY = BM.pos.y;
		if (!SampleFeelGroundY(CatchX, CatchY))
		{
			CatchX = LaleXNow;
			SampleFeelGroundY(CatchX, CatchY);
		}
		FeelLokumX = CatchX;
		FeelLokumY = CatchY;
		FeelLokumVelX = 0.0f;
		FeelLokumFacing = LaleFace;
		if (FeelSoundCues.Num() < 12)
		{
			FSunturnSoundCue C;
			C.Id = TEXT("tun_bell_lokum_1");
			C.Volume = 0.42f;
			C.Pitch = 1.04f;
			FeelSoundCues.Add(C);
		}
	}
	else if (FMath::Abs(Delta) > 0.28f)
	{
		const float Dir = (Delta > 0.0f) ? 1.0f : -1.0f;
		const float StepSpeed = FMath::Min(1.65f, FMath::Abs(Delta) * 1.45f);
		const float NextX = FeelLokumX + Dir * StepSpeed * Dt;
		float NextY = FeelLokumY;
		float AheadY = FeelLokumY;
		// Check 0.36 m ahead so Lokum halts politely before any chasm edge!
		if (SampleFeelGroundY(NextX, NextY) && SampleFeelGroundY(NextX + Dir * 0.36f, AheadY) && FMath::Abs(NextY - FeelLokumY) < 0.75f)
		{
			FeelLokumX = NextX;
			FeelLokumY = FMath::FInterpTo(FeelLokumY, NextY, Dt, 12.0f);
			FeelLokumVelX = Dir * StepSpeed;
			FeelLokumFacing = Dir;
			FeelLokumBobPhase += StepSpeed * Dt * 4.2f;
		}
		else
		{
			FeelLokumVelX = 0.0f;
		}
	}
	else
	{
		FeelLokumVelX = FMath::FInterpTo(FeelLokumVelX, 0.0f, Dt, 8.0f);
		float GroundY = FeelLokumY;
		if (SampleFeelGroundY(FeelLokumX, GroundY))
		{
			FeelLokumY = FMath::FInterpTo(FeelLokumY, GroundY, Dt, 10.0f);
		}
	}

	// Q / Pad Y: Call Lokum - plays his tiny brass bell chime & guides Lale to the next puzzle lamp!
	if (Input.bLokumCallPressed && FeelUiMode == 0 && !bReplayStarted)
	{
		static const TCHAR* LokumBells[6] = {
			TEXT("tun_bell_lokum_1"), TEXT("tun_bell_lokum_2"), TEXT("tun_bell_lokum_3"),
			TEXT("tun_bell_lokum_4"), TEXT("tun_bell_lokum_5"), TEXT("tun_bell_lokum_6")
		};
		if (FeelSoundCues.Num() < 12)
		{
			FSunturnSoundCue C;
			C.Id = LokumBells[FeelLokumBellCycle % 6];
			C.Volume = 0.72f;
			C.Pitch = 1.0f;
			FeelSoundCues.Add(C);
			++FeelLokumBellCycle;
		}

		// Find nearest unlit required lamp
		const std::vector<st::StrikeLamp>& Lamps = FeelLab.world().lamps;
		int32 BestUnlit = -1;
		float BestDist = 1.0e9f;
		for (int32 I = 0; I < static_cast<int32>(Lamps.size()); ++I)
		{
			if (!Lamps[std::size_t(I)].lit && stdemo::goal_lamp_counts(Lamps[std::size_t(I)]))
			{
				const float D = FMath::Abs(Lamps[std::size_t(I)].flame.x - LaleXNow);
				if (D < BestDist)
				{
					BestDist = D;
					BestUnlit = I;
				}
			}
		}

		FeelLokumHintTime = 4.5f;
		if (BestUnlit >= 0)
		{
			const st::StrikeLamp& Target = Lamps[std::size_t(BestUnlit)];
			const bool bPoleLit = FeelLab.strike().pole.lit;
			const int32 PoleMin = FeelLab.strike().pole.hour_min;
			const bool bMatches = bPoleLit && (Target.takes_from_min < 0 || (PoleMin >= Target.takes_from_min && PoleMin <= Target.takes_to_min));

			if (bMatches)
			{
				FeelLokumHintTargetX = Target.flame.x;
				FeelLokumHintTargetY = Target.flame.y;
				FeelLokumHintColor = HourBandLinearColor(PoleMin);
				FeelLokumHintMsg = FString::Printf(TEXT("Lokum %s fenerine bak\u0131yor \u2014 sol t\u0131kla yak!"),
					(Target.flame.x >= FeelLokumX) ? TEXT("do\u011Fudaki") : TEXT("bat\u0131daki"));
				FeelLokumHintMsgEn = FString::Printf(TEXT("Lokum looks to the %s lamp \u2014 left-click to light it"),
					(Target.flame.x >= FeelLokumX) ? TEXT("eastern") : TEXT("western"));
			}
			else
			{
				// Find a lit source lamp that satisfies Target's hour band!
				int32 BestSource = -1;
				float SrcDist = 1.0e9f;
				for (int32 I = 0; I < static_cast<int32>(Lamps.size()); ++I)
				{
					const st::StrikeLamp& S = Lamps[std::size_t(I)];
					if (!S.lit)
					{
						continue;
					}
					const bool bOk = (Target.takes_from_min < 0) || (S.hour_min >= Target.takes_from_min && S.hour_min <= Target.takes_to_min);
					if (bOk)
					{
						const float D = FMath::Abs(S.flame.x - LaleXNow);
						if (D < SrcDist)
						{
							SrcDist = D;
							BestSource = I;
						}
					}
				}
				if (BestSource >= 0)
				{
					const st::StrikeLamp& Src = Lamps[std::size_t(BestSource)];
					FeelLokumHintTargetX = Src.flame.x;
					FeelLokumHintTargetY = Src.flame.y;
					FeelLokumHintColor = HourBandLinearColor(Src.hour_min);
					FeelLokumHintMsg = FString::Printf(TEXT("Lokum %s rengini i\u015Faret ediyor \u2014 %s yanan fenerden ate\u015F al"),
						*HourBandNameTr(Src.hour_min),
						(Src.flame.x >= FeelLokumX) ? TEXT("do\u011Fudaki") : TEXT("bat\u0131daki"));
					FeelLokumHintMsgEn = FString::Printf(TEXT("Lokum points to %s \u2014 take fire from the lit %s lamp"),
						*HourBandNameEn(Src.hour_min),
						(Src.flame.x >= FeelLokumX) ? TEXT("eastern") : TEXT("western"));
				}
				else
				{
					FeelLokumHintTargetX = Target.flame.x;
					FeelLokumHintTargetY = Target.flame.y;
					FeelLokumHintColor = FLinearColor(1.0f, 0.85f, 0.45f);
					FeelLokumHintMsg = TEXT("Lokum do\u011Fudaki s\u00F6n\u00FCk fenere bak\u0131yor\u2026");
					FeelLokumHintMsgEn = TEXT("Lokum looks to the unlit lamp in the east\u2026");
				}
			}
			FeelLokumFacing = (FeelLokumHintTargetX >= FeelLokumX) ? 1.0f : -1.0f;
		}
		else
		{
			FeelLokumHintTargetX = FeelLab.strip().camera_x_hi + 3.0f;
			FeelLokumHintTargetY = FeelLokumY + 1.4f;
			FeelLokumHintColor = FLinearColor(1.0f, 0.86f, 0.42f);
			FeelLokumHintMsg = TEXT("B\u00FCt\u00FCn fenerler yand\u0131! Lokum do\u011Fudaki Alt\u0131n Kap\u0131ya bak\u0131yor.");
			FeelLokumHintMsgEn = TEXT("Every lamp is lit. Lokum looks to the Golden Gate in the east.");
			FeelLokumFacing = 1.0f;
		}
	}
}

// =================================================================================================
// Poetic Landmark Story Whispers & Regional Wildlife / City Life Audio
// =================================================================================================
void FSunturnProbe::UpdateFeelStoryAndAmbience(float Dt)
{
	FeelWhisperTimer = FMath::Max(0.0f, FeelWhisperTimer - Dt);
	FeelCatPurrCooldown = FMath::Max(0.0f, FeelCatPurrCooldown - Dt);
	if (bReplayStarted)
	{
		return;
	}

	const float X = FeelLab.body().pos.x;
	auto TryWhisper = [this, X](uint32 Bit, float MinX, const TCHAR* Line, const TCHAR* LineEn)
	{
		if ((FeelWhisperMask & (1u << Bit)) == 0u && X >= MinX && FeelWhisperTimer <= 0.1f)
		{
			FeelWhisperMask |= (1u << Bit);
			FeelWhisperText = Line;
			FeelWhisperTextEn = LineEn;
			FeelWhisperMax = 5.6f;
			FeelWhisperTimer = 5.6f;
		}
	};

	if (FeelChapter == 1)
	{
		TryWhisper(0, 30.0f, TEXT("\u201CGece otob\u00FCs\u00FC tepeden indi\u2026 kasaban\u0131n saati h\u00E2l\u00E2 05:17'de duruyor.\u201D"),
			TEXT("\u201CThe night bus came down the hill\u2026 the town clock still reads 05:17.\u201D"));
		TryWhisper(1, 54.0f, TEXT("\u201CDedemin f\u0131r\u0131n soka\u011F\u0131ndaki feneri h\u00E2l\u00E2 yan\u0131k; ak\u015Fam ate\u015Fi s\u00F6nmeden sabah gelmez.\u201D"),
			TEXT("\u201CGrandfather's lamp still burns by the bakery. No dawn till the evening fire is out.\u201D"));
		TryWhisper(2, 72.0f, TEXT("\u201CSabah mavisiyle ak\u015Fam kehribar\u0131\u2026 her ate\u015F yak\u0131ld\u0131\u011F\u0131 saati hat\u0131rlar.\u201D"),
			TEXT("\u201CMorning blue and evening amber\u2026 every fire remembers the hour it was lit.\u201D"));
		TryWhisper(3, 95.0f, TEXT("\u201CLiman saati k\u0131m\u0131ldad\u0131. Do\u011Fu kap\u0131s\u0131 Anadolu'ya a\u00E7\u0131l\u0131yor.\u201D"),
			TEXT("\u201CThe harbour clock stirred. The east gate opens onto Anatolia.\u201D"));

		// Sleeping ginger bakery cat purrs warmly when Lale passes by x=64.8!
		if (bFeelCatMesh && FMath::Abs(X - 64.8f) < 2.2f && FeelCatPurrCooldown <= 0.0f && FeelSoundCues.Num() < 12)
		{
			FSunturnSoundCue C;
			C.Id = TEXT("sfx_cmn_cat_purr");
			C.Volume = 0.52f;
			C.Pitch = 1.0f;
			FeelSoundCues.Add(C);
			FeelCatPurrCooldown = 18.0f;
		}
	}
	else if (FeelChapter == 2)
	{
		TryWhisper(0, 44.0f, TEXT("\u201CH\u0131d\u0131r'\u0131n dikti\u011Fi balonlar \u015Fafak r\u00FCzg\u00E2r\u0131n\u0131 bekliyor\u2026\u201D"),
			TEXT("\u201CThe balloons H\u0131d\u0131r sewed are waiting for the dawn wind\u2026\u201D"));
		TryWhisper(1, 57.0f, TEXT("\u201C\u015Eafak moru kayalara sinmi\u015F; mavi ate\u015Fle vadi uyanacak.\u201D"),
			TEXT("\u201CDawn violet lies in the rocks; blue fire will wake the valley.\u201D"));
		TryWhisper(2, 80.5f, TEXT("\u201CT\u00FCf rampadan yukar\u0131 \u2014 \u00F6\u011Fle alt\u0131n\u0131 \u00FCst terasta parl\u0131yor.\u201D"),
			TEXT("\u201CUp the tuff ramp \u2014 noon gold shines on the upper terrace.\u201D"));
		TryWhisper(3, 99.0f, TEXT("\u201C\u0130ki balon \u015Fafakla y\u00FCkseliyor. H\u0131d\u0131r'\u0131n eldivenleri art\u0131k hafif.\u201D"),
			TEXT("\u201CTwo balloons rise with the dawn. H\u0131d\u0131r's gloves are light now.\u201D"));
	}
	else if (FeelChapter == 3)
	{
		TryWhisper(0, 44.0f, TEXT("\u201CBambu orman\u0131nda ya\u011Fmur de\u011Fil, eski bir t\u00FCts\u00FC saatinin sesi var.\u201D"),
			TEXT("\u201CNot rain in the bamboo grove \u2014 the sound of an old incense clock.\u201D"));
		TryWhisper(1, 58.0f, TEXT("\u201CBin kap\u0131dan ge\u00E7en her ad\u0131m z\u00FCmr\u00FCt geceyi alt\u0131n ak\u015Fama yakla\u015Ft\u0131r\u0131r.\u201D"),
			TEXT("\u201CEach step through the gates draws emerald night toward golden evening.\u201D"));
		TryWhisper(2, 82.0f, TEXT("\u201CYosunlu basamaklar\u0131n sonunda Shokei'nin da\u011F tap\u0131na\u011F\u0131 bekliyor.\u201D"),
			TEXT("\u201CAt the top of the mossy steps, Shokei's mountain temple waits.\u201D"));
		TryWhisper(3, 99.0f, TEXT("\u201C\u00C7an yine be\u015F dakika erken \u00E7ald\u0131; Shokei g\u00FCl\u00FCmsedi, hi\u00E7 d\u00FCzeltmeye gerek yoktu.\u201D"),
			TEXT("\u201CThe bell rang five minutes early again; Shokei smiled. It never needed fixing.\u201D"));
	}
	else if (FeelChapter == 4)
	{
		TryWhisper(0, 44.0f, TEXT("\u201CVltava'n\u0131n sular\u0131 ak\u015Fam k\u0131z\u0131ll\u0131\u011F\u0131n\u0131 ayna gibi ta\u015F\u0131yor.\u201D"),
			TEXT("\u201CThe Vltava carries the evening's red like a mirror.\u201D"));
		TryWhisper(1, 58.0f, TEXT("\u201CD\u00F6rt kom\u015Fu, tek masa, bir k\u0131\u015F boyu kurulan saatler\u2026\u201D"),
			TEXT("\u201CFour neighbours, one table, a winter of making clocks\u2026\u201D"));
		TryWhisper(2, 80.5f, TEXT("\u201CKemerli k\u00F6pr\u00FCden Astronomik Saat Kulesi'ne: d\u00F6rt saat bir arada.\u201D"),
			TEXT("\u201COver the arched bridge to the Astronomical Clock: four clocks in one.\u201D"));
		TryWhisper(3, 99.0f, TEXT("\u201CD\u00F6rt ate\u015F birle\u015Fti. S\u0131ra en kuzeydeki fenerde, Signe'nin fiyordunda.\u201D"),
			TEXT("\u201CFour fires are one. Next, the northernmost lighthouse, in Signe's fjord.\u201D"));
	}
	else
	{
		TryWhisper(0, 44.0f, TEXT("\u201CKuzey \u0131\u015F\u0131klar\u0131 karl\u0131 da\u011Flar\u0131n \u00FCzerinde ye\u015Fil ve mor perdeler a\u00E7\u0131yor\u2026\u201D"),
			TEXT("\u201CThe northern lights open green and violet curtains over the snowy peaks\u2026\u201D"));
		TryWhisper(1, 58.0f, TEXT("\u201CSigne, dedemin b\u0131rakt\u0131\u011F\u0131 pirin\u00E7 merce\u011Fi k\u0131rk y\u0131ld\u0131r fenerde sakl\u0131yor.\u201D"),
			TEXT("\u201CFor forty years Signe has kept Grandfather's brass lens in the lighthouse.\u201D"));
		TryWhisper(2, 80.5f, TEXT("\u201CBuzlu burundan fener kayal\u0131\u011F\u0131na \u2014 t\u00FCm saatlerin ate\u015Fi burada bulu\u015Fuyor.\u201D"),
			TEXT("\u201CFrom the icy cape to the lighthouse rocks \u2014 every hour's fire meets here.\u201D"));
		TryWhisper(3, 99.0f, TEXT("\u201CSigne'nin feneri yand\u0131. Be\u015F \u00FClkenin \u0131\u015F\u0131\u011F\u0131yla eve, Saatli'ye d\u00F6nme vakti.\u201D"),
			TEXT("\u201CSigne's lighthouse burns. Home to Saatli now, by the light of five lands.\u201D"));
	}

	// Periodic soft regional world-life audio accents (never loud, always atmospheric)
	FeelAmbientLifeTimer -= Dt;
	if (FeelAmbientLifeTimer <= 0.0f && FeelSoundCues.Num() < 12)
	{
		FeelAmbientLifeTimer = 15.0f + float((FeelAmbientLifeIdx * 7) % 9);
		FSunturnSoundCue C;
		C.Volume = 0.34f;
		C.Pitch = 0.96f + 0.08f * float(FeelAmbientLifeIdx % 3) * 0.5f;
		// ruling 32: only sounds the catalogue keeps (the journey places' life is retired: docs/audio/TRIAGE.md)
		if (FeelChapter == 2)
		{
			C.Id = (FeelAmbientLifeIdx % 2 == 0) ? TEXT("tun_wind_gust_4") : TEXT("sfx_kap_rooster_crow");
		}
		else if (FeelChapter >= 3)
		{
			C.Id = (FeelAmbientLifeIdx % 2 == 0) ? TEXT("tun_wind_gust_1") : TEXT("sfx_cmn_pigeon_flurry");
			C.Volume = 0.24f;
		}
		else
		{
			C.Id = (FeelAmbientLifeIdx % 2 == 0) ? TEXT("tun_clock_tick") : TEXT("sfx_cmn_pigeon_flurry");
			C.Volume = 0.22f;
		}
		FeelSoundCues.Add(C);
		++FeelAmbientLifeIdx;
	}
}

// =================================================================================================
// Render 3D Lokum, Shell Candle Light, Saatli Cat, Chapter Weather VFX, Ignition Sparks & Portal!
// =================================================================================================
void FSunturnProbe::DrawFeelLokumAndFx(FSunturnFrame& Out)
{
	const float PlaneZ = FeelLab.strip().collision.plane_z;
	const float CamX = FeelLab.camera().target.x;
	const float CamY = FeelLab.camera().target.y;

	// 1. Live 3D Lokum Tortoise + flickering brass shell candle glow & warm point light! (a combat chapter's Lokum is the
	// lab's: DrawFeelCombat draws him from his portable state)
	if (bFeelLokumMesh && !IsFeelCombat())
	{
		const float WalkSpeedNorm = FMath::Clamp(FMath::Abs(FeelLokumVelX) / 1.5f, 0.0f, 1.0f);
		const float Bob = 0.016f * FMath::Abs(std::sin(FeelLokumBobPhase * 3.14159f)) * WalkSpeedNorm;
		const float WaddleRoll = 3.2f * std::sin(FeelLokumBobPhase * 3.14159f) * WalkSpeedNorm;
		const float YawDeg = (FeelLokumFacing >= 0.0f) ? 72.0f : -72.0f;

		FSunturnDynamicState LokumProp;
		LokumProp.Id = 780;
		LokumProp.AssetId = TEXT("pk_lokum_tortoise");
		LokumProp.Xform.Pos = FSunturnVecS(FeelLokumX, FeelLokumY + Bob, PlaneZ + 0.14f);
		LokumProp.Xform.Rot = MakeRotation(YawDeg, 0.0f, WaddleRoll);
		LokumProp.Xform.Scale = FSunturnVecS(1.0f, 1.0f, 1.0f);
		LokumProp.bCastShadows = true;
		Out.Dynamics.Add(LokumProp);

		const float Flicker = 0.90f + 0.10f * std::sin(TimeSeconds * 11.5f) * std::sin(TimeSeconds * 6.7f);
		FSunturnGlowState CandleGlow;
		CandleGlow.Id = 696;
		CandleGlow.Pos = FSunturnVecS(FeelLokumX, FeelLokumY + Bob + 0.46f, PlaneZ + 0.06f);
		CandleGlow.SizeX = 0.34f;
		CandleGlow.SizeY = 0.38f;
		CandleGlow.Color = FLinearColor(1.00f, 0.72f, 0.30f);
		CandleGlow.Intensity = 1.65f * Flicker;
		DemoGlows.Add(CandleGlow);

		FSunturnLightState CandleLight;
		CandleLight.Id = 5194;
		CandleLight.Pos = FSunturnVecS(FeelLokumX, FeelLokumY + 0.56f, PlaneZ - 0.18f);
		CandleLight.Color = FLinearColor(1.00f, 0.68f, 0.32f);
		CandleLight.IntensityCd = 3.8f * Flicker;
		CandleLight.RadiusM = 3.6f;
		CandleLight.SourceRadiusM = 0.06f;
		CandleLight.bShadows = false;
		Out.Lights.Add(CandleLight);
	}

	// 2. Saatli Sleeping Ginger Bakery Cat (Chapter 1 cozy environmental landmark!)
	if (FeelChapter == 1 && bFeelCatMesh)
	{
		const float Breath = 1.0f + 0.032f * std::sin(TimeSeconds * 2.15f);
		FSunturnDynamicState CatProp;
		CatProp.Id = 781;
		CatProp.AssetId = TEXT("pk_saatli_cat");
		CatProp.Xform.Pos = FSunturnVecS(64.8f, -0.46f, 0.84f);
		CatProp.Xform.Rot = MakeRotation(0.0f, 0.0f, 0.0f);
		CatProp.Xform.Scale = FSunturnVecS(1.0f, Breath, 1.0f);
		CatProp.bCastShadows = true;
		Out.Dynamics.Add(CatProp);
	}

	// 3. Chapter-Specific Studio-Ghibli Weather Particles (Petals in Kyoto, Canal Shimmer in Prague, Dawn Sparks in Kapadokya!)
	if (FeelChapter >= 2)
	{
		const int32 NumP = (FeelChapter == 2) ? 12 : 16;
		for (int32 I = 0; I < NumP; ++I)
		{
			const float Seed = float(I) * 1.618033f;
			const float SpanX = 24.0f;
			float Px = 0.0f;
			float Py = 0.0f;
			float Sz = 0.10f;
			FLinearColor Col(1.0f, 0.88f, 0.62f);
			float Inten = 0.85f;
			if (FeelChapter == 3) // Kyoto: drifting sakura-pink & golden shrine petals floating downward!
			{
				const float FallT = std::fmod(TimeSeconds * (0.28f + 0.09f * float(I % 3)) + Seed, 1.0f);
				Px = CamX - 12.0f + std::fmod(Seed * 19.7f + TimeSeconds * 0.45f + 0.9f * std::sin(TimeSeconds * 1.4f + Seed), SpanX);
				Py = CamY + 4.2f - FallT * 6.8f;
				Sz = (I % 3 == 0) ? 0.13f : 0.09f;
				Col = (I % 2 == 0) ? FLinearColor(1.00f, 0.72f, 0.80f) : FLinearColor(1.00f, 0.90f, 0.56f);
				Inten = 0.92f * std::sin(FallT * 3.14159f);
			}
			else if (FeelChapter == 4) // Prague: shimmering rose-gold twilight sparkles rising softly off the canal!
			{
				const float RiseT = std::fmod(TimeSeconds * (0.20f + 0.06f * float(I % 4)) + Seed, 1.0f);
				Px = CamX - 12.0f + std::fmod(Seed * 21.3f + 0.5f * std::cos(TimeSeconds * 0.9f + Seed), SpanX);
				Py = CamY - 2.4f + RiseT * 5.8f;
				Sz = 0.085f + 0.04f * float(I % 3);
				Col = (I % 2 == 0) ? FLinearColor(1.00f, 0.82f, 0.88f) : FLinearColor(1.00f, 0.88f, 0.62f);
				Inten = 0.88f * std::sin(RiseT * 3.14159f);
			}
			else if (FeelChapter == 5) // Kuzey: luminous Arctic snowflakes drifting softly beneath the Northern Lights!
			{
				const float FallT = std::fmod(TimeSeconds * (0.22f + 0.08f * float(I % 3)) + Seed, 1.0f);
				Px = CamX - 12.0f + std::fmod(Seed * 18.7f + TimeSeconds * 0.32f + 0.75f * std::sin(TimeSeconds * 1.1f + Seed), SpanX);
				Py = CamY + 4.4f - FallT * 6.9f;
				Sz = 0.075f + 0.035f * float(I % 3);
				Col = (I % 3 == 0) ? FLinearColor(0.68f, 1.00f, 0.92f) : FLinearColor(0.92f, 0.97f, 1.00f);
				Inten = 0.96f * std::sin(FallT * 3.14159f);
			}
			else // Kapadokya: warm rose-gold dawn embers floating lazily toward sunrise balloons!
			{
				const float RiseT = std::fmod(TimeSeconds * (0.18f + 0.05f * float(I % 3)) + Seed, 1.0f);
				Px = CamX - 12.0f + std::fmod(Seed * 17.9f + TimeSeconds * 0.25f, SpanX);
				Py = CamY - 1.8f + RiseT * 5.6f;
				Sz = 0.09f;
				Col = FLinearColor(1.00f, 0.74f, 0.50f);
				Inten = 0.85f * std::sin(RiseT * 3.14159f);
			}
			FSunturnGlowState W;
			W.Id = 710 + I;
			W.Pos = FSunturnVecS(Px, Py, PlaneZ + ((I % 2 == 0) ? -0.35f : 1.65f));
			W.SizeX = Sz;
			W.SizeY = Sz * (FeelChapter == 3 ? 0.75f : 1.0f);
			W.Color = Col;
			W.Intensity = Inten;
			W.AngleDeg = (FeelChapter == 3) ? (std::sin(TimeSeconds * 2.2f + Seed) * 35.0f) : 0.0f;
			DemoGlows.Add(W);
		}
	}

	// 4. Ignition Celebration Jewel Spark Fountain (bursts upward whenever Lale kindles a lamp!)
	if (FeelSparkBurstTime > 0.01f)
	{
		const float U = FMath::Clamp(1.0f - (FeelSparkBurstTime / 1.45f), 0.0f, 1.0f);
		const float Fade = (1.0f - U) * (1.0f - U);
		for (int32 K = 0; K < 10; ++K)
		{
			const float Ang = -1.1f + 2.2f * (float(K) / 9.0f);
			const float Speed = 1.4f + 0.65f * float(K % 3);
			const float Sx = FeelSparkBurstPos.X + std::sin(Ang) * Speed * U;
			const float Sy = FeelSparkBurstPos.Y + std::cos(Ang) * Speed * U - 0.55f * U * U;
			FSunturnGlowState Sp;
			Sp.Id = 740 + K;
			Sp.Pos = FSunturnVecS(Sx, Sy, FeelSparkBurstPos.Z - 0.06f);
			Sp.SizeX = 0.14f + 0.10f * Fade;
			Sp.SizeY = 0.14f + 0.10f * Fade;
			Sp.Color = FMath::Lerp(FeelSparkBurstColor, FLinearColor(1.0f, 0.98f, 0.85f), 0.35f);
			Sp.Intensity = 2.6f * Fade;
			DemoGlows.Add(Sp);
		}
	}

	// 5. Lokum Guiding Golden Firefly Arc (drifts from Lokum toward next puzzle objective on Q!)
	if (FeelLokumHintTime > 0.02f)
	{
		const float Fade = FMath::Clamp(FMath::Min((4.5f - FeelLokumHintTime) / 0.3f, FeelLokumHintTime / 0.9f), 0.0f, 1.0f);
		for (int32 J = 0; J < 7; ++J)
		{
			const float U = std::fmod((float(J) / 7.0f) + TimeSeconds * 0.42f, 1.0f);
			const float Gx = FMath::Lerp(FeelLokumX, FeelLokumHintTargetX, U);
			const float Gy = FMath::Lerp(FeelLokumY + 0.55f, FeelLokumHintTargetY, U) + 1.15f * std::sin(U * 3.14159f);
			FSunturnGlowState Guide;
			Guide.Id = 750 + J;
			Guide.Pos = FSunturnVecS(Gx, Gy, PlaneZ - 0.18f);
			Guide.SizeX = 0.16f + 0.08f * std::sin(U * 3.14159f);
			Guide.SizeY = Guide.SizeX;
			Guide.Color = FeelLokumHintColor;
			Guide.Intensity = 2.2f * Fade * std::sin(U * 3.14159f);
			DemoGlows.Add(Guide);
		}
	}

	// 6. Radiant Golden East Portal Beacon once all chapter lamps burn! (the gate is the strip's: stdemo::play_gate_point,
	// with no x limit; a combat chapter's way on is a warm light there, never a bar of light standing for it: REWORK 12)
	st::Vec2 GateAt;
	if (IsFeelChapterDone() && FeelLab.gate_point(GateAt))
	{
		const float PortalX = GateAt.x;
		const float PortalY = GateAt.y;
		if (IsFeelCombat())
		{
			FSunturnLightState GateLight;
			GateLight.Id = 5196;
			GateLight.Pos = FSunturnVecS(PortalX, PortalY + 2.2f, PlaneZ - 0.6f);
			GateLight.Color = FLinearColor(1.00f, 0.84f, 0.50f);
			GateLight.IntensityCd = 9.0f * (0.86f + 0.14f * std::sin(TimeSeconds * 3.2f));
			GateLight.RadiusM = 6.0f;
			GateLight.SourceRadiusM = 0.5f;
			GateLight.bShadows = false;
			Out.Lights.Add(GateLight);
		}
		else
		{
			const float Pulse = 0.86f + 0.14f * std::sin(TimeSeconds * 3.2f);
			for (int32 Layer = 0; Layer < 3; ++Layer)
			{
				FSunturnGlowState Gate;
				Gate.Id = 760 + Layer;
				Gate.Pos = FSunturnVecS(PortalX, PortalY + 1.45f + 0.25f * float(Layer), PlaneZ + 0.10f);
				Gate.SizeX = 1.15f + 0.45f * float(Layer);
				Gate.SizeY = 2.95f + 0.55f * float(Layer);
				Gate.Color = FLinearColor(1.00f, 0.84f, 0.42f);
				Gate.Intensity = (1.8f - 0.45f * float(Layer)) * Pulse;
				DemoGlows.Add(Gate);
			}
		}
	}
}

// =================================================================================================
// Living Studio-Ghibli Title Curtain (overlaid live on sunlit Saatli promenade!)
// =================================================================================================
void FSunturnProbe::BuildFeelTitleUi(TArray<FSunturnUiCmd>& Ui) const
{
	const FColor Cream(252, 244, 224, 255);
	const FColor CreamSoft(238, 226, 200, 215);
	const FColor Brass(232, 192, 114, 245);
	const FColor BrassFaint(228, 188, 110, 145);
	const FColor Shadow(14, 11, 10, 195);

	// Soft cinema top & bottom twilight vignette bands (keeps Lale & Lokum shining unobstructed in center!)
	UiRect(Ui, 0.0f, 0.0f, 1920.0f, 108.0f, FColor(16, 14, 20, 118));
	UiRect(Ui, 0.0f, 958.0f, 1920.0f, 122.0f, FColor(16, 14, 20, 148));

	// Translucent storybook title medallion placed gracefully high so Lale & Lokum shine cleanly below!
	UiRoundRect(Ui, 490.0f, 64.0f, 940.0f, 238.0f, 26.0f, FColor(16, 15, 22, 168));
	// Hand-crafted Brass Astrolabe Sun-Crest Emblem above title
	const float Cx = 960.0f;
	const float Cy = 108.0f;
	UiCircle(Ui, Cx, Cy, 24.0f, 2.2f, Brass);
	UiCircle(Ui, Cx, Cy, 13.0f, 1.5f, BrassFaint);
	UiCircle(Ui, Cx, Cy, 5.5f, 0.0f, FColor(255, 220, 128, 250));
	UiLine(Ui, Cx - 46.0f, Cy, Cx - 28.0f, Cy, 1.8f, BrassFaint);
	UiLine(Ui, Cx + 28.0f, Cy, Cx + 46.0f, Cy, 1.8f, BrassFaint);

	// Wide-spaced Studio-Ghibli Serif Title & Opening Line
	UiText(Ui, TEXT("G\u00DCND\u00D6ND\u00DC  \u00B7  SUNTURN"), 962.0f, 146.0f, ESunturnFont::Title, 54.0f, Shadow, ESunturnAlign::Center);
	UiText(Ui, TEXT("G\u00DCND\u00D6ND\u00DC  \u00B7  SUNTURN"), 960.0f, 144.0f, ESunturnFont::Title, 54.0f, Cream, ESunturnAlign::Center);
	UiLine(Ui, 630.0f, 218.0f, 1290.0f, 218.0f, 1.6f, BrassFaint);
	const TCHAR* OpeningLine = SunturnLoc::Tx(TEXT("\u201CDedem kasaban\u0131n saatini kurard\u0131.\u201D"),
		TEXT("\u201CMy grandfather used to wind the town clock.\u201D"));
	UiText(Ui, OpeningLine, 961.5f, 236.0f, ESunturnFont::Hand, 32.0f, Shadow, ESunturnAlign::Center);
	UiText(Ui, OpeningLine, 960.0f, 234.0f, ESunturnFont::Hand, 32.0f, FColor(246, 222, 168, 255), ESunturnAlign::Center);

	// Interactive Title Menu Card positioned cleanly on the right-center so Lale & Lokum remain 100% visible!
	const float Mx = 1140.0f;
	const float My = 398.0f;
	const float Mw = 540.0f;
	UiRoundRect(Ui, Mx, My, Mw, 322.0f, 22.0f, FColor(16, 15, 22, 188));

	const bool bHasProgress = (CompletedChaptersMask != 0u) || (SavedLastChapter > 1);
	const FString FirstItem = bHasProgress
		? FString::Printf(TEXT("%s  (%s)"), SunturnLoc::Tx(TEXT("DEVAM ET"), TEXT("CONTINUE")), ChapterShortName(SavedLastChapter))
		: FString(SunturnLoc::Tx(TEXT("YOLCULU\u011EA BA\u015ELA  (I \u00B7 SAATL\u0130)"), TEXT("BEGIN THE JOURNEY  (I \u00B7 SAATLI)")));
	const FString Items[5] = {
		FirstItem,
		SunturnLoc::Tx(TEXT("SAAT DEFTER\u0130 & \u00DCLKELER  (B)"), TEXT("BOOK OF HOURS & COUNTRIES  (B)")),
		FString::Printf(TEXT("%s  (%s)"), SunturnLoc::Tx(TEXT("SONRAK\u0130 \u00DCLKEYE GE\u00C7"), TEXT("NEXT COUNTRY")), ChapterShortName((FeelChapter % 5) + 1)),
		SunturnLoc::Tx(TEXT("AYARLAR"), TEXT("SETTINGS")),
		SunturnLoc::Tx(TEXT("\u00C7IKI\u015E"), TEXT("QUIT"))
	};
	for (int32 I = 0; I < 5; ++I)
	{
		const float RowY = My + 22.0f + float(I) * 56.0f;
		const bool bSel = (FeelMenuCursor == I);
		if (bSel)
		{
			UiRoundRect(Ui, Mx + 20.0f, RowY - 4.0f, Mw - 40.0f, 44.0f, 12.0f, FColor(228, 188, 110, 52));
			UiCircle(Ui, Mx + 42.0f, RowY + 18.0f, 5.5f, 0.0f, Brass);
		}
		UiText(Ui, Items[I], Mx + 0.5f * Mw, RowY + 6.0f, ESunturnFont::Ui, bSel ? 22.0f : 19.5f,
			bSel ? FColor(255, 232, 174, 255) : CreamSoft, ESunturnAlign::Center);
	}

	// Bottom 5-Country Lens Progress Preview & Quick Travel Hints
	UiRoundRect(Ui, 260.0f, 858.0f, 1400.0f, 62.0f, 16.0f, FColor(16, 15, 22, 162));
	for (int32 C = 1; C <= 5; ++C)
	{
		const float Bx = 294.0f + float(C - 1) * 272.0f;
		const bool bDone = (CompletedChaptersMask & (1u << uint32(C - 1))) != 0u;
		const FColor JCol = ChapterJewelColor(C, 255);
		if (bDone)
		{
			UiCircle(Ui, Bx + 14.0f, 889.0f, 10.0f, 0.0f, FColor(JCol.R, JCol.G, JCol.B, 90));
			UiCircle(Ui, Bx + 14.0f, 889.0f, 6.5f, 0.0f, JCol);
		}
		else
		{
			UiCircle(Ui, Bx + 14.0f, 889.0f, 6.5f, 2.0f, JCol);
		}
		UiText(Ui, FString::Printf(TEXT("[%d] %s"), C, ChapterShortName(C)), Bx + 30.0f, 878.0f, ESunturnFont::Ui, 16.0f,
			bDone ? Cream : CreamSoft, ESunturnAlign::Left);
	}

	if (FeelSettingsNoticeTime > 0.0f && FeelUiMode == 1)
	{
		UiText(Ui, SunturnLoc::Tx(TEXT("Kay\u0131tl\u0131 ilerleme s\u0131f\u0131rland\u0131."), TEXT("Saved progress was reset.")),
			1140.0f + 270.0f, 734.0f, ESunturnFont::Ui, 18.0f, FColor(244, 170, 120, 255), ESunturnAlign::Center);
	}
	UiText(Ui, SunturnLoc::Tx(
			TEXT("W / S Se\u00E7  \u00B7  Enter / Bo\u015Fluk Ba\u015Fla  \u00B7  1-5 \u00DClke Se\u00E7  \u00B7  E Evleri Yar  \u00B7  B Saat Defteri"),
			TEXT("W / S Select  \u00B7  Enter / Space Start  \u00B7  1-5 Choose a Country  \u00B7  E Part the Houses  \u00B7  B Book of Hours")),
		960.0f, 1002.0f, ESunturnFont::Ui, 17.0f, CreamSoft, ESunturnAlign::Center);
}

// =================================================================================================
// Illustrated Book of Hours (Saat Defteri & 5-Country World Atlas, B / Tab)
// =================================================================================================
void FSunturnProbe::BuildFeelBookUi(TArray<FSunturnUiCmd>& Ui) const
{
	// Soft dusk backdrop dim
	UiRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(14, 12, 18, 172));

	// Antique leather cover border + warm two-page open parchment spread
	UiRoundRect(Ui, 224.0f, 108.0f, 1472.0f, 834.0f, 24.0f, FColor(72, 46, 30, 248));
	UiRoundRect(Ui, 244.0f, 126.0f, 710.0f, 798.0f, 14.0f, FColor(242, 230, 202, 255)); // Left page
	UiRoundRect(Ui, 966.0f, 126.0f, 710.0f, 798.0f, 14.0f, FColor(236, 222, 192, 255)); // Right page
	// Spine crease shadow + crimson silk bookmark ribbon
	UiRect(Ui, 950.0f, 126.0f, 20.0f, 798.0f, FColor(126, 98, 66, 115));
	UiRect(Ui, 954.0f, 108.0f, 12.0f, 858.0f, FColor(146, 38, 42, 235));

	const FColor Ink(44, 32, 24, 255);
	const FColor InkSoft(88, 68, 50, 230);
	const FColor GoldRule(178, 134, 68, 210);

	// ---- LEFT PAGE: Grandfather Sabri Efendi's Book of Hours Ledger Entry ----
	const bool bEn = SunturnLoc::IsEnglish();
	UiText(Ui, SunturnLoc::Tx(TEXT("SABR\u0130 EFEND\u0130'N\u0130N SAAT DEFTER\u0130"), TEXT("SABRI EFENDI'S BOOK OF HOURS")),
		599.0f, 162.0f, ESunturnFont::Title, 25.0f, Ink, ESunturnAlign::Center);
	UiLine(Ui, 300.0f, 206.0f, 898.0f, 206.0f, 1.8f, GoldRule);

	const TCHAR* PlaceHour =
		(FeelChapter == 1) ? SunturnLoc::Tx(TEXT("B\u00F6l\u00FCm I \u00B7 Saatli, \u0130zmir \u00B7 05:17"), TEXT("Chapter I \u00B7 Saatli, Izmir \u00B7 05:17")) :
		(FeelChapter == 2) ? SunturnLoc::Tx(TEXT("B\u00F6l\u00FCm II \u00B7 Kapadokya, Anadolu \u00B7 06:05"), TEXT("Chapter II \u00B7 Cappadocia, Anatolia \u00B7 06:05")) :
		(FeelChapter == 3) ? SunturnLoc::Tx(TEXT("B\u00F6l\u00FCm III \u00B7 Kyoto, Japonya \u00B7 22:00"), TEXT("Chapter III \u00B7 Kyoto, Japan \u00B7 22:00")) :
		(FeelChapter == 4) ? SunturnLoc::Tx(TEXT("B\u00F6l\u00FCm IV \u00B7 Prag, Vltava \u00B7 20:00"), TEXT("Chapter IV \u00B7 Prague, Vltava \u00B7 20:00")) :
		SunturnLoc::Tx(TEXT("B\u00F6l\u00FCm V \u00B7 Kuzey Fiyordu, Norve\u00E7 \u00B7 23:40"), TEXT("Chapter V \u00B7 Northern Fjord, Norway \u00B7 23:40"));
	const TCHAR* LedgerTitle =
		(FeelChapter == 1) ? SunturnLoc::Tx(TEXT("Duran Saat ve \u0130ki Bardak \u00C7ay"), TEXT("The Stopped Clock and Two Glasses of Tea")) :
		(FeelChapter == 2) ? SunturnLoc::Tx(TEXT("H\u0131d\u0131r'\u0131n Eldivenleri ve \u015Eafak Balonlar\u0131"), TEXT("H\u0131d\u0131r's Gloves and the Dawn Balloons")) :
		(FeelChapter == 3) ? SunturnLoc::Tx(TEXT("Shokei'nin T\u00FCts\u00FC Saati ve Bin Kap\u0131"), TEXT("Shokei's Incense Clock and a Thousand Gates")) :
		(FeelChapter == 4) ? SunturnLoc::Tx(TEXT("D\u00F6rt Kom\u015Funun K\u0131\u015F\u0131 ve Astronomik Saat"), TEXT("Four Neighbours and the Astronomical Clock")) :
		SunturnLoc::Tx(TEXT("Signe'nin Feneri ve Kuzey I\u015F\u0131klar\u0131"), TEXT("Signe's Lighthouse and the Northern Lights"));

	UiText(Ui, PlaceHour, 300.0f, 230.0f, ESunturnFont::Ui, 19.0f, FColor(146, 52, 36, 255), ESunturnAlign::Left);
	UiText(Ui, LedgerTitle, 300.0f, 262.0f, ESunturnFont::Title, 28.0f, Ink, ESunturnAlign::Left);

	// 4 poetic ledger lines per country (handwritten font!)
	const TCHAR* Lines1[4] = {
		TEXT("Elli y\u0131l her g\u00FCn bat\u0131m\u0131nda kap\u0131s\u0131ndaki feneri yakt\u0131,"),
		TEXT("hi\u00E7 ge\u00E7 kalmad\u0131. Tezgahta h\u00E2l\u00E2 iki bardak \u00E7ay var."),
		TEXT("Ate\u015F yak\u0131ld\u0131\u011F\u0131 saati unutmaz: evleri yar, alt\u0131 feneri"),
		TEXT("do\u011Fru renklerle uyand\u0131r ki kasaban\u0131n saati y\u00FCr\u00FCs\u00FCn.")
	};
	const TCHAR* Lines2[4] = {
		TEXT("\u00DC\u00E7 sabah r\u00FCzg\u00E2r\u0131n dinmesini beklediler; H\u0131d\u0131r ona"),
		TEXT("kendi dikti\u011Fi ikinci \u00E7ift eldiveni verdi."),
		TEXT("\u201CBir sabah d\u00F6nerim,\u201D demi\u015Fti dedem. \u015Eafak moru,"),
		TEXT("sabah mavisi ve \u00F6\u011Fle alt\u0131n\u0131yla vadiyi uyand\u0131r.")
	};
	const TCHAR* Lines3[4] = {
		TEXT("Da\u011F tap\u0131na\u011F\u0131ndaki t\u00FCts\u00FC saati, ay do\u011Fmadan be\u015F dakika"),
		TEXT("\u00F6nce \u00E7alar. \u201CGelecek k\u0131\u015F d\u00FCzeltirim,\u201D demi\u015Fti dedem."),
		TEXT("Shokei k\u0131rk y\u0131ld\u0131r g\u00FCl\u00FCmseyerek bekliyor: bin kap\u0131y\u0131"),
		TEXT("z\u00FCmr\u00FCt, mor ve kehribar ate\u015Flerle ayd\u0131nlat.")
	};
	const TCHAR* Lines4[4] = {
		TEXT("Vltava k\u0131y\u0131s\u0131nda d\u00F6rt kom\u015Fuyla tek masada ge\u00E7en"),
		TEXT("koca bir k\u0131\u015F\u2026 \u201CBaharda d\u00F6nerim,\u201D diye s\u00F6z vermi\u015Fti."),
		TEXT("D\u00F6rt saatin ate\u015Fini Astronomik Saat Kulesi alt\u0131nda"),
		TEXT("birle\u015Ftir; kanal palazzolar\u0131n\u0131n s\u0131rr\u0131n\u0131 a\u00E7.")
	};
	const TCHAR* Lines5[4] = {
		TEXT("Kuzey fiyordunda g\u00FCne\u015F bir ay do\u011Fmaz; Signe, dedemin"),
		TEXT("pirin\u00E7 fener merce\u011Fini karl\u0131 burunda sakl\u0131yor."),
		TEXT("Aurora ye\u015Filiyle alt\u0131n\u0131 birle\u015Ftir ki be\u015F \u00FClkenin"),
		TEXT("saati birlikte \u00E7als\u0131n ve eve d\u00F6n\u00FC\u015F yolu a\u00E7\u0131ls\u0131n.")
	};
	// The same ledger in English (the lines must stay about as long: nothing wraps on the page).
	const TCHAR* Lines1En[4] = {
		TEXT("Fifty years he lit the lamp at his door each sunset,"),
		TEXT("never late. Tea for two still sits on the counter."),
		TEXT("Fire keeps the hour it was lit: part the houses, wake"),
		TEXT("six lamps in true colours so the town clock may run.")
	};
	const TCHAR* Lines2En[4] = {
		TEXT("Three mornings they waited for the wind to drop; H\u0131d\u0131r"),
		TEXT("gave him the second pair of gloves he had sewn."),
		TEXT("\u201CI'll be back one morning,\u201D Grandfather had said."),
		TEXT("Dawn violet, morning blue, noon gold: wake the valley.")
	};
	const TCHAR* Lines3En[4] = {
		TEXT("The temple's incense clock rings five minutes before"),
		TEXT("moonrise. \u201CI'll fix it next winter,\u201D Grandfather said."),
		TEXT("Shokei has waited forty years, smiling: light the"),
		TEXT("thousand gates with emerald, violet and amber fire.")
	};
	const TCHAR* Lines4En[4] = {
		TEXT("A whole winter at one table with four neighbours"),
		TEXT("by the Vltava\u2026 \u201CI'll be back in spring,\u201D he promised."),
		TEXT("Under the Astronomical Clock Tower, join the four"),
		TEXT("clocks' fire; open the secret of the canal palazzos.")
	};
	const TCHAR* Lines5En[4] = {
		TEXT("The sun does not rise for a month in the fjord; Signe"),
		TEXT("keeps Grandfather's brass lens on the snowy cape."),
		TEXT("Join aurora green with gold, so the clocks of five"),
		TEXT("countries ring together and the way home opens.")
	};
	const TCHAR* const* StoryLines =
		(FeelChapter == 1) ? (bEn ? Lines1En : Lines1) :
		(FeelChapter == 2) ? (bEn ? Lines2En : Lines2) :
		(FeelChapter == 3) ? (bEn ? Lines3En : Lines3) :
		(FeelChapter == 4) ? (bEn ? Lines4En : Lines4) : (bEn ? Lines5En : Lines5);
	for (int32 Li = 0; Li < 4; ++Li)
	{
		const float Ly = 330.0f + float(Li) * 52.0f;
		UiLine(Ui, 300.0f, Ly + 38.0f, 898.0f, Ly + 38.0f, 1.0f, FColor(186, 158, 112, 100));
		UiText(Ui, StoryLines[Li], 304.0f, Ly, ESunturnFont::Hand, 26.5f, Ink, ESunturnAlign::Left);
	}

	// Rule of Zaman Dikisi (Gundondu Yarigi), Fire & Lokum reminder box at bottom of Left Page
	UiRoundRect(Ui, 296.0f, 588.0f, 604.0f, 268.0f, 14.0f, FColor(224, 206, 170, 215));
	UiText(Ui, SunturnLoc::Tx(TEXT("ZAMAN D\u0130K\u0130\u015E\u0130 (G\u00DCND\u00D6ND\u00DC YARI\u011EI) & ATE\u015E"), TEXT("TIME SEAM (THE SUNTURN RIFT) & FIRE")),
		324.0f, 608.0f, ESunturnFont::Title, 18.0f, Ink, ESunturnAlign::Left);
	UiText(Ui, SunturnLoc::Tx(TEXT("\u00B7 E (Zaman Diki\u015Fi): Saatli'de 18:47 ak\u015Fam\u0131n\u0131, di\u011Fer \u00FClkelerde an\u0131 odas\u0131n\u0131 a\u00E7!"),
			TEXT("\u00B7 E (Time Seam): open the 18:47 evening in Saatli, a memory room elsewhere")),
		324.0f, 646.0f, ESunturnFont::Ui, 15.5f, FColor(126, 48, 22, 255), ESunturnAlign::Left);
	UiText(Ui, SunturnLoc::Tx(TEXT("\u00B7 E (Tekrar): Donmu\u015F An\u0131 Odas\u0131na gir, \u00E7an\u0131 \u00E7al ve Zaman Hat\u0131ras\u0131n\u0131 topla!"),
			TEXT("\u00B7 E (again): enter the frozen Memory Room, ring the bell, keep its memory")),
		324.0f, 680.0f, ESunturnFont::Ui, 15.5f, FColor(34, 96, 62, 255), ESunturnAlign::Left);
	UiText(Ui, SunturnLoc::Tx(TEXT("\u00B7 Sol T\u0131k: Yanan fenerden ate\u015F al / s\u00F6n\u00FCk feneri yak."),
			TEXT("\u00B7 Left-click: take fire from a lit lamp / light a dark one.")),
		324.0f, 714.0f, ESunturnFont::Ui, 15.8f, InkSoft, ESunturnAlign::Left);
	UiText(Ui, SunturnLoc::Tx(TEXT("\u00B7 Sa\u011F T\u0131k: Asadaki eski ate\u015Fi kapat\u0131p yeni saat rengine haz\u0131rlan."),
			TEXT("\u00B7 Right-click: snuff the staff's old fire, ready for a new hour.")),
		324.0f, 748.0f, ESunturnFont::Ui, 15.8f, InkSoft, ESunturnAlign::Left);
	UiText(Ui, SunturnLoc::Tx(TEXT("\u00B7 Q (Lokum): Kaplumba\u011Fa zili \u00E7alar, s\u0131radaki hedefi \u0131\u015F\u0131kla g\u00F6sterir."),
			TEXT("\u00B7 Q (Lokum): the tortoise rings his bell and lights the next goal.")),
		324.0f, 782.0f, ESunturnFont::Ui, 15.8f, InkSoft, ESunturnAlign::Left);
	UiText(Ui, SunturnLoc::Tx(TEXT("\u00B7 Ctrl + Z\u0131pla: Demir babalardan s\u0131r\u0131kla geni\u015F u\u00E7urumlar\u0131 a\u015F."),
			TEXT("\u00B7 Ctrl + Jump: vault off iron bollards across wide gaps.")),
		324.0f, 816.0f, ESunturnFont::Ui, 15.8f, InkSoft, ESunturnAlign::Left);

	// ---- RIGHT PAGE: Brass Astrolabe 5-Lens Dial & Instant 5-Country Travel Directory ----
	UiText(Ui, SunturnLoc::Tx(TEXT("USTURLAP & YOLCULUK ATLASI"), TEXT("ASTROLABE & JOURNEY ATLAS")), 1321.0f, 162.0f, ESunturnFont::Title, 25.0f, Ink, ESunturnAlign::Center);
	UiLine(Ui, 1020.0f, 206.0f, 1622.0f, 206.0f, 1.8f, GoldRule);

	// Miniature Brass Astrolabe Medallion with 5 Jewel Lens Sockets!
	const float Ax = 1321.0f;
	const float Ay = 304.0f;
	UiCircle(Ui, Ax, Ay, 74.0f, 3.0f, FColor(168, 122, 54, 240));
	UiCircle(Ui, Ax, Ay, 52.0f, 1.5f, GoldRule);
	UiCircle(Ui, Ax, Ay, 10.0f, 0.0f, FColor(196, 146, 64, 235));
	int32 AwakenedCount = 0;
	int32 TotalMemories = 0;
	for (int32 C = 1; C <= 5; ++C)
	{
		const bool bDone = (CompletedChaptersMask & (1u << uint32(C - 1))) != 0u;
		if (bDone) { ++AwakenedCount; }
		if ((CollectedMemoriesMask & (1u << uint32((C - 1) * 2 + 0))) != 0u) { ++TotalMemories; }
		if ((CollectedMemoriesMask & (1u << uint32((C - 1) * 2 + 1))) != 0u) { ++TotalMemories; }
		const float Ang = (-90.0f + 72.0f * float(C - 1)) * 3.14159265f / 180.0f;
		const float Lx = Ax + 63.0f * std::cos(Ang);
		const float Ly = Ay + 63.0f * std::sin(Ang);
		const FColor JCol = ChapterJewelColor(C, 255);
		if (bDone)
		{
			UiCircle(Ui, Lx, Ly, 13.5f, 0.0f, FColor(JCol.R, JCol.G, JCol.B, 95));
			UiCircle(Ui, Lx, Ly, 9.5f, 0.0f, JCol);
			UiCircle(Ui, Lx, Ly, 3.6f, 0.0f, FColor(255, 252, 240, 235));
		}
		else
		{
			UiCircle(Ui, Lx, Ly, 9.5f, 2.4f, JCol);
		}
	}
	UiText(Ui, bEn
			? FString::Printf(TEXT("%d / 5 Country Lenses  \u00B7  %d / 10 Time Memories"), AwakenedCount, TotalMemories)
			: FString::Printf(TEXT("%d / 5 \u00DClke Merce\u011Fi  \u00B7  %d / 10 Zaman Hat\u0131ras\u0131"), AwakenedCount, TotalMemories),
		Ax, 396.0f, ESunturnFont::Ui, 17.0f, InkSoft, ESunturnAlign::Center);

	// 5 Number-Selectable Country Cards ([1]..[5]) neatly fitted inside right page!
	for (int32 C = 1; C <= 5; ++C)
	{
		const float Cy = 442.0f + float(C - 1) * 86.0f;
		const bool bCur = (FeelChapter == C);
		const bool bDone = (CompletedChaptersMask & (1u << uint32(C - 1))) != 0u;
		const int32 ChMem = ((CollectedMemoriesMask & (1u << uint32((C - 1) * 2 + 0))) ? 1 : 0)
			+ ((CollectedMemoriesMask & (1u << uint32((C - 1) * 2 + 1))) ? 1 : 0);
		const FColor JCol = ChapterJewelColor(C, 255);

		UiRoundRect(Ui, 1018.0f, Cy, 606.0f, 74.0f, 12.0f,
			bCur ? FColor(214, 186, 134, 245) : FColor(226, 210, 178, 215));
		UiCircle(Ui, 1052.0f, Cy + 37.0f, 10.5f, bDone ? 0.0f : 2.5f, JCol);
		UiText(Ui, FString::Printf(TEXT("[%d]  %s"), C, ChapterFullTitle(C)), 1080.0f, Cy + 12.0f, ESunturnFont::Ui, 17.5f, Ink, ESunturnAlign::Left);
		const FString Meta = bEn
			? FString::Printf(TEXT("%s  \u00B7  Memories: %d/2  \u00B7  Best: %s%s"),
				bDone ? TEXT("AWAKE") : TEXT("Waiting"),
				ChMem,
				*FormatBestSec(BestChapterSeconds[C - 1]),
				bCur ? TEXT("  (You are here)") : TEXT(""))
			: FString::Printf(TEXT("%s  \u00B7  Hat\u0131ra: %d/2  \u00B7  En \u0130yi: %s%s"),
				bDone ? TEXT("UYANDI") : TEXT("Bekliyor"),
				ChMem,
				*FormatBestSec(BestChapterSeconds[C - 1]),
				bCur ? TEXT("  (Buradas\u0131n)") : TEXT(""));
		UiText(Ui, Meta, 1080.0f, Cy + 41.0f, ESunturnFont::Ui, 14.5f, bDone ? FColor(44, 112, 64, 255) : InkSoft, ESunturnAlign::Left);
	}

	UiText(Ui, SunturnLoc::Tx(TEXT("1 / 2 / 3 / 4 / 5: \u00DClkeye Git   \u00B7   B / Tab / Esc: Defteri Kapat"),
			TEXT("1 / 2 / 3 / 4 / 5: Go to a Country   \u00B7   B / Tab / Esc: Close the Book")),
		960.0f, 962.0f, ESunturnFont::Ui, 19.0f, FColor(246, 234, 206, 245), ESunturnAlign::Center);
}

// =================================================================================================
// Graceful Pause Menu (Esc)
// =================================================================================================
void FSunturnProbe::BuildFeelPauseUi(TArray<FSunturnUiCmd>& Ui) const
{
	UiRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(12, 12, 18, 156));
	// 8 rows since the rework: "Son fenere don" (design 2: the lab's back to the start moved here) under "devam et"
	const float Px = IsFeelCombat() ? 640.0f : 670.0f;   // a combat chapter shows every verb's keys beside it (ruling 22)
	const float Py = 222.0f;
	const float Pw = 580.0f;
	UiRoundRect(Ui, Px, Py, Pw, 636.0f, 24.0f, FColor(20, 18, 26, 232));
	UiLine(Ui, Px + 54.0f, Py + 96.0f, Px + Pw - 54.0f, Py + 96.0f, 1.5f, FColor(228, 190, 114, 180));
	const float Cx = Px + 0.5f * Pw;
	UiText(Ui, SunturnLoc::Tx(TEXT("DURAKLATILDI"), TEXT("PAUSED")), Cx, Py + 34.0f, ESunturnFont::Title, 34.0f, FColor(252, 242, 218, 255), ESunturnAlign::Center);
	UiText(Ui, SunturnLoc::Pick(FeelChapterTitle, FeelChapterTitleEn), Cx, Py + 108.0f, ESunturnFont::Ui, 16.0f, FColor(228, 190, 114, 235), ESunturnAlign::Center);

	const FString Items[8] = {
		SunturnLoc::Tx(TEXT("DEVAM ET  (Esc)"), TEXT("RESUME  (Esc)")),
		IsFeelCombat() ? FString(SunturnLoc::Tx(TEXT("SON FENERE D\u00D6N"), TEXT("BACK TO THE LAST LAMP")))
			: FString(SunturnLoc::Tx(TEXT("BA\u015ELADI\u011EIN YERE D\u00D6N"), TEXT("BACK TO WHERE YOU BEGAN"))),
		SunturnLoc::Tx(TEXT("SAAT DEFTER\u0130 & \u00DCLKELER  (B)"), TEXT("BOOK OF HOURS & COUNTRIES  (B)")),
		FString::Printf(TEXT("%s  (%s)"), SunturnLoc::Tx(TEXT("SONRAK\u0130 \u00DCLKE"), TEXT("NEXT COUNTRY")), ChapterShortName((FeelChapter % 5) + 1)),
		SunturnLoc::Tx(TEXT("B\u00D6L\u00DCM\u00DC BA\u015ETAN BA\u015ELAT"), TEXT("RESTART THIS CHAPTER")),
		SunturnLoc::Tx(TEXT("BA\u015ELANGI\u00C7 EKRANI"), TEXT("TITLE SCREEN")),
		SunturnLoc::Tx(TEXT("AYARLAR"), TEXT("SETTINGS")),
		SunturnLoc::Tx(TEXT("OYUNDAN \u00C7IK"), TEXT("QUIT THE GAME"))
	};
	for (int32 I = 0; I < 8; ++I)
	{
		const float Ry = Py + 150.0f + float(I) * 56.0f;
		const bool bSel = (FeelMenuCursor == I);
		if (bSel)
		{
			UiRoundRect(Ui, Px + 32.0f, Ry - 4.0f, Pw - 64.0f, 44.0f, 12.0f, FColor(228, 190, 114, 52));
			UiCircle(Ui, Px + 56.0f, Ry + 18.0f, 5.5f, 0.0f, FColor(232, 192, 114, 245));
		}
		UiText(Ui, Items[I], Cx, Ry + 6.0f, ESunturnFont::Ui, bSel ? 21.0f : 18.5f,
			bSel ? FColor(255, 232, 174, 255) : FColor(236, 224, 200, 215), ESunturnAlign::Center);
	}
	UiText(Ui, SunturnLoc::Tx(
			TEXT("W / S Se\u00E7  \u00B7  Enter Onayla  \u00B7  1-5 \u00DClkeye Git  \u00B7  Esc Devam"),
			TEXT("W / S Select  \u00B7  Enter Confirm  \u00B7  1-5 Go to a Country  \u00B7  Esc Resume")),
		Cx, Py + 604.0f, ESunturnFont::Ui, 15.0f, FColor(218, 204, 180, 190), ESunturnAlign::Center);
}

// =================================================================================================
// AYARLAR (Settings, FeelUiMode 4): sound levels, window mode, quality, language, the progress reset
// =================================================================================================
namespace
{
	const int32 SettingsRows = 8;   // master, music, effects, window, quality, language, reset, back

	FString SettingsValueText(const FSunturnUserSettings& S, int32 Row)
	{
		switch (Row)
		{
		case 0: return FString::Printf(TEXT("%d%%"), S.MasterPct);
		case 1: return FString::Printf(TEXT("%d%%"), S.MusicPct);
		case 2: return FString::Printf(TEXT("%d%%"), S.EffectsPct);
		case 3:
			return (S.WindowMode == 0) ? FString(SunturnLoc::Tx(TEXT("Tam Ekran"), TEXT("Full Screen")))
				: (S.WindowMode == 1) ? FString(SunturnLoc::Tx(TEXT("\u00C7er\u00E7evesiz Pencere"), TEXT("Borderless Window")))
				: FString(SunturnLoc::Tx(TEXT("Pencereli 1600 x 900"), TEXT("Windowed 1600 x 900")));
		case 4:
			return (S.Quality == 0) ? FString(TEXT("Epic + Lumen"))
				: (S.Quality == 1) ? FString(SunturnLoc::Tx(TEXT("Y\u00FCksek + Lumen"), TEXT("High + Lumen")))
				: FString(SunturnLoc::Tx(TEXT("Orta"), TEXT("Medium")));
		case 5:
			return (S.Language == 1) ? FString(TEXT("English")) : FString(TEXT("T\u00FCrk\u00E7e"));
		default:
			return FString();
		}
	}
}

void FSunturnProbe::AddFeelUiCue(const TCHAR* Id, float Volume, float Pitch)
{
	if (FeelSoundCues.Num() < 12)
	{
		FSunturnSoundCue C;
		C.Id = Id;
		C.Volume = Volume;
		C.Pitch = Pitch;
		FeelSoundCues.Add(C);
	}
}

void FSunturnProbe::RememberPlayedChapter()
{
	if (SavedLastChapter != FeelChapter)
	{
		SavedLastChapter = FeelChapter;
		SaveFeelProgress();
	}
}

void FSunturnProbe::LoadUserSettingsOnce()
{
	bUserSettingsLoaded = true;
	bUserSettingsFromFile = UserSettings.Load();
	UserSettings.Sanitize();
	if (ForcedLanguage >= 0)
	{
		UserSettings.Language = ForcedLanguage;   // this run only: the file is written only when the player changes a row
	}
	SunturnLoc::SetLanguage(UserSettings.Language);
	++UserSettingsRevision;
}

FString FSunturnProbe::GetDesiredMusic() const
{
	if (!bFeelLab)
	{
		return FString();
	}
	// Ruling 32: every music piece the v1.0 sprint wired was retired by the audio triage (storybook prompts; the theme is
	// composed, never generated: docs/audio/TRIAGE.md 2, S-2), so none plays until the theme exists (docs/quality/GAP_PLAN.md).
	return FString();
}

void FSunturnProbe::ChangeUserSetting(int32 Row, int32 Step)
{
	FSunturnUserSettings& S = UserSettings;
	switch (Row)
	{
	case 0: S.MasterPct = FMath::Clamp(S.MasterPct + 10 * Step, 0, 100); break;
	case 1: S.MusicPct = FMath::Clamp(S.MusicPct + 10 * Step, 0, 100); break;
	case 2: S.EffectsPct = FMath::Clamp(S.EffectsPct + 10 * Step, 0, 100); break;
	case 3: S.WindowMode = (S.WindowMode + Step + 3) % 3; break;
	case 4: S.Quality = (S.Quality + Step + 3) % 3; break;
	case 5:
		S.Language = 1 - S.Language;
		SunturnLoc::SetLanguage(S.Language);
		break;
	default: return;
	}
	S.Sanitize();
	S.Save();
	++UserSettingsRevision;
	AddFeelUiCue(TEXT("ui_menu_move"), 0.55f, (Step < 0) ? 0.94f : 1.06f);
}

void FSunturnProbe::ResetSavedProgress()
{
	// (the note "progress was reset" shows on the fresh title screen for a few seconds)
	CompletedChaptersMask = 0u;
	bFinaleSeen = false;
	CollectedMemoriesMask = 0u;
	for (float& Best : BestChapterSeconds)
	{
		Best = 0.0f;
	}
	SavedLastChapter = 1;
	bChapterCompletedThisRun = false;
	FeelGear = st::Gear();   // the rework: what she owns starts over too (8.4)
	FeelLab.set_gear(FeelGear);
	FeelGearDigest = st::gear_digest(FeelGear);
	FeelGearSavedDigest = FeelGearDigest;
	SaveFeelProgress();
	FeelSettingsNoticeTime = 6.0f;   // counts through the fade and shows on the new title
	// A fresh start: chapter I from its beginning, ending on the title screen.
	bRestartRequested = true;
	bTitleAfterNextLoad = true;
	TriggerChapterFade(ChapterProbeStem(1));
}

void FSunturnProbe::UpdateFeelSettingsInput(const FSunturnInput& Input)
{
	const bool bNavEdge = Input.bNavUpPressed || Input.bNavDownPressed;
	const bool bConfirm = Input.bConfirmPressed || (Input.bJumpPressed && !bNavEdge);
	auto GoBack = [this]()
	{
		FeelUiMode = FeelSettingsReturnMode;
		FeelMenuCursor = (FeelSettingsReturnMode == 1) ? 3 : 5;   // back on the AYARLAR row
		FeelSettingsResetStage = 0;
		AddFeelUiCue(TEXT("ui_back"), 0.62f);
	};
	if (Input.bNavUpPressed)
	{
		FeelSettingsCursor = (FeelSettingsCursor + SettingsRows - 1) % SettingsRows;
		FeelSettingsResetStage = 0;
		AddFeelUiCue(TEXT("ui_menu_move"), 0.55f);
	}
	else if (Input.bNavDownPressed)
	{
		FeelSettingsCursor = (FeelSettingsCursor + 1) % SettingsRows;
		FeelSettingsResetStage = 0;
		AddFeelUiCue(TEXT("ui_menu_move"), 0.55f);
	}
	else if (Input.bMenuEscapePressed || Input.bBookPressed)
	{
		GoBack();
	}
	else if (Input.bNavLeftPressed && FeelSettingsCursor <= 5)
	{
		ChangeUserSetting(FeelSettingsCursor, -1);
	}
	else if (Input.bNavRightPressed && FeelSettingsCursor <= 5)
	{
		ChangeUserSetting(FeelSettingsCursor, +1);
	}
	else if (bConfirm)
	{
		if (FeelSettingsCursor <= 5)
		{
			ChangeUserSetting(FeelSettingsCursor, +1);
		}
		else if (FeelSettingsCursor == 6)
		{
			if (FeelSettingsResetStage < 2)
			{
				++FeelSettingsResetStage;   // asked once, then once more: the third Enter resets
				AddFeelUiCue(TEXT("ui_select"), 0.6f, 0.9f);
			}
			else
			{
				FeelSettingsResetStage = 0;
				AddFeelUiCue(TEXT("ui_select"), 0.78f);
				ResetSavedProgress();
			}
		}
		else
		{
			GoBack();
		}
	}
}

void FSunturnProbe::BuildFeelSettingsUi(TArray<FSunturnUiCmd>& Ui) const
{
	const FColor Cream(252, 242, 218, 255);
	const FColor CreamSoft(236, 224, 200, 215);
	const FColor Brass(232, 192, 114, 245);
	const FColor Warn(244, 170, 120, 255);
	UiRect(Ui, 0.0f, 0.0f, 1920.0f, 1080.0f, FColor(12, 12, 18, 170));
	const float Px = 600.0f;
	const float Py = 186.0f;
	const float Pw = 720.0f;
	const float Ph = 676.0f;
	UiRoundRect(Ui, Px, Py, Pw, Ph, 24.0f, FColor(20, 18, 26, 236));
	UiLine(Ui, Px + 54.0f, Py + 92.0f, Px + Pw - 54.0f, Py + 92.0f, 1.5f, FColor(228, 190, 114, 180));
	UiText(Ui, SunturnLoc::Tx(TEXT("AYARLAR"), TEXT("SETTINGS")), 960.0f, Py + 32.0f, ESunturnFont::Title, 34.0f, Cream, ESunturnAlign::Center);

	const FString Labels[SettingsRows] = {
		SunturnLoc::Tx(TEXT("Ana Ses"), TEXT("Master Volume")),
		SunturnLoc::Tx(TEXT("M\u00FCzik"), TEXT("Music")),
		SunturnLoc::Tx(TEXT("Efektler"), TEXT("Effects")),
		SunturnLoc::Tx(TEXT("Ekran Modu"), TEXT("Display Mode")),
		SunturnLoc::Tx(TEXT("Grafik Kalitesi"), TEXT("Graphics Quality")),
		SunturnLoc::Tx(TEXT("Dil"), TEXT("Language")),
		(FeelSettingsResetStage == 0) ? FString(SunturnLoc::Tx(TEXT("Kay\u0131tl\u0131 \u0130lerlemeyi S\u0131f\u0131rla"), TEXT("Reset Saved Progress")))
			: (FeelSettingsResetStage == 1) ? FString(SunturnLoc::Tx(TEXT("Emin misiniz? Onaylamak i\u00E7in yeniden Enter"), TEXT("Are you sure? Press Enter again")))
			: FString(SunturnLoc::Tx(TEXT("Geri al\u0131namaz. Son onay: Enter"), TEXT("This cannot be undone. Last chance: Enter"))),
		SunturnLoc::Tx(TEXT("Geri"), TEXT("Back"))
	};
	for (int32 I = 0; I < SettingsRows; ++I)
	{
		const float Ry = Py + 126.0f + float(I) * 56.0f;
		const bool bSel = (FeelSettingsCursor == I);
		if (bSel)
		{
			UiRoundRect(Ui, Px + 32.0f, Ry - 4.0f, Pw - 64.0f, 44.0f, 12.0f, FColor(228, 190, 114, 52));
			UiCircle(Ui, Px + 56.0f, Ry + 18.0f, 5.5f, 0.0f, Brass);
		}
		const FColor TextCol = (I == 6 && FeelSettingsResetStage > 0) ? Warn : (bSel ? FColor(255, 232, 174, 255) : CreamSoft);
		const float Size = bSel ? 21.0f : 18.5f;
		if (I <= 5)
		{
			UiText(Ui, Labels[I], Px + 82.0f, Ry + 6.0f, ESunturnFont::Ui, Size, TextCol, ESunturnAlign::Left);
			const FString Value = SettingsValueText(UserSettings, I);
			const FString Shown = bSel ? FString::Printf(TEXT("<  %s  >"), *Value) : Value;
			UiText(Ui, Shown, Px + Pw - 70.0f, Ry + 6.0f, ESunturnFont::Ui, Size, bSel ? Cream : CreamSoft, ESunturnAlign::Right);
			if (I <= 2)
			{
				// a thin brass gauge under the percentage
				const float Gx = Px + Pw - 250.0f;
				const float Gw = 150.0f;
				const float Frac = float((I == 0) ? UserSettings.MasterPct : (I == 1) ? UserSettings.MusicPct : UserSettings.EffectsPct) / 100.0f;
				UiRect(Ui, Gx, Ry + 36.0f, Gw, 2.0f, FColor(228, 190, 114, 70));
				UiRect(Ui, Gx, Ry + 36.0f, Gw * Frac, 2.0f, FColor(232, 192, 114, bSel ? 235 : 150));
			}
		}
		else
		{
			UiText(Ui, Labels[I], 960.0f, Ry + 6.0f, ESunturnFont::Ui, Size, TextCol, ESunturnAlign::Center);
		}
	}
	if (FeelSettingsNoticeTime > 0.0f)
	{
		UiText(Ui, SunturnLoc::Tx(TEXT("Kay\u0131tl\u0131 ilerleme s\u0131f\u0131rland\u0131."), TEXT("Saved progress was reset.")),
			960.0f, Py + Ph - 86.0f, ESunturnFont::Ui, 17.0f, Warn, ESunturnAlign::Center);
	}
	UiText(Ui, SunturnLoc::Tx(
			TEXT("W / S Se\u00E7  \u00B7  A / D veya < > De\u011Fi\u015Ftir  \u00B7  Enter Onayla  \u00B7  Esc Geri"),
			TEXT("W / S Select  \u00B7  A / D or < > Change  \u00B7  Enter Confirm  \u00B7  Esc Back")),
		960.0f, Py + Ph - 48.0f, ESunturnFont::Ui, 15.0f, FColor(218, 204, 180, 190), ESunturnAlign::Center);
}

// =================================================================================================
// ZAMAN DIKISI (GUNDONDU YARIGI) - Living Diorama Parting, Zaman Koprusu, Frozen Memory Rooms & Mist!
// =================================================================================================
void FSunturnProbe::SetupFeelDioramas()
{
	FeelDioramas.Reset();
	FeelDepthLayer = 0;
	FeelDepthDioramaIdx = -1;
	FeelDepthZ = 0.0f;
	FeelDepthRoomX = FeelLab.body().pos.x;
	FeelDepthRoomVelX = 0.0f;
	FeelDepthRoomFacing = 1;
	FeelDioramaPulseTime = 0.0f;

	// The chapter's two seam houses (ruling 21) are its data since the integration ("seams": stdemo::PlaySeam, the same
	// numbers and words the v1.0 table here held; chapter I's stand on its new street): the shell reads them from the lab.
	for (const stdemo::PlaySeam& Seam : FeelLab.strip().play.seams)
	{
		FSunturnDioramaSlot S;
		S.X = Seam.at.x;
		S.Y = Seam.at.y;
		S.Z = Seam.z;
		S.SeamDepthOffset = Seam.depth_offset;
		S.BridgeX0 = Seam.bridge_x0;
		S.BridgeX1 = Seam.bridge_x1;
		S.BridgeY = Seam.bridge_y;
		S.bDungeon = !Seam.dungeon.empty();
		S.AssetPrefix = SunturnFiles::Utf8ToString(Seam.asset);
		S.TitleTr = SunturnFiles::Utf8ToString(Seam.title.tr);
		S.HourTagTr = SunturnFiles::Utf8ToString(Seam.hour_tag.tr);
		S.MemoryTitleTr = SunturnFiles::Utf8ToString(Seam.memory_title.tr);
		S.SecretWhisperTr = SunturnFiles::Utf8ToString(Seam.secret.tr);
		S.TitleEn = SunturnFiles::Utf8ToString(Seam.title.en);
		S.HourTagEn = SunturnFiles::Utf8ToString(Seam.hour_tag.en);
		S.MemoryTitleEn = SunturnFiles::Utf8ToString(Seam.memory_title.en);
		S.SecretWhisperEn = SunturnFiles::Utf8ToString(Seam.secret.en);
		const int32 BitIdx = FMath::Clamp(FeelChapter - 1, 0, 4) * 2 + FMath::Min(FeelDioramas.Num(), 1);
		S.bSanctuaryRung = (CollectedMemoriesMask & (1u << uint32(BitIdx))) != 0u;
		FeelDioramas.Add(S);
	}

	// Non-shipping verification switches (-SunturnPartDiorama / -SunturnEnterDiorama)
	if (ForcedDioramaMode >= 1 && FeelDioramas.Num() > 0 && !FeelLab.combat())
	{
		FeelDioramas[0].bOpen = true;
		FeelDioramas[0].OpenProgress = 1.0f;
		// Inject real bridge segment into strip collision immediately
		stdemo::Strip ModStrip = FeelLab.strip();
		st::CollisionSegment BridgeSeg;
		BridgeSeg.a = st::Vec2{FeelDioramas[0].BridgeX0 - 0.15f, FeelDioramas[0].BridgeY};
		BridgeSeg.b = st::Vec2{FeelDioramas[0].BridgeX1 + 0.15f, FeelDioramas[0].BridgeY};
		BridgeSeg.kind = st::SegmentKind::Ground;
		BridgeSeg.safe = true;
		ModStrip.collision.segments.push_back(BridgeSeg);
		FeelLab.set_strip(ModStrip);
		FeelDioramas[0].bBridgeInjected = true;
		FeelDioramas[0].BridgeLight = 1.0f;
	}
	if (ForcedDioramaMode >= 2 && FeelDioramas.Num() > 0)
	{
		// the small memory room: in a combat chapter the first house that is not the dungeon's door (seams[].dungeon)
		int32 RoomIdx = 0;
		for (int32 I = 0; I < FeelDioramas.Num(); ++I)
		{
			if (!(FeelDioramas[I].bDungeon && FeelLab.combat()))
			{
				RoomIdx = I;
				break;
			}
		}
		FeelDepthLayer = 1;
		FeelDepthDioramaIdx = RoomIdx;
		FeelDepthZ = 4.45f;
		FeelDepthRoomX = FeelDioramas[RoomIdx].X;
	}
}

void FSunturnProbe::UpdateFeelDioramas(float Dt, const FSunturnInput& Input)
{
	FeelDioramaPulseTime = FMath::Max(0.0f, FeelDioramaPulseTime - Dt);

	auto PushCue = [this](const TCHAR* Id, float Vol, float Pitch = 1.0f)
	{
		if (FeelSoundCues.Num() < 12)
		{
			FSunturnSoundCue C;
			C.Id = Id;
			C.Volume = Vol;
			C.Pitch = Pitch;
			FeelSoundCues.Add(C);
		}
	};

	// Animate all parting Zaman Dikisi houses, swing damped Memory Bells, & inject Zaman Koprusu collision!
	for (FSunturnDioramaSlot& Dio : FeelDioramas)
	{
		const float Target = Dio.bOpen ? 1.0f : 0.0f;
		Dio.OpenProgress = FMath::FInterpTo(Dio.OpenProgress, Target, Dt, 3.6f);
		if (Dio.BellSwingAmp > 0.05f)
		{
			Dio.BellSwingPhase += Dt * 6.8f;
			Dio.BellSwingAmp *= std::exp(-1.35f * Dt);
		}
		else
		{
			Dio.BellSwingAmp = 0.0f;
		}
		// v1.0: the Time Bridge wakes with the Memory Bell (rung now, or on an earlier visit), not with the parting alone
		Dio.BridgeLight = FMath::FInterpTo(Dio.BridgeLight, Dio.bBridgeInjected ? 1.0f : 0.0f, Dt, 2.2f);
		// (a combat chapter's collision is the lab's alone: its Time Bridge is the Memory Bell's geometry row, ruling 25)
		if (Dio.bOpen && Dio.OpenProgress >= 0.55f && !Dio.bBridgeInjected && Dio.bSanctuaryRung && !FeelLab.combat())
		{
			Dio.bBridgeInjected = true;
			Dio.bBridgeWakePending = (FeelDepthLayer == 1);
			stdemo::Strip ModStrip = FeelLab.strip();
			st::CollisionSegment BridgeSeg;
			BridgeSeg.a = st::Vec2{Dio.BridgeX0 - 0.15f, Dio.BridgeY};
			BridgeSeg.b = st::Vec2{Dio.BridgeX1 + 0.15f, Dio.BridgeY};
			BridgeSeg.kind = st::SegmentKind::Ground;
			BridgeSeg.safe = true;
			ModStrip.collision.segments.push_back(BridgeSeg);
			FeelLab.set_strip(ModStrip);
		}
	}

	// Smoothly interpolate Lale's Z-depth (0.0m front promenade <-> 4.45m inside parted 3D memory room!)
	const float TargetDepthZ = (FeelDepthLayer == 1) ? 4.45f : 0.0f;
	FeelDepthZ = FMath::FInterpTo(FeelDepthZ, TargetDepthZ, Dt, 5.2f);
	if (FeelDepthLayer == 0 && FeelDepthZ < 0.02f)
	{
		FeelDepthZ = 0.0f;
	}

	// While Lale is INSIDE a parted Z-depth Memory Room (FeelDepthLayer == 1): walk freely, ring bell, collect relic!
	if (FeelDepthLayer == 1 && FeelDepthDioramaIdx >= 0 && FeelDepthDioramaIdx < FeelDioramas.Num())
	{
		FSunturnDioramaSlot& Dio = FeelDioramas[FeelDepthDioramaIdx];
		const float MoveX = FMath::Clamp(Input.MoveX, -1.0f, 1.0f);
		const float WalkSpeed = 2.8f;
		FeelDepthRoomVelX = MoveX * WalkSpeed;
		if (FMath::Abs(MoveX) > 0.12f)
		{
			FeelDepthRoomFacing = (MoveX >= 0.0f) ? 1 : -1;
		}
		FeelDepthRoomX = FMath::Clamp(FeelDepthRoomX + FeelDepthRoomVelX * Dt, Dio.X - 1.65f, Dio.X + 1.65f);

		// Ring the hanging Memory Bell & collect this room's Zaman Hatirasi relic (saved permanently!)
		const uint32 MemBit = 1u << uint32(FMath::Clamp(FeelChapter - 1, 0, 4) * 2 + FeelDepthDioramaIdx);
		const bool bAlreadyCollected = (CollectedMemoriesMask & MemBit) != 0u;
		const bool bTriggeredCenter = !bAlreadyCollected && (Input.bStrikePressed || (ForcedDioramaMode == 0 && FMath::Abs(FeelDepthRoomX - Dio.X) < 0.42f));
		if (bTriggeredCenter)
		{
			Dio.bSanctuaryRung = true;
			Dio.BellSwingAmp = 24.0f;
			Dio.BellSwingPhase = 0.0f;
			CollectedMemoriesMask |= MemBit;
			SaveFeelProgress();
			PushCue(TEXT("tun_bell_lokum_4"), 0.92f, 0.55f);   // ruling 32: Lokum's small bell an octave down (the bronze bell is retired)
			FeelSparkBurstTime = 1.45f;
			FeelSparkBurstPos = FSunturnVecS(Dio.X, Dio.Y + 2.35f, Dio.Z + 0.42f);
			FeelSparkBurstColor = FLinearColor(1.0f, 0.88f, 0.40f);
			FeelWhisperText = FString::Printf(TEXT("Zaman Hat\u0131ras\u0131 Al\u0131nd\u0131: %s  \u2014  \u00e7an \u00e7ald\u0131, Zaman K\u00f6pr\u00fcs\u00fc uyand\u0131."),
				*Dio.MemoryTitleTr);
			FeelWhisperTextEn = FString::Printf(TEXT("Time Memory Kept: %s  \u2014  the bell rang, the Time Bridge wakes."), *Dio.MemoryTitleEn);
			FeelWhisperMax = 6.2f;
			FeelWhisperTimer = 6.2f;
			OnFeelBellRung(Dio.X, Dio.Y + 2.3f);   // Kyoto: the echo runs down the street
		}
		else if (Input.bStrikePressed)
		{
			Dio.BellSwingAmp = 18.0f;
			Dio.BellSwingPhase = 0.0f;
			PushCue(TEXT("tun_bell_lokum_5"), 0.78f, 0.60f);
			FeelSparkBurstTime = 1.15f;
			FeelSparkBurstPos = FSunturnVecS(Dio.X, Dio.Y + 2.55f, Dio.Z + 0.45f);
			FeelSparkBurstColor = FLinearColor(1.0f, 0.88f, 0.44f);
		}

		// Step smoothly back out to the sunlit front street on E or S!
		if (Input.bDioramaPressed || Input.bNavDownPressed)
		{
			FeelDepthLayer = 0;
			FeelDepthRoomVelX = 0.0f;
			PushCue(TEXT("sfx_cmn_door_wood"), 0.50f, 0.96f);
			if (Dio.bBridgeWakePending)
			{
				// v1.0: the bridge her bell woke rises as she comes back out
				Dio.bBridgeWakePending = false;
				FeelSparkBurstTime = 1.45f;
				FeelSparkBurstPos = FSunturnVecS(0.5f * (Dio.BridgeX0 + Dio.BridgeX1), Dio.BridgeY + 0.6f, 0.0f);
				FeelSparkBurstColor = FLinearColor(1.0f, 0.86f, 0.36f);
				PushCue(TEXT("sfx_prg_clockwork_ratchet"), 0.62f, 1.05f);
			}
		}
		return;
	}

	// Front-street interaction: press E near any Zaman Dikisi building to PART IT OPEN or STEP INSIDE!
	// (in a combat chapter E is the lab's: a seam house's dungeon, its small memory room - SunturnProbeCombat.cpp)
	if (Input.bDioramaPressed && FeelUiMode == 0 && !bReplayStarted && !IsFeelCombat())
	{
		const float PlayerX = FeelLab.body().pos.x;
		int32 BestIdx = -1;
		float BestDist = 4.10f;
		for (int32 I = 0; I < FeelDioramas.Num(); ++I)
		{
			const float D = FMath::Abs(FeelDioramas[I].X - PlayerX);
			if (D < BestDist)
			{
				BestDist = D;
				BestIdx = I;
			}
		}
		if (BestIdx >= 0)
		{
			FSunturnDioramaSlot& Dio = FeelDioramas[BestIdx];
			if (!Dio.bOpen)
			{
				// PART THE 3D HOUSE WIDE OPEN ALONG THE ZAMAN DIKISI!!
				Dio.bOpen = true;
				Dio.BellSwingAmp = 12.0f;
				Dio.BellSwingPhase = 0.0f;
				FeelDioramaPulseTime = 1.65f;
				FeelDioramaPulsePos = FSunturnVecS(Dio.X, Dio.Y + 2.4f, Dio.Z - 0.5f);
				FeelSparkBurstTime = 1.45f;
				FeelSparkBurstPos = FSunturnVecS(0.5f * (Dio.BridgeX0 + Dio.BridgeX1), Dio.BridgeY + 0.6f, 0.0f);
				FeelSparkBurstColor = FLinearColor(1.0f, 0.86f, 0.36f);
				PushCue(TEXT("sfx_prg_clockwork_ratchet"), 0.90f, 0.92f);
				PushCue(TEXT("sfx_cmn_door_wood"), 0.70f, 0.85f);
				FeelWhisperText = Dio.SecretWhisperTr;
				FeelWhisperTextEn = Dio.SecretWhisperEn;
				FeelWhisperMax = 6.2f;
				FeelWhisperTimer = 6.2f;
			}
			else if (Dio.OpenProgress > 0.72f)
			{
				// STEP INTO THE PARTED 3D MEMORY ROOM (Z-DEPTH LAYER)!
				FeelDepthLayer = 1;
				FeelDepthDioramaIdx = BestIdx;
				FeelDepthRoomX = FMath::Clamp(PlayerX, Dio.X - 1.35f, Dio.X + 1.35f);
				FeelDepthRoomVelX = 0.0f;
				FeelDepthRoomFacing = (FeelLab.body().facing < 0) ? -1 : 1;
				PushCue(TEXT("sfx_cmn_door_wood"), 0.55f, 1.05f);
			}
		}
	}
}

void FSunturnProbe::DrawFeelDioramasAndScenery(FSunturnFrame& Out)
{
	const float CamX = FeelLab.camera().target.x;
	const float CamY = FeelLab.camera().target.y;

	// ---- 1. Render All 3D Splittable Zaman Dikisi Hero Buildings + Animated Gears/Bells/Relics + Zaman Koprusu! ----
	for (int32 Di = 0; Di < FeelDioramas.Num(); ++Di)
	{
		const FSunturnDioramaSlot& Dio = FeelDioramas[Di];
		const float P = Dio.OpenProgress;
		// Smooth ease-out theatrical pop-up curve!
		const float Ease = 1.0f - (1.0f - P) * (1.0f - P) * (1.0f - P);
		const float SplitOffset = 2.28f * Ease;
		const float SwingYaw = 15.0f * Ease;
		const uint32 MemBit = 1u << uint32(FMath::Clamp(FeelChapter - 1, 0, 4) * 2 + Di);
		const bool bMemCollected = (CollectedMemoriesMask & MemBit) != 0u;
		// ruling 21: in a combat chapter the house whose seam opens the memory dungeon (seams[].dungeon, any house) is the
		// dungeon's door: parted, its warm interior shows the way in, but the small room's bell and relic are the other
		// house's (the dungeon's own Memory Bell rings inside it, SunturnProbeCombat.cpp)
		const bool bDungeonDoor = Dio.bDungeon && IsFeelCombat();

		// Left Half Shell (Tripo 2K PBR Hero Building - slides left & swings open like a living pop-up book!)
		FSunturnDynamicState HalfL;
		HalfL.Id = 800 + Di * 8 + 0;
		HalfL.AssetId = Dio.AssetPrefix + TEXT("_L");
		HalfL.Xform.Pos = FSunturnVecS(Dio.X - SplitOffset, Dio.Y, Dio.Z);
		HalfL.Xform.Rot = MakeRotation(-SwingYaw, 0.0f, 0.0f);
		HalfL.Xform.Scale = FSunturnVecS(1.0f, 1.0f, 1.0f);
		HalfL.bCastShadows = true;
		Out.Dynamics.Add(HalfL);

		// Right Half Shell (Tripo 2K PBR Hero Building - slides right & swings open symmetrically!)
		FSunturnDynamicState HalfR;
		HalfR.Id = 800 + Di * 8 + 1;
		HalfR.AssetId = Dio.AssetPrefix + TEXT("_R");
		HalfR.Xform.Pos = FSunturnVecS(Dio.X + SplitOffset, Dio.Y, Dio.Z);
		HalfR.Xform.Rot = MakeRotation(+SwingYaw, 0.0f, 0.0f);
		HalfR.Xform.Scale = FSunturnVecS(1.0f, 1.0f, 1.0f);
		HalfR.bCastShadows = true;
		Out.Dynamics.Add(HalfR);

		// Warm lived-in amber window glows aligned tightly to Prag (Ch 4) gothic arch & Kuzey (Ch 5) boathouse windows!
		if (FeelChapter == 4 || FeelChapter == 5)
		{
			const float WinFlicker = 0.93f + 0.07f * std::sin(TimeSeconds * 4.4f + float(Di) * 2.3f);
			const float WinY = (FeelChapter == 4) ? (Dio.Y + 3.12f) : (Dio.Y + 1.88f);
			const float WinOffX = (FeelChapter == 4) ? 0.56f : 1.50f;
			const float WinZ = Dio.Z - Dio.SeamDepthOffset - 0.04f;
			const float WinSzX = (FeelChapter == 4) ? 0.62f : 0.72f;
			const float WinSzY = (FeelChapter == 4) ? 1.02f : 0.78f;
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const float Sign = (Side == 0) ? -1.0f : 1.0f;
				FSunturnGlowState WinGlow;
				WinGlow.Id = 872 + Di * 2 + Side;
				WinGlow.Pos = FSunturnVecS(Dio.X + Sign * (SplitOffset + WinOffX), WinY, WinZ + 0.25f * Ease);
				WinGlow.SizeX = WinSzX;
				WinGlow.SizeY = WinSzY;
				WinGlow.Color = (FeelChapter == 5) ? FLinearColor(1.00f, 0.72f, 0.30f) : FLinearColor(1.00f, 0.76f, 0.34f);
				WinGlow.Intensity = (FeelChapter == 5 ? 0.68f : 0.48f) * WinFlicker;
				DemoGlows.Add(WinGlow);
			}
		}

		// Warm 3D Glowing Frozen Memory Room Interior (staged reveal after Ease > 0.14 so it NEVER pokes through roofs!)
		if (Ease > 0.14f)
		{
			const float RevealX = FMath::Clamp((Ease - 0.14f) / 0.38f, 0.0f, 1.0f);
			const float InnerScaleX = FMath::Lerp(0.45f, 1.0f, RevealX);

			FSunturnDynamicState Inner;
			Inner.Id = 800 + Di * 8 + 2;
			Inner.AssetId = Dio.AssetPrefix + TEXT("_in");
			Inner.Xform.Pos = FSunturnVecS(Dio.X, Dio.Y, Dio.Z + 0.22f);
			Inner.Xform.Rot = MakeRotation(0.0f, 0.0f, 0.0f);
			Inner.Xform.Scale = FSunturnVecS(InnerScaleX, 1.0f, 1.0f);
			Inner.bCastShadows = false;
			Out.Dynamics.Add(Inner);

			// Live Rotating Antique Brass Astrolabe Clockwork Gears mounted on the memory room back wall!
			if (bFeelGearMesh && Ease > 0.26f)
			{
				const float GearScale = FMath::Clamp((Ease - 0.26f) / 0.35f, 0.0f, 1.0f);
				FSunturnDynamicState BigGear;
				BigGear.Id = 800 + Di * 8 + 3;
				BigGear.AssetId = TEXT("pk_dio_gear");
				BigGear.Xform.Pos = FSunturnVecS(Dio.X, Dio.Y + 2.42f, Dio.Z + 2.10f);
				// v1.0 Prag: once both clockworks are in step they share one phase (and turn a little faster)
				const bool bGearSync = IsSeamGearSync();
				const float GearPhase = bGearSync ? 0.0f : float(Di);
				const float GearRate = bGearSync ? 1.35f : 1.0f;
				BigGear.Xform.Rot = MakeRotation(0.0f, 0.0f, TimeSeconds * 18.0f * GearRate + GearPhase * 35.0f);
				BigGear.Xform.Scale = FSunturnVecS(0.92f * GearScale, 0.92f * GearScale, 0.92f * GearScale);
				BigGear.bCastShadows = false;
				Out.Dynamics.Add(BigGear);

				FSunturnDynamicState SmallGear;
				SmallGear.Id = 800 + Di * 8 + 4;
				SmallGear.AssetId = TEXT("pk_dio_gear");
				SmallGear.Xform.Pos = FSunturnVecS(Dio.X + 1.18f, Dio.Y + 1.48f, Dio.Z + 2.02f);
				SmallGear.Xform.Rot = MakeRotation(0.0f, 0.0f, -TimeSeconds * 34.0f * GearRate + GearPhase * 20.0f);
				SmallGear.Xform.Scale = FSunturnVecS(0.48f * GearScale, 0.48f * GearScale, 0.48f * GearScale);
				SmallGear.bCastShadows = false;
				Out.Dynamics.Add(SmallGear);
			}

			// Hanging Brass Memory Bell swinging gently from the sanctuary ceiling beam!
			if (bFeelBellMesh && Ease > 0.28f && !bDungeonDoor)
			{
				const float BellSwing = Dio.BellSwingAmp * std::sin(Dio.BellSwingPhase) + 1.8f * std::sin(TimeSeconds * 1.4f + float(Di) * 1.9f);
				FSunturnDynamicState BellProp;
				BellProp.Id = 800 + Di * 8 + 5;
				BellProp.AssetId = TEXT("pk_dio_bell");
				BellProp.Xform.Pos = FSunturnVecS(Dio.X, Dio.Y + 4.30f, Dio.Z + 0.58f);
				BellProp.Xform.Rot = MakeRotation(0.0f, 0.0f, BellSwing);
				BellProp.Xform.Scale = FSunturnVecS(0.95f, 0.95f, 0.95f);
				BellProp.bCastShadows = false;
				Out.Dynamics.Add(BellProp);
			}

			// Floating Rotating Collectible Zaman Hatirasi Relic (glimmers clearly in center until collected!)
			if (bFeelShardMesh && !bMemCollected && Ease > 0.35f && !bDungeonDoor)
			{
				const float BobY = 0.11f * std::sin(TimeSeconds * 2.5f + float(Di) * 1.7f);
				const float ShardPop = FMath::Clamp((Ease - 0.35f) / 0.35f, 0.0f, 1.0f);
				FSunturnDynamicState Shard;
				Shard.Id = 800 + Di * 8 + 6;
				Shard.AssetId = TEXT("pk_memory_shard");
				Shard.Xform.Pos = FSunturnVecS(Dio.X, Dio.Y + 1.66f + BobY, Dio.Z + 0.25f);
				Shard.Xform.Rot = MakeRotation(TimeSeconds * 56.0f, 0.0f, 12.0f * std::sin(TimeSeconds * 1.9f));
				Shard.Xform.Scale = FSunturnVecS(ShardPop * 1.15f, ShardPop * 1.15f, ShardPop * 1.15f);
				Shard.bCastShadows = false;
				Out.Dynamics.Add(Shard);

				FSunturnGlowState ShardHalo;
				ShardHalo.Id = 854 + Di;
				ShardHalo.Pos = FSunturnVecS(Dio.X, Dio.Y + 1.66f + BobY, Dio.Z + 0.16f);
				ShardHalo.SizeX = 0.64f * ShardPop;
				ShardHalo.SizeY = 0.64f * ShardPop;
				ShardHalo.Color = FLinearColor(0.62f, 0.96f, 1.00f);
				ShardHalo.Intensity = (0.48f + 0.14f * std::sin(TimeSeconds * 4.2f)) * ShardPop;
				DemoGlows.Add(ShardHalo);
			}

			// Real warm golden Lumen GI Point Light spilling straight out of the parted memory room!
			const float Flicker = 0.92f + 0.08f * std::sin(TimeSeconds * 7.2f + float(Di) * 2.1f);
			FSunturnLightState RoomLight;
			RoomLight.Id = 5200 + Di;
			RoomLight.Pos = FSunturnVecS(Dio.X, Dio.Y + 2.35f, Dio.Z - 0.35f);
			RoomLight.Color = FLinearColor(1.00f, 0.78f, 0.36f);
			RoomLight.IntensityCd = 20.0f * Ease * Flicker;
			RoomLight.RadiusM = 9.5f;
			RoomLight.SourceRadiusM = 0.38f;
			RoomLight.bShadows = false;
			RoomLight.VolumetricScattering = 0.40f;
			Out.Lights.Add(RoomLight);

			// Soft warm hearth aura inside the parted memory room arch (gentle so gears, bell & relic read crisply!)
			FSunturnGlowState ArchGlow;
			ArchGlow.Id = 850 + Di;
			ArchGlow.Pos = FSunturnVecS(Dio.X, Dio.Y + 2.35f, Dio.Z + 1.65f);
			ArchGlow.SizeX = 2.40f * Ease;
			ArchGlow.SizeY = 3.25f * Ease;
			ArchGlow.Color = FLinearColor(1.00f, 0.78f, 0.34f);
			ArchGlow.Intensity = 0.36f * Ease * Flicker;
			DemoGlows.Add(ArchGlow);
		}
		else
		{
			// Delicate golden Zaman Dikisi shimmer hugging each Tripo facade's exact depth!
			const float SeamPulse = 0.65f + 0.35f * std::sin(TimeSeconds * 2.9f + float(Di) * 1.7f);
			FSunturnGlowState SeamGlow;
			SeamGlow.Id = 850 + Di;
			SeamGlow.Pos = FSunturnVecS(Dio.X, Dio.Y + 2.55f, Dio.Z - Dio.SeamDepthOffset);
			SeamGlow.SizeX = 0.14f;
			SeamGlow.SizeY = 3.85f;
			SeamGlow.Color = FLinearColor(1.00f, 0.84f, 0.38f);
			SeamGlow.Intensity = 0.85f * SeamPulse;
			DemoGlows.Add(SeamGlow);
		}

		// Golden Zaman Koprusu physically rising across the linked chasm once this seam's Memory Bell has rung (v1.0)
		const float BridgeEase = FMath::Min(Ease, Dio.BridgeLight * Dio.BridgeLight * (3.0f - 2.0f * Dio.BridgeLight));
		if (BridgeEase > 0.08f && bFeelLightBridgeMesh)
		{
			const float Bx = 0.5f * (Dio.BridgeX0 + Dio.BridgeX1);
			const float Span = FMath::Max(1.8f, Dio.BridgeX1 - Dio.BridgeX0 + 0.55f);
			const float ScaleX = Span / 3.50f;
			const float LiftY = FMath::Lerp(-1.15f, 0.0f, BridgeEase);

			FSunturnDynamicState Br;
			Br.Id = 820 + Di;
			Br.AssetId = TEXT("pk_light_bridge");
			Br.Xform.Pos = FSunturnVecS(Bx, Dio.BridgeY + LiftY, 0.0f);
			Br.Xform.Rot = MakeRotation(0.0f, 0.0f, 0.0f);
			Br.Xform.Scale = FSunturnVecS(ScaleX, 1.0f, 1.0f);
			Br.bCastShadows = false;
			Out.Dynamics.Add(Br);

			FSunturnGlowState BrGlow;
			BrGlow.Id = 860 + Di;
			BrGlow.Pos = FSunturnVecS(Bx, Dio.BridgeY + LiftY - 0.14f, -0.35f);
			BrGlow.SizeX = Span * 1.10f;
			BrGlow.SizeY = 0.42f;
			BrGlow.Color = FLinearColor(1.00f, 0.88f, 0.46f);
			BrGlow.Intensity = 1.35f * BridgeEase;
			DemoGlows.Add(BrGlow);
		}
	}

	// Expanding golden shockwave aura when a Zaman Dikisi opens!
	if (FeelDioramaPulseTime > 0.02f)
	{
		const float U = FMath::Clamp(1.0f - (FeelDioramaPulseTime / 1.65f), 0.0f, 1.0f);
		const float Fade = (1.0f - U) * (1.0f - U);
		FSunturnGlowState Wave;
		Wave.Id = 870;
		Wave.Pos = FeelDioramaPulsePos;
		Wave.SizeX = 1.6f + 7.5f * U;
		Wave.SizeY = 1.6f + 7.5f * U;
		Wave.Color = FLinearColor(1.00f, 0.86f, 0.42f);
		Wave.Intensity = 2.8f * Fade;
		DemoGlows.Add(Wave);
	}

	// ---- 1b. High Continuous Horizon Mist Band (z = 11.5..14.5 m) - soft upper-air veil with zero low puddles! ----
	{
		const FLinearColor MistCol =
			(FeelChapter == 1) ? FLinearColor(0.95f, 0.82f, 0.66f) :
			(FeelChapter == 2) ? FLinearColor(0.88f, 0.66f, 0.78f) :
			(FeelChapter == 3) ? FLinearColor(0.94f, 0.88f, 0.68f) :
			(FeelChapter == 4) ? FLinearColor(0.90f, 0.68f, 0.76f) :
			                     FLinearColor(0.24f, 0.56f, 0.68f);
		const float MistBase = (FeelChapter == 5) ? 0.055f : 0.042f;
		for (int32 M = 0; M < 5; ++M)
		{
			const float Drift = 1.6f * std::sin(TimeSeconds * (0.16f + 0.03f * float(M)) + float(M) * 1.6f);
			FSunturnGlowState Mist;
			Mist.Id = 920 + M;
			Mist.Pos = FSunturnVecS(CamX - 15.0f + float(M) * 7.5f + Drift, CamY + 1.95f + 0.45f * float(M % 2), 12.2f + float(M % 3) * 1.1f);
			Mist.SizeX = 18.0f;
			Mist.SizeY = 6.2f;
			Mist.Color = MistCol;
			Mist.Intensity = MistBase + 0.012f * std::sin(TimeSeconds * 0.42f + float(M) * 2.1f);
			DemoGlows.Add(Mist);
		}
	}

	// ---- 2. LIVING 5-COUNTRY ANIMATED SCENERY (Seagulls, Balloons, God-Rays, Torii Glow, Swans, Gondolas, Aurora!) ----
	if (FeelChapter == 1)
	{
		// Saatli: 3 soaring white Aegean seagulls gliding gently high across the golden sky!
		if (bFeelSeagullMesh)
		{
			for (int32 G = 0; G < 3; ++G)
			{
				const float Gx = 26.0f + std::fmod(TimeSeconds * (1.25f + 0.25f * float(G)) + float(G) * 29.0f, 88.0f);
				const float Gy = 5.4f + float(G) * 1.15f + 0.42f * std::sin(TimeSeconds * 1.6f + float(G) * 2.1f);
				const float Bank = 12.0f * std::cos(TimeSeconds * 1.6f + float(G) * 2.1f);
				FSunturnDynamicState Gull;
				Gull.Id = 880 + G;
				Gull.AssetId = TEXT("pk_ege_seagull");
				Gull.Xform.Pos = FSunturnVecS(Gx, Gy, 8.5f + float(G) * 2.4f);
				Gull.Xform.Rot = MakeRotation(0.0f, 0.0f, Bank);
				Gull.Xform.Scale = FSunturnVecS(1.35f, 1.35f, 1.35f);
				Gull.bCastShadows = false;
				Out.Dynamics.Add(Gull);
			}
		}
		// Warm slanting Mediterranean afternoon sunbeams!
		for (int32 R = 0; R < 3; ++R)
		{
			FSunturnGlowState Ray;
			Ray.Id = 900 + R;
			Ray.Pos = FSunturnVecS(CamX - 6.0f + float(R) * 6.5f, CamY + 3.2f, 6.5f);
			Ray.SizeX = 2.4f;
			Ray.SizeY = 12.5f;
			Ray.Color = FLinearColor(1.00f, 0.88f, 0.56f);
			Ray.Intensity = 0.24f + 0.06f * std::sin(TimeSeconds * 0.9f + float(R));
			Ray.AngleDeg = -22.0f;
			DemoGlows.Add(Ray);
		}
	}
	else if (FeelChapter == 2)
	{
		// Kapadokya: 4 LIVE bobbing & rising 3D Striped Anatolian Hot-Air Balloons drifting across the dawn valley!!
		if (bFeelBalloonMesh)
		{
			const float BalX[4] = { 38.0f, 58.0f, 78.5f, 99.0f };
			const float BalY[4] = { 4.2f,  5.8f,  3.8f,  5.6f  };
			const float BalZ[4] = { 11.5f, 13.8f, 10.2f, 12.4f };
			for (int32 B = 0; B < 4; ++B)
			{
				const float DriftX = BalX[B] + 2.2f * std::sin(TimeSeconds * 0.14f + float(B) * 1.9f);
				const float BobY = BalY[B] + 0.65f * std::sin(TimeSeconds * 0.52f + float(B) * 1.4f);
				const float Sway = 3.5f * std::sin(TimeSeconds * 0.45f + float(B));
				const float Sc = 0.62f + 0.12f * float(B % 2);
				FSunturnDynamicState Bal;
				Bal.Id = 880 + B;
				Bal.AssetId = TEXT("pk_kap_balloon");
				Bal.Xform.Pos = FSunturnVecS(DriftX, BobY, BalZ[B]);
				Bal.Xform.Rot = MakeRotation(TimeSeconds * 4.5f + float(B) * 40.0f, 0.0f, Sway);
				Bal.Xform.Scale = FSunturnVecS(Sc, Sc, Sc);
				Bal.bCastShadows = false;
				Out.Dynamics.Add(Bal);

				// Warm flickering burner glow right beneath the balloon mouth!
				const float Burn = 0.65f + 0.35f * std::max(0.0f, std::sin(TimeSeconds * 1.8f + float(B) * 2.7f));
				FSunturnGlowState Fl;
				Fl.Id = 900 + B;
				Fl.Pos = FSunturnVecS(DriftX, BobY + 0.20f * Sc, BalZ[B] - 0.25f);
				Fl.SizeX = 0.85f * Sc;
				Fl.SizeY = 0.95f * Sc;
				Fl.Color = FLinearColor(1.00f, 0.74f, 0.30f);
				Fl.Intensity = 1.45f * Burn;
				DemoGlows.Add(Fl);
			}
		}
	}
	else if (FeelChapter == 3)
	{
		// Kyoto: HEAVENLY GOLDEN MIST GLOW pouring straight out of the Thousand-Gates Torii Tunnel (x=63.6)!
		const float Pulse = 0.90f + 0.10f * std::sin(TimeSeconds * 1.9f);
		for (int32 Layer = 0; Layer < 2; ++Layer)
		{
			FSunturnGlowState ToriiSun;
			ToriiSun.Id = 900 + Layer;
			ToriiSun.Pos = FSunturnVecS(63.6f, 1.45f, 3.20f + float(Layer) * 1.4f);
			ToriiSun.SizeX = 3.2f + float(Layer) * 2.2f;
			ToriiSun.SizeY = 3.4f + float(Layer) * 1.8f;
			ToriiSun.Color = FLinearColor(1.00f, 0.80f, 0.36f);
			ToriiSun.Intensity = (1.35f - 0.45f * float(Layer)) * Pulse;
			DemoGlows.Add(ToriiSun);
		}
		// 4 Diagonal Golden Temple God-Rays filtering through the Kyoto bamboo & cedar canopy!
		for (int32 R = 0; R < 4; ++R)
		{
			FSunturnGlowState Ray;
			Ray.Id = 904 + R;
			Ray.Pos = FSunturnVecS(CamX - 7.5f + float(R) * 5.2f, CamY + 3.4f, 5.2f);
			Ray.SizeX = 2.0f;
			Ray.SizeY = 12.0f;
			Ray.Color = FLinearColor(1.00f, 0.90f, 0.56f);
			Ray.Intensity = 0.28f + 0.06f * std::sin(TimeSeconds * 0.8f + float(R) * 1.3f);
			Ray.AngleDeg = -26.0f;
			DemoGlows.Add(Ray);
		}
	}
	else if (FeelChapter == 4)
	{
		// Prague: 2 serene gliding 3D White River Swans + 2 softly bobbing moored Venetian/Prague Gondolas!!
		if (bFeelSwanMesh)
		{
			for (int32 S = 0; S < 2; ++S)
			{
				const float Phase = TimeSeconds * (0.22f + 0.05f * float(S)) + float(S) * 3.1f;
				const float Sx = (S == 0 ? 54.0f : 86.0f) + 7.5f * std::sin(Phase);
				const float Dir = std::cos(Phase);
				FSunturnDynamicState Swan;
				Swan.Id = 880 + S;
				Swan.AssetId = TEXT("pk_prg_swan");
				Swan.Xform.Pos = FSunturnVecS(Sx, -2.42f + 0.03f * std::sin(TimeSeconds * 2.4f + float(S)), 2.8f + float(S) * 1.4f);
				Swan.Xform.Rot = MakeRotation(Dir >= 0.0f ? 0.0f : 180.0f, 0.0f, 2.5f * std::sin(TimeSeconds * 2.0f + float(S)));
				Swan.Xform.Scale = FSunturnVecS(1.15f, 1.15f, 1.15f);
				Swan.bCastShadows = false;
				Out.Dynamics.Add(Swan);
			}
		}
		if (bFeelBoatMesh)
		{
			const float BoatX[2] = { 48.0f, 78.0f };
			for (int32 B = 0; B < 2; ++B)
			{
				const float Bob = 0.06f * std::sin(TimeSeconds * 1.7f + float(B) * 2.3f);
				const float Roll = 2.4f * std::cos(TimeSeconds * 1.5f + float(B) * 2.0f);
				FSunturnDynamicState Boat;
				Boat.Id = 885 + B;
				Boat.AssetId = TEXT("pk_prg_boat");
				Boat.Xform.Pos = FSunturnVecS(BoatX[B], -2.48f + Bob, 3.6f + float(B) * 0.8f);
				Boat.Xform.Rot = MakeRotation(0.0f, 0.0f, Roll);
				Boat.Xform.Scale = FSunturnVecS(0.95f, 0.95f, 0.95f);
				Boat.bCastShadows = false;
				Out.Dynamics.Add(Boat);
			}
		}
	}
	else if (FeelChapter == 5)
	{
		// Kuzey: Bobbing wooden Nordic skiff + 6 Animated Shimmering Emerald-Cyan-Violet Aurora Borealis Ribbons!
		if (bFeelBoatMesh)
		{
			const float Bob = 0.07f * std::sin(TimeSeconds * 1.5f);
			FSunturnDynamicState Skiff;
			Skiff.Id = 885;
			Skiff.AssetId = TEXT("pk_prg_boat");
			Skiff.Xform.Pos = FSunturnVecS(65.0f, -2.48f + Bob, 4.2f);
			Skiff.Xform.Rot = MakeRotation(12.0f, 0.0f, 2.8f * std::cos(TimeSeconds * 1.3f));
			Skiff.Xform.Scale = FSunturnVecS(0.90f, 0.90f, 0.90f);
			Skiff.bCastShadows = false;
			Out.Dynamics.Add(Skiff);
		}
		for (int32 A = 0; A < 6; ++A)
		{
			const float Wave = std::sin(TimeSeconds * 0.65f + float(A) * 1.15f);
			const float Ax = CamX - 10.5f + float(A) * 4.2f + 1.1f * Wave;
			const float Ay = CamY + 4.8f + 0.65f * std::cos(TimeSeconds * 0.55f + float(A) * 0.9f);
			FSunturnGlowState Aur;
			Aur.Id = 900 + A;
			Aur.Pos = FSunturnVecS(Ax, Ay, 11.5f + float(A % 2) * 2.5f);
			Aur.SizeX = 5.4f;
			Aur.SizeY = 3.2f;
			Aur.Color = (A % 3 == 0) ? FLinearColor(0.10f, 1.00f, 0.56f)
				: (A % 3 == 1) ? FLinearColor(0.12f, 0.88f, 0.96f)
				: FLinearColor(0.62f, 0.24f, 0.98f);
			Aur.Intensity = 0.42f + 0.18f * (0.5f + 0.5f * Wave);
			Aur.AngleDeg = 14.0f * Wave;
			DemoGlows.Add(Aur);
		}
	}
}
