# Research digest: controller rumble, feedback design, and driving it from code in UE5

Research scout report for the action layer, 2026-11-27. Topic: rumble (and its keyboard substitutes) that
players love rather than switch off, and exactly how our Unreal shell can play it **without any editor-made
asset**. Sister digests: `research_feel.md` (movement), `research_strike.md` (striking, hitstop, shake).
This file does not repeat their hitstop/screenshake numbers; it goes deeper on haptics and on the engine API.

How to read this file:
- **[S]** = stated by the linked source (I read it). **[D]** = derived by me from sourced facts (arithmetic
  shown). **[P]** = my proposal for Sunturn, a starting value to tune, not a fact.
- In Part 2: **[V-doc]** = name/parameters read today in Epic's official reference (UE 5.8 Python API
  reference, which mirrors reflected C++ members, or the Force Feedback manual page). **[V-forum]** =
  confirmed by an Epic forum thread. **[B]** = I believe it from memory of the C++ source; **must be checked
  in the real headers on the owner's PC before the shell relies on it.** None of these names are in
  `docs/ue_api_facts.json` yet, so by TECH_SPEC §9.1 the shell may not use them until the PC helper confirms
  them and they are folded into the facts file.
- Times in seconds and in **core steps (1 step = 1/120 s = 8.33 ms)**.
- The C++ API pages on dev.epicgames.com (`/API/Runtime/Engine/...`) are behind a Cloudflare challenge and
  could not be read by any tool here; I used the static Python reference instead (same reflected names).

---

## 0. The ten things that matter most

1. **The baseline is two spinning motors, not "HD".** On Windows/XInput the **left motor is low-frequency
   (heavy), the right is high-frequency (sharp)**, each 0..65535, and "they create different vibration
   effects" ([XInput]). GameInput adds two trigger motors on four-motor pads, but its struct "is also usable
   on controllers that don't have all four motors" ([GameInput]). Design for 2 channels: **weight (low)** and
   **edge (high)**. Everything else is a bonus.
2. **Spinning motors are slow.** Even a tiny 8 mm phone ERM motor needs ~9 ms to start, ~21 ms to reach half
   amplitude and ~49 ms to stop ([PMD]); a gamepad's larger masses are slower still [B]. So on our baseline
   a "tick" shorter than ~30 ms (4 steps) on the high motor or ~60 ms (7 steps) on the low motor is mostly not
   felt [D/P], and every pulse rings on after you stop it. The 10-20 ms keyclick of rich-haptics guidance
   ([Android]) only applies to LRA/voice-coil actuators (Switch, DualSense).
3. **Restraint makes peaks.** Housemarque kept a "middle-ground baseline" and preserved "the most intense and
   heavy feeling haptic moments for the greatest threats"; one shot (Killsight) gets maximum intensity "so it
   stands out from all other haptic feedback" ([Returnal]). Android: given buzzy haptics or none, "choose no
   haptics"; frequent events must be "very subtle" ([Android]).
4. **Scale strength to importance and frequency; ramp toward a target.** "Effects that become stronger as the
   interaction reaches a target, for example gradually increasing the amplitude of a sequence of ticks"
   ([Android]). That sentence is the recipe for **rising combos and charges**.
5. **Map physical energy, not button presses.** "The harder you land after jumping will dictate how hard you
   feel Selene's feet hit the ground" ([Returnal]); juicy-haptics study: haptics should convey an object's
   energy, vary in intensity *and* sharpness per event, and be **exactly synchronised** with the visual
   ([Juicy]). Rumble on a whiff or on input alone is wrong; rumble on confirmed contact ([UhiyamaUE]).
6. **Haptics are audio's sibling.** Returnal's sound designer: the controller behaves "similar to that of a
   loudspeaker", so sound-design technique transfers; rain pulses were "procedurally synthesised at runtime"
   ([Returnal]). IO Interactive's GDC 2024 talk: audio-driven haptics, which like audio should work
   subconsciously ([IOI-GDC]). Design each haptic **with** its sound, same onset, same envelope.
7. **Distinct patterns become a language.** Returnal's alt-fire-ready pulse was meant to build "a kind of
   Pavlovian response"; parasite damage got a unique "gripping and tightening" pattern ([Returnal]).
   Consistency: the same event always feels the same ([Android]). Celeste does it with only two parameters:
   strength {Light, Medium, Strong, Climb} x length {Short, Medium}, and **rhythm**: while climbing it pulses
   `Climb/Short` every 0.2 s ([Celeste]).
8. **Accessibility is not optional.** Always an off switch even if the platform has one; a **slider**; and
   **separate sliders per haptic type, like audio buses**; haptics can cause pain (RSI, carpal tunnel) and
   sensory overload ([GAG]). The Last of Us Part II goes further: optional *informative* vibration cues
   (combat cues, correct guitar note, ledge guard) and a 1-10 camera-shake slider ([TLOU2]).
