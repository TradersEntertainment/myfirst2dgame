"""Generates docs/design/anim/clip_list.json (lale-body part A). The list is data; this script only keeps every entry
in the same shape. Edit the tables here, re-run, then run pipeline/charmotion/clip_list_check.py."""
import json
import sys

OUT = sys.argv[1]
G_KEYED = ["G-M1 spec sheet", "G-M2 strip (194 px + 40 px silhouettes)", "G-M3 judge motion M-1..M-5", "G-M4 blind description", "G-M5 engine parity"]
G_PROC = ["G-M2 strip", "G-M3 judge motion", "G-M5 engine parity"]
G_STORY = ["G-M1 staging sheet (<= 3 poses, timing, look-at, camera)", "G-M2 strip", "G-M3 judge motion M-1, M-2", "G-M4 blind description", "G-M5 engine parity"]

clips = []


def c(id, character, owner, tier, layer, loop, root_speed, key_poses, frames_60, events, keyed_chains, props, body_state, sources,
      notes="", status="to_key", gate=None, aliases=None, face="evening", package="lale-locomotion (Q08 part C)"):
    clips.append({"id": id, "character": character, "owner": owner, "tier": tier, "layer": layer, "loop": loop,
                  "root_speed_mps": root_speed, "key_poses": key_poses, "frames_60hz": frames_60, "events": events,
                  "keyed_chains": keyed_chains, "props": props, "body_state": body_state, "face_of_day": face,
                  "gate": gate if gate is not None else (G_KEYED if owner in ("keyed", "blend", "pose_set") else G_PROC),
                  "status": status, "package": package, "sources": sources, "aliases": aliases or [], "notes": notes})


E = lambda name, f: {"name": name, "frame": f}
SPR = "springs only (braid, tails, fronts, strands)"
POLE_UP = "pole: pole_hand_r_upper (upright staff, middle zone)"
POLE_TRAIL = "pole: pole_hand_r_balance (trail carry, 5-10 deg down behind, flame 0.9-1.0 m behind)"

# ------------------------------------------------------------------ Lale, evening action (ACTION 9.1 Tier 1 = 16) + start/stop
c("idle_evening", "lale", "keyed", 1, "base", True, 0.0, ["idle_ev_weight_left", "idle_ev_shift", "idle_ev_weight_left_b", "idle_ev_breath_out"], 480,
  [E("pole_settle", 0)], ["none (springs)"], [POLE_UP + "; butt planted beside the right foot"],
  "Grounded, |vx| < 0.05 m/s, recovery_left == 0, not in a socket hold", ["ACTION 9.1 (idle)", "LALE 7 (waiting)", "QUALITY_BAR M-6"],
  "8 s loop with an uneven weight shift (no visible repeat in 30 s: phase-offset breath 4.6 s); one of the >= 4 evening idles of the idle set (idle_evening, idle_evening_arms_folded, seeds, check_watch).",
  status="draft exists (idle_a/idle_b, 4 s): re-key", aliases=[])
c("idle_evening_arms_folded", "lale", "keyed", 1, "base", True, 0.0, ["arms_folded_pole_on_shoulder", "arms_folded_shift"], 600, [],
  ["none"], ["pole: leaning on her right shoulder (no hand)"], "as idle_evening, after >= 6 s of stillness, chosen by context (waiting for Lokum)",
  ["LALE 7 (waiting: arms folded, the pole leaning on her shoulder)", "QUALITY_BAR M-6"], "idle variant 2 of 4 (evening).")
c("walk_evening", "lale", "keyed", 1, "base", True, 1.4, ["walk_contact", "walk_down", "walk_pass", "walk_up", "(mirrored x4)"], 64,
  [E("footstep_r", 0), E("pole_tap", 0), E("footstep_l", 32)], ["none (springs)"], [POLE_UP + "; ferrule taps every second step"],
  "Grounded, phase-synced locomotion blend weight at |vx| <= 1.4 m/s", ["ACTION 9.1 (walk)", "LALE 4 (evening gait: longer, lower, more forward)", "animation-acting M2"],
  "Cadence 1.875 steps/s at 1.4 m/s (stride 0.75 m). Engine fault (PC round 11): the pole pops shortly after the walk starts (the planted-butt gait solve). Fix in part C: the butt plant blends in over the first stride.",
  status="draft exists (128 frames at 120 Hz): re-key with a start", aliases=[])
c("run", "lale", "keyed", 1, "base", True, 3.6, ["run_contact", "run_down", "run_pass", "run_up", "(mirrored x4)"], 42,
  [E("footstep_r", 0), E("footstep_l", 21), E("coat_swish", 15)], ["coat_bl", "coat_br (tails lift 30-40 deg)", "coat_fl/coat_fr (front opens round the DRIVING thigh)", "braid (back 15-25 deg)"],
  [POLE_TRAIL], "Grounded, locomotion blend weight at |vx| >= 3.6 m/s (cap 4.5 grows the stride, not the cadence beyond 3.0 steps/s)",
  ["ACTION 9.1 (run (pole carried))", "LALE 7 (trail carry)", "animation-acting D4, P5"],
  "The draft run carries the pole level at chest height, 1 m ahead of her face: a lance at 40 px (D4). Part C re-poses: pole 5-10 deg down BEHIND, flame low behind, more forward lean at 3.6 m/s, left arm pumping low. Cadence 2.86 steps/s.",
  status="draft exists (run / run_keyed): re-pose carry", aliases=["run (pole carried)"])
c("locomotion", "lale", "blend", 1, "base", True, None, ["walk_evening <-> run, phase-synced by foot contact"], None, [],
  ["as the blended clips"], [POLE_TRAIL], "Grounded: blend weight = clamp((|vx| - 1.4) / 2.2, 0, 1); phase kept across the blend",
  ["animation-acting M2", "core_requests R10"], "One 1-D blend; never a single clip played faster. Needs the core's phase-synced blend (core-motion-runtime).",
  status="needs core blend", gate=G_PROC)
c("start", "lale", "keyed", 1, "base", False, None, ["run_first_step (LALE pose 3)", "run_push"], 7, [E("footstep_r", 0), E("footstep_l", 5)],
  ["braid and tails still hanging (the lag is the read)"], [POLE_TRAIL], "Grounded, |vx| rising from < 0.05 with input held: the 13-step 0 -> run",
  ["LALE 9.3", "animation-acting D9, P5"], "Zero anticipation; pelvis 4 cm down, 12 deg lean from the ankle. Fixes the 279 mm walk-start slide (M-1).",
  aliases=["first step of a run"])
