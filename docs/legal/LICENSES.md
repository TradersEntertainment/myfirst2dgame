# Lisans defteri / Licence ledger

*QUALITY_BAR §10 T-4, technology-production P02, AD-27/AD-32. Written 2026-11-27 (night) by the technical
director (package m0-ship-proof). Not legal advice: it records what each provider's own terms say, where they
were read, and what this project must do. Every row is backed by a dated copy in `docs/legal/terms/` or says
plainly that the terms could not be read.*

## Türkçe özet (sahip için)

- **Müzik (11 parça, ElevenLabs Music):** Şartlar "Studio Game"i Enterprise Music dışındaki tüm planlarda hariç
  tutuyor; ama **"Indie Game" bu tanımın dışında**: toplam geliri 500.000 $'ın altında kalan ve geliştiricisinin
  oyun geliri yılda 1.000.000 $'ın altında olan bir oyun. Yani **ücretli bir bireysel planla yapılan müzik bu
  oyunda kullanılabilir** — koşullar `MUSIC_VERDICT.md`'de. Kayıtlar parçaların **Pro** planla yapıldığını
  gösteriyor (kesin değil; sizin bir cümlelik onayınız gerekiyor). **Ama bu 11 parça yine de oyuna girmiyor:**
  hepsi eski "dünya yolculuğu" bölümleri ve kalite çıtasının reddettiği "sevimli / müzik kutusu / masal" sesleri
  için yazılmış. Yerlerine yenileri yapılacak (ses paketi Q10).
- **Ses efektleri (ElevenLabs):** Ücretli planda ticari kullanım serbest; tek koşul sesleri **tek başına dosya
  olarak** dağıtmamak (oyun paketinin içinde olmaları sorun değil).
- **3B modeller (Tripo):** Yardım sayfalarına göre ücretli planda ticari kullanım serbest. **Asıl hizmet şartları
  sayfası buradan açılamadı** (erişim engeli); PC'deki yardımcı tarayıcıdan kaydedecek.
- **Unreal Engine:** Ömür boyu gelir 1 milyon $'ı geçene kadar telif yok; satıştan önce Epic'e "Notice of
  Distribution" (dağıtım bildirimi) verilmeli. **EULA sayfası buradan açılamadı**; yardımcı kaydedecek.
- **Yazı tipleri:** Hepsi SIL Open Font License 1.1 — oyuna gömülebilir, lisans metni yanında durmalı (duruyor).
- **Mağaza:** Steam, oyunda kullanılan yapay zekâ içeriğini soruyor. Dürüst metin taslağı `AI_DISCLOSURE.md`'de.

## The table (one line per source whose output ships or may ship)

