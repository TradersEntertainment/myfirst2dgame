// SunturnProbeKf1.cpp - KF1, the first frame of the new look (docs/handoff/briefs/kf1_pc_round.md).
//
// probe_kf1.json places the frame as statics; its "kf1" block (lights, cameras, atmosphere, grade, hour,
// runtime materials) is read here into a fixed frame: no walking figure, no built-in lantern, no hour
// turning (-SunturnHour is ignored), the camera from -SunturnCam=<key>. Units as the rest of the shell:
// metres in S space, lights in candela (local) and lux (sun, moon), colours "#RRGGBB" sRGB.
//
// Light colours are normalised to their brightest channel (the intensity carries the brightness, as in
// the engine); emission colours are written as given (glTF: emissive = EmissiveFactor * EmissiveStrength).
// The few values that only the engine picture can decide (exposure, sky light, sky brightness, the
// lantern's halo) start from the defaults below, can be put into the file as "kf1.engine" and can be
// overridden on the command line (-SunturnKf1Ev= ...) for tuning without a rebuild.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnSpace.h"

#include "Core/st_json.h"

#include <cmath>
#include <cstddef>

namespace
{
	// What the file cannot say, tuned on the engine frames of PC round 9 (docs/handoff/pc_runs/2026-11-27/kf1/):
	// with these frame A measures as the Blender previz (moonlit wall OKLab L 0.273 vs 0.271, cobbles 0.157 vs
	// 0.164, sky 0.280 vs 0.260, pool wall 0.866 vs 0.895). Override with "kf1.engine" or -SunturnKf1*=.
	const float DefaultManualEv = -2.0f;          // white at 1.2 * 2^2 = 4.8 nits: the honey pool just below white
	const float DefaultSkyLight = 3.0f;           // the sky light's scale on the captured night sky
	const float DefaultSkyLuminance = 100.0f;     // the moonlit atmosphere is ~100x darker than the previz sky
	const FLinearColor DefaultRayleigh = FLinearColor(0.30f, 0.45f, 1.0f);   // Earth's (0.175, 0.41, 1) is too saturated
	const float DefaultLanternHalo = 0.3f;        // the lantern's share of the volumetric fog (engine default 1)
	const float SpotInnerShare = 0.5f;            // inner cone = half the outer cone (soft enamel shade)

	FLinearColor HexToLinear(const FString& Hex, const FLinearColor& Default)
	{
		FColor Srgb;
		if (!SunturnFiles::ParseHexColor(Hex, Srgb))
		{
			return Default;
		}
		return FLinearColor(Srgb);   // sRGB -> linear
	}

	FLinearColor Normalised(const FLinearColor& C)
	{
		const float M = FMath::Max3(C.R, C.G, C.B);
		return (M > 1.0e-6f) ? FLinearColor(C.R / M, C.G / M, C.B / M) : FLinearColor(1.0f, 1.0f, 1.0f);
	}

	FSunturnVecS NormalisedVec(const FSunturnVecS& V, const FSunturnVecS& Default)
	{
		const float L = std::sqrt(V.X * V.X + V.Y * V.Y + V.Z * V.Z);
		return (L > 1.0e-6f) ? FSunturnVecS(V.X / L, V.Y / L, V.Z / L) : Default;
	}

	float Length(const FSunturnVecS& A, const FSunturnVecS& B)
	{
		const float Dx = A.X - B.X;
		const float Dy = A.Y - B.Y;
		const float Dz = A.Z - B.Z;
		return std::sqrt(Dx * Dx + Dy * Dy + Dz * Dz);
	}

	// "#RRGGBB" with a share: [colour, share] in the grade block.
	bool ReadTint(const st::json::Value* Grade, const char* Field, FLinearColor& OutColor, float& OutShare)
	{
		const st::json::Value* Pair = SunturnFiles::GetArrayField(Grade, Field);
		if (Pair == nullptr || Pair->size() < 2 || !Pair->at(0).is_string() || !Pair->at(1).is_number())
		{
			return false;
		}
		OutColor = HexToLinear(SunturnFiles::Utf8ToString(Pair->at(0).as_string()), FLinearColor(0.0f, 0.0f, 0.0f));
		OutShare = Pair->at(1).as_float(0.0f);
		return true;
	}

	// The name after the set prefix: "sat_door_lantern" -> "door_lantern".
	FString AfterPrefix(const FString& Id)
	{
		int32 Underscore = INDEX_NONE;
		return Id.FindChar(TEXT('_'), Underscore) ? Id.Mid(Underscore + 1) : Id;
	}