c("stop", "lale", "keyed", 1, "base", False, None, ["stop_brake", "stop_skid (0.10 m)", "stop_settle"], 18, [E("footstep_l", 0), E("skid", 1), E("footstep_r", 9)],
  ["coat (swings forward, settles in 1.5 swings: springs)"], [POLE_TRAIL + " -> upright"], "Grounded, no input, speed falling on the 14-step stop curve",
  ["ACTION 2.3 amendment (14 steps, 0.10 m skid)", "animation-acting P5"], "Draft exists (0.30 s at 120 Hz, feet 0.0 mm drift).", status="draft exists: re-time to 14 steps + skid")
c("turn_skid", "lale", "keyed", 1, "base", False, None, ["turn_plant", "turn_head_leads", "turn_shoulders", "turn_pelvis"], 11, [E("footstep_l", 0), E("skid", 0), E("footstep_r", 8)],
  ["coat (swings the old way for one beat: keyed cloth_v2_turn)", "braid (to the far side and back)"], [POLE_TRAIL + " (swapped hand by the mirror)"],
  "TurnSkid event; turn_skid_left > 0 (22 steps); the facing flips at the clip's mid frame (mirror)", ["ACTION 9.1 (turn skid)", "ACTION 2.3 (0.18 s)", "LALE 5.3", "animation-acting M8"],
  "Head 2 frames before shoulders, shoulders before pelvis. The mirror (scale X -1) is invisible in 5.8.4 (PC round 11).", aliases=["turn skid"])
c("air_set", "lale", "pose_set", 1, "base", False, None, ["air_rise (vy >= +1.5)", "air_apex (|vy| < 0.8, the hang band)", "air_fall (vy <= -1.5)"], None,
  [E("takeoff", 0)], ["coat (keyed bell: cloth_v2_jump_*)", "braid (lags at take-off, floats at apex)"], [POLE_TRAIL],
  "Airborne (any ArcKind): weights from vy each step; the TookOff step shows air_rise at once (input beats animation)",
  ["ACTION 9.1 (air pose set)", "animation-acting M6, D10"], "Replaces take-off, rise, apex and fall: a 0.35 m hop, the 0.95 m jump, a 1.35 m bounce and a 1.60 m vault each look complete. The draft's fixed 125-frame jump retires when this lands.",
  status="draft has a fixed jump clip: replace", aliases=["air pose set"])
c("land_light", "lale", "keyed", 1, "additive", False, None, ["land_contact", "land_compress (pelvis drop = min(v/9.5,1) x 0.05..0.25 m)"], 2,
  [E("land", 0), E("footstep_l", 0), E("footstep_r", 1)], ["coat (hem 3 frames late, keyed cloth_v2_jump_land / land_late / slap)", "braid (drops onto the collar, one rebound)"],
  [POLE_TRAIL], "Landed(Light): impact < 7.2 m/s; recovery 4 steps; the pelvis drop carries the weight", ["ACTION 9.1 (land)", "ACTION 2.3 (light landing)", "LALE 5.3"],
  "The clip is a short additive over the locomotion it lands into; a buffered jump cancels it.", aliases=["land", "light landing"])
c("land_hard", "lale", "keyed", 1, "base", False, None, ["land_contact", "land_compress_deep (LALE pose 6)", "land_rise"], 6,
  [E("land", 0), E("footstep_l", 0), E("footstep_r", 1), E("ferrule_plant", 1)], ["coat (hem late, slap)", "braid"], ["pole: ferrule planted beside the right foot as a third leg"],
  "Landed(Hard): impact >= 7.2 m/s; recovery 12 steps", ["ACTION 9.1 (land)", "ACTION 2.3 (hard landing)", "LALE 9.6"], "Head 2 frames late (M-4).", aliases=["hard landing"])
c("roll", "lale", "keyed", 2, "base", False, None, ["roll_tuck", "roll_shoulder", "roll_up"], 19, [E("land", 0), E("roll_cloth", 6), E("footstep_r", 18)],
  ["coat (keyed wrap)"], ["pole: held along the body, never under her"], "Landed(Roll) then BodyPhase::Roll (38 steps), cancellable by a jump after step 8",
  ["ACTION 9.2 (Tier 2: roll)", "ACTION 2.3"], "Tier 2 flag: built only if the lab shows it is needed.", status="tier 2")
c("mantle_one_hand", "lale", "keyed", 1, "base", False, None, ["mantle_reach", "mantle_pull", "mantle_knee", "mantle_stand"], 22,
  [E("hand_plant", 0), E("knee_on_lip", 10), E("footstep_r", 21)], ["coat (keyed: hangs over the lip)"], ["pole: in the right hand, swung clear of the ledge (never on her back)"],
  "BodyPhase::Mantle (43 steps); cancellable into a jump after step 24", ["ACTION 9.1 (mantle)", "LALE 11 (mantle_one_hand)", "LALE 7 (climbing)"], aliases=["mantle"])
c("sweep", "lale", "keyed", 1, "upper", False, None, ["sweep_gather (startup)", "sweep_contact (held through hit-stop)", "sweep_follow", "sweep_recover"], 13,
  [E("whoosh", 1), E("contact", 2), E("coat_swish", 4)], ["braid (swings opposite the arc: keyed)", "tails"], ["pole: slides along its axis in the hand socket (procedural pole_slide)"],
  "st_strike sweep: startup 3, active 8, recovery 14 steps; upper layer over locomotion when running (85 % speed), full body standing; air: same clip + sweep_aim",
  ["ACTION 9.1 (sweep (one clip))", "ACTION 2.5", "LALE 7 (beat), 9.5", "animation-acting M10"],
  "A carpet-beater's arc from the shoulder (1.38 m), -35 to +80 deg ground, -75 to +40 air; never a spin. Engine fault (PC round 11): the draft strike's wind-up (from behind the head) arrives in 2-3 frames and reads as a snap. Rule now: the startup never travels the pole more than 40 mm per 60 Hz frame at the flame end beyond the carry it starts from; the arc starts where the carry already is (upright when walking: the arc goes forward-down; trail carry when running: the arc rises under and up). Contact pose is one line from rear toe to cup and is held through every hit-stop step.",
  status="draft strike_overhead exists: replace", aliases=["sweep (one clip)", "beat"])
c("plant_extend", "lale", "keyed", 1, "base", False, None, ["plant_down (pole straight down under her feet)", "plant_seek_hold"], 1,
  [E("plant_whoosh", 0)], ["coat (bell)"], ["pole: straight down, both hands upper zones"], "st_strike plant: startup 2 steps, then held while seeking (<= 30 steps) and latched (<= 60)",
  ["ACTION 9.1 (plant extend)", "ACTION A3"], "Readability is straightness: no tucked knees, never a pogo.", aliases=["plant extend"])
c("spring_off_iron", "lale", "keyed", 1, "base", False, None, ["plant_compress (contact, held through hit-stop)", "plant_push", "spring_release"], 8,
  [E("ferrule_iron", 0), E("pole_creak", 2)], ["coat (keyed bell)", "braid"], ["pole: bends (visual bend on the pole joint)"],
  "Plant resolve -> launch_body (Fixed arc, absolute apex); then air_set", ["ACTION 9.1 (spring off iron)", "ACTION A3.3-3.5"], "A vault off iron, never a pogo.", aliases=["spring off iron"])
