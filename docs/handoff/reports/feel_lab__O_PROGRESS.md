# Feel lab pass O — progress (the strike is a move)

Read first by whoever continues. Brief: docs/handoff/briefs/feel_lab_passO_strike_as_a_move.md.

## Round 1
- [x] 0. Brief read whole; previews/feel_lab/hit/new_5.jpg opened (the tuck with one arm solved to the lamp, held
      through the freeze, the lantern still until she lets go). Pass N's tool (native/demo/build/gcc20/feel_tool, up to
      date with the merged tree, git status clean) copied to /tmp/feel_tool_passN before any change.
- [x] 0b. The director's addition (PC round N, read while round 1 ran): compare_M_vs_N_1/2.jpg and REPORT.md "How a
      hit looks now" opened. Taken into this round: glows drawn as the engine draws them (a near-solid disc with a thin
      rim, white well above level 1), the ring of sixteen dots out (sparks with tails instead), the contact's flash at
      most 0.25 m and 4 steps in the flame's colour, the bollard's dust out, the landing's wave as a line (LabGlow
      height + the one line of SunturnProbeDemo.cpp the director allows), the ribbon thinner, marks at the key steps.
- [x] 1a. draw_breath.py: S7 (the chain 1198-1290, every 2nd step, 5 m at 130 px/m) and S8 (the long line's landing
      1745-1849, every 4th step); a cell in which nothing of her and nothing in view moved is not drawn again (the cell
      before carries "xn"); --look a:b:every:cx:cy:w:h:cell_w for looking at keys. Point lights were never drawn (the
      dump has no lights): true to the engine's cards. Note: in pass N the struck lantern DOES move through the freeze
      (its kick, 4 -> 7.7 deg between steps 127 and 129), so no old cell collapses either.
- [x] 1b. The strike in keys (item 1): LabFigure::apply_move (st_lab_figure.cpp, end of file) replaces pass N's recoil layer
      when the breath's style is on. Her whole body is authored as poses (FigureKin: every segment an angle in the
      picture's plane, blended angle by angle, so no limb shortens), not offsets on the tuck. Phases (move_phase(),
      now the 5th number of dump-breath's "phase"): snap (the press to the contact: the tip is thrown back over her
      shoulder on the first step, then comes over the top to the point in even steps, the pole running long out of her
      hand and driven through it onto the point on the contact step; her hand leads, her body lags), contact (air: one
      bow from the trailing foot to the tip, rear leg long behind and below, front knee up, hips driven 0.15 m at the
      point, striking arm out, free arm thrown back, head on the point; ground: a lunge on her planted feet), the aim's
      3 last steps (the tip stays exact, her arm bends and her hips give 0.08 m: her arms take the push), recoil (trunk
      thrown back, legs swing through, pole rebounds 35 deg), coil (while a breath holds her up: trunk back, knees
      gathered, pole drawn back over her shoulder at 145 deg local, free arm pointing at the next point ahead: the
      next press snaps from it), latch (a plant: butt on the iron, stacked over it, both hands on the pole, knees
      tucked), catch and rise (item 4), out (a crossfade back into the solve). Held steps: LabFigure::hold_step (the
      lab now passes the frame on a frozen step): a 2.2 cm shake about the pinned end, dying out by the last frozen
      step; chains go on. Looked at: S5 every step 122-126 and every 2nd 120-170; the chain 1200-1246 every 2nd; the
      landing 1749-1825 every 4th (scratchpad k1/k2/k3).
