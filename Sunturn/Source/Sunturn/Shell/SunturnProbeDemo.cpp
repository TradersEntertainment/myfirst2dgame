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
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"
#include "Containers/StringConv.h"
#include "Misc/FileHelper.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnLog.h"
#include "Shell/SunturnProbeSky.h"
#include "Shell/SunturnSpace.h"

#include "Core/st_json.h"
#include "Shell/Demo/st_demo.h"
#include "Shell/Demo/st_demo_replay.h"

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
	ExposureNightEv = SunturnFiles::GetNumber(Glow, "exposure_ev_night", 0.0f);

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
	if (Mark < 0 || Mark >= static_cast<int32>(DemoReplay.marks.size()))
	{
		return FString();
	}
	return SunturnFiles::Utf8ToString(DemoReplay.marks[std::size_t(Mark)].name);
}

bool FSunturnProbe::FinishDemoReplay()
{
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

	// ---- the prompt line (bottom centre): what E, a held E and Q would do now ----
	FString Prompt;
	FString PromptEn;
	auto AddPrompt = [this, &Prompt, &PromptEn](stdemo::Prompt Id)
	{
		if (Id == stdemo::Prompt::None)
		{
			return;
		}
		const FString Key = SunturnFiles::Utf8ToString(stdemo::prompt_name(Id));
		const FString* Words = DemoPrompts.Find(Key);
		Prompt += Prompt.IsEmpty() ? FString() : FString(TEXT("     "));
		Prompt += (Words != nullptr) ? *Words : Key;
		if (const FString* WordsEn = DemoPromptsEn.Find(Key))
		{
			PromptEn += PromptEn.IsEmpty() ? FString() : FString(TEXT("   \u00B7   "));
			PromptEn += *WordsEn;
		}
	};
	AddPrompt(F.prompt_tap);
	AddPrompt(F.prompt_hold);
	AddPrompt(F.prompt_q);
	// Above the help panel (which starts at y = 924 for four lines): at y = 930 the two overlapped.
	// Turkish first; the English words in a small line under them.
	if (!Prompt.IsEmpty())
	{
		UiRoundRect(Ui, 560.0f, 846.0f, 800.0f, 60.0f, 16.0f, Panel);
		UiText(Ui, Prompt, 960.0f, 852.0f, ESunturnFont::Ui, 24.0f, Cream, ESunturnAlign::Center);
		if (!PromptEn.IsEmpty())
		{
			UiText(Ui, PromptEn, 960.0f, 884.0f, ESunturnFont::Ui, 14.0f, CreamFaint, ESunturnAlign::Center);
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