c("vault_run_plant", "lale", "keyed", 1, "base", False, None, ["vault_plant (ferrule 1.2 m ahead)"], 4, [E("ferrule_plant", 0)], ["coat"],
  ["pole: pole_world (detached, planted)", "hands to the upper zones"], "st_strike vault: plant 8 steps", ["ACTION 9.1 (vault run-plant)", "ACTION 2.5, A4"], aliases=["vault run-plant"])
c("vault_pivot_release", "lale", "keyed", 1, "base", False, None, ["vault_pivot (LALE pose 4: push-over, pelvis past the pole)", "vault_release"], 12,
  [E("pivot_tick", 6), E("wood_creak", 6), E("release", 12)], ["coat (fanned below her like a bell turned sideways: keyed)", "braid (floating)"],
  ["pole: pole_world -> back to hand_r at release"], "st_strike vault pivot 24 steps (vertical at step 12, the perfect window), she leaves the ground on step 32 -> air_set",
  ["ACTION 9.1 (vault pivot-release)", "LALE 9.4"], "A push-over, never a hang or a pogo.", aliases=["vault pivot-release"])
c("socket_plant_in", "lale", "keyed", 1, "base", False, None, ["socket_lift_pole", "socket_set (pole upright in the ring, hood open)"], 15,
  [E("ferrule_ring", 14), E("hood_open", 15)], ["none"], ["pole: pole_world in the socket"], "A12 plant: down + strike held at a socket, plant 30 steps",
  ["ACTION 9.1 (socket plant-in)", "ACTION A12"], "Played reversed (18 steps) for the lift: see socket_lift.", aliases=["socket plant-in"])
c("socket_hold", "lale", "keyed", 1, "base", True, 0.0, ["socket_hold (both hands on the shaft)", "socket_hold_brace"], 120, [],
  ["none"], ["pole: in the socket, both hands at the middle zone"], "A12 held: she cannot walk; head turns, crouch and flinch are additive",
  ["ACTION 9.1 (socket hold)"], "The press of a karaltı on the pool's edge is felt in the hands (rumble), seen as a small brace (additive).", aliases=["socket hold"])
c("socket_lift", "lale", "keyed", 1, "base", False, None, ["socket_plant_in reversed"], 9, [E("ferrule_ring", 0)], ["none"], ["pole: socket -> hand"],
  "A12 release: lift 18 steps", ["ACTION 9.1 (lift = plant-in reversed)", "ACTION 2.5"], "Same clip as socket_plant_in, played backward at 30/18 speed.",
  aliases=["lift = plant-in reversed"])
c("check_swing_gather", "lale", "keyed", 1, "upper", False, None, ["gather_pole_to_chest", "gather_hold", "gather_release"], 15,
  [E("gather", 0)], ["braid"], ["pole: pulled in to her chest, head end up"], "A10.3: a living thing inside the arc (+0.25 m): no contact, she gathers",
  ["ACTION 9.1 (check-swing gather)", "ACTION A10.3"], "0.25 s; soft cloth-and-brass sound; a flinch of care, not of fear.", aliases=["check-swing gather"])
c("hood_repair", "lale", "keyed", 1, "base", False, 0.0, ["at_bench_loupe", "thread_hood", "test_hinge"], 180, [E("hinge_click", 150)], ["none"],
  ["pole: on his bench; the hood; the loupe"], "Interact (3 s close interact), standing at the bench", ["ACTION 9.1 (hood repair (P3, close))", "ACTION 2.4"],
  "Close shot: hands and face; blinks and gaze (M-9).", gate=G_STORY, aliases=["hood repair"], package="lale-character / staging")

# ------------------------------------------------------------------ Lale, procedural in the core (ACTION 9.2)
for pid, desc, src, st in [
    ("pole_slide", "the pole slides along its own axis in the hand socket so the tip meets the strike point on the contact step (no arm IK)", "ACTION 9.2", "Strike active"),
    ("sweep_aim", "additive aim rotation on clavicle and spine for the sweep (every height and the air arc)", "ACTION 9.2", "Strike startup/active"),
    ("hood_flick", "the cap: an 8-step additive thumb flick + the hood joint's rotation", "ACTION 9.2, 2.5 (Cap)", "Cap pressed"),
    ("breath_hold", "inhale-hold and exhale through st_anim's breathing parameter", "ACTION 9.2, A7", "A7 breath (tek nefes)"),
    ("people_stop_look", "people: stop plus a look-at (no pardon clip)", "ACTION 9.2, A10.5", "bumped a person"),
    ("step_back", "stepping back when her fire is closed over: a root offset over the hard-landing pose", "ACTION 9.2", "karalti close_over"),
    ("look_at", "head (and neck share) toward the target; eyes before hand >= 6 frames for every hand contact", "animation-acting M20, QUALITY_BAR M-7", "any authored target"),
    ("lean", "lean into acceleration (lean input = accel / K)", "ACTION 2.3", "Grounded acceleration"),
    ("pelvis_drop", "landing pelvis drop proportional to min(v / 9.5, 1), 0.05-0.25 m", "ACTION 2.3", "Landed")]:
    c(pid, "lale", "procedural", 1, "additive", None, None, [], None, [], [], [], st, [src], desc, status="core runtime", gate=G_PROC,
      package="core-motion-runtime")
c("put_out", "lale", "procedural", 1, "upper", False, 0.0, ["reach_up_lamp + hood held down"], 36, [E("hood_close", 30)], ["none"], ["pole hood"],
  "Cap held 72 steps within 1.2 m of a lamp or Lokum", ["ACTION 9.2 (put out = the existing reach_up_lamp plus the hood held down)", "ACTION 2.2"],
  "Composition of reach_up_lamp and hood_flick held; no new keys.", status="composition", gate=G_PROC, aliases=["put out"])
c("cupped_hands_lantern", "lale", "keyed", 2, "base", False, 0.0, ["cup_hands_at_glass (LALE 9.8 variant)", "breath"], 150, [E("breath_out", 120)],
  ["none"], ["his lantern on the wall"], "F, held strike at grandfather's lantern after lamps_ok", ["ACTION 9.2 (Tier 2: F's cupped hands)", "LALE 9.8 (variant, F)"],
  "The one authored moment where her face is close; the eye-contact exception is NOT here (see bible).", gate=G_STORY, status="tier 2 (F)", package="staging-and-faces", aliases=["F's cupped hands at the lantern"])
