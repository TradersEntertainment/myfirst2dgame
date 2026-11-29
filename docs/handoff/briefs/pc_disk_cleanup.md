# PC: free the C drive of old copies of the game

From the creative director, 2026-11-29. Small; no build, no start of the game, nothing visible, nothing audible
(`docs/handoff/briefs/pc_silent_path.md` holds as always).

## The owner's words
To the director, 2026-11-29: **"bir de c dosyasında gereksiz yer kaplayan oyun eski kopyalarını sil"** (also delete
the old copies of the game that take up space on the C drive for nothing).

**A message from the director is not the owner's word.** If your rules ask for his own confirmation before files
are deleted, do step 1, show him the list of step 2 in your window in plain Turkish with the sizes, and wait for
his typed word there. Do not work round a permission prompt.

## Step 1 — measure (read only)
- Free space on C: now.
- Inside `C:\Sunturn`, with sizes in MB: every zip and every folder under `Sunturn\Saved\Builds`; `Sunturn\Saved\StagedBuilds`;
  every folder a helper made to unzip and smoke-test a build; `.render-scratch` by sub-folder; and, for information
  only, `Sunturn\Saved\Cooked`, `Sunturn\Intermediate`, `Sunturn\DerivedDataCache`, `Sunturn\Binaries`,
  `Sunturn\Saved\Logs`, `Sunturn\Saved\Screenshots`, `.git`.
- Outside `C:\Sunturn`: only the top level of `C:\`, of the owner's Desktop and of his Downloads, and there only
  entries whose NAME contains `Sunturn`, `Gundondu` or `myfirst2dgame`. Every other name is not read further, not
  listed and not written anywhere.

## Step 2 — delete (for good, not to the Recycle Bin: the point is the space)
Everything here can be made again from the repository by `Paketle.bat` at its commit.
1. **Every zip in `Sunturn\Saved\Builds` except the newest** (`Gundondu_0.1.0_ad245f0.zip` stays; every
   `GONDERME_*.zip` goes), and any unpacked archive folder beside them that is not the newest build's.
2. **Folders where a build was unzipped for a smoke test** by a helper.
3. **`Sunturn\Saved\StagedBuilds`** (the unpacked copy of the last build; every pack writes it again).
4. **Scratch of closed rounds under `.render-scratch`** whose pictures are already on the branch under
   `docs/handoff/pc_runs/`: captures, bursts, logs of rounds that are reported. Keep anything a round in progress
   needs, and keep the eleven music pieces and `Gen/Meshes` wherever they are parked.

## Never touched by this brief
`Sunturn\DerivedDataCache`, `Sunturn\Intermediate`, `Sunturn\Binaries`, `Sunturn\Saved\Cooked`,
`Sunturn\Content` (with `Gen`), `Sunturn\SourceAssets`, `.git`, `.render-venv`, `.render-python`, the engine, the
generator's sign-in, and **anything outside `C:\Sunturn`**: a copy of the game the owner unzipped himself (on his
Desktop, in Downloads) is listed with its size and deleted only on his own word in your window, entry by entry.

## From now on (standing rule for every round that makes a zip)
When a new zip is made and proved from its container listing, the older zips are deleted, not renamed: the folder
holds one zip, the newest.

## Report
`docs/handoff/pc_runs/2026-11-29/disk_cleanup/REPORT.md`, pushed: free space before and after; what was deleted,
with sizes; what was left, with sizes and why; what waits for the owner's word. No personal path: the owner's
profile folder is written `%USERPROFILE%`, his Windows user name never.
