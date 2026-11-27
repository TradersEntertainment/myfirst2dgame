# PC round 9: KF1 in the real engine ("Saatli, 05:17, dedenin feneri")

Brief: `docs/handoff/briefs/kf1_pc_round.md`. Scene: `Content/Sunturn/Data/probe_kf1.json`. Targets:
`previews/kf1/KF1_A.jpg`, `KF1_B.jpg`. PC: UE 5.8.4, MSVC 14.44, RTX 3090, 1920×1080 windowed, Lumen on.

## Result

- **Build:** 0 errors, 0 warnings, in all six builds of the round, including the last one.
- **Import:** 46 new meshes, 0 errors.
- **Pictures:** the three captures are at 1920×1080: `kf1_A`, `kf1_B` (letterboxed) and `kf1_A_close`.
- **Frame A matches the previz in light level, measured:**

  | region | engine OKLab L | Blender OKLab L |
  |---|---|---|
  | moonlit wall | 0.273 | 0.271 |
  | cobbles | 0.157 | 0.164 |
  | sky | 0.280 | 0.260 |
  | honey pool | 0.867 | 0.895 |

- **Lumen holds the one honey pool in the cold night.**
- **Frame rate:** 146 / 153 / 150 fps.
- **Replay:** run (a) of round 8 still ends `RESULT OK`.
- **What the engine does not do yet:**
  - the lantern glass does not glow (run-time emission on translucent glass has no visible effect, A/B tested);
  - no halo;
  - no stars;
  - the pierced cap throws a solid shadow, not dots.

## 1. Import (the usual setup step)

`UnrealEditor.exe Sunturn.uproject -unattended` (editor_once): **46 meshes imported, 0 errors, 73 s**. The
manifest now has 63 meshes. Every KF1 lookup hits: `lookups: 46 hits, 0 misses`, `missing: none`.

