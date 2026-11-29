# Items, phase I1 — the first things she owns, in the feel lab

From the creative director, 2026-11-29. Two engineers one after the other in one working copy (the portable half,
then the shell), three reviewers, one repair round. Working copy: the one the director names.

## Why
The owner played the lab and asked for an item system: *"envanter sistemi oluşsun; asa gelişsin, kıyafet değişsin;
yanından geçtiğimiz ateşleri yakma, saat fark etmeksizin yakabilme gibi şeyler … bağımlı edecek kadar ilerlemeli
olsun ama karışık olmasın item dizme işleri"* (the staff grows, clothes change, powers such as lighting the lamps
she passes and lighting whatever the hour; enough progression to hook a player, no fiddly arranging of items).
The design is **`docs/design/ITEMS.md` (binding; read it whole first)**; `docs/design/MECHANIC.md` is the rule it
bends (every flame keeps the hour it was lit in) and `docs/design/ACTION.md` names the verbs and the breath. The
same evening he wrote that one lamp "would not light whatever I did": post 5 of the lab takes only a morning flame
and says so only after sixty seconds of standing beside it. This phase gives him, in the build he plays, the floor
(a refusal that teaches at once) and the first loop: lamps and breaths pay embers, four hard places pay a cog each,
the staff grows by three steps that change how the street is played, and what she owns is still hers tomorrow.

## The rule that does not move
With nothing owned and nothing bought, the lab is exactly what it is today: the four records (A, B, goal,
showpiece) replay to their digests byte for byte. The rules' digest reads an item only through what it does; what
she owns and has earned has a digest of its own. An animator's round is in flight on the figure: **do not edit
`Shell/Demo/st_lab_figure.*`, `Shell/Demo/st_lab_body.*`, `Shell/Demo/st_lab_wear.*`, `pipeline/body/`,
`native/demo/draw_breath.py` or `native/demo/draw_body.py`**; no new pose is authored in this phase.

## Part A — the portable half (engineer A)

**A0. The floor: a refusal teaches at once.** Today a lamp her pole cannot light shows its line only after she has
stood within 2 m of it for 60 s (`lab_goal_hint_steps`, pinned by a test: leave that rule and its test alone). Add:
when a strike or a passing flame is turned away by a lamp's hours, the lamp's line shows at that step and stays
until she is more than 2 m from it for one second (the same texts: the hours it wants; or that no flame of such an
hour burns anywhere, with the key that starts the round again as the help line names it). When the round becomes
a dead end, the lamp concerned says so at that step, once, wherever she stands. Presentation and events only; the
goal record's digest does not move. Tests that can fail.

**A1. The model: `Core/st_items.{h,cpp}`** (portable rules of `docs/TECH_SPEC.md`; tests in the core's own suite,
`make -C native test`). An item: id, slot (staff head, staff shaft, staff ferrule, outfit, charm), names and the
one sentence in Turkish and English, where it comes from (bought, found, earned), whether it is built yet, and its
modifiers by name. What she has: owned ids, the outfit worn, the charms worn (one slot; a second once), embers,
cogs, which cogs were taken (by id), the match's charges. Buying follows `ITEMS.md` exactly: any order within a
part, the price by how many she owns in that part (1 cog + 10 embers, 2 + 25, 3 + 50), only a built item, only
with enough of both. One function gives the sum of what she wears and owns as a plain struct of modifiers, neutral
when she owns nothing. A text form of the state that reads back to an equal state (for saving and for records),
tolerant of unknown ids (skipped and counted) and of a broken file (nothing owned). Its own digest.

**A2. The data: `Sunturn/Content/Sunturn/Data/items.json`.** Every item of `ITEMS.md` is listed (nine staff
steps, five outfits, five charms) with its Turkish and English texts; `built` is true for four: **Geçerken Yakan**
(`pass_light`), **Çift Fitil** (`twin_wick`), **Her Saatin Kibriti** (`match`) and the charm **Sabah Camı**
(`show_hours`). A test loads the shipped file and checks every item against the model (unique ids, a known slot,
both languages present, no sentence over 110 characters).

**A3. The lab's rules read the modifiers** (`Shell/Demo/st_feel_lab.*`, the core's strike and breath where the
rule lives):
- **Geçerken Yakan.** At 0.9 of her top run speed or more (on the ground or in the air), with the burning wick
  lit and no strike in progress, at the step she passes a lamp's x: if the lamp is unlit, counts for the goal, is
  within the reach a sweep from her pose would have, and takes her flame's hour, it lights with that hour as a
  strike would have lit it, with no hit-stop and no change to her speed. A lamp that burns is never touched. A lamp
  that refuses says why (A0). It is not a link of the breath: it neither adds a link nor holds the breath open.