	// The probe's statics name their meshes ("sat_door_lantern"); the runtime materials name a thing
	// ("lantern"). Pass 0: an explicit "asset" or the asset whose name after the prefix IS the key
	// ("lokum_lantern"); pass 1: the one unclaimed asset ending in "_<key>" ("door_lantern"); pass 2: the one
	// unclaimed asset starting with "<key>_" ("bakery_corner"). Empty: none or several.
	FString ResolveMaterialAsset(int32 Pass, const FString& Key, const st::json::Value* Entry, const TArray<FString>& Ids,
		const TSet<FString>& Claimed)
	{
		if (Pass == 0)
		{
			const FString Explicit = SunturnFiles::GetString(Entry, "asset", FString());
			if (!Explicit.IsEmpty())
			{
				return Explicit;
			}
			for (const FString& Id : Ids)
			{
				if (AfterPrefix(Id) == Key)
				{
					return Id;
				}
			}
			return FString();
		}
		FString Found;
		int32 Count = 0;
		for (const FString& Id : Ids)
		{
			const FString R = AfterPrefix(Id);
			const bool bHit = (Pass == 1) ? R.EndsWith(TEXT("_") + Key) : R.StartsWith(Key + TEXT("_"));
			if (bHit && !Claimed.Contains(Id))
			{
				Found = Id;
				++Count;
			}
		}
		return (Count == 1) ? Found : FString();
	}
}

