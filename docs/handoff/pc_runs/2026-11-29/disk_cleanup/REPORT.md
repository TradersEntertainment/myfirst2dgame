# PC disk cleanup (the owner's request): report, 2026-11-29

**Sahip için (Türkçe):**
1. C: sürücüsünde boş yer **25,1 GB'tan 44,9 GB'a** çıktı (yaklaşık 19,8 GB açıldı).
2. Silinenler kalıcı olarak (Geri Dönüşüm Kutusu'na değil) silindi:
   - 13 eski zip ve 13 eski paket klasörü;
   - senin açtığın eski kopya (`Gundondu_0.1.0_38dff7e`);
   - eski hata ayıklama dosyaları (symbols) ve ekran görüntüleri;
   - bitmiş turların çalışma dosyaları.
3. Kalan tek zip en yenisi: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_ad245f0.zip`. Müzikler ve `Gen/Meshes` yerinde.

**What was approved:** the owner gave his own word in my window, answering a question that listed every item with its
size. He chose **"Brif + symbols + Screenshots"**, which also covers the two items outside the brief, and **"Sil"** for
his own unzipped copy. The director's message alone was not taken as his word. No game or editor was started, no window
was shown and no sound played. Before deleting, I checked that no copy of the game was running.

## Free space on C:

| when | free |
|---|---:|
| before | **25.1 GB** |
| after | **44.9 GB** |

## Deleted (for good)

| what | size |
|---|---:|
| 13 `GONDERME_Gundondu_0.1.0_*.zip` (2f6c336, 38dff7e, 3969c95, 3fa6143, 498f270, 60f899a, 6452296, 6eb2a76, 7888767, 7ac105d, 84379a9, 978e0bf, 98632c1) | 3 706 MB |
| 13 `Saved\Builds\stage_0.1.0_*` folders (the same 13 builds) | 5 323 MB |
| `Saved\Builds\Gundondu_0.1.0_38dff7e` (the Kit2 build, unzipped by the owner at 21:41; deleted on his own "Sil") | 482 MB |
| `Saved\Builds\symbols\0.1.0_*` for the same 13 old builds (outside the brief; on the owner's word) | ≈ 2 300 MB of 2 696 MB |
| `Saved\StagedBuilds` | 487 MB |
| `Saved\Screenshots`, every file (outside the brief; on the owner's word: replay and shot captures, the useful ones already on the branch) | 4 138 MB |
| `.render-scratch`: my closed and reported rounds: `Body`, `fB_a`, `fB_b`, `feel_a`, `feel_b`, `J_B`, `J2_*`, `K`, `K2`, `Kit`, `Kit2`, `L`, `M`, `m0f`, `m0f2`, `N`, `O`, `S`, `S2`, `S2a`, `SCR`, `SCRM`, `SCRN`, `proof`, and the empty `*_out` folders | ≈ 3 595 MB |

## Left, and why

| what | size | why |
|---|---:|---|
| `Saved\Builds\Gundondu_0.1.0_ad245f0.zip` | 365 MB | the newest zip, the owner's |
| `Saved\Builds\stage_0.1.0_ad245f0` and `symbols\0.1.0_ad245f0` | ≈ 680 MB | the newest build's archive folder and symbols |
| `.render-scratch` (what remains) | 315 MB | the other helper's folders (`character`, `tripo-tools`, `board`, `street`), my scripts (`silent*.ps1`, `importBody.ps1`, ...), small logs and pak listings, and the empty `music_out` |
| the eleven `mus_*.uasset` and `Gen/Meshes` (349 files) | | in `Content/Sunturn/Gen`, where they belong (none was parked) |
| `DerivedDataCache`, `Intermediate`, `Binaries`, `Saved\Cooked`, `Content`, `SourceAssets`, `.git`, `.render-venv`, `.render-python`, the engine | | never touched by this brief |

**Outside `C:\Sunturn`:** at the top level of `C:\`, of `%USERPROFILE%\Desktop` and of `%USERPROFILE%\Downloads`, the
only entry whose name contains `Sunturn`, `Gundondu` or `myfirst2dgame` is `C:\Sunturn` itself. There is no other copy
of the game, and nothing outside `C:\Sunturn` was touched.

## Waiting for the owner's word

Nothing.

## From now on

A round that makes a new zip deletes the older zips (and their `stage_` folders) once the new one is proved, instead
of renaming them.