9. **Our architecture already wants this:** the core owns all decisions and the frame already carries
   `std::vector<FeedbackEvent> feedback` with kinds `Rumble / RumbleLow / RumbleHigh / CameraShake / Hitstop`;
   the core applies shake to `CameraView` and hitstop to its own simulation
   (`Sunturn/Source/Sunturn/Core/st_frame.h` lines 252-272). **Recommendation [P]:** let the core also
   synthesise the rumble **envelopes** and publish two numbers per frame (`low`, `high`, 0..1); the shell
   only forwards them. Then every pattern is deterministic and testable in `make -C native test`, and the
   untestable Unreal side is two function calls.
10. **Engine path with no asset [V-doc + B]:** `APlayerController::PlayDynamicForceFeedback(...)` exists in
    two overloads (latent for Blueprint, native returning `FDynamicForceFeedbackHandle`). Use the native one,
    two handles (large motors only / small motors only), `Duration = -1` (until stopped), `Update` every
    frame. **Never** use the latent overload from C++ with a default `FLatentActionInfo`: with no
    `CallbackTarget` the latent manager silently drops it ([UE-forum]). Camera shake and hitstop stay in the
    core (already decided); do **not** implement hitstop with `UGameplayStatics::SetGlobalTimeDilation`.

---

# Part 1 - Design

## 1. What the hardware can say

| Channel | Pad | Feels like | Good for | Source |
|---|---|---|---|---|
| Low-frequency motor (left grip) | every Xbox-style pad, DualShock 4, DualSense (emulated) | weight, thud, swell, engine, heartbeat | landings, heavy hits, finishers, charge body, earthquakes | [XInput] [S] |
| High-frequency motor (right grip) | every Xbox-style pad | buzz, edge, click, texture | contact, detents, sparks, crackle, ticks, small pickups | [XInput] [S] |
| Trigger motors | Xbox One/Series pads via GameInput / Windows.Gaming.Input | a localised tap under the finger | a draw, a click at full charge | [GameInput] [S]; UE default XInput path does not drive them [B] |
| LRA / voice-coil "HD" | Switch Joy-Con, DualSense, phones | sharp, textured, near-audio | surfaces, rain, objects rolling inside the pad | [HD-Switch] [S], [Returnal] [S] |
| Adaptive trigger resistance | DualSense only | a stiff spring, a click point | bow draw, half-press detent | [Returnal] [S], [UE-FF] [S] |

Consequences for us [D/P]:
- **"Sharpness" on a dual-motor pad = which motor.** High motor = sharp/bright, low motor = dull/heavy. A
  crisp contact is a short high pulse; a heavy body is a low pulse; a "solid hit" is both, the high one
  first and shorter.
- **No true panning.** On XInput the low motor sits in the left grip and the high one in the right; you cannot
  put a thud "on the right" ([XInput]). Returnal's dash "weighted to the corresponding side" ([Returnal]) is
  a DualSense trick. Unreal's left/right flags collapse on XInput (it takes the larger of left/right per
  motor size) [B, verify in `XInputInterface.cpp`]. Do not design information that depends on side.
- **Envelopes are coarse.** With ~20-50 ms motor inertia ([PMD]) a 120 Hz envelope is far finer than the
  motor can follow; author attack/hold/release in steps of 2-4 core steps and expect the motor to smooth it.
  A gentle swell (200 ms+) reads very well on a low motor; a crisp click only on the high motor.
- **Low intensities may do nothing.** ERM motors have a start-up threshold [B]; on many pads values below
  ~0.1-0.15 are not felt at all [B]. Our "faint" level should be tested on a real Xbox pad, and the core
  should treat anything under the per-pad floor as zero rather than send a buzz the hand cannot feel.

## 2. What "HD" designers have published, and what of it survives on two motors

| Published idea | Source | Survives on dual motor? |
|---|---|---|
| Haptics as audio: same tools, procedurally synthesised pulses (rain) | [Returnal] [S] | **Yes, as rhythm and envelope** (rain as irregular short high pulses works on ERM, just coarser) |
| Landing strength from fall speed | [Returnal] [S] | **Yes**, low motor, strength and length from impact speed |
| Unique pattern per damage source (parasite "gripping and tightening") | [Returnal] [S] | **Partly**: a rising low swell with high flutter reads as "tightening" |
| Peak reserved for one weapon | [Returnal] [S] | **Yes**, completely |
| Physics + haptics: "you can feel each individual leaf", ice cubes "feel the material", gold "the hardness", feathers "the softness" | [Astro] [S] (Doucet) | **Texture differences, coarsely**: hard = short high; soft = longer low at low strength |
| Surface footsteps, shrunken hero has damped haptics | [AstroTR] (journalist, secondary) | Coarse yes; but footsteps on ERM quickly become noise, keep them off by default [P] |
| HD Rumble from LRAs instead of ERMs; balls rolling inside the pad (1-2-Switch) | [HD-Switch] [S] | **No**; needs an LRA |
| Adaptive trigger: half-pull, feel the click, full pull for alt mode | [Returnal] [S] | **No**; substitute a high-motor click when the threshold is crossed |
| Subconscious haptics that do not break the illusion | [IOI-GDC] [S, from session abstract] | **Yes**, it is a mixing rule |
| Rich haptics: flutter, texture, wobble, heaviness and reverberation; avoid buzzy | [Android] [S] | Heaviness/reverberation yes (low motor); flutter partly (high motor pulse trains); texture no |
| Juicy haptics improve player experience; any vibrotactile feedback beat none; synchronise exactly; convey energy; vary intensity and sharpness | [Juicy] [S] (CHI 2021, 38 participants, Breakout) | **Yes** |