void FSunturnProbe::LoadKf1(const st::json::Value* Root, FSunturnDiagnostics& Diag)
{
	Kf1 = FSunturnKf1();
	const st::json::Value* K = SunturnFiles::GetObjectField(Root, "kf1");
	if (K == nullptr)
	{
		return;
	}
	Kf1.bActive = true;
	if (const st::json::Value* Texts = SunturnFiles::GetObjectField(Root, "texts"))
	{
		Kf1.Title = SunturnFiles::GetString(Texts, "title", FString());
	}
	FSunturnSkyState& S = Kf1.Sky;

	// ---- hour: fixed (the sky's hour; the pool keeps its own, which only the materials show) ----
	if (const st::json::Value* HourObj = SunturnFiles::GetObjectField(K, "hour"))
	{
		S.Hour = SunturnFiles::GetNumber(HourObj, "sky", 5.0f);
	}

	// ---- lights ----
	S.SunLux = 0.0f;
	S.MoonLux = 0.0f;
	S.CloudCoverage = 0.0f;
	int32 NextId = 101;
	if (const st::json::Value* Lights = SunturnFiles::GetArrayField(K, "lights"))
	{
		for (std::size_t Index = 0; Index < Lights->size(); ++Index)
		{
			const st::json::Value* L = &Lights->at(Index);
			const FString Name = SunturnFiles::GetString(L, "name", FString());
			const FString Type = SunturnFiles::GetString(L, "type", FString());
			const FLinearColor Color = Normalised(HexToLinear(SunturnFiles::GetString(L, "color", FString()), FLinearColor(1.0f, 1.0f, 1.0f)));
			if (Type == TEXT("sun"))
			{
				const float Lux = FMath::Max(0.0f, SunturnFiles::GetNumber(L, "lux", 0.0f));
				FSunturnVecS Toward;
				if (Name == TEXT("moon") && SunturnFiles::GetVec3(L, "toward", Toward))
				{
					S.MoonDir = NormalisedVec(Toward, FSunturnVecS(0.0f, 1.0f, 0.0f));
					S.MoonElevationDeg = FMath::RadiansToDegrees(std::asin(FMath::Clamp(S.MoonDir.Y, -1.0f, 1.0f)));
					S.MoonLux = Lux;
					S.MoonColor = Color;
				}
				else
				{
					// The sun: below the horizon and off (no dawn seam: the rig's twilight floor is 0 at -16 deg and below).
					const float Elevation = SunturnFiles::GetNumber(L, "elevation_deg", -21.0f);
					const float E = FMath::DegreesToRadians(Elevation);
					S.SunDir = FSunturnVecS(0.0f, std::sin(E), std::cos(E));
					S.SunElevationDeg = Elevation;
					S.SunLux = Lux;
					S.SunColor = Color;
				}
			}
			else if (Type == TEXT("sky"))
			{
				// The engine's sky light takes its colour from the captured sky, so the sky's hue is set on the
				// atmosphere (Rayleigh colour, tuned to the previz) and the sky light stays untinted. The file's
				// sky "color" and the visible zenith / horizon colours are kept for the report only (the rig
				// draws the physical sky; it has no gradient or star layer).
				S.SkyLightTint = FLinearColor(1.0f, 1.0f, 1.0f);
				if (const st::json::Value* Visible = SunturnFiles::GetObjectField(L, "visible"))
				{
					S.ZenithColor = HexToLinear(SunturnFiles::GetString(Visible, "zenith", FString()), S.ZenithColor);
					S.HorizonColor = HexToLinear(SunturnFiles::GetString(Visible, "horizon", FString()), S.HorizonColor);
					S.StarVisibility = SunturnFiles::GetBool(Visible, "stars", false) ? 1.0f : 0.0f;
				}
			}
			else if (Type == TEXT("point") || Type == TEXT("spot"))
			{
				FSunturnLightState Light;
				Light.Id = NextId++;
				Light.bSpot = (Type == TEXT("spot"));
				SunturnFiles::GetVec3(L, "pos", Light.Pos);
				Light.Color = Color;
				Light.IntensityCd = FMath::Max(0.0f, SunturnFiles::GetNumber(L, "cd", 0.0f));
				Light.RadiusM = FMath::Max(0.1f, SunturnFiles::GetNumber(L, "radius", 4.0f));
				Light.SourceRadiusM = FMath::Max(0.0f, SunturnFiles::GetNumber(L, "source_radius", 0.02f));
				Light.bShadows = SunturnFiles::GetBool(L, "shadow", false);
				if (Light.bSpot)
				{
					FSunturnVecS Dir(0.0f, -1.0f, 0.0f);
					SunturnFiles::GetVec3(L, "direction", Dir);
					Light.Dir = NormalisedVec(Dir, FSunturnVecS(0.0f, -1.0f, 0.0f));
					Light.OuterConeDeg = FMath::Clamp(0.5f * SunturnFiles::GetNumber(L, "cone_deg", 70.0f), 1.0f, 80.0f);
					Light.InnerConeDeg = SpotInnerShare * Light.OuterConeDeg;
				}
				if (Name == TEXT("lantern"))
				{
					Kf1.LanternLightIndex = Kf1.Lights.Num();
					Light.VolumetricScattering = DefaultLanternHalo;
				}
				Kf1.Lights.Add(Light);
			}
		}
	}

	// ---- cameras ----
	if (const st::json::Value* Cameras = SunturnFiles::GetObjectField(K, "cameras"))
	{
		for (std::size_t Index = 0; Index < Cameras->size(); ++Index)
		{
			const st::json::Member& Item = Cameras->member(Index);
			const st::json::Value* C = &Item.value;
			FSunturnKf1Camera Cam;
			SunturnFiles::GetVec3(C, "pos", Cam.Pos);
			SunturnFiles::GetVec3(C, "look_at", Cam.LookAt);
			Cam.VFovDeg = SunturnFiles::GetNumber(C, "vfov_deg", Cam.VFovDeg);
			Cam.SensorWidthMm = SunturnFiles::GetNumber(C, "sensor_width_mm", Cam.SensorWidthMm);
			Cam.Fstop = SunturnFiles::GetNumber(C, "fstop", Cam.Fstop);
			Cam.FocusM = SunturnFiles::GetNumber(C, "focus_m", Length(Cam.Pos, Cam.LookAt));
			Cam.Letterbox = SunturnFiles::GetNumber(C, "letterbox", 0.0f);
			Kf1.Cameras.Add(SunturnFiles::Utf8ToString(Item.key), Cam);
		}
	}
	if (!Kf1.Cameras.Contains(Kf1.CameraKey) && Kf1.Cameras.Num() > 0)
	{
		for (const auto& Pair : Kf1.Cameras)
		{
			Kf1.CameraKey = Pair.Key;
			break;
		}
	}

	// ---- atmosphere: height fog, volumetric fog ----
	if (const st::json::Value* Atmosphere = SunturnFiles::GetObjectField(K, "atmosphere"))
	{
		if (const st::json::Value* Fog = SunturnFiles::GetObjectField(Atmosphere, "height_fog"))
		{
			S.FogDensity = SunturnFiles::GetNumber(Fog, "density", S.FogDensity);
			S.FogHeightFalloff = SunturnFiles::GetNumber(Fog, "height_falloff", S.FogHeightFalloff);
			S.FogColor = HexToLinear(SunturnFiles::GetString(Fog, "inscattering", FString()), S.FogColor);
			S.FogStartM = SunturnFiles::GetNumber(Fog, "start", 0.0f);
		}
		if (const st::json::Value* Volumetric = SunturnFiles::GetObjectField(Atmosphere, "volumetric"))
		{
			S.FogVolumetric = 1.0f;
			S.FogScatteringDistribution = SunturnFiles::GetNumber(Volumetric, "forward_scattering", 0.3f);
			S.FogAlbedo = HexToLinear(SunturnFiles::GetString(Volumetric, "albedo", FString()), S.FogAlbedo);
			S.FogExtinctionScale = 1.0f;        // the engine default (the rig's derived value would be 3)
			S.DirectionalVolumetric = 1.0f;     // the engine default
		}
	}

	// ---- grade ----
	if (const st::json::Value* Grade = SunturnFiles::GetObjectField(K, "grade"))
	{
		S.GradeTemperatureK = SunturnFiles::GetNumber(Grade, "white_balance_k", 6500.0f);
		S.GradeTint = 0.0f;
		S.GradeContrast = SunturnFiles::GetNumber(Grade, "contrast", 1.0f);
		S.GradeSaturation = SunturnFiles::GetNumber(Grade, "saturation", 1.0f);
		S.GradeGain = FLinearColor(1.0f, 1.0f, 1.0f);
		FLinearColor TintColor;
		float Share = 0.0f;
		if (ReadTint(Grade, "shadow_tint", TintColor, Share))
		{
			S.GradeShadowTint = FLinearColor(TintColor.R * Share, TintColor.G * Share, TintColor.B * Share);   // an offset in the shadows
		}
		if (ReadTint(Grade, "highlight_tint", TintColor, Share))
		{
			// The rig multiplies the highlights by 1 + tint: lean them toward the colour by the share.
			S.GradeHighlightTint = FLinearColor((TintColor.R - 1.0f) * Share, (TintColor.G - 1.0f) * Share, (TintColor.B - 1.0f) * Share);
		}
		if (const st::json::Value* Bloom = SunturnFiles::GetObjectField(Grade, "bloom"))
		{
			S.BloomIntensity = SunturnFiles::GetNumber(Bloom, "intensity", S.BloomIntensity);
			S.BloomThreshold = SunturnFiles::GetNumber(Bloom, "threshold", S.BloomThreshold);
		}
		S.Vignette = SunturnFiles::GetNumber(Grade, "vignette", S.Vignette);
		S.Grain = SunturnFiles::GetNumber(Grade, "grain", S.Grain);
		// "chromatic_aberration" 0 and "lens_dirt" 0: the rig always has no fringe and no dirt mask.
	}

	// ---- what the engine picture decides (optional "kf1.engine"; the command line can override) ----
	S.bManualExposure = true;
	S.ManualExposureBiasEv = DefaultManualEv;
	S.SkyLightIntensity = DefaultSkyLight;
	S.SkyLuminanceFactor = FLinearColor(DefaultSkyLuminance, DefaultSkyLuminance, DefaultSkyLuminance);
	S.RayleighScattering = DefaultRayleigh;
	if (const st::json::Value* Engine = SunturnFiles::GetObjectField(K, "engine"))
	{
		FSunturnVecS Rayleigh;
		if (SunturnFiles::GetVec3(Engine, "rayleigh", Rayleigh))
		{
			S.RayleighScattering = FLinearColor(Rayleigh.X, Rayleigh.Y, Rayleigh.Z);
		}
		S.ManualExposureBiasEv = SunturnFiles::GetNumber(Engine, "exposure_bias_ev", S.ManualExposureBiasEv);
		S.SkyLightIntensity = SunturnFiles::GetNumber(Engine, "sky_light_intensity", S.SkyLightIntensity);
		const float Lum = SunturnFiles::GetNumber(Engine, "sky_luminance_factor", DefaultSkyLuminance);
		S.SkyLuminanceFactor = FLinearColor(Lum, Lum, Lum);
		if (Kf1.Lights.IsValidIndex(Kf1.LanternLightIndex))
		{
			Kf1.Lights[Kf1.LanternLightIndex].VolumetricScattering =
				SunturnFiles::GetNumber(Engine, "lantern_volumetric", DefaultLanternHalo);
		}
	}

	// ---- runtime materials -> slot emissions on statics ----
	if (const st::json::Value* Materials = SunturnFiles::GetObjectField(K, "runtime_materials"))
	{
		TArray<FString> Ids;
		for (const FSunturnPlacement& P : Statics)
		{
			Ids.AddUnique(P.AssetId);
		}
		// Resolve every key first (exact names claim their asset before any looser match is tried).
		TArray<FString> Resolved;
		Resolved.SetNum(int32(Materials->size()));
		TSet<FString> Claimed;
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			for (std::size_t Index = 0; Index < Materials->size(); ++Index)
			{
				if (!Resolved[int32(Index)].IsEmpty())
				{
					continue;
				}
				const st::json::Member& Item = Materials->member(Index);
				const FString Found = ResolveMaterialAsset(Pass, SunturnFiles::Utf8ToString(Item.key), &Item.value, Ids, Claimed);
				if (!Found.IsEmpty())
				{
					Resolved[int32(Index)] = Found;
					Claimed.Add(Found);
				}
			}
		}
		for (std::size_t Index = 0; Index < Materials->size(); ++Index)
		{
			const st::json::Member& Item = Materials->member(Index);
			const FString Key = SunturnFiles::Utf8ToString(Item.key);
			const FString Asset = Resolved[int32(Index)];
			if (Asset.IsEmpty())
			{
				Diag.Warn(FString::Printf(TEXT("kf1 runtime material '%s': no single static asset matches (add \"asset\")"), *Key));
				continue;
			}
			auto AddSlot = [this, &Asset](const FString& Slot, const st::json::Value* Def)
			{
				FSunturnSlotEmission E;
				E.AssetId = Asset;
				E.Slot = Slot;
				E.Color = HexToLinear(SunturnFiles::GetString(Def, "color", FString()), FLinearColor(1.0f, 1.0f, 1.0f));
				E.Nits = SunturnFiles::GetNumber(Def, "nits", 0.0f);
				Kf1.Emission.Add(E);
			};
			if (const st::json::Value* Glass = SunturnFiles::GetObjectField(&Item.value, "glass"))
			{
				AddSlot(TEXT("glass"), Glass);
			}
			if (const st::json::Value* Emit = SunturnFiles::GetObjectField(&Item.value, "emit"))
			{
				for (std::size_t Slot = 0; Slot < Emit->size(); ++Slot)
				{
					const st::json::Member& SlotItem = Emit->member(Slot);
					AddSlot(SunturnFiles::Utf8ToString(SlotItem.key), &SlotItem.value);
				}
			}
			Diag.Info(FString::Printf(TEXT("kf1 runtime material '%s' -> %s"), *Key, *Asset));
		}
	}

	Diag.Info(FString::Printf(TEXT("kf1: %d local lights, %d cameras (default %s), %d slot emissions; %s"),
		Kf1.Lights.Num(), Kf1.Cameras.Num(), *Kf1.CameraKey, Kf1.Emission.Num(), *DescribeKf1()));
}