Warnings in the editor log of the import session:
- **6 × `LogInterchangeEngine: Warning: [<glb>: '', Unknown] Yeniden Adlandırılmış Öğeler:`** ("Renamed
  items:", empty list). They come from `cmn_lokum_lantern`, `sat_bakery_corner`, `sat_door_lantern`,
  `sat_far_quarter`, `sat_far_sea` and `sat_street_lamp`: exactly the assets whose emissive slot uses the
  base-colour image as its emissive texture. Interchange imports that image a second time and renames it
  (`…_atlas_base1`, seen in the material probe below). This is the round-5 quirk; harmless.
- **17 × `LogAutomationTest: Error: Condition failed`** at editor start, next to `LogTemp: Error test:
  UE::UnifiedErrorTest::…`. These are the engine's own error-system self-tests, not our assets.
- Otherwise only the usual missing optional DLLs (VTune, aqProf, WinPixGpuCapturer, Wintab32), one layout key
  and an HTTP connectivity probe timing out.
- The setup log has no WARN or ERROR line.

## 2. What the shell gained (behind the probe file; no core change)

| file | change |
|---|---|
| `Shell/SunturnProbeKf1.cpp` (new) | reads `kf1`: lights (point/spot in candela, moon and sun in lux, the sky), cameras, height and volumetric fog, grade, runtime materials; builds a fixed frame (no walking figure, no built-in lantern or board, no ambience; `-SunturnHour` ignored and logged) |
| `Shell/SunturnProbe.h/.cpp`, `SunturnProbeUi.cpp` | `FSunturnKf1`, the hooks (load, update, UI: the letterbox and one caption line) |
| `Shell/SunturnFrame.h` | sky: `SkyLuminanceFactor`, `RayleighScattering`, `FogScatteringDistribution`, `FogExtinctionScale`, `DirectionalVolumetric`, `bManualExposure` + `ManualExposureBiasEv`; light: `VolumetricScattering`; frame: `StaticEmission` (`FSunturnSlotEmission`) |
| `Shell/SunturnSkyRig.h/.cpp` | applies the above; **every default reproduces the old behaviour** (the luminance factor and Rayleigh colour are set only when they differ from the engine defaults) |
| `Shell/SunturnScenery.h/.cpp` | `ApplySlotEmission`: one dynamic material per matching slot of a static group (`EmissiveFactor`, `EmissiveStrength`); every light gets `SetVolumetricScatteringIntensity` (default 1 = the engine's) |
| `Shell/SunturnDirector.h/.cpp` | switches; `-SunturnNoHud` keeps the KF1 letterbox; the report's probe line carries the KF1 settings |

**Switches:**
- `-SunturnCam=A|B|B_moon` picks a camera from the file.
- `-SunturnCamLook=x,y,z` aims the camera at a probe-space point (the focus follows); `-SunturnCamFov=<deg>`
  sets the vertical field of view.
- For tuning without a rebuild: `-SunturnKf1Ev=`, `-SunturnKf1Sky=`, `-SunturnKf1SkyLum=`,
  `-SunturnKf1Halo=`, `-SunturnKf1Rayleigh=r,g,b`.
- The same values can live in the file as `kf1.engine`: `exposure_bias_ev`, `sky_light_intensity`,
  `sky_luminance_factor`, `rayleigh` [r,g,b], `lantern_volumetric`.

**How the file is read, decisions to check:**
- **Light colours:** normalised to their brightest channel, so the candela value carries the brightness.
  Emission colours are written as given (glTF: emissive = factor × strength).
- **Spot lamp:** outer cone = `cone_deg`/2 = 65°, inner = half of that.
- **Lantern halo:** the light named `lantern` gets volumetric scattering 0.3.
- **Runtime-material keys** name things, not meshes. They are resolved by name:
  - `lokum_lantern`, `street_lamp` and `far_sea` match exactly;
  - `lantern` → `sat_door_lantern` (ends with `_lantern` once `cmn_lokum_lantern` is taken);
  - `bakery` → `sat_bakery_corner`.
  - Please add an explicit `"asset"` to each entry; the reader prefers it.
  - `glass` also covers `glass_mend` and `glass_steam`.
- **Far windows:** the file says 12 nits (`far_sea.emit_window`), the brief says 4; I used the file.
- **Fixed-mood values not used:**
  - The sky light's own `color` (`#4A5A7E`) and the visible `zenith`/`horizon` colours: the rig draws the
    physical sky, so its hue is set on the atmosphere instead (below). It has no gradient or star layer.
  - `grade.exposure` 0.3 and `fog_scale`: Blender-side numbers; exposure is manual (below).
  - `sea_mist` and `aerial`: no engine counterpart in the shell yet.

## 3. The values only the engine picture could decide (tuned, now the code defaults)

| value | default | why |
|---|---|---|
| manual exposure bias | **−2.0 EV** | with the physical camera off, manual exposure puts white at 1.2 nits × 2^−bias (engine source below), so white is at 4.8 nits; the pool wall reads L 0.867 |
| sky luminance factor | **100** | the moonlit physical sky (0.15 lux) is about 100× darker than the previz sky. The real-time sky-light capture includes this factor, so it also lifts the ambient |
| sky light intensity | **3** | with the factor above, the moonlit wall reads L 0.273 (target 0.24–0.30) |
| Rayleigh colour | **(0.30, 0.45, 1.0)** | Earth's (0.175, 0.41, 1) made the sky and the sky-lit walls almost pure blue (wall sRGB (0, 38, 123) vs Blender (23, 37, 68)). A colour derived from the file's zenith came out too grey (0.447, 0.595, 1); the tuned one matches |
| lantern volumetric scattering | **0.3** | no visible halo at 0.3 or at 1.0 (cropped A/B); "halo ≤ 0.6 m" is met trivially |

How I got there:
- Ten test captures and a sweep of the sky factor (1, 10, 30, 100, 150) and the sky light (1, 3, 5, 8).
- The measurements are OKLab L on the displayed frame, in boxes projected through camera A (the
  `measure.py` regions without a position pass). Blender's `KF1_A.jpg` went through the same boxes.

| region | Blender `KF1_A` | engine `kf1_A` |
|---|---|---|
| frame mean | 0.216 | 0.198 |
| moonlit wall x 3..4 | 0.271 (23, 37, 68) | **0.273 (25, 38, 66)** |
| façade x 6..7 | 0.281 (25, 39, 71) | 0.275 (24, 39, 66) |
| pool wall beside the flame | 0.895 (240, 220, 155) | 0.867 (232, 208, 169) |
| cobbles mid | 0.164 (7, 13, 29) | 0.157 (5, 12, 28) |
| sky gap top left | 0.260 (27, 34, 63) | 0.280 (26, 41, 71) |

Lossless PNGs of the three shots are next to the JPEGs (`kf1_*.png`, 1.9–2.5 MB) for `measure.py`.

## 4. The pictures

| file | camera | what it shows |
|---|---|---|
| `kf1_A.jpg` / `.png` | A (`-SunturnCam=A -SunturnNoHud`) | The **one honey pool** on the lime wall under a dark soot fan, the cap's shadow as a sharp butterfly. The shop clock lit, readable at 6:47. Lale a dark figure against the lit wall, head up. Lokum's small lavender light on the cobbles at the left. The bakery window warm and steady at the left. The shuttered window and the cat on the large pot outside the pool, in blue. The wet line: puddles mirror the lantern and Lokum. The neighbour pale at her window. Fig branch and wire soft in the foreground. **No stars** (none in the sky gap). |
| `kf1_B.jpg` / `.png` | B, 2.39 letterbox (bars 138 px = 12.8 %) | The tower's dead face at about 5:17 above the roofs, and the shop clock under the lantern, in one picture. The minaret on the left. The street lamp's pool on the right wall. The hill: a dark silhouette with **the town as grey horizontal bands**, and barely any fog separation between the layers. **No stars.** The A-only framers (plane tree, fig branch, wire) are also drawn here; see 6. |
| `kf1_A_close.jpg` / `.png` | A aimed at (−1.1, 2.2, 1.0), 6° (`-SunturnCamLook=-1.1,2.2,1.0 -SunturnCamFov=6`) | Clock numerals and hands sharp, the aperture window showing the half sun in the sea. The lantern's pierced cap, glass and candle. Plaster texture and normal map clean at 1080p. The death notice readable as a notice. The neighbour's face clearly visible. |
| `kf1_A_vs_blender.jpg`, `kf1_B_vs_blender.jpg` | — | side by side, Blender left, engine right |

**Frame rate** (smoothed, from the F9 report at the moment of each capture): **A 146.2, B 153.0, close-up
149.7 fps** at 1920×1080. Settings: Lumen on, the start scalability (custom), RTX 3090.

## 5. My frank comparison (engine vs Blender)

**Better in the engine:**
1. **Lumen holds the one honey pool in the cold night.** Same size and place as the previz, no warm leak into
   the blue, a crisper edge. The cap's shadow fan is sharper than Blender's.
2. **The street floor is better:** the cobbles have real depth, and the wet line works. The puddles mirror the
   lantern and Lokum's light; the previz cobbles are flatter.
3. **Plaster, clock and door hold up at 1080p** (the close-up): the lime over stone, the damp patches, the
   numerals, the notice. There is no sampling pepper anywhere, where the previz has grain.
4. **It is cheap:** about 150 fps at 1080p with Lumen, and every frame is clean.

**Worse:**

5. **The lantern glass does not glow**: the run-time emission on the translucent glass slots changes nothing
   (A/B below).
6. **The pierced cap throws a solid shadow fan**, not dots of light.
7. **No halo:** the volumetric fog draws nothing visible around the lantern, at 0.3 or 1.0.
8. **The sky had to be forced:** a factor of 100 on a physical night sky, plus a greyer Rayleigh colour. It
   now matches the previz in level and roughly in hue, but it is a uniform navy with no stars (Blender's B
   shows stars), less violet, and no gradient control.
9. **Frame B is weaker:** the hill town reads as grey stripes, the fog does not separate the layers at these
   distances, and the plane and fig leaf cards read as dark blobs.
10. **Smaller differences:**
    - The neighbour's face is plainly lit by the sky light, not a pale shape.
    - The pool is a little less yellow than the previz (more blue ambient mixed in).

## 6. Open, with the evidence

- **Glass emission (point 5 of the brief) does not show:**
  - The importer gave every glass slot (alphaMode BLEND) the parent
    `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Blend` (BLEND_TRANSLUCENT), with these defaults:
    static switch `bHasEmissiveTexture=False`, `EmissiveTexture=T_White_srgb`, `EmissiveFactor` (0,0,0),
    `EmissiveStrength` 1 (headless material probe).
  - So the parameters exist, and the shell sets them on a dynamic instance per slot (logged:
    `slot emission: sat_door_lantern slot 1 'glass' EmissiveFactor (1.000, 0.451, 0.063) EmissiveStrength 12.00`).
  - **A/B on the close-up** (the same frame from a temporary copy of the file without `runtime_materials`;
    the copy is deleted):
    - glass panes (195, 177, 147) vs (195, 177, 148): no change;
    - flame (238, 208, 152) vs (236, 206, 150): the colour change on an opaque, saturated slot.
  - Why the translucent path shows nothing I could not settle without editing materials. Candidates: emission
    scaled by the glass opacity 0.1, or the translucency lighting mode.
  - **Suggested fixes:**
    - give the glass materials in the GLB an emissive factor and strength, so the importer builds them with
      emission and it can be checked in a still; or
    - let the shell put the existing `glow` enhancement material on glass slots.
- **The emissive brightness of opaque slots** (round 3's open question) is still unmeasured in nits: the fire,
  oven and bulb slots are saturated at this exposure.
- **The "frame A only" framers:** `sat_fig_branch`, `sat_plane_fore` and `sat_wire_lamp` say so only in a
  `note`, so the shell draws them in B as well. A field such as `"frames": ["A"]` would let the probe skip
  them; I did not invent one.
- **Stars:** the file says `"stars": false`, but Blender's B shows stars, and the brief's table asks for
  them. The rig has no star layer (round 3).

## 7. Regression: the maquette replay (round 8 run (a)) after the changes

```
LogSunturn: replay marks: 10 OK, 0 MISMATCH; event mismatches: 0
LogSunturn: replay finished: 2339 updates, 10 marks, events 71/71 matched, digest a94078ac4b25c0dc expected a94078ac4b25c0dc RESULT OK
LogSunturn: replay: 2339 updates in 27.2 s of real time (86 per second, the still pictures included)
```

Exit code 0, 59 s.

## 8. Facts for the Linux gate (UE 5.8.4 headers and source)

- `ENGINE_API void USkyAtmosphereComponent::SetSkyLuminanceFactor(FLinearColor NewValue)`,
  `Engine/Classes/Components/SkyAtmosphereComponent.h:224`.
  - Default white (`SkyAtmosphereComponent.cpp:128`).
  - **Observed:** the real-time sky-light capture includes the factor (the ambient rose with it: wall L
    0.047 → 0.087 from 1 to 100 at the same sky light).
- `ENGINE_API void USkyAtmosphereComponent::SetRayleighScattering(FLinearColor NewValue)`, `SkyAtmosphereComponent.h:201`.
  - Default `(0.005802, 0.013558, 0.0331) / 0.0331` = (0.1753, 0.4096, 1.0), with
    `RayleighScatteringScale` 0.0331 (`SkyAtmosphereComponent.cpp:108-110`).
- `ENGINE_API void ULightComponent::SetVolumetricScatteringIntensity(float NewIntensity)`,
  `Engine/Classes/Components/LightComponent.h:292`.
  - It is declared on `ULightComponent`, so point and spot lights have it.
  - Default 1.0 (`LightComponent.cpp:438`); the field is `ULightComponentBase::VolumetricScatteringIntensity`
    (`LightComponentBase.h:120`).
- `ENGINE_API void UMaterialInstanceDynamic::SetScalarParameterValue(FName ParameterName, float Value)`,
  `Engine/Public/Materials/MaterialInstanceDynamic.h:24`; `SetVectorParameterValue(FName, FLinearColor)` `:109`.
- **Manual exposure:**
  - `CalculateManualAutoExposure` (`Renderer/Private/PostProcess/PostProcessEyeAdaptation.cpp:520-531`):
    white-point luminance = `LuminanceMax` (0.78 / lens attenuation 0.65 = 1.2) × 2^EV100_physical, which
    is 0 when `AutoExposureApplyPhysicalCameraExposure` is off.
  - `AEM_Manual` uses `GreyMult` 1.0, not 0.18 (`:625-626`), and `AutoExposureBias` is the compensation.
  - So with `AEM_Manual` and the physical camera off: **white ≈ 1.2 nits × 2^(−bias)**.
- `static CORE_API bool FParse::Value(const TCHAR* Stream, const TCHAR* Match, FString& Value, bool bShouldStopOnSeparator = true, const TCHAR** OptStreamGotTo = nullptr)`,
  `Core/Public/Misc/Parse.h:71`.
  - **By default the value ends at a comma** (observed: `-SunturnKf1Rayleigh=0.373,0.493,1.0` arrived as
    `0.373`). Pass `false` for lists.
- `CORE_API int32 ParseIntoArray(TArray<UE_STRING_CLASS>& OutArray, const ElementType* pchDelim, bool bInCullEmpty = true) const`,
  `Core/Public/Containers/UnrealString.h.inl:1746` (FString; already used in `SunturnAssetLibrary.cpp`).
- **Interchange glTF:**
  - `alphaMode BLEND` → parent `MI_Default_Blend`, BLEND_TRANSLUCENT, base `/InterchangeAssets/gltf/M_Default`.
  - Its static switches include `bHasEmissiveTexture`, `bHasBaseColorTexture` and the rest; with no emissive
    texture, `EmissiveTexture` defaults to `T_White_srgb`.
  - A GLB that uses one image as both base-colour and emissive texture gets the "Renamed items" warning and
    a second texture asset (`…_atlas_base1`).
- **Mock-compile stubs** the Linux side needs for this round:
  - `USkyAtmosphereComponent::SetSkyLuminanceFactor` and `SetRayleighScattering`;
  - `ULightComponent::SetVolumetricScatteringIntensity` on point lights (the same base class as the
    directional use);
  - `UMaterialInstanceDynamic::SetScalarParameterValue`;
  - `EAutoExposureMethod::AEM_Manual`;
  - the four-argument `FParse::Value(…, bool)`.

## 9. State left behind

- Content: the 46 imported meshes live under `Content/Sunturn/Gen` (not committed, as always), and
  `gen_manifest.json` is updated.
- No local edits to Core or `probe_*.json`; the temporary `probe_kf1x.json` is deleted.
- Binaries: the build of this round.
