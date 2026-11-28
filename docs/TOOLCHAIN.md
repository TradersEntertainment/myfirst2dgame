# Araç zinciri — sabitlenmiş sürümler / The pinned toolchain

*QUALITY_BAR §10 T-6, AD-59. Written 2026-11-27 (night) by the technical director (package m0-ship-proof).*

## Sahibi için kart: "Güncelle"ye basma

> **Oyun bitene kadar Unreal Engine, Visual Studio ve Epic Games Launcher'daki motoru güncellemeyin.**
> Launcher bir gün "5.8.5 hazır" ya da "Update" derse **basmayın**. Oyun 5.8.4 ile yapılıyor; motor
> değişirse kod derlenmeyebilir ve her şeyi yeniden denememiz gerekir. Bir güncelleme gerçekten
> gerekirse (ör. bir çökme düzeltmesi) önce biz deneriz, sonra size "şimdi basın" deriz.
>
> **Otomatik güncellemeyi kapatmak (bir kez, 2 dakika):**
> 1. Epic Games Launcher → sol menü **Unreal Engine** → üstte **Library** (Kitaplık).
> 2. "Engine Versions" altında **5.8** kutusundaki küçük ok (▾) → **Auto-Update** işaretini **kaldırın**.
> 3. Visual Studio Installer'da Visual Studio **2022** için "Güncelle" (Update) çıkarsa da basmayın.
>    (Bilgisayarda Visual Studio 2026 da var; Unreal 5.8 onunla sorun çıkarıyor. 2022'de kalıyoruz.)
>
> Yardımcı oturum bunu bir sonraki turda kontrol edip bize yazacak (`m0a_archive_pc_round.md` §1).

*English: do not press Update in the Epic Games Launcher or the Visual Studio Installer until version 1; turn
off Auto-Update on the 5.8 engine tile (Library → 5.8 ▾ → untick Auto-Update). Any upgrade is a costed
package with a rollback plan, tested first by the nightly round (technology-production §7).*

## The pins

The block below is machine-read by `python3 tools/version.py toolchain-check` (gate step `toolchain`). It
compares each pin with the newest `docs/handoff/pc_runs/**/toolchain_reported.json` the PC helper writes; a
trailing `*` means "starts with". Change a pin only with the director's signature and a line in the history below.

```toolchain-pins
ue_version            = 5.8.4
ue_changelist         = 58902052
ue_install_dir        = D:\Epic Games\UE_5.8
ue_auto_update        = off
msvc_toolset          = 14.44.35207    # the MSVC FOLDER name in parentheses on UBT's line "Using Visual Studio 14.44.35230 toolchain (...\MSVC\14.44.35207)", not the 14.44.35230 before it
visual_studio         = 17.14.*
windows_sdk           = 10.0.*
gpu_driver            = *
```

(`gpu_driver = *` records the value without judging it; the helper's report fills it in, and the nightly round of
technology-production P13 is where a driver change shows up first.)

### Owner's PC (where the engine runs)

| Tool | Pin | Evidence | Note |
|---|---|---|---|
| Unreal Engine | **5.8.4**, changelist 58902052 (compatible 55116800), `++UE5+Release-5.8`, launcher build | PC REPORT §2 (round 1) | frozen until version 1; no source build (technology-production §7) |
| Engine folder | `D:\Epic Games\UE_5.8` | PC REPORT §2 | `Derle.bat`, `Oyna.bat`, `Paketle.bat` find it through the launcher's list |
| Visual Studio | **2022 17.14.45**, MSVC **14.44.35207** | HANDOFF §2 | VS 2026 (18.12.1, MSVC 14.52) is installed beside it; UE 5.8 must keep picking 14.44 (check `UnrealBuildTool` log line "Using Visual Studio 2022 14.44…") |
| Windows SDK | not recorded | — | the helper reports it in `m0a_archive_pc_round.md` §1 |
| GPU / driver | RTX 3090; driver not recorded | HANDOFF §2 | reported each round from now on |
| Renderer | DX12, SM6 (and SM5), software Lumen, VSM, TSR | `Sunturn/Config/DefaultEngine.ini` | pinned in config, not by the launcher |
| Blender on the PC (render farm) | must equal the Linux bpy below (5.3.x) | `pc_render_farm.md` | the farm brief installs bpy into a venv; same minor version or renders differ |

### Linux machine (where the core, the gate and the pipeline run)

| Tool | Version seen 2026-11-27 | Pin rule |
|---|---|---|
| Ubuntu | 24.04 | CI runs on `ubuntu-24.04` |
| g++ | 13.3.0 | major 13 |
| clang++ | 18.1.3 (+ libc++-18, libclang-rt-18 for the sixth configuration) | major 18 |
| Python (pipeline venv `/opt/sunturn/venv`) | 3.13.18 | 3.13 |
| bpy (Blender as a module, Cycles CPU) | **5.3.0** | 5.3.x — a new Blender minor changes renders; upgrade only as a package |
| numpy / scipy / pillow / soundfile | 2.5.5 / 1.18.1 / 13.0.0 / 0.14.0 | exact |
| jsonschema / fonttools | 4.26.0 / 4.69.1 | exact |
| Node | 22.23.5 | major 22 |
| ffmpeg | 6.1.1 | major 6 (loudness measures in `pipeline/audio/qa.py`) |

**Gap (recommendation for the pipeline owner, not changed here):** `pipeline/setup_env.sh` installs
`bpy numpy pillow scipy soundfile fonttools brotli jsonschema` **without versions**, so a fresh container can get a
newer bpy and render differently. Pin them in that script (`bpy==5.3.0 numpy==2.5.5 …`) or with a
`requirements.txt`; this package may not edit the script.

### Outside generators (model ids that made shipped or candidate content)

| Service | Model / version ids seen | Where recorded |
|---|---|---|
| Tripo (3D) | text-to-model `v3.1-20260211`, family `hd`; rig `v3.0-20260909`; exports "default" | `pipeline/_explore/*/manifest.json` (every call) |
| ElevenLabs music | `music_v2_5` (fallback `music_v2` never used), format `pcm_44100` | `Sunturn/SourceAssets/audio/audio_manifest.json` (`generator`) |
| ElevenLabs sound effects | `eleven_text_to_sound_v2`, format `wav_44100` | same |
| Fonts | Google Fonts repository files (OFL 1.1), instanced/subset with fontTools | `Content/Sunturn/Data/fonts/FONTS.txt`, `pipeline/ui/fonts/FONTS.txt` |

A generator's model id is part of an asset's provenance: a re-generation with a new model id is a new asset (new
row in `docs/legal/GENERATIONS.md`), never a silent replacement.

## Upgrade rule

1. No upgrade of the engine, MSVC, Blender/bpy or a generator model mid-production unless a crash fix needs it.
2. An upgrade is a package with: the reason, the PC round that tests it on a copy (nightly replay digest equal to
   Linux, packaged smoke test), the rollback (the old installer kept; the launcher keeps old engine versions side
   by side), and the director's signature.
3. The pin block above changes in the same commit as the upgrade; the gate's `toolchain` step then compares the
   helper's next report with the new pin.

## History

| Date | Change | Who |
|---|---|---|
| 2026-11-27 | First manifest; owner's card; pin block read by `tools/version.py toolchain-check` | m0-ship-proof |