## 3. Principles (each with its source)

1. **Silence is the canvas.** Frequent events subtle, important events strong ([Android]); keep a baseline so
   peaks surprise ([Returnal]). [P] Outside set pieces, rumble should be **on** at most ~15 % of any 10 s
   window; in quiet story beats **zero**.
2. **One event, one shape, always.** Consistency builds meaning ([Android]); learned cues ([Returnal]).
3. **Contact, not intention.** Fire on confirmed hit/landing, never on button press ([UhiyamaUE] pitfalls).
4. **Energy in, rumble out.** Strength from speed, mass, combo depth ([Returnal], [Juicy]).
5. **With the sound, on the same step.** Out-of-sync haptics feel "unsettling... the user may perceive the
   haptic actuator to be broken" ([Android]); exact sync ([Juicy]).
6. **Short beats long.** Avoid long one-shot buzzes: on weak actuators they ring 20-50 ms past a 20 ms input
   ([Android]); ERM stop time ~49 ms ([PMD]). A long feeling is better built as a swell with a soft release.
7. **Prioritise.** Returnal prioritises haptics for "the most important combat cues" ([Returnal]). One
   strong event should duck the weak ones briefly [P].
8. **Never the only carrier.** No game-critical information only in rumble ([GAG]); and the reverse: an
   *optional* informative rumble mode helps players who cannot hear ([TLOU2]).

## 4. Pattern library for Sunturn [P]

All values are starting points for the feel lab, as `{motor: strength, attack/hold/release in core steps}`.
`L` = low motor, `H` = high motor; strength 0..1 before the player's sliders. "Tick" = attack 0, hold n,
release 2. A one-line rationale ties each to its source.

### 4.1 Body and movement
| Event | Pattern | Why |
|---|---|---|
| Footstep | **none** by default; optional "texture" category: H 0.12, hold 4, only on loose boards/gravel | frequent events must be very subtle or absent ([Android]) |
| Jump take-off | H 0.15 tick, hold 4 | small, confirms input took |
| Landing | L = 0.15 + 0.55 x k, hold 4 + 8k, release 6; H 0.2 tick hold 3 at contact; `k = clamp((v_down - 4 m/s)/(12 - 4), 0, 1)`; nothing below 4 m/s | strength from fall speed ([Returnal]); light landing light ([Celeste] Light) |
| Bounce (springy surface, bell, awning) | H 0.3 hold 4 then L 0.3 hold 6; rising pitch in audio | Celeste super-bounce = Medium/Medium + directional shake 0.1 ([Celeste]) |
| Dash / lunge | L 0.45 hold 10 release 8 + H 0.25 hold 4 | Celeste dash = Strong/Medium ([Celeste]); ours softer, Lale is not a superhero |
| Wall/ledge grab | H 0.3 hold 5 | Celeste climb grab = Medium/Short ([Celeste]) |
| Climbing / straining | H 0.1 hold 3 every 24 steps (0.2 s) while straining; L 0.1 every 24 steps when tired | Celeste climbing pulse every 0.2 s ([Celeste]) |

### 4.2 Striking and combos (feel of combat; nothing living is killed)
| Event | Pattern | Why |
|---|---|---|
| Whiff | nothing (sound only) | contact, not intention |
| Light strike connects (on an object, a mechanism, a hostile non-living thing) | H 0.30 hold 5 release 2, L 0.20 hold 6, **starting on the hitstop's first step** | rumble felt during the freeze makes the freeze physical |
| Combo link n (n = 1..4) | H = 0.25 + 0.08n (cap 0.55), hold 5; L = 0.15 + 0.07n, hold 6 + n | "gradually increasing the amplitude of a sequence of ticks" ([Android]) |
| Combo finisher | L 0.85 attack 1 hold 14 release 12; H 0.6 hold 6; then **forced silence 36 steps (0.3 s)** | one reserved peak ([Returnal]); silence after makes it land |
| Blocked / deflected / "refused" | H 0.45 hold 3 then H 0.2 hold 3 (double tick) | a distinct shape for "no" |
| Being struck / pushed | L 0.5 hold 10 release 10, no H; repeated within 0.5 s: x0.6 | distinct per source ([Returnal]) |
| Charge (hold to wind up) | L ramps 0.05 -> 0.35 over the charge; at full: H 0.5 "click" hold 4, then L holds 0.2 with a 4 Hz tremolo (+/-0.08) | ramp to target ([Android]); "ready" pulse as Pavlovian cue ([Returnal]); click replaces the DualSense trigger detent |
| Charge release | as finisher if full, as light strike if not | energy in, rumble out |

