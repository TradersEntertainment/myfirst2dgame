# Feel lab pass N — progress (the hit and the flow)

Read first by whoever continues. Brief: docs/handoff/briefs/feel_lab_passN_hit_and_flow.md.

## Round 1
- [x] 0. Brief read; pass M's tool built as it stood and kept at /tmp/feel_tool_passM (the jury's "old" frames).
      Pops before (figure-measures, style on): A 18 (0.22 m), B 34+3 cloth (0.44 m), goal 2 (0.10 m), showpiece 99+13
      cloth (1.15 m, right hand, step 1669); off: showpiece 85+14.
- [x] 1. Pops, first cut (round 1). Every step round the largest was drawn and looked at (/tmp/feelN/popstrip.py:
      40 steps, each at 1/120 s; step 1669: the tuck's pole goes to a plant's latch in one step, both hands drop a
      metre). The families: an aim taken in one step (a sweep's contact retargeted, a latch), a hand taken on/off the
      pole, a change of the pole's mode, the first step out of a hit-stop. Written: LabFigure::settle_pops()
      (st_lab_figure.cpp), after the solve, on her hands and the pole's two ends (pelvis-relative):
      - on a step on which the HOLD changes (the pole's mode, except into a sweep, whose thrust is the solve's own;
        an aim taken or let go; a hand onto or off the pole) what the points add to their pace is carried as an
        offset that eases out (critically damped, 26 rad/s). Designed moves are never touched (an earlier generic
        filter that caught any change of pace broke the take-off, the pivot and the post: it was thrown away);
      - out of a hit-stop the drawn hands start again from stillness: 5, 10, 20, 40 cm a step at most
        (LabFigure::hold(), called by the lab on a held step);
      - an aimed pole keeps its point exact and turns about it to pass through her hand; a pole butt that stands
        still in the world (a staff, a post, the walking staff's plant) stays and the pole turns about it;
      - the arms are solved again only where the hand was moved (elsewhere the solve's own elbow, exactly); the
        elbow's side comes round 0.12 rad a step at most; the right hand stays on the pole (the pole comes to it).
      The solve's own state is kept apart (raw_sk_): the next solve starts from it, so the rules and every pass-L
      test of the solve see what they saw.
      Pops now (style on / off): A 14 / 14 (was 18), B 26+3 / 25+3 (was 34+3), goal 0 / 0 (was 2), showpiece 49+13 /
      49+14 (was 99+13 / 85+14); the largest 1.15 m -> 0.49 m. NOT zero: the legs (A's thigh 0.22 m, step 3748),
      the spine (1118, 1206, 1642: the trunk at a sweep's contact), the cloth, and the sweeps whose contact the
      wind-up did not foresee are left.
- [x] 2. The count as a test: native/demo/pops_ceiling.awk, run in all five configurations after figure-measures
      with the style on and off (Makefile); a ceiling per record, at today's counts; it may only come down.
- [x] 3. The hit (BreathShow::begin_hit / hit_glow / point_flare; st_feel_lab world_view): on every contact and
      latch, a ring of 16 motes opens from the contact in the hour of the flame she carries (a capped pole: pale
      iron, dimmer) and is gone in 24 steps (it opens through the hit-stop); a short flash at the contact; the
      contact's sparks thrown along the pole's travel (a 40-degree fan) and the link's spit aimed the same way. By
      kind: a lamp's glass flares and its flame leaps and settles (0.27 s); a sign kicks round its bracket the way the
      pole went and rattles back (3 Hz, 0.45 s); a bell swings out and its mouth shows a warm light; a lantern rocks;
      a bollard's brass cap flashes and a ring of dust opens at its foot (0.4 s); a post's iron flashes. Drawn as
      kind Ribbon (the 6.5 flash keeps its kind and two frames: test_feel_b).
- [x] 4. The first strike: the ribbon runs on 0.5 m past the rule's length as a fading wake and is brighter and
      wider from the first link; a small exhale of sparks at the landing for 1-2 links; her body sighs (FigureFrame
      exhale_links: shoulders up as she draws it, then down below rest, the chest sinks, the head dips, 1.4 s).
- [x] 5. The steps of the build-up (no hue, nothing counted): at 4, 8, 12, 16 a pulse runs the ribbon tip to tail;
      from 4 wider at the root and embers shed as it goes that float and linger (more at each step); from 8 a second
      fine strand winds about it, from 12 a third.
- [ ] 6. The vault as three pictures: NOT done this round (S6 shows pass M's vault, unchanged but for the ring at
      the bar).
- [x] 7. draw_breath.py: S5 (116-162 every 2nd, 5 m fixed window round her and post 1's lamp, 130 px/m), S6 (286-380
      every 4th, 6 m), --tool, --styles; sheets wrap to stay under 3200 px. Jury: /tmp/mv_n1 (Q = now, P = pass M
      from /tmp/feel_tool_passM; style on in both). All twelve opened.
- [x] 8. make -C native/demo test JOBS=3 green (5 configurations, the pops ceiling included); bash
      native/mock_compile.sh green. Digests unchanged under both styles (A 687493cdf1204f21, B e8476e68a6db4556,
      goal 34c1bfed92fb8254, showpiece 8425b391d40eb753); planted-foot slide 0.00000 m everywhere.

## Weak (what I still see, round 1)
- Pops are halved, not gone: legs, spine and cloth untouched; sweeps retargeted at contact still jump.
- S1 (the beginner's strike at the strip's scale) is hard to tell from pass M at a glance: the ring and the wake are
  small at 65 px/m. S5 (twice the scale) shows the difference; S6 (the vault) is the same as pass M until the bar.
- The contact silhouette in her (the pole at full reach, one line foot-hip-shoulder-tip, the hold through the
  hit-stop, the follow-through by kind) is not built; the vault's plant / pivot / release not built.
- The hanging ribbon of a long breath (S4) still reads as a bright knot at its head for half a second.
- At contact on a lamp the lamp's flare and the contact flash merge into one white blob for 3-4 cells; the ring
  only reads after the freeze.

## Round 2 (after the blind jury of round 1: exciting 6 / 6 / 7, watch 6, hit 6, first 5 / 6 / 6; all three: "the flash
## is there but her body and the struck thing do not feel the hit")
- [x] 1. The hit in her body (LabFigure::apply_recoil, st_lab_figure.cpp; FigureFrame::hit_answer, on with the breath's
      style only): on a contact or latch she holds through the freeze (the rule's hit-stop, she is not advanced) and
      the aimed beat beside it; then her trunk snaps back from the struck point (a turn about the waist, by kind: a
      lamp's port 0.55 rad, a bell 0.36, a sign 0.30, iron 0.26, a plant's latch 0.10 drawn in), held 8 steps and
      rebounding past her pose (a loose spring); in the air all of her is thrown off it (a lamp 0.30 m, 1.5 times when
      the flame passes) and her legs bow the other way about her hips. The pole kicks off the iron about her right hand
      once the aim lets go (her left arm solved again to it); through the wheel after a port the wheel leads the pole
      (test figure_strike_wheel). An aimed end stays exact (aim error 0.00000). Drawn only: raw_sk_ never sees it.
- [x] 2. The struck thing moves: BreathShow::point_jolt (a lantern, a bell, a sign shudder 7.5 cm the way the pole
      went, 8 Hz, gone in a quarter second) and a lantern's swing 0.50 rad (was 0.22). The lamp's flare is smaller
      and keeps its hour (3.2 x leap, 75 % hue) so the jolt reads through it; the ring starts open (0.24 m) and is
      thinner; the sparks fly on through a hit-stop (they piled into one white blob at the point).
- [x] 3. The first strike: the exhale of one or two links ends in the pole's practised wheel (the idle's), and a lit
      pole that wheels after an exhale streaks its flame (BreathShow::streak, 10 glows) and flings embers; the sigh
      is deeper (she bows 18 deg over it). Still small at strip 1's scale (see Weak).
- [x] 4. The heap after the long line (S3 33-35, S4 7-10): inside a breath (heat > 0.2) a hard landing folds half as
      deep, comes up sooner and puts no hand to the stone. Pass L's landing (style off, or outside a breath) is as it
      was (test figure_jump).
- [x] 5. The vault's flight (apply_vault_flight): off the pole her legs gather and lead (thighs up in front, shins
      folded under, the near leg higher), held over the top and let down as she falls to the landing. The plant and the
      pivot are still pass M's (see Weak).
- [x] 6. The engine's notes (the director's addition): one gain, show_glow_gain (st_breath_show.h, 1.0) on every glow
      of the layer; ribbon motes 1.5 times the size (the head less: no knot), levels down so a core keeps its hue; sparks
      fewer (72) with a tail along their velocity and warmer; floating embers go out in 2.5 s (the jury's "uniform
      haze"); the exhale is low glows along the lane and a short warm point light (one of the lab's 8 lights), no dome;
      pigeons have two beating wings. The pole's bow (item 7) is NOT drawn: the pole is one part of the 40.
- [x] 7. Drafts made honest (draw_breath.py): the breath's glows have a short bloom and a core that whitens with its
      level (as the engine's stills), dust is a soft puff (a hard pale ellipse read as a cushion under her).
- [x] 8. Pops (style on / off): A 14 / 14, B 26+2 / 25+3, goal 0 / 0, showpiece 39+10 / 49+14: under the ceilings.
      make -C native/demo test JOBS=3 green in five configurations; mock_compile green; digests unchanged under both
      styles; planted-foot slide 0.00000 everywhere.
- [x] 9. Jury: /tmp/mv_n2 (P = now, Q = pass M from /tmp/feel_tool_passM; style on in both); all twelve opened.

## Weak (what I still see, round 2)
- Strip 1 at 65 px/m is still hard to tell from pass M at a glance: the wheel, the streak and the sigh are small there.
- The vault's plant and pivot are pass M's: the pole is straight (one part: no bow) and her legs splay stiffly through
  the pivot (S6 9-13); only the flight after the release was changed.
- The recoil is a drawn layer over the solve, not a pose of its own: the contact silhouette (foot-hip-shoulder-tip in
  one line, the free hand out) is not built.
- Bollards and posts are statics: they cannot shake (their answer is still the cap's flash and the dust ring).
- Pops are not zero (legs, spine, cloth; the showpiece's largest 0.51 m at step 1235).
- The hanging ribbon after a long breath is still a bright comet over her head for half a second (S4 9-18).