bool FSunturnProbe::SetKf1Camera(const FString& Key)
{
	if (!Kf1.Cameras.Contains(Key))
	{
		return false;
	}
	Kf1.CameraKey = Key;
	return true;
}

void FSunturnProbe::SetKf1CameraLook(const FSunturnVecS& LookAt)
{
	Kf1.bLookOverride = true;
	Kf1.LookOverride = LookAt;
}

void FSunturnProbe::SetKf1CameraFov(float VFovDeg)
{
	Kf1.FovOverride = FMath::Clamp(VFovDeg, 1.0f, 120.0f);
}

void FSunturnProbe::SetKf1Tuning(const TCHAR* Name, float Value)
{
	FSunturnSkyState& S = Kf1.Sky;
	const FString N(Name);
	if (N == TEXT("ev"))
	{
		S.ManualExposureBiasEv = Value;
	}
	else if (N == TEXT("sky"))
	{
		S.SkyLightIntensity = FMath::Max(0.0f, Value);
	}
	else if (N == TEXT("skylum"))
	{
		const float V = FMath::Max(0.0f, Value);
		S.SkyLuminanceFactor = FLinearColor(V, V, V);
	}
	else if (N == TEXT("halo") && Kf1.Lights.IsValidIndex(Kf1.LanternLightIndex))
	{
		Kf1.Lights[Kf1.LanternLightIndex].VolumetricScattering = FMath::Max(0.0f, Value);
	}
}

