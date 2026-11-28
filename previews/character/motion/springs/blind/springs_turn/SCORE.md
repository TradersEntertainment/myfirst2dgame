# Blind round `springs_turn`: score (by the rule in `KEY.md`, written before the answers)

Answers: `answers/V1.txt` … `V5.txt` (verbatim, as returned, 2026-11-28). Prompt: `prompt.txt`. Pictures: `1.png`, `2.png`
(copies of `/tmp/q8_qpohak/`). Key: 1 = AFTER (v3 springs + keyed cloth), 2 = BEFORE. Counted by hand; banned words
also found by grep and read in their sentences.

## Rule 1: choice (Q4)

| viewer | choice | quote | AFTER |
|---|---|---|---|
| V1 | 1 | "Picture 1 is more like real hair and cloth" | 1 |
| V2 | 1 | "Picture 1 moves more like real hair and cloth" | 1 |
| V3 | 1 | "Picture 1 moves more like real hair and real cloth" | 1 |
| V4 | split | "Picture 2 has the more believable cloth, Picture 1 the more believable hair" | 0.5 |
| V5 | 1 | "Picture 1 moves more like real hair and cloth" | 1 |

AFTER **4.5 of 5** (needed ≥ 4). **Rule 1 HOLDS.**

## Rule 2: words for 1.png

Weight / swing words, **5 of 5** (needed ≥ 3): V1 "hangs straight and heavy", "The coat has weight"; V2 "it seems to have
weight", "The coat hem swings with the legs"; V3 "The coat hem swings and flares", "settle under gravity"; V4 "The coat
skirt swings out", "The scarf ends hang straight down and look heavy"; V5 "swing out the other way", "heavy fabric with
weight and momentum".

Banned words for 1.png (none allowed):
- **V2:** "1, tenth to twelfth: the scarf end forms a stiff zigzag or S-curve in mid-air."
- **V4:** "In the later frames they stick out backward in thin stiff strands"; "they curl into a stiff "S" shape";
  "The bell-shaped flare in frames 10–12 of Picture 1 looks like a stiff rubber skirt"; "it curls into a rigid "S" that
  looks rubbery"; "the hair ends poke out backward in stiff thin spikes".
- Near misses, not on the list and not counted: V3 "a little too springy" (scarf), V5 "a bit too whippy" (scarf).

**2 of 5 viewers use a banned word for 1.png. Rule 2 FAILS.**

## Result: **FAIL** (rule 1 holds 4.5/5; rule 2 fails, 2 viewers)

The fault is one and the same in every answer: **the overshoot after the turn is too big.**
- The hem in AFTER frames 10–12 opens into a flat disc: V1 "a very wide, flat disc", V2 "an almost flat disc, which looks
  too wide for one step", V3 "very wide and flat, almost like a disc … exaggerated for a heavy wool coat", V4 "a flat,
  rigid disc", V5 "the coat flares very wide". **5 of 5.**
- The scarf end in AFTER frames 10–12 snaps into an S: **5 of 5** (V1 "sharp S-curl", V2 "stiff zigzag", V3 "too
  springy", V4 "rigid S", V5 "too whippy").
- The hair ends in AFTER frames 9–12 poke out as "stiff thin spikes" (V4 only).
So the AFTER's lag reads right (V5: "lag behind the body, overshoot when the direction changes, and then settle"), but
its size after the turn is too much: the hem's overshoot in the turn and the scarf's swing need more damping (a tighter
tip limit through core request R3's `lim_taper` and more damping on the scarf, and a smaller keyed hem flare on the
run-back). Tuned in the prototype table only; nothing is changed in this pass.

Recorded, as the key asked (unprompted mentions):
- LALE 5.3, the skirt "swings the old way for one beat": seen by V1 ("flares out after the turn, so it responds to the
  body's momentum with a delay"), V3 ("the scarf even keeps swinging after the turn"), V5 ("swings out heavily in frames
  10-11 after the turn, as if it's catching up with the body"). 3 of 5, but at the size of the fault above.
- LALE 5.1, the loop swinging to the far side: V5 "Then they swing out the other way when the direction changes". 1 of 5.
- Mood: "upbeat and carefree", "light-hearted or playful", "lively and playful", "lively and alert", "restless". The
  TEST body clip (a high-kneed skip) reads playful; this is the body, not the springs, and belongs to part C (the real
  turn), where the heroine's grief has to show.
- Disc: BEFORE frames 3 and 5–6 floating off the coat (V2, V3, V4, V5); AFTER frames 6–7 hidden (V5, "possibly just
  covered by the turn").