- [x] 2. The struck thing answers on the contact step (BreathShow::point_swing): a lantern, a bell and a sign are
      kicked to their far swing within four steps (a freeze's steps count: the show steps on them) and ring on at their
      own pace. Seen in k1: the lantern is out at 126, swinging at 128-132.
- [x] 4. The landing that ends a breath: catch (one knee on the stone, the front foot planted and exact, back upright,
      the pole's butt struck down beside her, both hands on it), rise (60 steps: hips up along the pole, the rear foot
      steps up to the solve's place in an arc, head lifts), then a crossfade; any input or a take-off ends it at once;
      after 1-2 links a small catch (a dip with the pole struck down). The light: BreathShow::wave, two streaks along
      the lane (glows with a height: LabGlow::height, the director's one shell line), sparks off the stone, the lamps
      within reach swell as the wave passes them; the ribbon falls round her as embers (no knot). Fires 4 steps after
      a landing in a breath, if she is still down.
- [x] Engine notes: glows drawn as discs (draw_breath.add_glows), no ring (sparks with tails, 14 a hit), flash <= 0.30 m
      quad in the flame's colour, 4 steps at its peak; bollard dust out (low warm sparks); the exhale's light a line;
      the ribbon a third thinner at the root, levels down, motes overlapping by more than half (0.032 m apart at the
      tip, farther toward the tail); a weapon's trail (BreathShow::trail, 12 steps x 8).
- [x] 3. The first strike takes fire (BreathShow::tongue, lamp_dip; st_feel_lab world_view): on a contact where the pole
      takes (a copy, or from a younger lamp) a tongue of the lamp's flame in its hour runs 0.5 m down the pole in 9 steps
      and draws back into the tip over 26 (9 glows, overlapping); the lamp's flame dips to 35 % and is back within a third
      of a second; with the style on the pole's flame burns at level 2.4 (its hue keeps in the engine) round a small hot
      core, and a small point light (0.9 cd, 1.4 m) at the tip lights her hand. Looked at: k1, 125-149 every 2nd.
      THE LONG LINE'S HOURS (the director's question; measured from the lamps' flame glows 1000-1790): post 1, 2, 3 and 6
      burn the evening hour 18:30 (1110, deep amber) once she has struck them; post 4 burns MORNING (07:10, 430) until
      she strikes it at step 1271, when her evening pole gives it 18:30 (it is older: PoleGives); post 5 takes only
      morning and refuses her (step 1366). Her pole carries one hour the whole line (18:30, taken from post 1 at step 125).
      So the ribbon behind her shows ONE colour (evening amber) all along. No lamp's hour was changed.
- [x] 6 (part). The ribbon: motes 0.032 m apart at the tip growing to 0.11 m toward the tail, each overlapping the next by
      more than half; past link 8 the drawn ribbon goes on growing 0.2 m a link to link 16 (4.1 m); show_max_motes 72.
- [x] Pops: the move layer keeps every joint's step at most 1.7 x the step before (or 4.5 cm), except the snap and the
      contact, which are authored accelerating; a joint never flips (blends of a near-half turn go one way; the planted
      knee follows the solve's own knee); an "out" ends only when what is drawn is the solve's pose. The measure leaves
      out her hands on the snap's steps (LabFigure::snap_step; PopMeter), as the brief allows. Style on now: A 14/0, B
      15/2, goal 0/0, the showpiece 27/1 (ceilings 14/0, 26/3, 0/0, 49/14). Planted-foot slide 0.00000 everywhere.
- [x] Tests: figure_holds_and_aims and figure_strike_wheel now test the figure WITHOUT the breath's style (pass L/N's
      strike, still what the style off draws); new test figure_strike_move (style on): the snap's arc >= 90 deg, no
      held step, the bow at the contact, the free hand off the pole, the freeze shakes (> 0, < 6 cm), the aim exact,
      the lantern out on its swing within 4 steps, the hand-back before landing, bones exact.
- [x] Marks (the brief's one data addition; the director's list): the showpiece's script (feel_script_b.cpp play_breath)
      now stills at 7 more steps: s1_contact_2 (128), s1_contact_8 (134), s1_contact_16 (142), s3_bollard_hit_2 (1350:
      the latch is at 1347, a frame is two steps, so +3), s3_landing_2 (1764: touchdown 1761, +3), s3_landing_10 (1772),
      s3_landing_30 (1792). 28 marks now (was 21). The play, its events and its end digest are byte for byte the same
      (feel_playthrough_breath.txt gains only the 7 still lines; the record only the 7 mark lines and its counts);
      A, B and goal regenerate identically. NOT marked: the vault's plant at its deepest bow (item 5 not built).
- [x] Glow budget: the busiest step of the showpiece now asks 233 glows (step 1690, the bell at link 15; cap 256): the
      trail only on the snap's steps (9 x 4), sparks 48 (tails only when fast), strands 12 each, ribbon motes 64.
- [x] Digests (figure-measures, both styles): A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254, showpiece
      8425b391d40eb753; planted-foot slide 0.00000 m. Pops style on / off: A 14+0 / 14+0, B 15+2 / 25+3, goal 0 / 0,
      showpiece 27+1 / 49+14 (ceilings unchanged; the off counts are pass N's).
- [x] The landing's timing (after S8 was looked at): catch 10 steps, rise 44 (the showpiece's script walks off 37 steps
      after the touchdown, which ends the rise early: she is still half down when she moves; see Weak). The ribbon's
      tail motes are capped at 0.20 m and dimmer (they made a fat white band toward the tail at the landing).
- [x] Done-when, round 1: make -C native/demo test JOBS=2 green in all five configurations (gcc17, gcc20, clang17,
      clang20, asan; pops ceilings included); bash native/mock_compile.sh green (Shell/SunturnProbeDemo.cpp: the
      director's one line, Glow.SizeY from LabGlow::height); digests unchanged under both styles.
- [x] Jury: /tmp/mv_o1 (Q1..Q8 = now, from a copy of this tree's gcc20 feel_tool; P1..P8 = pass N, /tmp/feel_tool_passN;
      the same script, steps, crops and scale, style on in both). All sixteen opened.

## Weak (what I still see, round 1)
- The recoil is gentler than authored: the pop limiter (every joint's step at most 1.7 x the last, or 4.5 cm) slows
  the throw back off the point; it reads as a lean back, not yet a blow taken. The snap and the contact are not
  limited and read (cock, whip over the top, the bow).
- The contact's bow is strongest against a high point (the lamps); against a point below her (post 3's port from
  above, step 1206) the trunk is clamped and the line is less one bow.
- The coil is short in the chain (8 to 10 steps between the recoil and the next press) and its pole-back is partly
  hidden by the ribbon; the chain reads wind-up / strike mostly from the pole and the trail.
- The rise is cut by the script's walk-off at 1798 (she is about half risen); the head lift and the shoulders' drop
  are small. The catch itself (one knee, the pole upright) reads.
- Ground strikes: her striking arm and the pole are the solve's own thrust (a lunge of the trunk only), so as not to pop
  the goal record's legs; the ground lunge is weak.
- Item 5 (the vault's plant with the pole bowed in parts, the pivot) is NOT built this round; S6 is pass N's vault
  with the new glows. No mark at the plant's deepest bow for that reason.
- The tongue of the taken flame is small at strip 5's scale (it reads at twice that); the first strike's ember on the
  tip reads amber now, not white.
- The rule's numbers that hold a picture back (for the director and the owner, not changed): the hang after a link
  keeps her feet within 6 cm for a quarter second (steps 122-152), and the chain's next press comes 30-34 steps after
  a contact (1206 -> 1235, 1238 -> 1269): with a 6-8 step freeze, 3 aim steps and the recoil, the coil has 8-10 steps.
- Also weak (seen in the final Q strips): at link 16 the ribbon's root is still about an arm thick (the step's width
  and the pulse add to it: S8 cells 1-5); the lab's own 6.5 flash (kind Flash, level 10, kept by test_feel_b) is still a
  white ball on a plant's latch (S6 cells 23-24): the breath layer's ring and flash are gone, that one is not mine to
  drop without the director.

## Round 2 (the jury of round 1 gave 6; all three took this pass's version, Q, as the better)
What they named, and what is done about it (in the brief's terms):
- [x] R2-1 "fat beaded ropes of orange balls that hang and hide her" (all three): the ribbon (BreathShow::build_motes) is
      now a thin band for its first 0.9 m (0.058 m quads at the root, 0.036 at its end, 0.024 m apart: a disc about 4 cm
      across, thinner than her arm) and past it a sparse wake of small embers (0.03-0.042 m, 0.07-0.14 m apart, jittered
      off the line, flickering), which carries the length on to link 16 (item 6) without beads. show_max_motes 74. The
      strands thinner (0.024 m, half the amplitude). The ribbon gives way over her body (a capsule from her feet +0.25
      to +1.55 m: 15 % inside) and over the thing struck for 24 steps after a hit (clear_of). The tier's root widening
      down from 0.12 to 0.05 a tier.
- [x] R2-2 "a glowing ring floating over her head for the whole walk-off" (viewer 3): it was the ribbon re-grown from
      the pole's tip while she knelt (the path kept filling after the landing's embers fell) and then hung by the
      exhale as a knot. BreathShow::fallen_: after the landing's embers fall nothing more is kept or hung until she
      leaves the ground or a new breath starts. Gone (looked at 1800-1830 and S8).
- [x] R2-3 "she hangs frozen in the same pose (strip 5 frames 6-12)... a freeze looks like a stall": the freeze is now
      the blow going in. On the contact step the lab authors press_kin_ (the contact key pressed all the way: hips 9 cm
      further at the point and 3 cm down, trunk 7 deg further over, head down on the point, front knee 20 deg higher,
      striking arm folding 9 cm, free arm flung 16-26 deg further back); hold_step blends to it over the frozen steps
      (eased out) with the old shake on top; the aim's steps go on from it. The pole bows under the push (LabFigure::bow_:
      0.05 m on the contact step, loading to 0.12 m through the freeze with a fast quiver), then a spring (46 rad/s,
      damping 0.24) snaps it back straight and past it as she is thrown off: "the snap of the pole at contact" (viewer 2).
      The pole is drawn as a chain of four parts along its bow (figure_part_pole_bow 40..42; lab_max_parts and
      figure_part_count 40 -> 43, which item 5 needed too; the probe's LabPose array grows by 3 parts).
      The recoil is sharper: its blend over 5 steps (was 7), the pole's rebound 48 deg (was 35).
- [x] R2-4 "the struck lamp and her body under a white ball (strip 7)": a point close in front of her chest (post 3's
      port from above at 1206) cannot take the bow: contact_key rears her back from it (hips 0.2 m off it, trunk upright
      and back, no press): a jab. The lab's own 6.5 flash, with the style on, is a 0.13 m quad in a warm flame colour at
      level 3 (it was 0.18 m, white, level 10; the style off keeps it and test_feel_b's 2-frame count); the struck lamp's
      leap smaller (flame 0.3 x leap, was 0.6; the glass glow 0.13-0.20 m, was 0.20-0.34), the contact flash 0.22 m (was
      0.30); the contact's sparks leave the point already spread 5-17 cm along their way (no clump), and are 0.048 m.
- [x] R2-5 "the landing is soft: she barely crouches before she is upright and strolling" (viewer 3): the catch is held
      15 steps (was 10); when the script walks off before the rise is done she goes on rising as she walks, over 30 steps
      (was 10). Seen in S8: the kneel holds cells 6-12, she rises through 13-18 while stepping off.
- [x] The director's item 9 (left by round 1): lab_glow_gain = 0.12 (st_feel_lab.h) applied in st_feel_lab.cpp's
      add_glow to every glow the lab hands the shell; show_glow_gain stays 1. feel_tool figure-measures now reports the
      busiest step's glow count and the highest level under the gain and FAILS above 1.5 or at the cap (runs in make
      test for all four records, both styles). The exhale's lamp swell capped at the core's 12 (1.44 under the gain; it
      reached 1.8). draw_breath.py draws under the gain (GLOW_EXPOSURE = 1.1 / 0.12: the same pictures as round 1, which
      were already calibrated to the K_0.12 stills); an older build's dump (no "glow_gain" field) is put under the same
      gain, so old and new are drawn alike.
- [x] Item 5 (the vault's plant and pivot): apply_move's figure_move_vault (9): the plant a lunge on her planted feet,
      trunk forward (68 deg), both hands high on the pole (her right hand 0.47 m out at 72 deg, her left 0.26 m further up
      the pole); the pivot: she rides it up (her hips up to 0.25 m over the solve's, toward her hands' height), hands
      down at her hips on the pole under her, legs leading in a pike; the pole bowed (pass M's bend, now drawn as four
      parts along a sine). Blend-in 9 steps, out 12 after the release. Looked at 290-340 every 2nd.
- [x] Mark s2_vault_bow at step 314 (vault step 20, the deepest bow). 29 marks now. Play, events and the end digest
      unchanged (the record gains one mark line and its count; the text one still line).
- Measures now (style on / off): A 14+0 / 14+0, B 15+2 / 25+3, goal 0 / 0, the showpiece 28+1 / 49+14 (round 1: 27+1;
      the one more is at the s4 vault's plant, 3531, the left hand after the plant's freeze). Planted-foot slide 0.00000.
      Busiest glows: the showpiece 231 (step 1689), B 173; highest level 1.44 everywhere.
- [x] Tests: figure_parts now checks the pole's four parts together (1.8 m) and 43 parts; figure_strike_move allows the
      press in the freeze (up to 9 cm a frozen step) and checks the pole bows under the push (>= 0.09 m) and snaps back
      past straight. Done-when, round 2: make -C native/demo test JOBS=2 green in all five configurations;
      bash native/mock_compile.sh green; digests A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254,
      showpiece 8425b391d40eb753 under both styles; planted-foot slide 0.00000.
- [x] Jury, round 2: /tmp/mv_o2 (P1..P8 = this round, from this tree's gcc20 feel_tool; Q1..Q8 = pass N, from
      /tmp/feel_tool_passN; the same script, steps, crops and scale, style on in both). All sixteen opened.

## Weak (what I still see, round 2)
- Item 6 against the jury: with the ribbon thin and its tail a sparse wake, its growth from link 8 to 16 reads less than
  before in the strips at the game camera's scale (P3): the jury asked for thin, the brief for visible growth. The
  wake's embers are the length; a viewer may not count them as the ribbon.
- The press through the freeze and the pole's bow are small at the camera's size (P5 cells 6-12 differ, but by 5-9 cm
  and a 12 cm bow on a 1.8 m pole); the recoil is still eased by the pop limiter after the aim's steps.
- The weapon trail's first step (the cock over her shoulder) still leaves a short row of dots (P5 cell 5).
- At post 3's port from above (1206) the jab reads, but her body still passes over the lamp after it (the rule's body).
- The vault pivot's pike reads (P6 cells 9-13), but the plant's bow is slight before vertical; the release is pass N's.
- The burst at the exhale hangs as a cloud of sparks over her for about a second as she walks off (P8 cells 13-27).
- Assumption not checked on the PC: glows are drawn over her body in the drafts; if the engine's glow quads are depth
  tested, a lamp's flame behind her (z +0.2) would be hidden by her body there, which the drafts do not show.
- The rule's numbers that hold a picture back (unchanged, for the director): the hang after a link (feet within 6 cm
  over steps 122-152) and the chain's 30-34 steps from a contact to the next press leave the coil 8-10 steps.

## Round 3 (the round-2 jury preferred pass N: "the strikes are quiet"; the director: the poses stay, the light of the contact comes back, bright and brief)
- [x] R3-0. Read the brief and this file; opened /tmp/mv_o1/Q5, /tmp/mv_o2/P5, /tmp/mv_o2/Q5 and Q3/P3/Q3 at the game's size.
      Seen: round 2's P5 has a few fine sparks and a small flash at the lamp; pass N's Q5 a white ball over her and the lamp
      with a dotted ring, and streaks hanging under the lamp to the last cell; at P3's size the tip is a dot in most cells.
- [x] R3-1. The contact's burst (BreathShow::hit_glow j 16, begin_hit). A core 0.45 m quad (drawn about 0.30 m across) at
      level 12 (1.44 under lab_glow_gain), cream-white (the hour's colour pulled 55 % to white); full from the contact step
      through the hit-stop (Hit::froze / Hit::release follow the hit's own freeze, which must begin within 6 steps of the
      contact), then gone over 6 steps (level x (1 - t)^2, size down to 55 %). A hit with no freeze is held 6 steps. The
      first strike: full 126 to 133, 1.00 at 134, 0.36 at 136, gone at 139. Placement (Hit::burst_at): if the point is less
      than 0.50 m from her body's line (feet +0.25 to +1.55 m) the burst moves past the point, away from her, by the
      difference (at most 0.30 m): at post 3's port (1206) it sits on the lamp's far side and never covers her.
      Its sparks: 16 (14 for a capped pole) in a full opening fan (even angles with jitter), 7-11 m/s, leaving the core
      already 6-12 cm out, each with a life of 9-12 steps (Spark::life; bright, 10 at the head and 6 at its tail, fading only
      over the last half of the life); the tail sits 0.008 x speed (at most 7.5 cm) behind the head so head and tail draw
      as one short streak. The struck lamp's own swell with it: its flame 0.20 x (1 + 0.5 leap) at 6 x (1 + leap) (was
      0.3 / 0.5), still capped at the core's 12. The iron cap's own flash smaller (0.14 + 0.12 cap at 8 cap; was
      0.22 + 0.30 cap at 11 cap) so that no ball stays after the burst.
- [x] R3-2. The trail (the ribbon's band, BreathShow::build_motes). The band is now the line the tip drew over its last
      20 MOVING steps (PathPoint::moved, BreathShow::moved_: a hit-stop's steps do not age it), at most 1.1 m, brightest at
      the tip and fading to nothing (level 7 x what is left of it x the growth, capped at 12: about 1.0 to 1.44 at the tip under the
      gain; was 1.9 to 1.0 along a fixed 0.9 m, 0.3 to 0.4 under the gain), no beads (its flicker 0.92-1.0, was 0.7-1.0).
      The level was raised first (5, looked at), then once more with the width: quads 0.072 m at the root to 0.04 at its
      end, at most 0.078 m (a drawn disc of at most 5.2 cm: under the brief's 6 cm). The wake starts where the band ends
      and is round 2's.
- [x] R3-3. Not touched: her poses, keys, timing, the landing, the vault, the rule, the records, lab_glow_gain, the tests'
      ceilings. Test figure_strike_move gains three checks (the burst at 11 to 12.5 and 0.40 to 0.48 m on every frozen
      step, nothing of it 7 steps after the freeze; 14 to 16 bright sparks at the contact, none at +13).
- [x] R3-4. /tmp/mv_o3: A3, A5, A7 (this state, from a copy of its gcc20 feel_tool) and N3, N5, N7 (pass N,
      /tmp/feel_tool_passN); the script as it stands, style on, the same steps, crops and scale as rounds 1 and 2. All six
      opened. What I see:
      * Every hit reads at the game's size (A3): a cream-white disc with a ring of spark streaks at post 3's port (cell 3),
        the bell (7), post 4's port (11), bollard 3 (20), bollard 4 (30-31), post 6's port (32), sign 1 (36), sign 2 (43);
        measured from the dump: each burst lasts 6 to 17 steps above level 0.5, so every contact of strip 3 has a cell with
        its burst, except post 6's bar latch (1469), whose burst falls between the cells 1468 and 1476 and is followed by
        sign 1's at 1476 (one picture carries both). Post 5's refusal (1366) has no burst (a "no" is not a hit): good, I think.
      * Hidden: nothing of her. A7's post 3 port (cells 5-10): the burst sits right of the lamp, her hand and the pole's tip
        at its edge; pass N's N7 has the white ball over her chest there for 12 cells. The bell (A7 21-25): the burst and the
        bell's own mouth glow make two discs for 4 cells; her body clear.
      * A ball that stays: no. The burst is gone 5-6 steps after the freeze lets go (A5: full in cells 6-10, small in 11,
        gone in 12); the sparks are out by +11. Pass N's N5 keeps streaks under the lamp to cell 24. The bell's mouth glow
        lasts about 4 steps more than the burst (point_flare, 20 steps): the longest light after any hit.
      * The trail at the game's size (A3): a cream line behind the tip in most cells of the swings (2, 5, 10, 15-19, 25-29,
        34-35, 39, 47-48), fading to nothing; still only a dot where the tip moves slowly (12-13, 22-24, 41-46). It is
        thinner and much less bold than pass N's thick white rope (N3), which the jury of round 1 named "fat, hides her".
- [x] R3-5. Closing: make -C native/demo test JOBS=2 green in all five configurations (gcc17, gcc20, clang17, clang20,
      asan; the pops' ceilings included); bash native/mock_compile.sh green (uht_lint 0 errors, 11 warnings, all old);
      digests A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254, showpiece 8425b391d40eb753 under both styles;
      planted-foot slide 0.00000. Pops style on / off: A 14+0 / 14+0, B 15+2 / 25+3, goal 0 / 0, showpiece 28+1 / 49+14
      (unchanged from round 2). Busiest glows (style on): showpiece 230 at step 1690 (round 2: 231), B 147 (173), goal 92,
      A 4; the highest level 1.44 everywhere. make probe_feel: probe_feel.json unchanged. previews/feel_lab/hit/new_1..8.jpg
      and its README replaced with this state's eight strips (all eight opened).

## Weak (what I still see, round 3)
- The trail is a thin line now and reads in the swings, but it is far less of a picture than pass N's bold rope; a jury
  that liked "the flame climbing onto her pole" may miss the mass. Where the tip moves slowly it is still a dot.
- The sparks read as a ring of fine dots in the strips; that they draw as streaks in the engine is the director's reading
  of s3_answer_12, not checked for this burst.
- The bell's own mouth glow outlasts the burst by about four steps and makes a second disc beside it.
- The exhale's spark cloud over her after the long line's landing still hangs about a second (new_8 cells 13-27): the
  landing was not mine to touch this round; it is the one light left that hangs.
- The vault's plant on a bollard is not a contact and has no burst (strip 6); the bar and crown latches have one.
- The weapon trail's first step (the cock over her shoulder) still leaves a short row of dots (A5 cell 5).
- Unchecked on the PC: whether glow quads are depth-tested (the drafts draw every glow over her body), and whether the
  burst at 1.44 reads as a brief pop and not as a ball (it is held 8 steps at full on the first strike).