### 4.3 Fire, hours and story (our signature)
| Event | Pattern | Why |
|---|---|---|
| Match strike | three H ticks 0.2/0.25/0.3, hold 3, gap 6 steps; then the catch | the scratch is rhythm, not strength |
| Flame catches (kindled) | H 0.3 hold 4, then L swell 0 -> 0.25 over 36 steps, release 48 steps | a breath: the light being born should feel warm and slow, a low swell not a buzz |
| Flame refuses (more recent flame gives / wrong hour) | H 0.35 hold 3, gap 4, H 0.2 hold 3 (the "no" shape) | consistent "refusal" across systems |
| Two flames meet (the newer gives) | L 0.2 hold 6 then H 0.25 tick on the hand-over | the rule made tactile: weight passes, then a click |
| Astrolabe: each hour detent | H 0.12 hold 4 per detent; **the chapter's target hour** H 0.3 + L 0.15 | detent ticks ([Android] snapping); no continuous buzz while turning |
| Lens light lands on something | H 0.15 hold 3 per newly lit object, max one per 6 steps | Returnal's pickup "granular tap" ([Returnal]) |
| Lokum nearby (hearth) | **off by default.** Optional "story" category: heartbeat at 54 bpm, L 0.12 lub (hold 8) + L 0.08 dub (hold 7) 0.14 s later, only when Lale is in darkness and Lokum within 3 m | heartbeat must be rare to mean something |
| Heartbeat as tension (story beats only) | lub-dub, L 0.25 / 0.15, rate 60 -> 96 bpm over the beat; stop dead at the climax, 1-2 s of silence | silence is the canvas |
| Rain, wind, bells | rain: irregular H 0.08-0.14 ticks, Poisson, mean 3 per s, only when Lale is in the open; bells: L 0.25 attack 4 hold 10 release 40 | Returnal rain ([Returnal]); a bell is a swell, not a hit |
| Cutscenes | authored per shot, never more than 2 events per 10 s | Returnal cinematics felt "each moment" but sparingly |

### 4.4 The mixer [P]
- **Two outputs per frame**: `low = max over active voices`, `high = max over active voices` (max, not sum:
  sums saturate and blur). Then apply the floor (values < floor -> 0) and the player's gains.
- **Priority classes**: 3 finisher/hurt, 2 contact/landing, 1 movement/world, 0 texture/ambient. A class 3
  voice ducks classes 0-1 to 30 % for 18 steps (0.15 s).
- **Per-source cooldowns**: footsteps >= 30 steps apart; lens taps >= 6 steps; ambient rain voices never more
  than one at a time.
- **Pause / menus / focus lost**: both outputs 0 at once; resume with no catch-up.
- **Hitstop**: rumble voices *keep running in real time* during hitstop (the freeze is when the player feels
  them). The core advances rumble envelopes on the step clock even when the simulation is frozen.

## 5. Mistakes to avoid (from sources and practice)
- Constant low hum in quiet scenes ("buzzy" haptics are worse than none) ([Android]).
- Same strength for everything: no peaks, everything is noise ([Returnal]).
- Rumble on input rather than contact; rumble on whiffs ([UhiyamaUE]).
- Long one-shot buzzes; they ring on ([Android], [PMD]).
- Information only in rumble ([GAG]).
- Effects out of sync with picture/sound ([Android], [Juicy]).
- Forgetting pause/alt-tab: a stuck motor on Windows (Duration -1 effects play until stopped [V-doc]).
- Shake + rumble + flash + hitstop all at full on every hit: save the full stack for the finisher.

## 6. Accessibility and options [P, built on [GAG] and [TLOU2]]
Settings > Titreşim / Vibration (Turkish first):
- **Titreşim (Açık/Kapalı)** - master toggle; default on.
- **Titreşim gücü 0-150 %** - master slider, default 100 %.
- Per-category sliders (0-150 %): **Darbe** (impacts, combos, hits), **Hareket** (jump, land, climb),
  **Dünya** (fire, astrolabe detents, rain, bells), **Hikâye** (heartbeat, cutscenes; default 100 %).
- **Bilgi titreşimleri** (informative cues, default off): ledge warning, "correct hour" detent, flame within
  reach - like TLOU2's guitar/ledge/combat vibration cues ([TLOU2]); each also has a sound and a visual.
- **Kamera sarsıntısı 0-10** and **Vuruş donması (hit-stop) Açık/Azaltılmış/Kapalı** - TLOU2 offers camera
  shake 1-10 ([TLOU2]); hitstop and flashes can disturb some players [P].
- Turning vibration off never removes information (principle 8).