for hid, kp in (("hook_catch", ["hook_reach", "hook_catch"]), ("hook_swing", ["hook_swing_fwd", "hook_swing_back"]), ("hook_release", ["hook_release"])):
    c(hid, "lale", "keyed", 2, "base", hid == "hook_swing", None, kp, None, [], ["coat", "braid"], ["pole: hooked on the fixture"],
      "A5 hook (Tier 2: built only if lab phase E needs it)", ["ACTION 9.2 (the hook set (catch, swing poses, release))", "ACTION A5"], status="tier 2",
      aliases=["the hook set"] if hid == "hook_catch" else [])

# ------------------------------------------------------------------ Lale, the hour-in-the-light and puzzle verbs (st_player.h list kept)
P_MORN = "pole: folded on the bag strap (morning) / taper in hand"
for pid, tier, layer, loop, kp, fr, ev, props, st, src, notes, alias in [
    ("kneel_kindle_match", 1, "base", False, ["kneel_down (right knee on the cobbles)", "THE COVER (LALE pose 2)", "match_strike", "cup_flame", "rise"], 150,
     [E("knee_down", 20), E("match_strike", 60), E("flame_take", 110)], ["matchbox", "pole on the ground along her line", "the lighter by her knee"],
     "R10 kindle at Lokum (standing strike-press at Lokum = the kneel)", ["st_player.h", "LALE 9.2 (THE COVER)", "ACTION A10.2"],
     "Back panels pooled on the cobbles behind the right knee (keyed: cloth_v2_kneel). Lokum side-on in front of her knee.", ["kneel_kindle", "kneel_light", "the kneel"]),
    ("light_taper", 1, "upper", False, ["dip_taper_to_wick", "hold", "lift"], 60, [E("flame_take", 36)], ["taper"], "R10 meeting at Lokum with a taper (the slow dip)",
     ["st_player.h", "ACTION A10.2 (the slow dip)"], "", ["the dip"]),
    ("reach_up_lamp", 1, "upper", False, ["reach_up", "touch_wick", "lower"], 48, [E("wick_touch", 24)], ["taper or pole"], "R10 at a lamp's wick",
     ["st_player.h", "CORE_DELTA M2"], "", []),
    ("pinch_taper", 1, "upper", False, ["bring_to_face", "pinch (LALE 9.8)", "smoke_turn_away"], 42, [E("pinch", 24)], ["taper"], "cap tap with a taper and nothing in focus",
     ["st_player.h", "ACTION 2.2", "LALE 9.8"], "", ["pinch_flame"]),
    ("pinch_wick", "story", "upper", False, ["lower_pole_through_left_hand", "pinch_through_lid (LALE 9.8)", "turn_from_smoke"], 54, [E("pinch", 34)],
     ["pole: lowered through the left hand, cup at face height"], "story put-out at a door lamp", ["SLICE_V3 5", "HOUSEHOLDS (pinch wick)", "LALE 9.8"], "", ["pinch wick"]),
    ("blow_lantern", 1, "upper", False, ["cup_hands", "breath"], 60, [E("breath_out", 40)], ["a lantern"], "putting out a lantern by breath",
     ["st_player.h", "CORE_DELTA M2", "LALE 9.8 variant"], "Outside F the put-out is the hood or the pinch; this clip is kept for the lanterns that have no hood.", []),
    ("carry_flame_up", "story", "upper", False, ["taper_cupped_climb"], None, [], ["taper"], "carrying a hand flame up a stair (portal walk)", ["SLICE_V3 5"], "", []),
    ("astrolabe_raise", 1, "upper", False, ["astro_raise (LALE pose 7)"], 24, [E("chain_taut", 18)], ["astrolabe on its chain"], "LT, grounded and < 0.5 m/s (A13)", ["st_player.h", "ACTION 2.2, A13"], "", []),
    ("astrolabe_hold", 1, "upper", True, ["astro_hold"], 120, [], ["astrolabe"], "astrolabe raised", ["st_player.h"], "The one pose in which she looks like him.", []),
    ("astrolabe_turn", 1, "upper", False, ["thumb_push_rim"], 12, [E("rim_tick", 6)], ["astrolabe"], "LB/RB while raised", ["st_player.h", "LALE 9.7"], "", ["turning the astrolabe"]),
    ("astrolabe_lower", 1, "upper", False, ["astro_lower"], 18, [], ["astrolabe -> pocket"], "astrolabe lowered", ["st_player.h"], "", []),
    ("reach", 1, "upper", False, ["reach_hand"], 30, [E("hand_contact", 15)], [], "interact at hand height", ["st_player.h"], "", []),
    ("reach_low", 1, "base", False, ["crouch_reach"], 40, [E("hand_contact", 20)], [], "interact at ground height", ["st_player.h"], "", []),
    ("reach_high", 1, "upper", False, ["reach_overhead"], 36, [E("hand_contact", 18)], [], "interact overhead", ["st_player.h"], "", []),
    ("pick_up", 1, "base", False, ["bend", "grip", "rise"], 36, [E("hand_contact", 16)], ["item: prop swap on the hidden frame"], "Hands (B/E) on an item", ["st_player.h", "CORE_DELTA 10.8"], "", []),
    ("put_down", 1, "base", False, ["bend", "release", "rise"], 36, [E("release", 18)], ["item"], "Hands (B/E) put back", ["st_player.h", "CORE_DELTA 10.8"], "", []),
    ("give", 1, "upper", False, ["offer", "release"], 36, [E("release", 20)], ["item"], "give to a person", ["st_player.h"], "", []),
    ("push", 1, "base", True, ["push_lean"], 60, [], [], "Hands (B/E) held on a pushable", ["st_player.h", "CORE_DELTA 10.8"], "", ["palm on door / push"]),
    ("pull_hold", 1, "base", True, ["pull_lean"], 60, [], [], "Hands held on a pullable", ["st_player.h", "CORE_DELTA 10.8"], "", []),
    ("crank", 1, "base", True, ["crank_up", "crank_down"], 72, [E("ratchet", 36)], ["crank"], "Hands held on a crank", ["st_player.h"], "", []),
    ("carry_idle", 1, "upper", True, ["carry_hand"], 120, [], ["item in one hand (hand carry)"], "holding an item, standing", ["st_player.h"], "", []),
    ("carry_walk", 1, "upper", True, ["carry_hand_walk"], 64, [], ["item"], "holding an item, walking (upper layer over walk_morning / walk_evening)", ["st_player.h"], "", []),
    ("carry2_idle", 1, "upper", True, ["carry_both"], 120, [], ["big item in both hands"], "both-hands carry, standing", ["st_player.h"], "", []),
    ("carry2_walk", 1, "upper", True, ["carry_both_walk"], 64, [], ["big item"], "both-hands carry, walking", ["st_player.h"], "", []),
    ("door_enter", 1, "base", False, ["hand_on_door", "step_through"], 48, [E("door_push", 12), E("footstep_r", 30)], [], "portal use", ["st_player.h", "CORE_DELTA 10.8"], "", []),
    ("sit", 1, "base", True, ["sit_down", "sit"], 90, [], [], "sit on an authored seat", ["st_player.h", "CORE_DELTA 10.8"], "", ["sit stool / bench"]),
    ("call", 1, "upper", False, ["turn_head_call"], 30, [E("call", 10)], [], "Lokum come (Y/Q)", ["st_player.h", "ACTION 2.2"], "No wave: a half-turn of the head and a word (audio).", []),
    ("point", 1, "upper", False, ["point_spot"], 30, [], [], "Lokum go: send him to a spot", ["st_player.h", "ACTION 2.2"], "Hers, not his: Lokum never points (DIRECTOR_NOTES 14.2).", []),
    ("nod", 1, "additive", False, ["nod"], 24, [], [], "gesture used by scripts", ["st_player.h"], "", []),
    ("shake_head", 1, "additive", False, ["shake"], 30, [], [], "gesture used by scripts", ["st_player.h"], "", [])]:
    c(pid, "lale", "keyed", tier, layer, loop, 0.0 if layer == "base" and not loop else None, kp, fr, ev, ["springs only"], props, st, src, notes,
      face="both", gate=G_STORY if tier == "story" else G_KEYED, aliases=alias, package="hands-on-the-world (P7)")

