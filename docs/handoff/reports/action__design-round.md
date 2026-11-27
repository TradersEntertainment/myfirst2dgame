# Report: the action layer (workflow `sunturn-fun-layer`: 5 research digests → 6 designs → 3 judges → synthesis → 3 stress tests → revision), 2026-11-27

Nineteen Opus agents, two hours. The text below is the lead designer's final report after the revision, unchanged.
The research digests and the six entries are in `docs/design/action/`; the decision on every stress finding is in
`docs/design/ACTION.md` Appendix B; the workflow script is in `tools/workflows/`.

---

I've revised the action layer and made it binding. Everything written is design text; no code was built or run in this step, and nothing has been tried in anyone's hands. The director committed a snapshot of the repository while I worked, so most of my edits are already in HEAD (461ed72).

Files written or changed:
- /home/user/myfirst2dgame/docs/design/ACTION.md (rewritten as revision 2; Appendix B is the full decision log)
- /home/user/myfirst2dgame/docs/design/MECHANIC.md (27 dated marks "[action, 2026-11-27]")
- /home/user/myfirst2dgame/docs/design/CHAPTERS_V2.md (14 marks)
- /home/user/myfirst2dgame/docs/design/CORE_DELTA.md (marks in §5, §7 and §8, plus a new §10)
- /home/user/myfirst2dgame/docs/handoff/briefs/feel_lab.md (new)
- /home/user/myfirst2dgame/docs/design/action/OZET_AKSIYON_TR.md (rewritten)

