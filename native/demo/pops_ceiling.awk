# pops_ceiling.awk - pass N (the hit and the flow): the living body's single-step pops over 6 cm, per record, must not
# rise above their ceilings (body parts, cloth and hair), with the breath's style on and off. Read: the output of
# `feel_tool figure-measures` (both styles, one after the other). The goal of pass N is 0 everywhere; each ceiling
# comes down as the pops are taken out, never up (docs/handoff/reports/feel_lab__N_PROGRESS.md).
# Before pass N (pass M as it stood): A 18 / 0, B 34 / 3, goal 2 / 0, the showpiece 99 / 14.
# Pass N's ceilings were A 14 / 0, B 26 / 3, goal 0 / 0, the showpiece 49 / 14. The rework of 2026-12-01 (REWORK_2026_12.md
# ruling 1) re-authored all four records for its movement on today's strip (new verbs: the tap's mantles, the double
# jump, the dash, the plants chained at the 2.4 m jump's pace), so their pops were counted again on the new records,
# breath style on and off, the larger of the two kept: A 28 / 5, B 37 / 8, goal 4 / 0, the showpiece 17 / 9. The worst
# are listed in docs/handoff/reports/phase1__final.md for the animation pass; from here they only come down.
BEGIN {
    body["feel_playthrough_A_replay.txt"] = 28;      cloth["feel_playthrough_A_replay.txt"] = 5
    body["feel_playthrough_B_replay.txt"] = 37;      cloth["feel_playthrough_B_replay.txt"] = 8
    body["feel_playthrough_goal_replay.txt"] = 4;    cloth["feel_playthrough_goal_replay.txt"] = 0
    body["feel_playthrough_breath_replay.txt"] = 17; cloth["feel_playthrough_breath_replay.txt"] = 9
    bad = 0
    seen = 0
}
/^  feel_playthrough_.*_replay\.txt:/ { rec = $1; sub(/:$/, "", rec); next }
/single-step pops over 6 cm/ {
    line = $0
    sub(/.*after\): /, "", line)
    split(line, w, " ")
    nb = w[1] + 0
    sub(/.*parts, /, "", line)
    split(line, c, " ")
    nc = c[1] + 0
    seen++
    if (!(rec in body)) { print "pops_ceiling: unknown record " rec; bad = 1; next }
    if (nb > body[rec] || nc > cloth[rec]) {
        print "pops_ceiling: " rec ": " nb " body / " nc " cloth over the ceiling " body[rec] " / " cloth[rec]
        bad = 1
    }
}
END {
    if (seen != 8) { print "pops_ceiling: expected 8 records' pops (4 records x 2 styles), read " seen; bad = 1 }
    exit bad
}