# ------------------------------------------------------------------ Lale, morning body, idles, tells and changes (LALE 4, 11; M-6)
for pid, tier, layer, loop, rs, kp, fr, ev, props, st, src, notes, alias, face in [
    ("idle_morning", 1, "base", True, 0.0, ["hands_in_pockets", "weight_shift", "look_a_beat_long"], 480, [], [P_MORN], "Grounded still, morning face",
     ["st_player.h (idle)", "LALE 4 (morning)"], "Morning idles 1 of >= 4: idle_morning, idle_morning_look, yawn, knee_rub.", [], "morning"),
    ("idle_morning_look", 1, "base", False, 0.0, ["look_at_thing", "hold", "look_away"], 180, [], [P_MORN], "after >= 5 s still, a thing of interest in view",
     ["st_player.h (idle_look)", "LALE 4 (looks at things a beat long)"], "", [], "morning"),
    ("walk_morning", 1, "base", True, 1.2, ["heel_first_contact", "down", "pass", "up", "(mirrored)"], 60, [E("footstep_r", 0), E("footstep_l", 30)], [P_MORN],
     "Grounded walk, morning face", ["st_player.h (walk)", "LALE 4 (heel first, quick, then stopping short)", "QUALITY_BAR M-6 (told apart blind 4/5)"], "", [], "morning"),
    ("stop_short", 1, "base", False, None, ["stop_short"], 14, [E("footstep_l", 0), E("footstep_r", 8)], [P_MORN], "morning stop", ["LALE 4 (stopping short)"], "", [], "morning"),
    ("yawn", 1, "additive", False, None, ["yawn_open", "yawn_hold", "yawn_close"], 150, [E("yawn", 30)], [], "tell: data-triggered (tiredness), also mid-walk (upper layer)",
     ["LALE 11 (yawn)", "LALE 1.2", "QUALITY_BAR M-6", "animation-acting M18"], "", [], "both"),
    ("seeds", 1, "upper", False, None, ["seed_to_teeth", "crack", "spit_shell"], 120, [E("seed_crack", 50)], ["sunflower seeds"], "tell: waiting (Lokum catching up), standing",
     ["LALE 11 (seeds (wait))", "LALE 8 (she cracks a seed)", "QUALITY_BAR M-6"], "", [], "both"),
    ("check_watch", 1, "upper", False, None, ["lift_wrist", "look", "lower"], 72, [], ["his watch"], "tell: data-triggered (night nurse habit); removed after Saniye's household",
     ["HOUSEHOLDS (check_watch idle (removed after Saniye))", "QUALITY_BAR M-6"], "", ["check_watch idle"], "both"),
    ("knee_rub", 1, "upper", False, None, ["heel_of_hand_on_knee", "rub"], 96, [], [], "tell: sitting or after kneeling (the kneeling knee, ten years of it)",
     ["LALE 9.9", "QUALITY_BAR M-6"], "", ["the knee rub"], "both"),
    ("sit_step_dawn", "story", "base", True, 0.0, ["dawn_on_his_step (LALE pose 9)"], 600, [], ["tea glass on the step"], "authored dawn beat on the workshop step",
     ["LALE 9.9"], "Combines with knee_rub and yawn as additives.", ["dawn on his step"], "morning"),
    ("dusk_change", 1, "base", False, 0.0, ["bag_off_to_hook", "pole_join_two_clicks", "glove_on", "braid_out_of_collar", "scarf_loosen"], 180,
     [E("bag_hook", 30), E("pole_click", 70), E("pole_click", 82), E("braid_swap", 120), E("scarf_swap", 150)], ["bag", "pole (folded -> joined)", "glove", "braid loop shown on a hidden frame"],
     "the first-dusk transition, standing at the workshop door", ["LALE 4 (dusk change, 3 s)", "LALE 11 (dusk_change)", "LALE 7 amendment (two clicks)"],
     "The braid chain is KEYED for the whole clip until set_spring_weight exists (core_requests R9). Mesh swaps only under the hands (M-21).", [], "both"),
    ("dawn_change", 1, "base", False, 0.0, ["braid_twist_into_collar", "scarf_up"], 120, [E("braid_swap", 70), E("scarf_swap", 100)], ["braid hidden on a hidden frame"],
     "the dawn transition", ["LALE 4 (dawn change, 2 s)", "LALE 11 (dawn_change)"], "Braid chain keyed (R9).", [], "both"),
    ("buttons", 1, "upper", False, None, ["button_up"], 90, [], [], "buttons, playable while walking (upper layer)", ["LALE 4 (buttons, 1.5 s)"], "", [], "both")]:
    c(pid, "lale", "keyed", tier, layer, loop, rs, kp, fr, ev, ["springs only" if pid not in ("dusk_change", "dawn_change") else "braid (keyed)"],
      props, st, src, notes, face=face, aliases=alias, gate=G_STORY if tier == "story" else G_KEYED, package="lale-character (P6)")