== VERDICTS (A = accepted, P = accepted in part, R = rejected; none rejected outright) ==
- T1 plant capsule — A. The capsule only latches the target. The bounce resolves when her feet are within 0.15 m of the iron. Height is a fixed apex (iron top +1.00, or +1.35 for perfect). Perfect means the press came 0–10 steps before contact.
- T2 landings — P. Light below 7.2 m/s (4 steps), hard above (12). The roll lasts 38 steps, a jump can cancel it after step 8, and it keeps the breath alive. The stumble is cut entirely rather than moved to 9.3 m/s.
- T3 air arc — A. In the air the sweep covers −75° to +40° at 1.9 m and weights downward when falling. Every scripted strike must sit inside its arc (lint V26).
- T4 putting out — A. Moved to holding the cap button for 0.6 s.
- T5 jump cut — A. The release cut applies only while jump is the only input. Bounces, vaults and hitches are fixed arcs. The apex hang applies to every arc.
- T6 lamp-post targets — A. Bar, crown and bracket are plant-only. Targets are chosen by category first, then angle. The 10° overwrite margin counts only against other ports.
- T7 diagonal stick — A. Down counts only within 35° of straight down. Holding down never brakes. The 0.3 s lean is cut.
- T8 vault — A. Plant 8 + pivot 24 steps; perfect is ±5 steps at pivot step 12. A jump pressed early is held, never a cancel; the pole ticks at the vertical. P's gap is 3.0 m, and a perfect vault reaches an upper landing at 3.6 m.
- T9 the breath's payoff — P. An ember ribbon trails the pole tip and grows per link. Every fourth link the place answers once. One optional "his round" line per town. Reach growth is cut; run speed grows up to link 8. Not taken: the stopped tower hand twitching (the tower stays dead until F).
- T10 first ten minutes — P. A cold bell and two swinging signs open Son Tur, instead of an iron lane before P2. The dry tock gets 4 steps of freeze and H 0.18.
- T11 karaltı too short — P. Added a reach (2.5 m, 0.35 s telegraph, a lunge) and closing at 0.9 m for 30 steps. In the slice, the wrapped lamp burns a wrong hour, so the lift must be followed by laying the right hour, and the second figure needs a copy. Not taken: template behaviours as variety.
- T12 freeze budget — A. Every freeze is an even number of steps, at least 4 (or 0). Cap of 16 frozen steps in any 120. Links never lengthen a freeze.
- T13 rumble — A. Link bonus capped at +0.10/+0.08. Forced silences mute classes 0–1 only, never a contact. Socket pressure is a pulse, not a hum. Floor 0.12. Wrong hour H 0.16. No take-off or swinging rumble.
- T14 keyboard cap — A. K or the right mouse button (F still works). Bind by physical key if the engine allows it. Full rebinding.
- T15 check-swing — A. Only a living thing inside the arc + 0.25 m. The gather has its own sound and the animal flinches.
- T16 socket hold — A. The pool's ring is drawn on the cobbles before planting. Perfect is ±15 steps. The pull to the pool's edge is written as rule R6.5a.
- T17 visibility — A. Polished patches at least 0.12 m. Valid targets glint.
- T18 long holds — A. Assist "Basılı tut yerine dokun" (tap instead of hold).
- T19 follower speed — A. A calmed karaltı follows at her speed up to 1.6 m/s and never loses her.
- T20 too little action — P. One set piece plus two iron lanes per chapter, plus "his round" lines. Never inside a puzzle space whose condition is still open.
- R1 herding — A. New R6.5a (karaltılar are the one exception), §8 amended, the morning/evening band split signed as R7.5.
- R2 K2 and the agent — A. K2 amended. A karaltı wraps only its own lamp. Morning puzzles are agent-free (V23).
- R3 Lokum's gates — A. Full-height barriers (V24); she can always get back to Lokum (V25, K11).
- R4 the lantern — A. One rule: a port before lamps_ok, cup-and-breathe after (M13).
- R5 put-out meeting — A. Same as T4.
- R6 the Street at night — A. The night room starts before the day is solved; 82 is unlit; no lamp at 88.
- R7 ridge path — A. Uses only what I2 taught. The dovecote boards are plant-only.
- R8 set pieces on ★ puzzles — A. V21 is hard. IV's set piece moves to the ferry and relay. X3's doors are untouched. XII's wick door can't be swept. F1 stays a standing puzzle.
- R9 F1's tools — A. Each corner's tool is enforced in data (`light_by`).
- R10 routine fixtures — A. They read the hour only from settled light, for look and strike point alike; they are a separate kit from progress tells.
- R11 wrong hours — A. Growth dropped; K8 stays true.
- R12 breath as progress — A. Calming depends only on pools and positions.
- R13 carried hour — A. The overwrite guard protects the pole too; the collar "click" only on a deliberate copy.
- R14 P too busy — A. P1–P4 are the body only; the pole is found in P3.
- R15 unveil is a blow — A. It is now a lift over the head: no body contact, no freeze. Turkish banned words added.
- R16 bestiary — P. Each karaltı walks toward what its owner lost; no templates, no unnamed karaltılar; L 0.9 is used once in the game. Kept one shared trait (the reach for evening fire), because the pole's fire needs a readable cause.
- R17 tower chime — A. Links play the street's own iron phrase. The chime is unheard until F.
- R18 windows — A. No strike point within 1.5 m of an occupied window. The check-swing covers plant and hook too.
- R19 hush too late — P. Authored hush volumes instead of a core prediction.
- R20 originality — A. Six rows added after a web check. The novelty claim is narrowed.
- R21 hit-stop determinism — A. Restated: the setting is recorded and tested per setting.
- R22 "never touches lamps" — A. Reworded: it never puts out or relights; it wraps only its own lamp.
- R23 chalk — A. He redrew the arrows after every rain.
- C1 lab written twice — A. The modules are written once, in Core/.
- C2 rumble unverified — A. Phase 0 comes first.
- C3 testers — A. Two-tier gates; the owner plus replays is binding.
- C4 validator soundness — P. Hand flames count only while she is grounded; I dropped the speed clause. Bars are never standable.
- C5 animation bill — A. 16 keyed clips; the rest procedural; one clip contract.
- C6 solution scripts — A. Puzzle proofs use `goto <stand point>`; movement is proven by route bots.
- C7 flame vs determinism — A. The moving flame is presentation only.
- C8 hush — A. Hush volumes, lint V27.
- C9 lanes — A. Cut: one play plane per space.
- C10 Lokum's map — A. His path is generated from the ground collision.
- C11 launch props — A. Cut.
- C12 slice — A. Slice = Son Tur plus the Street at night.
- C13 polished spot pixels — A. Glints, and a 14–16 m camera in action zones.
- C14 hand-typed collision — A. Authored in Blender and exported; budget revised.
- C15 rail work — A. Withdrawn.
- C16 three body sources — A. feel.json is the single source.

