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
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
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
	// bBackHoldDone: stdemo::HoldToFire says R has just been held 0.33 s (keys_defaults): the lab's hands press,
	// the same input pad B gives (false when the key is not read).
	stdemo::LabInput FeelToLabInput(const FSunturnInput& Input, float ShapedStickX, bool bBackHoldDone)
	{
		stdemo::LabInput In;
		In.move = stdemo::lab_move(Input.LabKeysX, ShapedStickX);
		In.walk = Input.bHurry;   // Left Shift (the garden's hurry key) walks; the pad walks below 0.6 deflection
		In.down = Input.bDown;
		In.jump_held = Input.bJumpHeld;
		In.jump_pressed = Input.bJumpPressed;
		In.strike_held = Input.bStrikeHeld;
		In.strike_pressed = Input.bStrikePressed;
		In.cap_held = Input.bCapHeld;
		In.cap_pressed = Input.bCapPressed;
		In.hands_held = Input.bHandsHeld || bBackHoldDone;
		In.hands_pressed = Input.bHandsPressed || bBackHoldDone;
		In.pad = Input.bActionGamepad && !bBackHoldDone;   // an R hold is a keyboard press
		In.stick_x = Input.LabStickX;   // R5: the raw pad stick (0 in keys mode); a format-3 record keeps it at each strike press
		In.stick_y = Input.LabStickY;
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
			A.hands_pressed == B.hands_pressed;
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
			const stdemo::LabInput In = FeelToLabInput(Input, 0.0f, false);   // keys mode: no stick, no R hold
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
	const bool bFirst = !bFeelLab;
	bDemo = true;
	bFeelLab = true;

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
		FeelLab.init(Strip, Feel, FeelText);
		FeelLab.set_camera_params(Camera);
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
	DemoGlows.Reset();
	DemoMotes.Reset();
	Status += TEXT("; feel lab strip (phases A and B)");
}

void FSunturnProbe::PlaceFeelBackdrop(USunturnAssetLibrary& Library, FSunturnDiagnostics& Diag)
{
	FeelCardEmission.Reset();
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
	for (const stdemo::LabStatic& Card : CardStatics)
	{
		FSunturnPlacement Placement;
		Placement.AssetId = SunturnFiles::Utf8ToString(Card.asset);
		Placement.Xform.Pos = ToS(Card.pos);
		Placement.bCastShadows = Card.shadows;
		Statics.Add(Placement);
		FSunturnSlotEmission Emission;
		Emission.AssetId = Placement.AssetId;
		Emission.Slot = SunturnFiles::Utf8ToString(Card.slot);
		Emission.Color = FLinearColor(1.0f, 1.0f, 1.0f);
		Emission.Nits = Card.nits;
		FeelCardEmission.Add(Emission);
	}
	Diag.Info(FString::Printf(TEXT("feel lab: %d backdrop cards behind the strip, %d skipped (goal end hour %.2f)"),
		static_cast<int32>(CardStatics.size()), static_cast<int32>(Skipped.size()), double(FeelLab.goal_end_hour())));
}