void FSunturnProbe::SetKf1Rayleigh(const FLinearColor& Rayleigh)
{
	Kf1.Sky.RayleighScattering = FLinearColor(FMath::Max(0.0f, Rayleigh.R), FMath::Max(0.0f, Rayleigh.G), FMath::Max(0.0f, Rayleigh.B));
}

FString FSunturnProbe::DescribeKf1() const
{
	const FSunturnSkyState& S = Kf1.Sky;
	const float Halo = Kf1.Lights.IsValidIndex(Kf1.LanternLightIndex) ? Kf1.Lights[Kf1.LanternLightIndex].VolumetricScattering : -1.0f;
	return FString::Printf(TEXT("camera %s%s, manual exposure bias %.2f EV, sky light %.3f, sky luminance %.3f, rayleigh (%.3f, %.3f, %.3f), lantern volumetric %.2f, moon %.2f lux"),
		*Kf1.CameraKey, Kf1.bLookOverride || Kf1.FovOverride > 0.0f ? TEXT(" (aimed)") : TEXT(""), S.ManualExposureBiasEv,
		S.SkyLightIntensity, S.SkyLuminanceFactor.R, S.RayleighScattering.R, S.RayleighScattering.G, S.RayleighScattering.B,
		Halo, S.MoonLux);
}

