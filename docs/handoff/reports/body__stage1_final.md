# Kahramanın bedeni, 1. aşama: son rapor / The heroine's body, stage 1: final report

**Sahibine (üç satır):**
1. Jürinin üçü de aynı şeyi söyledi: uzun zincirin sonundaki iniş ağırlıksızdı. Şimdi Lale arka dizini taşa koyup öne
   eğilerek ağır iniyor, asası yanına dikili, bir an tutuyor, sonra kalkıp yürüyor.
2. Sırıkla atlamada ve havadaki vuruşlarda bacakları artık paltonun altında "oturur gibi" toplanmıyor: biri önde dizli,
   öbürü arkada uzun; palto havada disk gibi açılmıyor, hareketin tersine sürükleniyor.
3. Karanlık sokakta kaybolmasın diye bedenin ışığı güçlendi ve çevresine hafif soğuk bir hale verildi (renklerine
   dokunulmadı). 2. tur jürisi için resimler: `/tmp/body_m2/` (P = Lale, Q = kapsül).

*(English: the catch that ends the long line now has weight, a knee on the stone and a held beat; her legs read in the
vault's flight and the air strikes; her coat trails against her motion; a stronger fill and rim and a faint cool halo
make her read at dusk. Round 2 of 2 for the jury.)*

Brief: `docs/handoff/briefs/body_stage1_measures_and_bones.md`. Log: `docs/handoff/reports/body__stage1_PROGRESS.md`
(every command and number; round 2 is its last part, steps B0-B6). Figure: `r3_e` (`pipeline/body/rest_r3_e.json`).

## What was built
Foundations (items 1-5): the engineers before; contracts unchanged.

Items 6-8, round 1 (kept): her coat and ponytail found by rule (`pipeline/body/rig_extras.py`), the coat's springs
(`st_lab_body`), the motion in proportion to her measures (pops down to the ceilings), hands / free arm / gaze
(`body_present_apply`), the clock staff fitted to the pole (`pipeline/body/wear.py: Staff`), a cool rim.

Round 2, on what the jury named (every lab change gated on "her measures are not the lab's own"):
- **The catch that ends the long line** (`st_lab_figure.cpp`, `apply_move` / `land_key`): its places in her metres
  (the rear knee on the stone half a leg behind the front ankle, the shin laid back along the stone, the hips a thigh's
  length over the knee, the staff struck down ahead of the front foot); at the touchdown her trunk folds on over her
  front knee and comes up over the held beat; the catch is held 22 steps and the rise takes 16, so she is up as the
  record walks off (before, the rise was half done when she walked).
- **Her flight off the vault** (`apply_vault_flight`, `vault_key`): a stride (near knee forward, far leg long behind)
  in place of the tuck; on the pole her legs swing up long and her trunk opens back instead of a seated pike.
- **The coil between the chain's hits** (`coil_key`): the near knee drawn up, the far leg long below and behind.
- **Her coat's cloth** (`body_skirt_step`): the trail against her motion (pelvis velocity, its vertical part at 0.35);
  15 % of the damping against the world (it runs on past her stops and settles); the bell in the air 10 -> 4 degrees
  (the "disc"); three ring passes. Presentation only.
- **Her light** (`wear.py` setup_dusk, `draw_body.py` paste): fill 0.35 -> 0.70, rim 4 -> 6, and a faint cool halo of the
  dusk's sky round her outline under the sprite (3.8 cm, 34 %). Her colours untouched.

## Numbers
| record | ceiling body / cloth | her measures, round 1 (on / off) | her measures now (on / off) |
|---|---|---|---|
| A | 14 / 0 | 7 / 0, 7 / 0 | 7 / 0, 7 / 0 |
| B | 26 / 3 | 13 / 1, 19 / 2 | 13 / 1, 19 / 2 |
| goal | 0 / 0 | 0 / 0, 0 / 0 | 0 / 0, 0 / 0 |
| showpiece | 49 / 14 | 31 / 0, 49 / 14 | 30 / 0, 49 / 14 |
Planted slide 0.00000 m. Digests 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753 unchanged
(default measures and hers, breath style on and off). The default figure's figure-measures byte-identical. Suite green
in five configurations; mock compile green.

## The jury
- Round 1 (`/tmp/body_m1/`): exciting 6 / 6 / 6, watch 6 / 6 / 6, figure 7 / 6 / 6.5, landing 4 / 4 / 4. All three took
  her body over the capsules ("looks like a game I could buy") and named the same faults: no weight in the final
  landing, legs folded into a seat under the coat in the vault and the air strikes, the coat as one stiff piece or a
  disc, lost in the dark street, the staff stood up like a prop.
- Round 2 hand-over: `/tmp/body_m2/` (P1-P8 her body now, Q1-Q8 the capsule figure of `/tmp/feel_tool_passO`; same
  steps, crops and scale; breath style on). Her eight also in `previews/character/body/r3_e/` (round 1's in
  `round1/`). **Not judged yet when this was written.**

## Unverified until the engine has posed her
- Nothing ran in Unreal. The shell must call per frame after the lab's step: `body_solve`, `body_skirt_step` (default
  `BodySkirtTuning`; it now reads her pelvis' motion from the poses it is given, so it must be stepped every lab step,
  a freeze included), `body_present_apply`, `body_hair_apply`; and `lab.set_figure_measures(figure_measures_of(rest))`
  once. The halo is a 2D sketch of what a rim and a sky fill would do in the engine; the engine needs its own light.
- `pipeline/body/out/r3_e/r3_e_body.glb` was not re-imported anywhere.

## What is weak (honest)
- The walk-out after the catch is still the record's slow walk (1.5 m/s) with the staff as a walking stick: upright,
  calm. The jury asked to rise "into a run"; the speed is the rule's, and a more driven walk posture moves the goal
  record's pops (ceiling 0): not tried.
- The jump from standing still has no deeper wind-up (S5 1-4): the rule's own 7 cm dip.
- The staff can line up with her striking arm in the chain's first cells (S7 1-3).
- The halo can read a little like a glow at the close strips' size.
- The generated mesh's fingers are fused (a mitten-fist on the staff); the coat is one fused shell with the trousers
  above the hem, so the coat's front edges can only be re-weighted, never separated.
