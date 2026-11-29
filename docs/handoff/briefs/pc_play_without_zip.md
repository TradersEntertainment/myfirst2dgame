# PC: the owner plays without a zip

From the creative director, 2026-11-29. Small. `docs/handoff/briefs/pc_silent_path.md` holds as always.

## The owner's words
To the director, minutes after he asked for the old copies to be deleted: **"bir de beni bu ziplerden kurtar, çok
saçma bir oyun yükleme şekli"** (and free me from these zips; it is a silly way to install a game). He is right:
the zip was made for sending the game to friends, and he plays on the PC that builds it.

## What it becomes
The newest build of the game stands unpacked in one fixed folder, **`C:\Sunturn\Oyun`**, and he starts it with
**`C:\Sunturn\GUNDONDU.bat`** (new, at the repository's root) or a shortcut. Every round that makes a build for
him replaces that folder's content. No zip exists unless the director asks for a friends' copy.

## Now, without a new pack
1. Pull. `GUNDONDU.bat` is at the root; `Sunturn\Paketle.bat` has a new mode `oyna` (read its diff).
2. The newest build's archived folder is still on the disk if round Body left it: `Sunturn\Saved\Builds\stage_0.1.0_ad245f0\Windows`
   (it holds `Sunturn.exe`; its `Sunturn\Content\Sunturn\Data\version.json` must say `ad245f0`). Move it to
   `C:\Sunturn\Oyun` (a rename on one drive). If that folder is gone, unpack `Gundondu_0.1.0_ad245f0.zip` into
   `C:\Sunturn\Oyun` instead. Prove: `C:\Sunturn\Oyun\Sunturn.exe` exists, the folder's size, the version file.
3. Then **every zip in `Sunturn\Saved\Builds` goes, the newest too** (this replaces the line of
   `pc_disk_cleanup.md` that kept it), and the emptied stage folder. The symbols folder stays.
4. Do not start the game for this. If the screen is free by the usual rule (ten idle minutes or the owner's word),
   the packaged exe's first start may be tried once from `C:\Sunturn\Oyun` by the silent path, and reported.

## A shortcut on his Desktop
A shortcut named `Gündöndü` on his Desktop to `C:\Sunturn\Oyun\Sunturn.exe` (start in `C:\Sunturn\Oyun`) is what he
would expect of an installed game. It is a file outside `C:\Sunturn`: ask him in your window in one plain Turkish
line and make it only on his own "evet" there.

## From now on
- A round that makes a build for the owner runs **`Paketle.bat oyna`** (not `arkadas`). The mode was written on
  Linux and has never run: its first run is a test of the script. Report what it printed, that `C:\Sunturn\Oyun`
  holds the new build (the version file), and that `Oyun_eski` and the stage folder are gone. The container
  listing proof is made from `C:\Sunturn\Oyun\Sunturn\Content\Paks`.
- If the owner is playing, the script ends with code 2 and touches nothing (a folder with an open file cannot be
  renamed). Then wait until the game is closed and do the two moves the script would have done; never close his
  game.
- `Paketle.bat arkadas` (a zip) only when the director asks for a friends' copy.
- The music pieces and `Gen/Meshes` are parked before the cook and brought back after it exactly as before: the
  owner's own copy holds what the friends' zip would hold.

## Report
A section "No zip" in `docs/handoff/pc_runs/2026-11-29/disk_cleanup/REPORT.md`: what stands in `C:\Sunturn\Oyun`
(version, size), what was deleted, free space before and after, the shortcut (made or waiting for his word).
