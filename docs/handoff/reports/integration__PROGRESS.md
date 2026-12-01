# The rework's integration — progress (started 2026-12-01)

Brief: `docs/handoff/briefs/rework_integration.md`. Binding: `docs/design/REWORK_2026_12.md` (§15 and §17 win). Working
copy `/home/user/wt/integrate` (branch `wt/integrate`). Each engineer writes only in their own section.

---

## Engineer A: the loop

Owns: the brief's items 1-4 in the portable code (`Shell/Demo/st_play.{h,cpp}` new, the lab's hooks in
`Shell/Demo/st_feel_lab.{h,cpp}`, the breath's external link in `Core/st_breath`, the monotonic kindle clock in
`Core/st_body`, the barrier ids in the collision parser), their tests (`native/demo/test_play.cpp`), the first combat
record and this section.

### Plan (2026-12-01, evening)

1. **The loop.** `LabPlay` (st_play) owns the fight: one `CombatWorld` per region (the street, its memory dungeon:
   each region has at most one arena), her `LaleCombat`, Lokum (`LokumState`, `LokumWorld`), the gear (`Gear`, mods,
   shell stats), the forge's page, the geometry table and the moving platforms. `FeelLab::step` calls it in place of
   its own body / strike / breath block when the strip's combat switch is on; the seam's order is the sandbox's
   (`native/sandbox/combat_sandbox.cpp`). With the switch off nothing of it runs.
2. **The data.** The probe's root gains `"combat"` (seed, Lokum and his hour, foes, breakables, hazards, bulbs, the
   keeper's arena and a guardian's, ground lamps, plates, buttons, geometry, platforms, updrafts), `"regions"`,
   `"seams"`, `"townsperson"`, `"updrafts"` (any chapter) and `lab.strip.gate`. Read by `read_probe_feel_value` into
   `Strip::play`.
3. **Checkpoints and death** through st_combat's rules; the loop places her (the body's placement keeps its step in a
   combat chapter: the monotonic kindle clock), ends the breath, puts the strike away, places Lokum, resets the
   region worlds' foes.
4. **Geometry and input.** An id -> segment table (collapsed, never erased); platforms moved each step; the updraft as
   data; `LabInput` gains focus, wave, Lokum, forge, a screen open and "back to the last lamp" (letters `FRQGML`); record
   format 5 names the probe, the seed, the gear and the abilities.

### Log
