# Report: core M3 — world simulation, Game facade, headless simulator (single agent, 2026-11-27)

**Director's verification (same night, after the agent finished):**
- `nice -n 5 make -C native JOBS=2 test`: lint self-test 50/50; lint 76 files, 0 findings; 40 core headers compile
  on their own; **277 tests, 0 failed** in each of gcc17, gcc20, clang17, clang20, asan, libcxx (the count
  includes the feel lab's new `test_body` / `test_feel`).
- `native/build/st_sim --solve-all`: `PASS calibration (4.3 s of play, 259 frames)`, `PASS sandbox (177.6 s,
  10658 frames)`, `PASS sandbox_hour (125.9 s, 7555 frames)`; `--check-clips`: 0 missing; `--check-data`: 35
  files checked, 0 with errors.
- The Hour Garden slice: `st_sim --chapter sandbox_hour --solve --dump-dir … --layers both --debug-anchors` run
  twice into two scratch folders: 14 files each, `diff -r` identical, and identical to the files committed under
  `Sunturn/Content/Sunturn/Data/slice/`.
- Not verified by anyone: MSVC (the next PC round compiles the whole core); anything in the real engine; the
  soak and the benchmark figures were not re-run by the director.

The agent's report follows, unchanged.

---

## Report: core M3 (world simulation, Game facade, headless simulator), 2026-11-27

Everything the brief counts as "done" is in place: the sandbox completes by its solution script, the calibration chapter loads, dumps and completes, the seven Hour Garden frames and their layer-1 variants are written byte-identically, and the full test target is green. MSVC was not run. Nothing here has been seen in Unreal.

### Gate (I ran it and read the output)
`nice -n 5 make -C native JOBS=2 test`:
- lint self-test 50/50; lint 76 files, 0 findings
- 40 core headers compile on their own
- **277 tests, 0 failed in each of gcc17, gcc20, clang17, clang20, asan and libcxx**
- 31 of the tests are mine (`test_world.cpp` 18, `test_game.cpp` 13). The rest are the 199 earlier tests plus the feel lab's new `test_body` / `test_feel`.

`native/build/st_sim`:
- `--solve-all`: calibration PASS (4.3 s of play), sandbox PASS (177.6 s), sandbox_hour PASS (125.9 s).
- `--soak 300 --seed 5 --recover` on all three chapters: invariants held every frame, recovery PASS.
- `--check-data`: 35 files, 0 with errors. `--check-clips`: 0 missing.
- `--bench` (gcc20 -O2), one update of 1/60 s plus `frame()`:
- sandbox_hour: median 75 µs, p99 137 µs
- sandbox: median 96 µs, p99 481 µs
- The budget is 500 µs, so the median is well inside it. The sandbox p99 comes close; I measured it on the shared machine while render jobs were running and did not investigate further.

Slice frames: I ran `st_sim --chapter sandbox_hour --solve --dump-dir Content/Sunturn/Data/slice --layers both --debug-anchors` twice; `diff -r` found the two outputs identical. That gives 14 files: foil, t0d, t1, t2, t0n, t3, t4, each with an `_l1` variant. I checked the contents against the CORE_DELTA 6.3 table:
- the windows' owners and hours match each frame;
- the sky stands at 12:00 / 20:00 to within 0.005 h;
- Lale stands at x 6.03.

### What I found when I arrived
- Every M3 file was still an ARCH stub: rail movement did not move, and World, Game, camera, particles and st_sim did nothing.
- The test target was green at 199 × 6.
- Neither sample `.sol` had ever been run. `sandbox.sol` had four real errors (listed below under the changes outside my files).

### What I implemented (all in `Sunturn/Source/Sunturn/Core/` unless noted)
- **`st_rail.{h,cpp}`**: geometry, movement with junctions chosen by input direction and priority, gates tested on entry (nobody is stranded), and shortest paths filtered by who may use a segment (`follow:false` included).
- **`st_player.{h,cpp}`** (new .cpp): the `PlayerBody` interface and `RailBody`. The state-machine data, plus the kindling clip names added to both clip contracts.
- **`st_world.{h,cpp}`** + new **`st_world_hour.cpp`** + new **`st_world_frame.cpp`**:
- the step in the order of CORE_DELTA 2.1;
- the player state machine: walk, hurry, carry, interact, hold, astrolabe (only while standing, A13; it brakes first if she is moving), the kneel beat, portals with fade, rides, scripted moves;
- items and slots: swap, put back, consume, `return_home`, `home_on_swap`, never lost;
- Lokum: follow, pack, sent, stay, asleep, ride, scripted; the settled flag and the 1.2 ↔ 3.0 m reach animation; hints with look, crane, the hint walk with his pool off, and the L3 socket pulse / notch;
- the hour field: sources, the resolver every 4th step or when dirty, flame variables, per-place dwell, pool strength fades;
- kindle / meet / put out: R2 "the younger gives", `catch_if`, fixed flames and `snuff_if`, a hand flame going out when it leaves the hand, kindle serials, Lokum lighting a wick;
- actors: schedules on the sky or the local hour with the dwell, playlists, scripted commands, reactions;
- props: poses, tweens, bindings with `here` and the clock blink, attachment; lights with flicker;
- particle emitters; every world action and every world query;
- in the frame: pools, motes, pool lights with the shadow cap, glass tints, pool voices, debug anchors, and the joints of Lale, Lokum and actors every frame in stable rig order;
- checkpoint snapshots, saved and restored with the K2 clearing.
- **`st_camera.{h,cpp}`**: zones and shots. **`st_audio.{h,cpp}`** (new .cpp): music with seeded gaps, ambience, emitters, notebook duck. **`st_particles.{h,cpp}`**: the deterministic CPU particle list within its budget.
- **`st_game.{h,cpp}`**:
- init, `load_chapter` with `validate_chapter` (errors block), fixed 1/120 s sub-steps, `frame()` without side effects, `drain_events`, hot reload;
- the UI wiring: `UiInput` every frame, the language menu on first run, settings applied, the notebook closed through the UI;
- checkpoints written with `snapshot_to_json`; completion, lens grant, postcard and journal, the next chapter;
- new seams: `request_hold`, `set_safe_layers`, `set_body_factory`, `save_text`.
- **`native/sim/st_sim.cpp`** + new **`native/sim/st_sol.h`**: the header-only script parser and runner, which the unit tests also use. Modes: solve, solve-all, soak with `--recover` and `.traps` support, dump-at, dump-every, `--layers both`, debug anchors, validate, check-clips, bench, strict.
- Tests: `native/tests/test_world.cpp`, `test_game.cpp`, `m3_fixtures.h`. Rule-named tests cover R1.2, R1.3a, R1.4, R1.5, R1.6, R2.2, R3.2, R3.3, R4.1, R6.3, R6.5, R6.9, R10, R11.3, K3, K6, K8, D1, D2, D5 and A8.
- The D5 test loads the same mid-chapter save twice and checks both loads give byte-equal dumps; it does not compare against the run that never saved.
- The micro-benchmark test only asserts a generous 20 ms, because sanitizer and -O0 builds run it too. The real budget figures are the `st_sim --bench` numbers above.

### The body interface as built (st_player.h)
```
class PlayerBody {                               // Lale's body; today RailBody, M3b's PlatformBody next
virtual void init(const Chapter&) = 0;
virtual void place(Vec3 pos, float facing) = 0;          // start, teleport, portal, restore
virtual void step(const BodyIntent&, float dt, const std::vector<std::uint8_t>& open) = 0;
virtual void attach(Vec3 pos, float facing) = 0; virtual void detach() = 0;   // rides, scripts
virtual bool navigate(Vec3 target, float radius, const std::vector<std::uint8_t>& open, BodyIntent& out);
virtual void hold(const BodyIntent&);                    // a hit-stop step (st_body: hold_body)
virtual Vec3 position() const = 0; virtual Vec3 velocity() const = 0;
virtual bool grounded() const = 0; virtual float facing() const = 0; virtual StandState stand() const = 0;
virtual RailPos rail_pos() const; virtual float lift() const; virtual float landing_speed() const;
};
```
`BodyIntent` carries move_x/y, hurry, walk, jump and jump_held, down, strike and cap (pressed and held), brake and speed_scale. Nothing outside `st_player` and `st_rail` knows about the rail:
- `on()` uses the body's rail position when it has one, otherwise geometry;
- footsteps and focus use the nearest segment geometrically.

The readiness test proves this: a test-only body that just teleports between the validator's stand points plays the whole sandbox to completion. A second readiness test proves a hold of N steps freezes the simulation while flicker moves, and that the run afterwards equals the run without the hold, shifted by N steps.

**What M3b has to do to drop the platformer body in:** write a `PlatformBody : PlayerBody` that owns st_body's `BodyMotion`, `Collision` and `BodyTuning`, and maps each field of `BodyIntent` onto st_body's `BodyInput` every step (no state is copied). Then:
- `step` → `step_body`; `hold` → `hold_body`; `place` → `place_body`;
- `landing_speed` comes from the Landed event;
- `navigate` uses the default straight walk, or a real search later;
- plug it in with `WorldConfig::body_factory` / `Game::set_body_factory`;
- fill slots 4b–4d in `World::step_player` (marked in code and in CORE_ARCHITECTURE 3);
- route strike contacts on a lamp through `World::meet_flames`;
- request hit-stops with `World::request_hold`.

I checked st_body.h when it appeared (20:44). It is compatible with this interface, and `st_world.h` and `st_body.h` compile together in one translation unit.

### Changes outside my ownership (smallest additive; logged in INTEGRATION_NOTES)
- `st_platform.h`: `Button::Jump, Strike, Cap, Hands` appended before `Count`. The ACTION 2.2 input table is what's implemented; the table is in DATA_FORMATS §5.12:
- Strike (pad X / J) = the fire acts;
- Hands (pad B) = the hand interactions;
- keyboard E does both, hands first.
- `solutions/sandbox.sol` had four real errors: no step closed the opening notebook page; it expected the lens before the timed `lale_play` had ended; it expected `kept(dawn_lamp)` at 06:00, which is quiet (R5.2); and it gave the finale too little time (the cat's 50 m `actor_go` is timed). Each correction is explained in DATA_FORMATS appendix B item 27.
- `docs/CORE_ARCHITECTURE.md`: step 4's M3b slots (4a body, 4b strike, 4c breath, 4d feedback) and the hold, as the brief asked. `docs/DATA_FORMATS.md`: §5.12 inputs and focus as built, §8 runner and st_sim modes, appendix B items 22–27.
- Departures worth the architect's eye:
- `PlayerBody` is a virtual interface held in a `std::unique_ptr`, and GameImpl holds Chapter and World by `unique_ptr`. CORE_ARCHITECTURE 6 allows neither; the brief asked for this seam.
- Game interns the mode words of Lokum, Lale and items into its own copy of the chapter, because `compile_chapter_expr` rejects state names the data never mentions.

### Known gaps
- MSVC not run; no Unreal verification of anything.
- `--recover` restarts the chapter with the soaked save instead of replaying the solution from the soaked state (that replay was cut, MECHANIC 11.16). No `.traps` files exist yet.
- Actors walk straight lines; there is no lane graph. Particle emitter bindings are not smoothed. Credits are a fixed 3 s task.
- The sample actor rigs (`sbx_cat`) don't exist, so they fall back to the placeholder rig, logging their missing clips once.
- Lokum lights a wick when settled within 1.0 m of it. That distance is my choice; the data documents don't give one.
- The feel lab's half-finished `st_body.cpp` / `test_body.cpp` broke the full link for a while. During that time I ran my tests in isolation; the final gate above is with their files present and linking.
- While the feel lab ran their own `make test`, my `make -k all` overlapped with it once. I did not start the final gate until nobody else was building.

### For the integrator
- The shell must map pad B to Hands (and Back in menus), pad X / J / left mouse to Strike, and keyboard N to Journal.
- The slice JSONs under `Content/Sunturn/Data/slice/` are fresh (regenerated after the director's last snapshot).
- Commit the files under "What I implemented", the slice JSONs, and the doc, note and `sandbox.sol` edits.

Everything is listed in `/home/user/myfirst2dgame/native/INTEGRATION_NOTES.md` (last two M3 entries).