void FSunturnProbe::UpdateKf1(FSunturnFrame& Out)
{
	Out.Sky = Kf1.Sky;

	const FSunturnKf1Camera* Cam = Kf1.Cameras.Find(Kf1.CameraKey);
	if (Cam != nullptr)
	{
		Out.Camera.Pos = Cam->Pos;
		Out.Camera.Target = Kf1.bLookOverride ? Kf1.LookOverride : Cam->LookAt;
		Out.Camera.FovVDeg = (Kf1.FovOverride > 0.0f) ? Kf1.FovOverride : Cam->VFovDeg;
		Out.Camera.FocusDistanceM = Kf1.bLookOverride ? Length(Cam->Pos, Kf1.LookOverride) : Cam->FocusM;
		Out.Camera.ApertureFstop = Cam->Fstop;
		Out.Camera.SensorWidthMm = Cam->SensorWidthMm;
	}

	if (AppliedStaticRevision != StaticRevision)
	{
		Out.Statics = Statics;
		Out.StaticEmission = Kf1.Emission;
		Out.StaticRevision = StaticRevision;
		AppliedStaticRevision = StaticRevision;
	}
	Out.Dynamics.Reset();      // no built-in figure, lantern post or calibration board in this frame
	Out.Lights = Kf1.Lights;
	Out.Ambience.Reset();
}

void FSunturnProbe::AppendFrameOverlay(TArray<FSunturnUiCmd>& Ui) const
{
	if (!Kf1.bActive)
	{
		return;
	}
	const FSunturnKf1Camera* Cam = Kf1.Cameras.Find(Kf1.CameraKey);
	if (Cam == nullptr || Cam->Letterbox <= 0.0f)
	{
		return;
	}
	// The 16:9 canvas keeps a band of aspect Letterbox: 2.39 -> 803 px of 1080, bars of 138 px (12.8 %).
	const float Visible = FMath::Min(1080.0f, 1920.0f / Cam->Letterbox);
	const float Bar = 0.5f * (1080.0f - Visible);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Rect;
		Cmd.X = 0.0f;
		Cmd.Y = (Side == 0) ? 0.0f : 1080.0f - Bar;
		Cmd.W = 1920.0f;
		Cmd.H = Bar;
		Cmd.Color = FColor(0, 0, 0, 255);
		Ui.Add(Cmd);
	}
}

void FSunturnProbe::BuildKf1Ui(TArray<FSunturnUiCmd>& Ui) const
{
	AppendFrameOverlay(Ui);
	// A small caption so a hand-started frame says what it is (the stills use -SunturnNoHud).
	FSunturnUiCmd Caption;
	Caption.Kind = ESunturnUiKind::Text;
	Caption.X = 40.0f;
	Caption.Y = 24.0f;
	Caption.Text = FString::Printf(TEXT("%s \u00B7 KF1 %s \u00B7 Esc \u2014 \u00E7\u0131k\u0131\u015F"), *Kf1.Title, *Kf1.CameraKey);
	Caption.Font = ESunturnFont::Ui;
	Caption.SizePx = 24.0f;
	Caption.Color = FColor(236, 226, 206, 200);
	Ui.Add(Caption);
}