# ------------------------------------------------------------------ Lale, story clips (SLICE_V3 5, HOUSEHOLDS, FINALE)
for pid, kp, fr, src, notes, alias in [
    ("cot_lie", ["lie_on_cot"], None, ["SLICE_V3 5", "HOUSEHOLDS (cot lie)"], "", ["cot lie"]),
    ("cot_sit_refuse", ["sit_on_cot_look_at_window"], None, ["SLICE_V3 5", "HOUSEHOLDS (cot sit/refuse)"], "No watch: she looks at the window and the light under the door.", ["cot sit/refuse", "cot lie/sit/refuse"]),
    ("plate_carry", ["carry_plate_two_hands"], 64, ["SLICE_V3 5", "HOUSEHOLDS (plate carry)"], "Upper layer over walk_morning; the plate that comes back full (P-?).", ["plate carry"]),
    ("condolence_nod", ["hand_to_chest_nod"], 48, ["SLICE_V3 5", "HOUSEHOLDS (condolence nod)"], "\"Dostlar sağ olsun\" (voice); a nod with the right hand to the chest; cultural reviewer checks it.", ["condolence nod"]),
    ("palm_on_door", ["palm_flat_on_door (LALE pose 1 variant)", "take_hand_away"], 120, ["SLICE_V3 5", "HOUSEHOLDS (palm on door / push)", "LALE 9.1"], "The gesture to remember: the hand taken away without pushing.", ["at his door"]),
    ("write_chart", ["write_standing"], 150, ["SLICE_V3 5", "HOUSEHOLDS (write chart)"], "A nurse's chart; the ledger hand.", ["write chart"]),
    ("kneel_feed_crock", ["kneel", "feed"], 120, ["SLICE_V3 5"], "", []),
    ("carry_crock", ["carry_crock"], 64, ["SLICE_V3 5"], "upper layer", []),
    ("sighting", ["stop", "look_up_long"], 180, ["SLICE_V3 5", "HOUSEHOLDS (the sighting)"], "The look up at the tower: a held stillness (stillness is a rule).", ["the sighting"]),
    ("lay_apron", ["two_hand_lay"], 90, ["SLICE_V3 5", "HOUSEHOLDS (lay/give)"], "The one two-hand close act, retargeted per household.", ["lay/give"]),
    ("wind_crank", ["crank_pull_down (LALE pose 10)", "crank_up"], 72, ["HOUSEHOLDS (wind crank)", "LALE 9.10", "FINALE (the winding)"], "Held input drives it (G-10): each turn is the player's.", ["winding the clock"]),
    ("hold_bus_door", ["hand_on_door_frame"], None, ["FINALE (holds B: her hand on the bus's door frame)"], "The bus leaves only when she lets go.", []),
    ("sit_bench_beside", ["sit_bench"], None, ["FINALE (Lale may sit beside her)"], "", [])]:
    c(pid, "lale", "keyed", "story", "upper" if pid in ("plate_carry", "carry_crock") else "base", pid in ("cot_lie", "sit_bench_beside", "hold_bus_door"), 0.0 if pid not in ("plate_carry", "carry_crock") else None,
      kp, fr, [], ["springs only"], [], "authored story beat (action runner)", src, notes, gate=G_STORY, aliases=alias, face="both", package="staging-and-faces (P12)")

# ------------------------------------------------------------------ Lokum (ACTION 9.3, st_player.h companion list, LOKUM.md)
for pid, owner, kp, src, notes, alias, status in [
    ("idle", "keyed", ["stand", "breathe (throat pump)"], ["st_player.h (companion)"], "", [], "to_key"),
    ("walk", "keyed", ["diagonal couplet gait"], ["st_player.h (companion)", "animation-acting M22"], "Root speed 0.3 / 0.45 / 0.6 m/s decided by LOKUM phase 2 strips (0.6 is MECHANIC 5 but reads as a scurry, LOKUM.md). Duty factor >= 0.75, foot drift <= 3 mm, shell roll 3-5 deg; lantern and bell lag the gait.", [], "to_key"),
    ("turn", "keyed", ["pivot_on_plastron"], ["st_player.h (companion)"], "A tortoise turning in place is a real behaviour (Lale's on-the-spot turn is the retired one).", [], "to_key"),
    ("hide", "keyed", ["withdraw"], ["st_player.h (companion)"], "", [], "to_key"),
    ("hidden", "keyed", ["withdrawn"], ["st_player.h (companion)"], "", [], "to_key"),
    ("unhide", "keyed", ["emerge"], ["st_player.h (companion)"], "", [], "to_key"),
    ("withdraw_and_peek", "keyed", ["withdraw", "peek"], ["ACTION 9.3"], "Tier 1: when a karaltı passes within 2 m.", ["withdraw-and-peek"], "to_key"),
    ("crane", "keyed", ["neck_stretch"], ["st_player.h (companion)", "CORE_DELTA M2"], "Kept ONLY as curiosity at food or warmth; never toward a puzzle target (he never points: DIRECTOR_NOTES 14.2).", [], "to_key"),
    ("sleep", "keyed", ["asleep"], ["st_player.h (companion)"], "", [], "to_key"),
    ("wake", "keyed", ["wake"], ["st_player.h (companion)"], "", [], "to_key"),
    ("stretch", "keyed", ["neck_and_legs_out"], ["st_player.h (companion)"], "", [], "to_key"),
    ("settle", "keyed", ["settle_down_plastron"], ["st_player.h (companion: sit)", "LOKUM (the settling gesture)"], "The companion list's `sit`.", ["sit"], "to_key"),
    ("bask", "keyed", ["neck_and_back_legs_flat_on_warm_stone"], ["LOKUM 6 (the bask clip on warm stone)"], "", ["the bask clip"], "to_key"),
    ("dig_in", "keyed", ["dig_at_path_edge", "dig_in_bed"], ["LOKUM (tries to dig in (clip))", "DIRECTOR_NOTES 14.2 (4) winter sleep after the kırkı"], "", [], "to_key"),
    ("settle_bloom", "procedural", ["lantern flame stands up on settling"], ["st_player.h (companion)", "CORE_DELTA M2"], "The flame, not the body.", [], "core runtime"),
    ("rise_lower", "procedural", ["lantern flame lowers on rising"], ["st_player.h (companion)", "CORE_DELTA M2"], "", [], "core runtime")]:
    c(pid, "lokum", owner, 1, "base", pid in ("idle", "walk", "hidden", "sleep", "bask"), None, kp, None, [],
      ["lantern (bail lag)", "bell"], ["his lantern"], "companion state", src, notes, status=status, aliases=alias, face="both",
      gate=["G-M2 strip", "G-M3 judge motion (M-1 feet 3 mm)", "G-M4 blind ('a tortoise walking slowly' 4/5)"], package="lokum-and-animals-acting (P10)")