void FSunturnProbe::UpdateFeelLab(float DeltaSeconds, const FSunturnInput& Input, FSunturnFrame& Out)
{
	const float Dt = FMath::Clamp(DeltaSeconds, 0.0f, 0.25f);
	if (Input.bToggleOverlay)
	{
		bFeelOverlay = !bFeelOverlay;
	}
	const float StickX = FeelStick.shape(Input.LabStickX, Input.LabStickY, Dt);
	const bool bBackHoldDone = FeelBackHold.update(Input.bBackKeyHeld, Dt);
	FeelLab.update(Dt, FeelToLabInput(Input, StickX, bBackHoldDone), FeelToLabKeys(Input));
	TimeSeconds += Dt;
	if (Input.PresetPressed != 0)
	{
		// The log names the choices (the screen never does, unless F1 is open: the owner chooses blind).
		UE_LOG(LogSunturn, Log, TEXT("lab %.1fs (step %d): key %d -> blind choices '%s' (run-up %d, length %d)"), TimeSeconds,
			static_cast<int32>(FeelLab.steps()), Input.PresetPressed, *SunturnFiles::Utf8ToString(FeelLab.preset()),
			FeelLab.runup_choice(), FeelLab.length_choice());
	}
	LogFeelLab();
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
	for (int32 Index = 0; Index < FeelLab.event_count(); ++Index)
	{
		const stdemo::LabEvent& Ev = FeelLab.event_at(Index);
		if (Ev.e.kind == st::BodyEventKind::Footstep)
		{
			continue;
		}
		UE_LOG(LogSunturn, Log, TEXT("lab %.2fs: %s"), double(Ev.step) / 120.0, *SunturnFiles::Utf8ToString(stdemo::lab_event_text(Ev)));
	}
	// Phase B: every strike event, and the cues of the feedback (the pattern started with its two peaks;
	// the sub-bass layer and the flash of 6.5, which this shell has no sound for yet: logged only).
	for (int32 Index = 0; Index < FeelLab.strike_event_count(); ++Index)
	{
		const stdemo::LabStrikeEvent& Ev = FeelLab.strike_event_at(Index);
		UE_LOG(LogSunturn, Log, TEXT("lab %.2fs: %s"), double(Ev.step) / 120.0,
			*SunturnFiles::Utf8ToString(stdemo::lab_strike_event_text(Ev, FeelLab.world())));
	}
	for (int32 Index = 0; Index < FeelLab.cue_count(); ++Index)
	{
		UE_LOG(LogSunturn, Log, TEXT("lab feedback: %s"), *SunturnFiles::Utf8ToString(stdemo::lab_cue_text(FeelLab.cue_at(Index), FeelLab.world())));
	}
	// A stand-in contact sound until the strike has its own (ACTION 6.5: the sound carries the weight on a
	// keyboard): one click per contact pattern and one per delayed flash (the refusal's "no" clicks twice).
	// The director plays them through the verified one-shot path (USunturnAudio::PlayUi).
	FeelSounds.Reset();
	for (int32 Index = 0; Index < FeelLab.contact_clicks() && Index < 4; ++Index)
	{
		FeelSounds.Add(FString(TEXT("ui_select")));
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
	if (!bFeelRecording || FeelSessionPath.IsEmpty() || FeelSavedSteps == FeelSession.step_count())
	{
		return;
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
	// ---- sky (the probe's own day table at the file's start hour; pass J-2: slid to dusk when every lamp burns) ----
	SunturnProbeSky::Evaluate(FeelLab.goal_sky_hour(Hour), Out.Sky, Lamp, Daylight);
	// Pass K2: probe_feel.json "look" over the hour (fog, grade, the moon light as the play plane's key);
	// absent fields keep the hour's values. Field assignments only: the rig applies them as before.
	if (bFeelBackdrop && FeelLook.any())
	{
		stdemo::LabSkyFields Look;
		Look.fog_density = Out.Sky.FogDensity;
		Look.fog_color = ToLook(Out.Sky.FogColor);
		Look.sky_light_intensity = Out.Sky.SkyLightIntensity;
		Look.sky_light_tint = ToLook(Out.Sky.SkyLightTint);
		Look.exposure_bias_ev = Out.Sky.ExposureBiasEv;
		Look.grade_temperature_k = Out.Sky.GradeTemperatureK;
		Look.grade_tint = Out.Sky.GradeTint;
		Look.grade_saturation = Out.Sky.GradeSaturation;
		Look.grade_contrast = Out.Sky.GradeContrast;
		Look.grade_gain = ToLook(Out.Sky.GradeGain);
		Look.grade_shadow_tint = ToLook(Out.Sky.GradeShadowTint);
		Look.grade_highlight_tint = ToLook(Out.Sky.GradeHighlightTint);
		Look.moon_lux = Out.Sky.MoonLux;
		Look.moon_color = ToLook(Out.Sky.MoonColor);
		Look.moon_elevation_deg = Out.Sky.MoonElevationDeg;
		Look.moon_dir = st::Vec3{Out.Sky.MoonDir.X, Out.Sky.MoonDir.Y, Out.Sky.MoonDir.Z};
		stdemo::apply_lab_look(FeelLook, Look);
		Out.Sky.FogDensity = Look.fog_density;
		Out.Sky.FogColor = FromLook(Look.fog_color);
		Out.Sky.SkyLightIntensity = Look.sky_light_intensity;
		Out.Sky.SkyLightTint = FromLook(Look.sky_light_tint);
		Out.Sky.ExposureBiasEv = Look.exposure_bias_ev;
		Out.Sky.GradeTemperatureK = Look.grade_temperature_k;
		Out.Sky.GradeTint = Look.grade_tint;
		Out.Sky.GradeSaturation = Look.grade_saturation;
		Out.Sky.GradeContrast = Look.grade_contrast;
		Out.Sky.GradeGain = FromLook(Look.grade_gain);
		Out.Sky.GradeShadowTint = FromLook(Look.grade_shadow_tint);
		Out.Sky.GradeHighlightTint = FromLook(Look.grade_highlight_tint);
		Out.Sky.MoonLux = Look.moon_lux;
		Out.Sky.MoonColor = FromLook(Look.moon_color);
		Out.Sky.MoonElevationDeg = Look.moon_elevation_deg;
		Out.Sky.MoonDir = ToS(Look.moon_dir);
	}

	// ---- camera (TECH_SPEC 8: 21 m, FOV 24.7; the lab frames it, ACTION 6.3) ----
	const stdemo::LabCameraView& Cam = FeelLab.camera();
	Out.Camera.Pos = ToS(Cam.pos);
	Out.Camera.Target = ToS(Cam.target);
	Out.Camera.FovVDeg = Cam.fov_v;
	Out.Camera.FocusDistanceM = Cam.focus_m;
	Out.Camera.ApertureFstop = Cam.fstop;
	Out.Camera.SensorWidthMm = Cam.sensor_mm;

	// ---- the strip: statics (probe_feel.json "statics") only when they changed ----
	if (AppliedStaticRevision != StaticRevision)
	{
		Out.Statics = Statics;
		Out.StaticEmission = FeelCardEmission;   // pass K: the cards' emit_card strengths
		Out.StaticRevision = StaticRevision;
		AppliedStaticRevision = StaticRevision;
	}

	// ---- the mannequin: Tier 0 blocked poses and the coat tail, as engine shapes ----
	// (body stage 2: with her body worn only the pole's parts; her body is the skeletal mesh, Out.Body below)
	FeelLab.world_view(FeelWorld);
	const bool bBodyShown = FeelWorld.body.count > 0 && !FeelBodyAsset.IsEmpty();
	Out.Dynamics.Reset();
	const stdemo::LabPose& Pose = FeelLab.pose();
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
	Out.Lights.Reset();
	Out.Ambience.Reset();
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
	for (int32 Index = 0; Index < FeelWorld.glow_count && Index < stdemo::lab_max_glows; ++Index)
	{
		const stdemo::LabGlow& G = FeelWorld.glows[std::size_t(Index)];
		FSunturnGlowState Glow;
		Glow.Id = 600 + G.id;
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
		Light.Id = 5100 + L.id;
		Light.Pos = ToS(L.pos);
		Light.Color = FLinearColor(L.r, L.g, L.b);
		Light.IntensityCd = L.candela;
		Light.RadiusM = L.radius;
		Light.SourceRadiusM = 0.02f;
		Light.bShadows = false;
		Out.Lights.Add(Light);
	}

	// ---- body stage 2: her pose for the director's SunturnBody (names only when the decision changed) ----
	Out.Body.bShown = bBodyShown;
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
	// Pass K / K2: the words are cream whenever the sky is dark (a picture behind the strip, the goal's end, or
	// a dark hour; stdemo::lab_words_cream): the dark ink would vanish into it.
	const bool bGoalDone = FeelLab.goal().stage == stdemo::GoalStage::Done;
	const bool bCreamInk = stdemo::lab_words_cream(bFeelBackdrop, bGoalDone, FeelLab.goal_sky_hour(Hour));
	const FColor Ink = bCreamInk ? FColor(244, 233, 208, 255) : FColor(46, 44, 40, 255);
	const FColor InkFaint = bCreamInk ? FColor(244, 233, 208, 190) : FColor(46, 44, 40, 170);
	const FColor Cream(244, 233, 208, 255);
	const FColor CreamFaint(244, 233, 208, 160);
	const FColor Brass(200, 160, 80, 255);
	const FColor Panel(20, 22, 30, 150);
	auto Word = [this](const TCHAR* Key) -> FString
	{
		const FString* Found = FeelTexts.Find(FString(Key));
		return (Found != nullptr) ? *Found : FString();
	};

	// ---- the goal's lines are read first: the plate behind the words is sized by them ----
	std::vector<std::string> GoalLines;
	FeelLab.goal_lines(GoalLines);
	// PC round K2 (2026-11-29): with the street's picture behind the strip the words at the top left stood on a lit
	// window at the goal's end and could not be read. They get the dark plate the key legend already has.
	if (bFeelBackdrop)
	{
		const float PlateBottom = GoalLines.empty() ? 100.0f : 114.0f + 34.0f * float(GoalLines.size());
		UiRoundRect(Ui, 32.0f, 18.0f, 904.0f, PlateBottom - 18.0f, 14.0f, Panel);
	}

	// ---- title (top left): a test rig, not the look of the game ----
	UiText(Ui, Word(TEXT("title")), 48.0f, 30.0f, ESunturnFont::Title, 30.0f, Ink, ESunturnAlign::Left);
	UiText(Ui, Word(TEXT("not_game")) + TEXT("   ") + Word(TEXT("title_en")) + TEXT(" \u00B7 ") + Word(TEXT("not_game_en")), 48.0f, 72.0f,
		ESunturnFont::Ui, 15.0f, InkFaint, ESunturnAlign::Left);

	// ---- pass J-2: the goal's line under the title (Turkish first) and a lamp's hint beside the lamp ----
	{
		const bool bDusk = bCreamInk;   // the sky darkens (or is dark): cream on it
		for (std::size_t Index = 0; Index < GoalLines.size(); ++Index)
		{
			UiText(Ui, SunturnFiles::Utf8ToString(GoalLines[Index]), 48.0f, 112.0f + 34.0f * float(Index), ESunturnFont::Ui,
				(Index == 0) ? 26.0f : 18.0f, (Index == 0) ? (bDusk ? Cream : Ink) : (bDusk ? CreamFaint : InkFaint), ESunturnAlign::Left);
		}
		std::string HintText;
		st::Vec3 HintAt;
		float HintX = 0.0f;
		float HintY = 0.0f;
		if (FeelLab.goal_hint(HintText, HintAt) && FeelLab.project(HintAt, HintX, HintY))
		{
			UiText(Ui, SunturnFiles::Utf8ToString(HintText), HintX, HintY - 28.0f, ESunturnFont::Ui, 16.0f, Ink, ESunturnAlign::Center);
		}
	}

	// ---- small state lines (top right): recording, replay, the action-zone camera ----
	float RightY = 30.0f;
	if (bReplayStarted && !bReplayFinished)
	{
		UiText(Ui, Word(TEXT("replay")) + TEXT("  \u00B7  ") + Word(TEXT("replay_en")), 1872.0f, RightY, ESunturnFont::Ui, 18.0f, Ink, ESunturnAlign::Right);
		RightY += 26.0f;
	}
	else if (bFeelRecording)
	{
		UiCircle(Ui, 1660.0f, RightY + 10.0f, 5.0f, 0.0f, FColor(170, 60, 50, 200));
		UiText(Ui, Word(TEXT("recording")), 1872.0f, RightY, ESunturnFont::Ui, 14.0f, InkFaint, ESunturnAlign::Right);
		RightY += 22.0f;
	}
	if (FeelLab.camera().zone)
	{
		UiText(Ui, Word(TEXT("camera_zone")) + TEXT(" \u00B7 ") + Word(TEXT("camera_zone_en")), 1872.0f, RightY, ESunturnFont::Ui, 14.0f, InkFaint,
			ESunturnAlign::Right);
	}

	// ---- "setting chosen" for a second after keys 1-5, never which one (the owner chooses blind) ----
	if (FeelLab.preset_flash())
	{
		UiRoundRect(Ui, 760.0f, 110.0f, 400.0f, 64.0f, 16.0f, Panel);
		UiText(Ui, Word(TEXT("preset_changed")), 960.0f, 116.0f, ESunturnFont::Ui, 26.0f, Cream, ESunturnAlign::Center);
		UiText(Ui, Word(TEXT("preset_changed_en")), 960.0f, 150.0f, ESunturnFont::Ui, 14.0f, CreamFaint, ESunturnAlign::Center);
	}

	// ---- zones 2 and 3 are not built in this phase: say so when the camera looks there ----
	const int32 Zone = FeelLab.zone_in_view();
	if (Zone >= 2)
	{
		const FString Key = (Zone == 2) ? FString(TEXT("zone2")) : FString(TEXT("zone3"));
		UiText(Ui, Word(*Key), 48.0f, 984.0f, ESunturnFont::Ui, 20.0f, Ink, ESunturnAlign::Left);
		UiText(Ui, Word(*(Key + TEXT("_en"))), 48.0f, 1012.0f, ESunturnFont::Ui, 14.0f, InkFaint, ESunturnAlign::Left);
	}

	// ---- the rumble test page (phase 0), Turkish line then its English line ----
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

	// ---- F1: the live numbers (right) and the body box drawn around her ----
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

	// ---- notices (F9) as in the garden ----
	if (Info.NoticeLines.Num() > 0)
	{
		const float Top = 520.0f;
		UiRoundRect(Ui, 180.0f, Top, 1560.0f, 30.0f * float(Info.NoticeLines.Num()) + 36.0f, 22.0f, FColor(70, 22, 48, 205));
		for (int32 Index = 0; Index < Info.NoticeLines.Num(); ++Index)
		{
			UiText(Ui, Info.NoticeLines[Index], 960.0f, Top + 18.0f + 30.0f * float(Index), ESunturnFont::Ui, 22.0f, Cream, ESunturnAlign::Center);
		}
	}

	// ---- the keys (bottom right, Turkish first, the English line small) ----
	if (FeelHelp.Num() > 0)
	{
		const FString HelpEn = Word(TEXT("help_en"));
		const int32 Count = FeelHelp.Num() + (HelpEn.IsEmpty() ? 0 : 1);
		const float W = 1000.0f;
		const float X = 1920.0f - 32.0f - W;
		const float Top = 1080.0f - 32.0f - 26.0f * float(Count) - 20.0f;
		UiRoundRect(Ui, X, Top, W, 26.0f * float(Count) + 20.0f, 14.0f, Panel);
		for (int32 Index = 0; Index < FeelHelp.Num(); ++Index)
		{
			UiText(Ui, FeelHelp[Index], X + 16.0f, Top + 10.0f + 26.0f * float(Index), ESunturnFont::Ui, 17.0f, Cream, ESunturnAlign::Left);
		}
		if (!HelpEn.IsEmpty())
		{
			UiText(Ui, HelpEn, X + 16.0f, Top + 10.0f + 26.0f * float(FeelHelp.Num()), ESunturnFont::Ui, 13.0f, CreamFaint, ESunturnAlign::Left);
		}
	}
}