== THE FINAL RULES IN TEN LINES ==
1. A strike is a flame meeting (R2) on the contact step; the taker is kindled on that step, so cap-and-sweep copies and the next sweep pastes.
2. Plant = latch iron within 1.10 m below, resolve at 0.15 m above it, fixed apex +1.00 (perfect +1.35, press 0–10 steps before contact). Vault = 8 + 24 steps, perfect ±5.
3. Targets by category first (karaltı > port > bell > iron), then angle. Bar, crown and bracket are plant-only. Overwrite margins protect lamps and the pole's hour.
4. One play plane per space; no hour changes any collision; hand flames count only while she is grounded.
5. The breath: different contacts add links; the step link and the roll keep it alive; growth is the ember ribbon and run speed; every fourth link the place answers; nothing feeds a trigger.
6. Hit-stop is even, at least 4 steps, capped at 16 per 120; the flame keeps moving as presentation; 0 inside hush volumes.
7. Rumble is mixed in the core (max per motor, classes, floor 0.12); one action peak per chapter; L 0.9 once in the game (the clock's first strike in F).
8. A karaltı walks toward its owner's lost thing; morning pools are walls; it wraps only its own lamp; it reaches for evening fire and can close over the pole's fire, the only loss.
9. The lift (no contact) with the right hour unveils it for 4 s. It is calmed by any right-band pool, by pools and positions only, and is never lost.
10. Morning puzzles are agent-free; Lokum's gates are full height; there is always a way back to Lokum; every set piece has a lower line; the sky turns only in stillness.

== VERBS AND INPUTS (pad / keyboard) ==
- Move: left stick / A, D (Shift walks)
- Jump: A / Space
- Strike (sweep): X / J or left mouse
- Down + strike in the air = plant; running = vault; at a socket, held = socket hold. Down is the stick within 35° of straight down, or S.
- Cap: LB tap / K or right mouse (F also)
- Put out a lamp or Lokum: cap held 0.6 s
- Hands: B / E
- Astrolabe: LT / Tab, standing still only
- Lokum: Y / Q
- Book: View / N
- Hook: Tier 2 only

== WHAT CHANGED IN MECHANIC.md ==
- R1.1: grandfather's pole, found in P3.
- R1.4: the taker is kindled on that step.
- R1.5: a karaltı can close over the pole's open evening-side flame.
- R1.6: the lantern's one rule (port, then cup-and-breathe, let go after 1.2 s).
- R2.1 and R2.2: meetings by sweep; bloom and collar change on the contact step; 2 s of shared breathing.
- R3.1: socket row; hand flames count only when grounded. R3.6 new: wrapped lamps.
- R6.2: no hour changes collision.
- R6.5a new: karaltılar are walled by morning pools.
- R6.9: portals instead of rail gates.
- R7.5 new: morning and evening sides.
- R10: inputs with the pole.
- R12–R15: seams (placeholder, unsigned), strike points, the living, sockets.
- K2 (wrap state as an input), K3, K6, K7, K8 amended; K9–K11 new.
- §6 gains a "hand" column; §8 additions; §11 decision 20.

== THE FEEL LAB IN FIVE LINES ==
1. Its code is the game's code: st_body, st_strike, st_breath, st_feedback and st_karalti go in Core/, tests in native/tests/; the demo only builds a strip at x 30–90 in the chalk-white look.
2. Phase 0 first: a PC round verifies a two-motor force-feedback call against the real 5.8.4 headers, with a rumble test page; nothing in phase B is built until the owner says "I feel both motors".
3. Then A body, B strike and plant, C breath and copy/paste with vault and socket, D the person-shaped karaltı, E hook only if needed. Every number has a native test.
4. Gates have two tiers: the owner plus replay measures is binding; outside testers can only raise a concern. Phase D asks the owner first, in their own words, what they did to the figure.
5. feel.json is hot-reloaded with F5; Hisset.bat starts it; there is a PC-round brief per phase with the owner's questions in Turkish.

== STILL UNPROVEN ==
- Every feel number.
- Whether either force-feedback candidate exists with the assumed signature, and what pulse lengths the owner's pad renders.
- Physical key binding on a Turkish F keyboard.
- The vault distances (≈3.3 m ordinary, ≈3.8 m perfect) are my arithmetic; I am moderately sure, and the lab measures them.
- Whether the lift reads as care rather than violence.
- Whether the ember ribbon, the place's answers and the notes satisfy "kombo".
- The route bot's cost.
- The rigs carrying the pole slide and the aim additive.
- The Kena, Sea of Solitude and Alan Wake comparisons are from memory; the web check only confirmed the jam "Lamplighter" games and Shady Part of Me.
- PREMISE_V3 §5's examples (the baker's half "swallows flames") are reinterpreted under the rule that a karaltı wraps only its own lamp; the director should confirm.
- The CORE_DELTA budget (4–6 agent-days plus 2–3 PC rounds per chapter) is an estimate.

== FOR THE CORE TEAM (files the brief forbids the lab engineer to touch) ==
- st_frame.h: RumbleView and BreathView.
- st_player.h: the merged clip contract.
- st_rail.h: mark the player contract withdrawn.
- core_M3-world-sim.md: rewrite for the free body.
- The motion brief and the garden demo's BodyParams: adopt feel.json's numbers before any run or jump clip is keyed.

== QUESTIONS ONLY THE OWNER CAN ANSWER (yes/no, my recommendation) ==
1. Should all of version 1 take place in Saatli? Recommend YES.
2. May a karaltı put out only the fire on Lale's pole, and nothing else? Recommend YES.
3. Should the karaltı moment be a lift of the night over its head, with no blow and no freeze? Recommend YES.
4. Cut the launching props (hatches and boards that throw her)? Recommend YES.
5. Add the hook swing only if the feel lab shows the verbs going stale? Recommend YES.
6. Keep the tower chime silent until the finale? Recommend YES.
7. Find the pole only in P3, with the morning after the funeral being movement only? Recommend YES.
8. Keep Saatli's street lamps electric (grandfather's six oil lamps as his ritual)? Recommend YES.
9. Play the feel lab (rumble page first) before the first dressed scene? Recommend YES.
10. Use the visible ember trail behind the pole as the only "combo" read, with no numbers? Recommend YES.
11. Put the keyboard cap on K or the right mouse button? Recommend YES.
