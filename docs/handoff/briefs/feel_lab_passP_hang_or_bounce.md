# Feel lab, pass P — after a hit in the air: hang or bounce (a blind choice for the owner's hand)

From the creative director, 2026-11-29. One engineer; small. Working copy: the one the director names when this
starts. Start it only when pass O is merged (it touches the lab's key handling and the breath's rule).

## Why
When a strike lands in the air, the breath's link lifts her 0.11 m and she hangs: a tap jump's strike keeps her
feet within 6 cm of one height for a quarter of a second (DIRECTOR_NOTES §52). Pass N's jury read that as "she
floats". The hang is what lets a player aim the next strike, so a jury of stills cannot rule on it. The other
school of this kind of game is a **bounce**: the hit throws her up and on in a clear arc. Which one is right is
a question for the hand. The owner settled the jump the same way (keys 1 to 5, never labelled): this pass gives
him the same choice for the hit.

## What to build
1. **Two settings of one group, on keys 6 and 7, never labelled to the player** (the lab's blind-choice
   mechanism as the jump's groups use it; a combination never sets a field twice; F5 and the choice behave as
   for the jump's groups):
   - **6, the hang** (today's values; the lab starts on it; nothing changes for anyone who never presses 7);
   - **7, the bounce:** a link in the air sets her rising speed so that she gains about 0.45 m from the contact
     (derive the speed from the rise gravity, as the jump's numbers are derived), her run speed along the lane
     is kept, and the reduced gravity of the hang does not apply on the way up. The hit-stop, the link's window
     and the bridged landing do not change.
2. **The numbers live in `feel.json`** beside the breath's (the single source; defaults equal the file, by the
   same kind of test the other sections have). The help line gains "6 7".
3. **Tests:** under 6 everything is byte for byte what it was (all four records and their digests); under 7 a
   tap jump's strike at the apex lifts her feet 0.45 m (within 0.03) above the contact height and she lands
   later by the steps that follows from it; the long line stays playable under 7: script one chain of at least
   eight links under 7 on the present strip (a new record `feel_playthrough_bounce_replay.txt`, in the suite),
   or say exactly which link cannot be reached and why (then the strip, not the rule, is the director's next
   question).
4. **The showpiece and the other records stay recorded under 6.** A record names the settings it was made
   under, as it does for the jump's.
5. **Three Turkish lines for the owner** in the report: what 6 and 7 are ("vurduktan sonra: 6 ve 7'yi dene"),
   without saying which is which, and that he should say only which number felt right.

## Done when
The core's suite in six configurations and the lab's in five are green, the mock compile and the gate are
green, the four digests are unchanged, and `docs/handoff/reports/feel_lab__P_final.md` says what each key sets,
in numbers.

## Rules
Portable code rules of `docs/TECH_SPEC.md`. Never run a state-changing git command. At most 2 build jobs.