# ------------------------------------------------------------------ karaltı (ACTION 9.4, SLICE_V3 5)
for pid, kp, src, notes, alias in [
    ("walk", ["weightless walk (no foot contact read, no bob)"], ["ACTION 9.4", "SLICE_V3 5 (Cevdet's karaltı)"], "", []),
    ("wrapped", ["wrapped_stand"], ["ACTION 9.4"], "", []),
    ("lean", ["lean_reach (the pull at 1.0 + lean)"], ["ACTION 9.4 (lean (the reach))"], "", ["lean (the reach)"]),
    ("press", ["press_at_pool_edge"], ["ACTION 9.4 (press at a pool's edge)", "ACTION A12.4"], "", ["press at a pool's edge"]),
    ("calmed_stand", ["calmed"], ["ACTION 9.4", "SLICE_V3 5"], "", ["calmed stand"]),
    ("follow_walk", ["follow"], ["ACTION 9.4", "SLICE_V3 5"], "", ["follow-walk"]),
    ("walk_roof", ["walk on the roof edge"], ["SLICE_V3 5 (Rahmi's karaltı)"], "", []),
    ("stand_look_down", ["lean over the skylight"], ["SLICE_V3 5"], "", []),
    ("telegraph_gulp", ["telegraph 0.35 s"], ["SLICE_V3 5", "ACTION A11"], "", []),
    ("lunge", ["lunge 2.6 m/s"], ["SLICE_V3 5", "ACTION A11"], "", []),
    ("close_over", ["close over her fire"], ["SLICE_V3 5"], "", []),
    ("unveil", ["unveiled pose held (the lift itself is a material effect, not a clip)"], ["SLICE_V3 5", "ACTION 9.4"], "", []),
    ("on_seam_turn", ["turn on the seam"], ["SLICE_V3 5"], "", []),
    ("stairs_down", ["navigation down a stair"], ["SLICE_V3 5 (nav)"], "A karaltı's nav clip; Lale's stairs_* stay retired.", []),
    ("raise_hand_knock", ["raise hand", "knock"], ["SLICE_V3 5 (Cevdet's karaltı)"], "", [])]:
    c(pid, "karalti", "keyed", 1, "base", pid in ("walk", "wrapped", "calmed_stand", "follow_walk", "walk_roof", "stand_look_down"), None, kp, None, [], ["cloth (fills like a sail; never body growth)"],
      [], "st_karalti state", src, notes, status="to_key", aliases=alias, face="evening",
      gate=["G-M2 strip", "G-M3 judge (weight meter reads the opposite of Lale)", "G-M4 blind ('a person', 'sad', 'lost'; never 'monster')"], package="karalti-motion (P8)")

retired = [
    {"id": "hop", "character": "lale", "reason": "children's-game signal (QUALITY_BAR 0b, M-11); the rail era's cosmetic hop. A jump is a real jump (air_set).", "replaced_by": "air_set"},
    {"id": "cheer", "character": "lale", "reason": "children's-game signal (0b: cheering, 'you did it'); chapter ends are not celebrated.", "replaced_by": None},
    {"id": "wave", "character": "lale", "reason": "cute clip (0b); greetings are a nod or the condolence nod.", "replaced_by": "nod / condolence_nod"},
    {"id": "paint", "character": "lale", "reason": "the postcard mechanic is retired ('Kartpostal' is a retired word in the judge kit's text rules).", "replaced_by": None},
    {"id": "stairs_up", "character": "lale", "reason": "rail-era; stairs are portals with a cut or a short scripted walk (ACTION A1.1, CORE_DELTA 10.8).", "replaced_by": "walk_* on a scripted root path"},
    {"id": "stairs_down", "character": "lale", "reason": "as stairs_up (the karaltı keeps its own nav clip of that name)", "replaced_by": "walk_* on a scripted root path"},
    {"id": "ladder", "character": "lale", "reason": "no ladder anywhere in Saatli (SAATLI, SLICE_V3 9.2; CORE_DELTA 10.8).", "replaced_by": None},
    {"id": "turn", "character": "lale", "reason": "the on-the-spot 180 deg turn of the rail era (CORE_DELTA 10.8): she turns by the mirror and a turn skid or a walking turn.", "replaced_by": "turn_skid"},
    {"id": "hurry", "character": "lale", "reason": "a faster walk clip played between walk and run is what M2 forbids: speed comes from one phase-synced walk <-> run blend.", "replaced_by": "locomotion"},
    {"id": "carry_hurry", "character": "lale", "reason": "as hurry.", "replaced_by": "carry_walk over locomotion"},
    {"id": "idle_hum", "character": "lale", "reason": "a fidget fired on a timer (6 s) is refused (animation-acting 4); she does not hum in a hushed town; idles are chosen by context.", "replaced_by": "idle set (idle_morning*, idle_evening*, seeds, check_watch, yawn)"},
    {"id": "kneel_kindle_lens", "character": "lale", "reason": "the lens is retired ('Mercek' is a retired word); kindling is by match or taper.", "replaced_by": "kneel_kindle_match"},
    {"id": "ride_stand", "character": "lale", "reason": "rides belonged to the journey chapters (held for later towns); Saatli v1 has no ride. Her hand on the bus door in the finale is hold_bus_door.", "replaced_by": "hold_bus_door"},
    {"id": "ride_sit", "character": "lale", "reason": "as ride_stand.", "replaced_by": None},
    {"id": "basket_carry_with_pole", "character": "lale", "reason": "LALE 11 asked for it, but QUALITY_BAR 0c (binding, newer): Lokum is never carried in view; the basket is the pack, off screen (LOKUM.md).", "replaced_by": None},
    {"id": "pardon", "character": "lale", "reason": "never made: people are a stop plus a look-at (ACTION 9.2).", "replaced_by": "people_stop_look"},
    {"id": "trot", "character": "lokum", "reason": "a tortoise does not trot (M22: diagonal couplet, slow); a cartoon device.", "replaced_by": "walk"},
    {"id": "pack_ride", "character": "lokum", "reason": "Lokum is never carried in view (QUALITY_BAR 0c).", "replaced_by": None},
    {"id": "hop_off", "character": "lokum", "reason": "follows pack_ride; a hop is a cute device.", "replaced_by": None},
    {"id": "ride_sit", "character": "lokum", "reason": "as pack_ride.", "replaced_by": None},
    {"id": "flame_sneeze", "character": "lokum", "reason": "cute device (0b); he never performs (DIRECTOR_NOTES 14.2).", "replaced_by": None},
    {"id": "light_offer", "character": "lokum", "reason": "'presents the candle': he never performs or helps; the player does the act (DIRECTOR_NOTES 14.2 rule 2).", "replaced_by": "kneel_kindle_match / light_taper (hers)"},
    {"id": "crane_flicker", "character": "lokum", "reason": "an attention hint toward a target: he never points, leads or warns (DIRECTOR_NOTES 14.2).", "replaced_by": None},
    {"id": "push", "character": "lokum", "reason": "treadwheel and nudging belonged to the journey chapters (a fable's helper, DIRECTOR_NOTES 14.2).", "replaced_by": None},
    {"id": "jump", "character": "lale", "reason": "the draft's fixed 125-frame jump: a fixed jump clip is what M6 forbids.", "replaced_by": "air_set + land_*"},
    {"id": "jump_keyed", "character": "lale", "reason": "the draft's keyed-cloth variant of the fixed jump (the keyed cloth moves into air_set's poses).", "replaced_by": "air_set + land_*"},
    {"id": "run_keyed", "character": "lale", "reason": "the draft's keyed-cloth variant: the keyed cloth is part of run itself from now on (one clip).", "replaced_by": "run"},
    {"id": "strike_overhead", "character": "lale", "reason": "the draft's strike (wind-up from behind the head in 3 steps: the engine's snap).", "replaced_by": "sweep"},
]