| Source | What of ours comes from it | Terms read (date, where) | What they say for us | Plan in force | Attribution | Verdict |
|---|---|---|---|---|---|---|
| **ElevenLabs Music** (`music_v2_5`) | 11 music pieces, `Sunturn/SourceAssets/audio/music/`, generated 2026-11-27 | Music Terms, last updated 09 Oct 2026, read 2026-11-27 — `terms/2026-11-27_elevenlabs_music_terms.txt` | Studio Games excluded on Free…Enterprise Music Lite; **Indie Game** (< $500k game revenue, < $1M entity game revenue/yr, net) is not a Studio Game; 60 days to upgrade if the game stops qualifying; Pro and below "individual use only"; output keeps the plan it was made under (§1.5) | **Pro, inferred** (see `MUSIC_VERDICT.md` §2); owner to confirm | none on paid plans (Free: "Created in collaboration with ElevenLabs") | legally usable under the Indie Game clause **if** Pro is confirmed; **not shipped anyway** — content retired (§3 of the verdict) |
| **ElevenLabs sound effects** (`eleven_text_to_sound_v2`) | 23 ambience, 11 positional loops, 65 sfx ids (89 files) = 123 files in `Sunturn/SourceAssets/audio/` | Terms of Use, last updated 09 Oct 2026, §1(c), §4(a)(c) — `terms/2026-11-27_elevenlabs_terms_of_use_excerpt.txt`; ElevenCreative Terms Exhibit 4 (Sound Effects), 09 Oct 2026 — `terms/2026-11-27_elevenlabs_creative_terms_sound_effects_excerpt.txt` | Paid users may use output commercially; "you retain all rights in and to your Output"; SFX may go into **games** "only in respect of Output combined with other material", never "as isolated audio files or samples" or a sound library | Pro, inferred (same account, same night) | none | **usable** in a cooked build (sounds live inside the pak, combined with the game). Never ship `SourceAssets/audio/` loose; never publish a soundtrack/SFX pack of them |
| **Synthesised audio** (our code, `pipeline/audio/synth/`) | 98 tuned + 7 UI sounds | — | our own work | — | none | **usable** |
| **Tripo** (text-to-model `v3.1-20260211` HD, rig `v3.0-20260909`) | 7 ingested meshes in `Sunturn/SourceAssets/meshes/` (`chr_lale`, `chr_lale_bag`, `chr_neighbour`, `cmn_street_cat_loaf`, `cmn_tortoise`, `sat_shop_clock`, `sat_workshop_door`); 80 calls of exploration (`GENERATIONS.md`) | **Could not read**: `https://www.tripo3d.ai/terms` and the two help pages return HTTP 403 to this machine (curl and the fetch tool, 2026-11-27). Second-hand: technology-production §9 read the help pages ("Can I use the model for commercial purposes?", "How to use Tripo models commercially") on 2026-11-27: paid-plan outputs may be used commercially | paid plan: commercial use allowed (help pages, second-hand); free-plan terms, training licence, and the MCP route **unverified** | owner: paid **annual** plan (HANDOFF §2d); which tier unrecorded | unknown until read | **provisionally usable**; the PC helper saves the binding Terms as PDF (`m0a_archive_pc_round.md` §2) and the director re-reads before any public build |
| **Unreal Engine 5.8.4** (Epic EULA) | the engine, packaged into every build | **Could not read**: `https://www.unrealengine.com/en-US/eula/unreal` returns HTTP 403 here (2026-11-27). Second-hand: technology-production A26 | 5 % royalty on lifetime gross revenue above $1M per product; the $1M exclusion requires a **Notice of Distribution**; Epic Games Store sales royalty-free; attribution / "Powered by Unreal" rules **unverified** | standard (launcher) EULA | to verify | **usable**; read the EULA (PC helper saves it) and file the Notice of Distribution before any sale (owner's hands, technology-production §6) |
| **Fonts in the build today** — Cormorant Garamond (`title.ttf`), Nunito (`ui.ttf`), Patrick Hand (`hand.ttf`) | `Sunturn/Content/Sunturn/Data/fonts/` (staged loose) | SIL OFL 1.1, official text read 2026-11-27 — `terms/2026-11-27_sil_ofl_1.1.txt`; each font's own OFL file beside it | embedding and bundling allowed; licence + copyright notice must travel with the font; no Reserved Font Name used by the subset copies (FONTS.txt) | — | the OFL file beside each TTF (present) | **usable** (Nunito and Patrick Hand are retired on tone grounds by ART_DIRECTION §10 / AD-29, not on legal ones) |
| **Fonts proposed** — EB Garamond, Caveat, Cedarville Cursive | `pipeline/ui/fonts/` (previews only, not shipped yet) | same OFL 1.1; OFL files present | same | — | same | **usable** when adopted (copy the OFL file with each TTF) |
| **Steam store** (no page yet) | the AI-content disclosure | Steamworks "Content Survey", section 3, read 2026-11-27 — `terms/2026-11-27_steam_content_survey_ai_excerpt.txt` | pre-generated AI content that ships and is consumed by players must be described; reviewed like any content | — | — | draft text in `AI_DISCLOSURE.md` |
| **Code libraries** | none: the core is the C++ standard library; the shell uses only engine modules (`Sunturn.Build.cs`); no Python or JS ships | grep of `Sunturn/Source` for licence headers: none (2026-11-27) | — | — | — | nothing to list; re-check when a library is added |
| **Hand-made / code-generated content** (Blender scripts in `pipeline/assets/`, the core, data) | every other mesh, all data | — | our own work | — | — | **usable** |

## Shipped file families → source (the ledger rows; the gate will check them once P02's script exists)

| Pattern | Source | Ships? |
|---|---|---|
| `SourceAssets/audio/music/mus_*.ogg` (11) | ElevenLabs Music, `music_v2_5`, 2026-11-27 | **no** (retired; excluded from any build that leaves the owner's PC — see verdict §5) |
| `SourceAssets/audio/{ambience,loops,sfx}/*` (123 files) | ElevenLabs SFX, `eleven_text_to_sound_v2`, 2026-11-27 | cooked into the pak only |
| `SourceAssets/audio/{tuned,ui}/*` (105) | synthesised in code | cooked |
| `SourceAssets/meshes/*/<id>.glb` with `generator` = `pipeline/assets/*/ingest/<id>.json` (7) | Tripo HD base → our Blender ingest (decimate, re-texture, rig transfer) | cooked |
| `SourceAssets/meshes/*/<id>.glb` with `generator` = a `.py` (56) | our Blender code | cooked |
| `Content/Sunturn/Data/fonts/*.ttf` (3) | Google Fonts repository, OFL 1.1, subset | loose, with `OFL_*.txt` |
| `Content/Sunturn/Data/**` (JSON, text) | our data | loose |

## What this ledger does not yet do (and who does it)

- `LEDGER.csv` + `tools/legal/third_party.py` + the gate check "every file under `SourceAssets/` and `fonts/`
  matches one row" (technology-production P02 deliverables) are **not built in this package** (its write list does
  not include `tools/legal/`); the table above is the hand-made seed. Owner of the follow-up: the next legal pass
  (rank 100 `shipping-words-and-credits`, or a small P02 remainder package).
- The Tripo Terms and the Unreal EULA must be saved from a browser on the owner's PC (`m0a_archive_pc_round.md` §2) and
  re-read by the director; until then those two rows are second-hand.
- The owner's two answers (ElevenLabs plan and since when; Tripo plan tier) go in the "Plan in force" column.