## 7. Keyboard-and-mouse players: substitutes for rumble
Nobody on keyboard feels anything; their "rumble" must come through ear and eye. Use the same event table
and route each event to these channels [P, building on [Returnal], [Juicy], [Vlambeer] via research_strike]:
| Rumble element | Substitute |
|---|---|
| Low-motor weight (landing, finisher, bell) | a **sub-bass layer** in the sound (40-80 Hz thump, 60-150 ms) - "audio rumble"; a slight low-pass duck of ambience for 100 ms |
| High-motor edge (contact, detent) | a crisp transient in the SFX; a **1-2 frame emissive flash** on the struck thing / the flame |
| Swell (flame catches) | light bloom swell on the flame + warm audio swell; vignette breathes 0.3 -> 0.25 |
| Heartbeat | audible heartbeat, very low in the mix; vignette pulse in time |
| Combo escalation | rising pitch per link (+1 semitone), slightly longer hitstop per link, camera nudge growing |
| Charge | rising tone, particles gathering, **slow-in** (animation eases in, a 2-4 step hold at full) |
| Hitstop itself | already presentational: works on any device |
| Camera shake | directional and tiny (we are an adult, cinematic camera), never random noise |
Keep these **on for controller players too** (rumble is the extra layer, not a replacement).

---

# Part 2 - Implementation in Unreal Engine 5 (5.4-5.8), no editor assets

## 8. Where things are decided
- **Core** (portable, tested natively): synthesises envelopes, mixes, applies sliders and floor, applies
  camera shake into `CameraView`, applies hitstop to its simulation. Already declared in `st_frame.h`
  (`FeedbackEvent`, `FrameView::feedback`). **Proposed addition [P]:** `struct RumbleView { float low = 0, high = 0; bool active = false; };` in `FrameView`,
  so the shell never runs envelopes or timers (the existing `FeedbackEvent` list can stay for logging and
  for the KB+M audio/visual routing).
- **Shell**: each frame, forwards `low`/`high` to the controller; stops both on pause, focus loss, level end.

## 9. Rumble from C++ without an asset