delegated = [
    {"package": "town-acting (P9)", "character": "townsfolk", "source": "docs/design/saatli/HOUSEHOLDS.md (Clips paragraphs) and SLICE_V3 5",
     "rule": "every backticked id in a 'Clips' paragraph of HOUSEHOLDS and in SLICE_V3 5's non-Lale, non-karaltı rows; owned and gated by P9 with this list's fields"},
    {"package": "lokum-and-animals-acting (P10)", "character": "cat", "source": "docs/design/SLICE_ASSETS.md (sbx_cat clips)", "rule": "the garden cat's clips"},
    {"package": "town-acting (P9)", "character": "the girl", "source": "docs/design/saatli/HOUSEHOLDS.md (Clips (the girl, 8))", "rule": "her eight clips"}]

request_names = {
    "_about": "Names the code requests (st_player.h). Puppet::set_variant picks '<name>_<variant>' first: variant 'morning' or 'evening' from the face of the day (DIRECTOR_NOTES 8 one posing path).",
    "lale": {"idle": ["idle_morning", "idle_evening"], "idle_look": ["idle_morning_look"], "walk": ["walk_morning", "walk_evening"],
             }}

body_contract = {
    "_about": "st_body / st_strike state -> clip. Both the feel lab's mannequin and Lale read THIS table (animation-acting D30). Steps are 1/120 s, frames 1/60 s.",
    "rows": [
        {"state": "Grounded, |vx| < 0.05, recovery_left == 0", "clip": "idle set (by face and context)", "blend_in_frames": 6},
        {"state": "Grounded, |vx| >= 0.05", "clip": "locomotion (walk <-> run, phase-synced; weight = clamp((|vx| - 1.4) / 2.2, 0, 1))", "blend_in_frames": 3},
        {"state": "Grounded, speed rising from rest with input (the 13-step 0 -> run)", "clip": "start", "blend_in_frames": 1},
        {"state": "Grounded, no input, on the 14-step stop curve", "clip": "stop", "blend_in_frames": 2},
        {"state": "event TurnSkid; turn_skid_left > 0 (22 steps)", "clip": "turn_skid", "blend_in_frames": 1},
        {"state": "event TookOff (any TakeoffKind); BodyPhase::Airborne", "clip": "air_set (weights by vy every step)", "blend_in_frames": 0, "rule": "the take-off step already shows air_rise (input beats animation, M-3)"},
        {"state": "event Landed(Light)", "clip": "land_light (additive pelvis drop = landing_pelvis_drop(speed))", "blend_in_frames": 0},
        {"state": "event Landed(Hard); recovery_left > 0 (12 steps)", "clip": "land_hard", "blend_in_frames": 0},
        {"state": "event Rolled; BodyPhase::Roll (38 steps)", "clip": "roll (Tier 2)", "blend_in_frames": 0},
        {"state": "event Mantled; BodyPhase::Mantle (43 steps, cancellable after 24)", "clip": "mantle_one_hand", "blend_in_frames": 1},
        {"state": "BodyPhase::VoidCut", "clip": "none (the cut); then idle set on Respawned", "blend_in_frames": 0},
        {"state": "event HeadBump", "clip": "additive head flinch (procedural)", "blend_in_frames": 0},
        {"state": "st_strike sweep (startup 3 / active 8 / recovery 14)", "clip": "sweep (+ sweep_aim, pole_slide); upper layer over locomotion when running", "blend_in_frames": 0},
        {"state": "st_strike plant (startup 2, seek <= 30, latched <= 60)", "clip": "plant_extend", "blend_in_frames": 0},
        {"state": "plant resolve -> launch_body (Fixed)", "clip": "spring_off_iron, then air_set", "blend_in_frames": 0},
        {"state": "st_strike vault: plant 8, pivot 24, leaves the ground on step 32", "clip": "vault_run_plant -> vault_pivot_release -> air_set", "blend_in_frames": 0},
        {"state": "A12 socket: plant 30 / held / lift 18", "clip": "socket_plant_in -> socket_hold -> socket_lift", "blend_in_frames": 1},
        {"state": "A10.3 check-swing", "clip": "check_swing_gather", "blend_in_frames": 0},
        {"state": "hit-stop (hold_body)", "clip": "the current pose held (the contact pose); the flame and its chain keep moving (A8.2)", "blend_in_frames": 0},
        {"state": "event Footstep (st_body)", "clip": "gameplay only (noise, Lokum); sound, rumble and dust fire from the CLIP's footstep events (M-10), which the locomotion phase keeps within +-1 frame of the body's", "blend_in_frames": None}],
    "transition_rule": "every transition is an inertial blend of <= 3 frames into the new clip's first key (M-3), never a hold; no clip locks input to finish itself"}

doc = {
    "format": "sunturn-clip-list/1",
    "about": ("The ONE clip list (lale-body part A, 2026-11-28). Every clip any binding document names for Lale, Lokum and the karaltı is "
              "here once, or in 'retired' with a reason; townsfolk, the girl and the cat are delegated to their packages with the same fields. "
              "Frame counts are at 60 Hz (the core steps at 120 Hz: 2 steps = 1 frame). Checked by pipeline/charmotion/clip_list_check.py. "
              "Bible: docs/design/ANIMATION_BIBLE.md."),
    "fps": 60, "core_step_hz": 120,
    "fields": {
        "owner": "keyed (key poses as data, sampled by the core) | procedural (core runtime, no keys) | blend (a 1-D blend of keyed clips) | pose_set (poses weighted by a body value) | composition (existing clips combined)",
        "tier": "1 = the slice; 2 = later / only if a lab gate needs it; story = authored beats",
        "layer": "base (full body) | upper (mask from spine_01) | additive",
        "frames_60hz": "null = driven by a body value or held by state",
        "events": "frame at 60 Hz relative to the clip start; fire sound, rumble and dust within +-1 frame (M-10)",
        "keyed_chains": "spring chains keyed in this clip (path (b), LALE 5.0); 'springs only' = the chains only lag",
        "body_state": "the st_body / st_strike state that requests it (body contract below)",
        "gate": "G-M1..G-M5 of the bible: all must pass before the owner sees it (QUALITY_BAR M-12)"},
    "clips": clips,
    "retired": retired,
    "delegated": delegated,
    "request_names": request_names,
    "body_contract": body_contract,
}
json.dump(doc, open(OUT, "w"), indent=1, ensure_ascii=False)
print(len(clips), "clips,", len(retired), "retired")
