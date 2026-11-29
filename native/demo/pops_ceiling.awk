# pops_ceiling.awk - pass N (the hit and the flow): the living body's single-step pops over 6 cm, per record, must not
# rise above their ceilings (body parts, cloth and hair), with the breath's style on and off. Read: the output of
# `feel_tool figure-measures` (both styles, one after the other). The goal of pass N is 0 everywhere; each ceiling
# comes down as the pops are taken out, never up (docs/handoff/reports/feel_lab__N_PROGRESS.md).
# Before pass N (pass M as it stood): A 18 / 0, B 34 / 3, goal 2 / 0, the showpiece 99 / 14.
BEGIN {
    body["feel_playthrough_A_replay.txt"] = 14;      cloth["feel_playthrough_A_replay.txt"] = 0
    body["feel_playthrough_B_replay.txt"] = 26;      cloth["feel_playthrough_B_replay.txt"] = 3
    body["feel_playthrough_goal_replay.txt"] = 0;    cloth["feel_playthrough_goal_replay.txt"] = 0
    body["feel_playthrough_breath_replay.txt"] = 49; cloth["feel_playthrough_breath_replay.txt"] = 14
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