### 9.1 `APlayerController::PlayDynamicForceFeedback` (primary path)
Header `GameFramework/PlayerController.h`, module `Engine` [V-doc: Python reference "C++ Source: Module:
Engine, File: PlayerController.h"].

Reflected (Blueprint, latent) overload - read today in the 5.8 Python reference [V-doc]:
```
play_dynamic_force_feedback(intensity, duration=-1.000000, affects_left_large=True, affects_left_small=True,
    affects_right_large=True, affects_right_small=True, action, latent_info) -> None
"Latent action that controls the playing of force feedback. Begins playing when Start is called. Calling
 Update or Stop if the feedback is not active will have no effect. Completed will execute when Stop is called
 or the duration ends. When Update is called the Intensity, Duration, and affect values will be updated."
intensity: "Valid values are between 0.0 and 1.0"; duration: "If the value is negative it will play until stopped"
```
Enum `EDynamicForceFeedbackAction` (PlayerController.h): `Start = 0, Update = 1, Stop = 2` [V-doc].
So the latent C++ form is `void PlayDynamicForceFeedback(float Intensity, float Duration, bool
bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall,
TEnumAsByte<EDynamicForceFeedbackAction::Type> Action, FLatentActionInfo LatentInfo)` [V-doc names; exact
C++ spelling of the enum parameter type B].

**Trap [V-forum]:** called from C++ with a default `FLatentActionInfo`, the latent manager destroys the action
and nothing plays; the fix is `LatentInfo.CallbackTarget = <any valid UObject>` ([UE-forum]). Avoid this
overload in C++.

Native overload (what we want) - existence and shape confirmed by Epic's API index snippet returned by search
("allows playing of a dynamic force feedback event from native code", returns `FDynamicForceFeedbackHandle`,
last argument a handle) [V-doc via search snippet; page itself unreadable], exact signature [B]:
```cpp
FDynamicForceFeedbackHandle PlayDynamicForceFeedback(float Intensity, float Duration,
    bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall,
    EDynamicForceFeedbackAction::Type Action = EDynamicForceFeedbackAction::Start,
    FDynamicForceFeedbackHandle ActionHandle = 0);
// FDynamicForceFeedbackHandle is (I believe) a typedef for uint64. [B]
```
Shell sketch [P, uncompiled]:
```cpp
// ASunturnPlayerController members
FDynamicForceFeedbackHandle RumbleLowHandle = 0;   // large motors only
FDynamicForceFeedbackHandle RumbleHighHandle = 0;  // small motors only

void ASunturnPlayerController::ApplyRumble(float Low, float High, bool bActive)
{
    if (!bActive) { StopRumble(); return; }
    RumbleLowHandle = PlayDynamicForceFeedback(Low, -1.f, /*LL*/true, /*LS*/false, /*RL*/true, /*RS*/false,
        RumbleLowHandle ? EDynamicForceFeedbackAction::Update : EDynamicForceFeedbackAction::Start, RumbleLowHandle);
    RumbleHighHandle = PlayDynamicForceFeedback(High, -1.f, false, true, false, true,
        RumbleHighHandle ? EDynamicForceFeedbackAction::Update : EDynamicForceFeedbackAction::Start, RumbleHighHandle);
}
void ASunturnPlayerController::StopRumble()
{
    if (RumbleLowHandle)  { PlayDynamicForceFeedback(0.f, 0.f, true, false, true, false, EDynamicForceFeedbackAction::Stop, RumbleLowHandle);  RumbleLowHandle = 0; }
    if (RumbleHighHandle) { PlayDynamicForceFeedback(0.f, 0.f, false, true, false, true, EDynamicForceFeedbackAction::Stop, RumbleHighHandle); RumbleHighHandle = 0; }
}
```
Things to verify on the PC [B]: (a) the native overload's exact parameters and that `Update` returns the same
handle; (b) that `Start` with intensity 0 keeps the action alive; (c) how simultaneous actions combine (I
believe per-channel max inside `ProcessForceFeedbackAndHaptics`); (d) that dynamic actions keep running
while the game is paused (if not, it does not matter: we stop them on pause); (e) `PlayerTick` overrides
must call `Super::PlayerTick`, or force feedback is never processed (reported in the same forum family of
threads [V-forum, older engine]).

Related reflected members read today [V-doc]: `bForceFeedbackEnabled` (python `force_feedback_enabled`);
`SetDisableHaptics(bool bNewDisabled)` - "disable all haptic requests from being fired, e.g. in the case of a
level loading"; `ClientStopForceFeedback(UForceFeedbackEffect*, FName Tag)`; `PlayHapticEffect(...)` and
`SetHapticsByValue(float Frequency, float Amplitude, EControllerHand Hand)` (frequency/amplitude 0..1 - these
are the **motion-controller/XR haptics** path; on a gamepad they map to rumble on some platforms [B]; do not
use for our baseline).

### 9.2 Runtime-built `UForceFeedbackEffect` (secondary path)
`ClientPlayForceFeedback(UForceFeedbackEffect*, FForceFeedbackParameters)` is the documented C++ call
([UE-FF], [S]); Blueprint name `K2_ClientPlayForceFeedback(Effect, Tag, bLooping, bIgnoreTimeDilation,
bPlayWhilePaused)` [V-doc]. `FForceFeedbackParameters` fields (Tag, bLooping, bIgnoreTimeDilation,
bPlayWhilePaused) [B, mirrored by the K2 parameters]. An effect can be created with
`NewObject<UForceFeedbackEffect>(this)` and its `ChannelDetails` (array of `FForceFeedbackChannelDetails`:
`bAffectsLeftLarge/LeftSmall/RightLarge/RightSmall`, `FRuntimeFloatCurve Curve`) filled in code [V-doc for
the property names; header `ForceFeedbackEffect.h`, module Engine]. Risk [B]: the effect's `Duration`
("Read-Only ... Duration of force feedback pattern in seconds" [V-doc]) is computed from curve keys and may
only be refreshed in editor code paths, so a runtime-made curve might report 0 length. **Prefer 9.1.**
World-placed attenuated rumble: `UGameplayStatics::SpawnForceFeedbackAtLocation` / `SpawnForceFeedbackAttached`
[V-doc]; needs an effect object; we do attenuation in the core instead.

### 9.3 Below Unreal (not recommended)
`IInputInterface::SetForceFeedbackChannelValues(int32 ControllerId, const FForceFeedbackValues&)` with
`FForceFeedbackValues{LeftLarge, LeftSmall, RightLarge, RightSmall}` [B]. The PlayerController writes these
every tick itself and would overwrite us. Unreal's Windows XInput path maps large -> `wLeftMotorSpeed`
(low freq) and small -> `wRightMotorSpeed` (high freq), max of left/right [B; to check in
`Runtime/ApplicationCore/Private/Windows/XInputInterface.cpp`]. Trigger motors and DualSense features go
through `UInputDeviceSubsystem` device properties (`InputDeviceTriggerFeedbackProperty`,
`InputDeviceTriggerVibrationProperty` exist in 5.8 [V-doc]) and platform plugins; out of scope for the
baseline. DualSense audio-based vibration is experimental, PS5 only, needs `[SonyController]
VibrationMode=Advanced` ([UE-FF] [S]).

## 10. Camera shake from code without an asset
**Decision already taken: the core applies shake to `CameraView`** (`FeedbackKind::CameraShake` is
"informative for the platform"). Keep it: deterministic, previz-visible, testable. For completeness, the
engine route [V-doc names]:
- `UCameraShakeBase* APlayerCameraManager::StartCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass,
  float Scale = 1.f, ECameraShakePlaySpace PlaySpace = ECameraShakePlaySpace::CameraLocal,
  FRotator UserPlaySpaceRot = FRotator::ZeroRotator)` - python `start_camera_shake(shake_class, scale=1.0,
  play_space=CameraShakePlaySpace.CAMERA_LOCAL, user_play_space_rot=[0,0,0])`, header
  `Camera/PlayerCameraManager.h` (python: File PlayerCameraManager.h, Module Engine) [V-doc; C++ default
  spellings B]. Also `StopCameraShake(UCameraShakeBase*, bool bImmediately = true)`,
  `StopAllCameraShakes(bool bImmediately = true)`, `StartCameraShakeFromSource(...)` [V-doc].
- `APlayerController::ClientStartCameraShake(TSubclassOf<UCameraShakeBase> Shake, float Scale = 1.f, ...)`
  [V-doc]; `UGameplayStatics::PlayWorldCameraShake(WorldContext, Shake, Epicenter, InnerRadius, OuterRadius, ...)` [V-doc].
- No asset: write a **C++ subclass** of `UCameraShakeBase` (header `Camera/CameraShakeBase.h`, Engine) whose
  constructor creates its pattern: `UPerlinNoiseCameraShakePattern` or `UWaveOscillatorCameraShakePattern`
  (both in plugin/module **EngineCameras**, headers `PerlinNoiseCameraShakePattern.h`,
  `WaveOscillatorCameraShakePattern.h`), with `Duration`, `BlendInTime`, `BlendOutTime`,
  `LocationAmplitudeMultiplier`, per-axis `FPerlinNoiseShaker{Amplitude, Frequency}` / `FWaveOscillator
  {Amplitude, Frequency, InitialOffsetType}` [V-doc property names], and `SetRootShakePattern(...)` [V-doc].
  `UDefaultCameraShakeBase` (EngineCameras) is "Like UCameraShakeBase but with a perlin noise shake pattern by
  default" [V-doc]. Requires `"EngineCameras"` in `Sunturn.Build.cs` and the plugin enabled [B]. Worked
  Blueprint numbers for a hit shake: duration 0.15 s, blend in/out 0.02/0.08 s, pitch amplitude 1.0 at 25 Hz,
  scale 0.5, tuned down to 0.25 ([UhiyamaUE], secondary, unverified by its author).
- Why not for us: it shakes the *view* after our `CameraView`, is not in previz, is time-dilation dependent,
  and adds an unverified plugin dependency to a shell that must stay thin.

## 11. Hitstop and time dilation
**Decision already taken: hitstop is in the core** (`FeedbackKind::Hitstop`: "the simulation froze for
duration_s"). The core simply does not advance gameplay entities for N steps while presentation (rumble
envelopes, shake, particles if desired) keeps running. Engine facts, for presentation-side effects only:
- `UGameplayStatics::SetGlobalTimeDilation(const UObject* WorldContextObject, float TimeDilation)` -
  "Sets the global time dilation"; `GetGlobalTimeDilation(WorldContextObject)`; header
  `Kismet/GameplayStatics.h`, Module Engine [V-doc]. Clamped by `AWorldSettings::MinGlobalTimeDilation` /
  `MaxGlobalTimeDilation` ("Lowest/Highest acceptable global time dilation") [V-doc].
- `AActor::CustomTimeDilation` (float): "The DeltaTime for a frame is multiplied by the global TimeDilation
  (in WorldSettings) and this CustomTimeDilation for this actor's tick"; `GetActorTimeDilation()` [V-doc].
- `UGameplayStatics::GetRealTimeSeconds` ("does NOT stop when game pauses, NOT dilated") vs
  `GetTimeSeconds` / `GetUnpausedTimeSeconds` [V-doc]; timers and delays are affected by global dilation
  ([UhiyamaUE]; forum threads), so a "restore dilation after 0.07 s" timer stretches (0.07 / 0.05 = 1.4 s) [D].
- **Trap [P]:** if the shell feeds the core with dilated `DeltaSeconds`, a global dilation would slow the core
  itself and desynchronise it from its own hitstop. The shell should feed the core **undilated real delta**
  and never call `SetGlobalTimeDilation` for gameplay. If presentation-only freezes are wanted (Niagara,
  cloth), set `CustomTimeDilation` on the presentation actors for the hitstop duration, driven from the
  frame (not from a timer).
- Pause-free: since the core freezes itself, the engine never pauses for hitstop; `SetGamePaused` is only for
  the menu.

## 12. Test plan (what can be proven where)
- Native (Linux, now): unit tests for the rumble synthesiser - each pattern's envelope sample-exact per step;
  mixer max/priority/duck/cooldown; floor; sliders (0 % gives exact zero); pause gives zero within one frame;
  hitstop keeps envelopes running. `st_sim --solve` traces can dump `low/high` per step for plotting.
- PC (helper session): compile check of the native `PlayDynamicForceFeedback` overload; a probe
  (`-SunturnProbeFile`) that plays the pattern library in sequence on an Xbox pad; owner feels it and says
  "too much / too little" per category; record the per-pad floor.

---

## Sources (all opened/read today unless marked)
- [XInput] Microsoft, XINPUT_VIBRATION - https://learn.microsoft.com/en-us/windows/win32/api/xinput/ns-xinput-xinput_vibration
- [GameInput] Microsoft GDK, GameInputRumbleParams - https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/input/gameinput/structs/gameinputrumbleparams
- [PMD] Precision Microdrives 308-102 ERM datasheet figures (via search snippet; datasheet not opened) - https://precisionmicrodrives.com/cdn/catalog_product/826d8a66-dc5c-493a-8740-b0e05c5115ff/308-102-datasheet.pdf ; https://www.precisionmicrodrives.com/new-testing-for-the-precision-haptic-erms
- [Returnal] PlayStation Blog, "How Housemarque created Returnal's immersive DualSense controller effects" (Louden, Scott) - https://blog.playstation.com/2021/05/13/how-housemarque-created-returnals-immersive-dualsense-controller-effects/
- [Android] Android Developers, Haptics design principles - https://developer.android.com/develop/ui/views/haptics/haptics-principles
- [Juicy] Singhal & Schneider, "Juicy Haptic Design", CHI 2021 (project page) - https://uwaterloo.ca/haptic-experience-lab/projects/juicy-haptic-design-vibrotactile-embellishments-can-improve ; paper https://uwspace.uwaterloo.ca/handle/10012/16894 (not opened)
- [IOI-GDC] GDC 2024, Kristian Rømer (IO Interactive), "Haptics: A Playful Collaboration Between Audio and Design" (abstract only) - https://gdcvault.com/play/1034338/Haptics-A-Playful-Collaboration-Between
- [Celeste] Celeste `Player.cs`, official source release - https://raw.githubusercontent.com/NoelFB/Celeste/master/Source/Player/Player.cs (lines 1909, 3066, 3249, 3458 cited)
- [Astro] TechRadar interview with Nicolas Doucet (Team Asobi) - https://www.techradar.com/gaming/astro-bot-nicolas-doucet-interview
- [AstroTR] TechRadar opinion on Astro Bot haptics (secondary, via search) - https://techradar.com/gaming/astro-bot-has-reminded-me-why-i-fell-in-love-with-the-dualsense-controller
- [HD-Switch] TechRadar on HD Rumble (LRA vs ERM; via search summary, page body not rendered) - https://techradar.com/news/meet-the-minds-behind-nintendo-switchs-hd-rumble-tech ; Nintendo Ask the Developer Vol. 16 pt 2 (not opened) - https://www.nintendo.com/us/whatsnew/ask-the-developer-vol-16-nintendo-switch-2-part-2/
- [GAG] Game Accessibility Guidelines, "Include toggle/slider for any haptics" - https://gameaccessibilityguidelines.com/include-toggle-slider-for-any-haptics/
- [TLOU2] PlayStation Blog, "The Last of Us Part II accessibility features detailed" - https://blog.playstation.com/2020/06/09/the-last-of-us-part-ii-accessibility-features-detailed
- [UE-FF] Epic, Force Feedback in Unreal Engine - https://dev.epicgames.com/documentation/en-us/unreal-engine/force-feedback-in-unreal-engine
- [UE-Py-PC] Epic, Unreal Python API 5.8, `unreal.PlayerController` - https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PlayerController
- [UE-Py-PCM] `unreal.PlayerCameraManager` - https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PlayerCameraManager
- [UE-Py-GS] `unreal.GameplayStatics` - https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GameplayStatics
- [UE-Py-misc] `DynamicForceFeedbackAction`, `ForceFeedbackEffect`, `ForceFeedbackChannelDetails`, `ForceFeedbackComponent`, `CameraShakeBase`, `DefaultCameraShakeBase`, `SimpleCameraShakePattern`, `PerlinNoiseCameraShakePattern`, `PerlinNoiseShaker`, `WaveOscillatorCameraShakePattern`, `WaveOscillator`, `WorldSettings`, `Actor`, `InputDeviceSubsystem` - same base URL `.../python-api/class/<Name>`
- [UE-API] Epic C++ API pages (Cloudflare-blocked; only search-index snippets seen) - https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/APlayerController/PlayDynamicForceFeedback , https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FDynamicForceFeedbackDetails
- [UE-forum] Epic forums, "Play Dynamic Forcefeedback C++" (2017) - https://forums.unrealengine.com/t/play-dynamic-forcefeedback-c/374909
- [UhiyamaUE] "Making Hits Feel Good in UE5: Hitstop, Camera Shake, and Knockback" (secondary tutorial) - https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/
- [Vlambeer], Sakurai hitstop: see `research_strike.md` §7.

## What I am unsure of
- Exact C++ signature of the native `PlayDynamicForceFeedback` overload and its handle semantics (B).
- How Unreal combines multiple dynamic actions, and its exact XInput mapping (B, check in source on the PC).
- Gamepad motor spin-up times: I only found phone-motor figures; the "~30 ms / ~60 ms shortest useful pulse"
  is an inference to be measured with the probe.
- Whether a runtime-built `UForceFeedbackEffect` reports a valid duration outside the editor.
- Whether UE 5.4-5.8 on Windows uses GameInput (trigger motors) by default; I believe XInput is the default and
  GameInput is an optional plugin in recent versions.
- All pattern numbers in §4 are proposals; only the Celeste, Returnal, Android and TLOU2 items are sourced.
