# Büyük dosyalar politikası / Large-file (LFS) policy

*technology-production P03 (policy half), AD-32. Written 2026-11-27 (night) by the technical director (m0-ship-proof).
**Policy only:** this package changes no `.gitattributes`, `.gitignore` or history. The migration is package
`lfs-hygiene` (GAP_PLAN rank 97) and needs the director's go.*

## Türkçe özet

Depo büyüyor: `.git` bu gece **732 MB** (öğleden sonra 655 MB idi). İzlenen 2.289 dosyanın 1.336'sı ikili
(model, ses, resim); en büyük pay `pipeline/_explore/` (**320 MB**, çoğu Tripo denemeleri) ve
`Sunturn/SourceAssets/` (**158 MB**). GitHub 50 MB'ta uyarır, 100 MB'ta dosyayı reddeder; şimdilik en büyük dosya
8,4 MB, sorun yok. Ama yüzlerce model gelince klonlama ve GitHub Desktop yavaşlar. Kural: **bir tarihten sonra yeni
ikili dosyalar Git LFS ile girer, eski geçmiş yeniden yazılmaz.** Bunun için yönetmenin "başla" demesi gerekiyor.

## 1. Measured tonight (2026-11-27 23:40 UTC)

| Figure | Value | How |
|---|---|---|
| `.git` on disk | 732 MB (582 MiB loose objects + 147 MiB pack) | `du -sh .git`, `git count-objects -vH` |
| tracked files | 2,289, of which 1,336 binary (`glb fbx wav ogg png jpg exr webp blend ttf`) | `git ls-files` |
| tracked bytes in the working tree | 620 MB | `git ls-files -z \| xargs -0 du -cb` |
| largest tracked file | 8.35 MB (`pipeline/_explore/lale_round1/lale_r1_f/rigged.glb`); 6 files over 8 MB | same |
| by folder | `pipeline/_explore` 319.5 MB · `Sunturn/SourceAssets` 157.7 MB · `previews/character` 42.3 MB · `previews/_explore` 34.9 MB · `previews/ui` 17.8 MB · `docs/handoff` 13.8 MB | same |
| LFS | none (`.gitattributes` holds only `*.bat text eol=crlf`) | file |
| GitHub LFS quota of the owner's account | **not checked** (needs `gh api` with the owner's token; P03 deliverable) | — |

## 2. The rule (to take effect from a dated commit the director chooses)

1. **LFS types** (new files only): `*.glb *.fbx *.wav *.ogg *.exr *.blend *.npy *.ttf *.otf` everywhere, and
   `*.png *.jpg *.jpeg *.webp` under `Sunturn/SourceAssets/`, `pipeline/_explore/`, `previews/**/raw/`. Small preview JPEGs in
   `previews/` and `docs/` (≤ 500 kB) stay plain git, so a reviewer sees them on GitHub without LFS.
2. **Never committed:** `Sunturn/Content/Sunturn/Gen/` (engine imports), `Binaries/ Intermediate/ Saved/ DerivedDataCache/`,
   `Builds/` and `Sunturn/Saved/Builds/` (packaged zips), `pipeline/_explore/**/_big/` (until archived), `.render-venv`,
   crash dumps, engine sample content, any `/tmp` render folder.
3. **Per-file ceiling:** 8 MB without a director's note in the commit message; 50 MB never (GitHub warns at 50 MB and blocks
   at 100 MB).
4. **Exploration is not a store.** When an exploration is decided, its report stays, its chosen pictures stay (small JPEG),
   and its binaries move to the archive (`docs/legal/GENERATIONS.md` §5: owner's drive + private release) **before** they
   are removed from the working tree in a normal commit. History keeps the old blobs; nobody rewrites history.
5. **Audio:** long bell tails in `SourceAssets/audio/tuned/` (63 MB of stereo WAV) are re-rendered as mono OGG by the audio
   package (HANDOFF §3; ≈ 63 → 8 MB).
6. **The archive comes first:** nothing listed in `docs/legal/GENERATIONS.md` is pruned until that file names two durable
   copies of it.

## 3. Drafts for the director to commit (not applied here)

`.gitattributes` additions (keep the existing `*.bat text eol=crlf` line first):

```
*.glb    filter=lfs diff=lfs merge=lfs -text
*.fbx    filter=lfs diff=lfs merge=lfs -text
*.wav    filter=lfs diff=lfs merge=lfs -text
*.ogg    filter=lfs diff=lfs merge=lfs -text
*.exr    filter=lfs diff=lfs merge=lfs -text
*.blend  filter=lfs diff=lfs merge=lfs -text
*.npy    filter=lfs diff=lfs merge=lfs -text
*.ttf    filter=lfs diff=lfs merge=lfs -text
*.otf    filter=lfs diff=lfs merge=lfs -text
Sunturn/SourceAssets/**/*.png  filter=lfs diff=lfs merge=lfs -text
Sunturn/SourceAssets/**/*.jpg  filter=lfs diff=lfs merge=lfs -text
pipeline/_explore/**/*.png     filter=lfs diff=lfs merge=lfs -text
pipeline/_explore/**/*.jpg     filter=lfs diff=lfs merge=lfs -text
pipeline/_explore/**/*.webp    filter=lfs diff=lfs merge=lfs -text
```

`.gitignore` additions:

```
# packaged builds (Paketle.bat writes Sunturn/Saved/Builds/, already ignored through Sunturn/Saved/)
Builds/
# written by tools/version.py before every cook (Paketle.bat)
Sunturn/Content/Sunturn/Data/version.json
# generator downloads over 8 MB, until archived (docs/legal/GENERATIONS.md)
pipeline/_explore/**/_big/
```

**Before the M0 packaging round — independent of the LFS migration, the director does this now (2026-11-28 review).**
`version.json` is **already tracked** (another session's snapshot committed it as `0.1.0+4fe3a85.dirty`); a `.gitignore` line
alone leaves a tracked file tracked, and `Paketle.bat` rewrites it on the PC, so GitHub Desktop would show a local change and
refuse or conflict on the next pull. Untrack it in the same commit as its ignore line (two state-changing git commands;
agents do not run them):

```
git rm --cached Sunturn/Content/Sunturn/Data/version.json
printf '%s\n' '# written by tools/version.py before every cook (Paketle.bat)' 'Sunturn/Content/Sunturn/Data/version.json' >> .gitignore
git add .gitignore && git commit -m "Untrack the generated version.json (written by Paketle.bat on the PC)"
```

After that, the file stays on disk and nothing reads a committed copy: the shell does not read it yet (M1), the gate's
`tree_complete.py` already skips it, and `tools/version.py` ignores it when deciding `.dirty`. The `.gitignore` block above then
loses its `version.json` lines.

**Caution for the migration package:** `.ttf` files are read at runtime from `Content/Sunturn/Data/fonts/` (staged loose).
With LFS, a clone without LFS gets pointer files and the HUD silently loses its fonts; the helper must confirm GitHub Desktop
fetched real files (size > 1 kB) before building. The CI workflow must check out with `lfs: true`.

## 4. Checks

- `tools/ci/tree_complete.py` (gate step `tree`) already refuses a needed file that is not committed; it will also flag a font
  that is an LFS pointer once a size check is added (follow-up in `lfs-hygiene`).
- After the migration: `git lfs ls-files` lists the new types; a fresh GitHub Desktop clone on the PC is timed before and
  after (P03 done-means).