- **Çift Fitil.** Her pole has two wicks, one burning and one kept. One input (Q) swaps them, not during a
  strike's active steps, at most once in twelve steps. Everything the rules say about "the pole's flame" is said
  about the burning wick (the cap, the put-out, taking a lamp's hour when unlit, both overwrite rules); the kept
  wick is touched by nothing but the swap. An empty burning wick is an unlit pole.
- **Her Saatin Kibriti.** One charge. A standing act, on purpose: grounded, slower than a walk, the burning wick
  lit, within 2 m of a lamp that counts for the goal, is unlit and has turned her flame away in this round (by a
  strike or by a passing flame), one input (E) lights that lamp with her flame's hour and spends the charge. No
  other lamp can take the match; a fixed lamp stays fixed; with no charge the input does nothing. The lamp's
  refusal line (A0) ends with "· E: kibrit" while she has a charge. The charge returns when the round is done and
  when the round is started again.
- **Sabah Camı** changes no rule: see A6.

**A4. What she earns in the lab** (events of the lab, counted by the model):
- Embers: one for each lamp lit (by a strike or by passing), **each lamp once a round**; one more for each link of
  a breath after the fourth; five for a bell rung inside a breath, **each bell once a breath**; ten when the
  round's last lamp burns. Putting a lamp out and lighting it again pays nothing.
- Four cogs, each taken once ever: the high bell (ring it); the round's seal (the first round done); a breath of
  six links; and one placed where only a vault or a struck bounce reaches: choose the place from the strip as it
  stands, and prove with a record that it is reached.
- Sabah Camı lies beside the start, on her way: walking through it takes it and wears it.
- The round's page remembers: lamps lit, her best time, her longest breath, cogs found, and whether the best round
  was done without the match.

**A5. The book as a page model** (portable, the pattern of `Shell/Demo/st_rumble_page.*`: a model that takes
inputs and gives lines of text for the shell to draw). One input opens and closes it; while it is open the lab's
step stands still (as a page of the lab does today; say in the report exactly how). Four pages: **Asa** (the nine
steps under Baş, Gövde, Uç: name, the one sentence, and one of: *sende* / its price / *sonra*), **Üstüm** (the
outfits), **Tılsımlar** (the charms; a click wears or takes off), **Sokak** (A4's page, with one short phrase for
each cog not yet found: "yüksekte bir çan", "altı halkalık bir nefes", "sokağın tamamı", and yours for the
fourth). Left and right turn the page, up and down move a mark, one input takes or wears, one closes. Buying needs
her within 2 m of a lamp that burns; when a purchase cannot be made the marked line says the one thing missing
("yanan bir fenerin yanında dur", "3 köz eksik", "1 çark eksik"). Turkish first, English under it, as the lab's
other texts.

**A6. What the shell is handed to draw** (the lab's world view; presentation, outside every digest; mind
`docs/BUGS.md` B-030 and the budgets of glows and lines):
- the kept wick as a small flame under the pole's head in its hour's colour; a two-step glint at a swap;
- the match: a small white point on the pole's head while she has the charge, gone when it is spent; a white
  flash on the lamp when it is struck;
- a lamp lit by passing: a short streak of sparks from the pole's head to the lamp (glows carry an angle);
- a cog not yet taken: a small warm glint that turns slowly; taken: a brief burst and a line;
- an ember earned: one spark from the lamp to her pole's head;
- with Sabah Camı worn: beside every flame in sight its hour as small figures ("07:10"), beside every lamp with
  limited hours the hours it takes ("05–09"), by the pattern of the hint's line (a drawn dial is phase I2);
- a count line ("Köz 14 · Çark 1") shown for three seconds after it changes, never otherwise;
- the help lines: `Tab defter` always; `Q fitil` once she owns the twin wick (the match is named by the lamp's
  own line, not by the help).
A cog's glint and the sparks are light. Nothing in this phase is a new object on the screen.

**A7. Records and the tool.** A record names the items it starts with as it names its tuning, and a purchase, a
worn charm or a taken cog inside a record is an event of the record, as a retune is. New records, each with its
digests pinned in the suite: one for each of the three staff steps showing its rule and its guard (the passing
flame refused by post 5 and leaving a burning lamp alone; the twin wick carrying 18:30 and 07:10 to light all six;
the match struck at post 5 after its refusal, and doing nothing at a lamp that has not refused), and **the loop from nothing**: she
lights, rings the high bell, opens the book beside a burning lamp, buys Geçerken Yakan and runs the street with
it. `feel_tool` gains what the reviewers and the director need to look without the engine: the items' table as
text, a round played with a named set of items, and for each record the embers and cogs earned by time.
`probe_feel.json` regenerated.

**A8. Kept between sittings.** The model's text form (A1) is what is saved; the lab hands it to the shell on every
change and takes it at the start. Part B writes and reads the file.

**A9. Pictures here.** A new draft script (do not edit the breath's) that draws a still of the lab with the item
presentation on (kept wick, the match's white point, dials, a cog's glint) and the book's four pages as text images, into
`previews/items/`. Look at every picture you make.

**Done for part A:** `make -C native test` green; `make -C native/demo test JOBS=2` green in five configurations
with the four old digests unchanged; the new records replay to their pinned digests; the progress log
`docs/handoff/reports/items__I1_PROGRESS.md` current after every step, ending with a section "for the shell
engineer": every new field of the world view and of the lab's input, with its meaning and its unit.

## Part B — the shell (engineer B)
Thin and conservative: every new line repeats a pattern the file already uses; an Unreal name the project has not
used before is checked against the engine's documentation and written into `docs/ue_api_facts.json` as unverified
until the PC has built it. `bash native/mock_compile.sh` and its selftest green (repair an anchor you move, never
delete a case). No file-scope name in a shell `.cpp` that the engine is likely to use itself (`Map`, `Set`,
`Array`, `Name`, `Text`, `Lock`, `Min`, `Max`, `Log`: a unity build broke on one this week).

**B1. Keys** (one hand on W A S D, the other on the mouse; the layout of `docs/handoff/briefs/keys_defaults.md` is
in the base): **Tab** opens and closes the book in the lab; in the book A / D turn the page, W / S move the mark,
the left button takes or wears, the right button closes. **Q** swaps the wick, **E** strikes the match (E does
nothing else in the lab since the keys pass). The mouse's wheel is left free (the winding stem, a later phase). The garden's keys keep their meaning in the garden:
the lab's and the garden's inputs are separate fields of one controller. The gamepad: the book on the view
button, the wick and the match on two buttons that are free in the lab; say which.

**B2. The book drawn** by the pattern that draws the rumble page (a panel of lines, the marked line lit), the
count line, the dials' figures by the pattern of the hint's line, the new glows as the lab hands them.

**B3. Saving.** The state's text is written to one small file under the project's saved folder by the pattern the
session record's writer uses, on every change, and read at start by the pattern the replay's reader uses; a
missing or broken file means nothing owned and is said in the log in one line. A switch starts with nothing and
reads no file (`-SunturnItemsFresh`); a switch starts with a named set for captures (`-SunturnItems=`). A replay
never reads or writes the file: a record carries its own items.

**B4. The owner's guide and the PC brief.** `docs/KURULUM.md` gains the three keys and one paragraph on the book.
`docs/handoff/briefs/feel_lab_pc_roundItems.md`, modelled on `docs/handoff/briefs/feel_lab_pc_roundBody.md` (its
silent-path lines and its capture-proof rule word for word): the build; the four old replays and the new records
to their digests; stills from the records' marks (the book's Asa page, the kept wick, the match's white point, a cog's
glint, the dials, a lamp lit by passing, the refusal's line with "E: kibrit") each beside its draft; the saved file written, read back at a second
start and ignored by a replay, proved from the log; the frame rate as the median of three starts; **the owner's copy by
`Paketle.bat oyna`** (no zip: `docs/handoff/briefs/pc_play_without_zip.md`), proved from the container listing; and
the list of things only a hand can try when the screen is free (every key, buying, the book's feel).

## The reviewers
Three, reading only: **the rules** (do the old digests hold and why; determinism of the new records; what each
modifier touches; the portable code rules; tests that cannot fail), **the play** (plays the lab through the tool
with each set of items: how many minutes from nothing to the first cog and to each purchase; the best round with
each set; every way to earn without playing; whether any item makes the street play itself or makes another item
pointless; the Turkish of every line the player reads), **the Unreal side** (every new call against the engine's
documentation, the saved file's path and what happens when it cannot be written, the keys against the garden's,
the unity build).

## Reports
`docs/handoff/reports/items__I1_final.md`: three Turkish lines for the owner first; what was built, item by item
of this brief; the economy as measured (minutes to each purchase); every Unreal call added with the place whose
pattern it follows; what is unverified until the PC round; what is weak; what phase I2 should do first.

## Not in this phase
The staff's other six steps, the outfits' effects and the other charms (listed in the data as not built, shown in
the book as *sonra*). Anything seen on her body or on the staff as geometry; drawn pages; a drawn dial; new
generated pieces. The streets' pages of the real game.

## Rules
Portable code rules of `docs/TECH_SPEC.md` for everything under `Core/` and `Shell/Demo/`. Never run a
state-changing git command. At most 2 build jobs; builds and tests under `nice -n 10`.
