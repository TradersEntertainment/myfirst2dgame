# Müzik kararı / The music verdict (ElevenLabs Music, 11 pieces)

*QUALITY_BAR §10 T-4 ("the ElevenLabs music licence verdict written before any public build"); technology-production
P02, A23. Written 2026-11-27 (night) by the technical director. To be signed by the director. Not legal advice.*

## Karar (Türkçe, önce)

**Bu 11 parça hiçbir dışarıya giden sürüme girmez; yerlerine yenileri yapılır.** Sebep hukuki değil, içerik:
hepsi eski dünya yolculuğu bölümleri (Kapadokya, Nil, Prag, Japonya, Kuzey) ve kalite çıtasının açıkça reddettiği
"müzik kutusu, cam ışıltısı, sevimli, masal kitabı" sesleri için yazıldı (QUALITY_BAR §0b).

**Hukuki durum (yeni ElevenLabs müziği için de geçerli):** Parçalar kayıtlara göre **Pro** planla, 27 Kasım 2026'da
yapıldı (kesinleşmesi için sizin onayınız gerekiyor). Pro planda şartlar "Studio Game"i hariç tutuyor; ama
**"Indie Game" Studio Game sayılmıyor**. Oyun indie sayıldığı sürece — oyunun toplam net geliri 500.000 $'ın,
sizin (ya da şirketinizin) bir yıldaki tüm oyun geliri 1.000.000 $'ın altında kaldığı sürece — Pro planla yapılan
müzik bu oyunda **kullanılabilir**. Sınır aşılırsa 60 gün içinde Enterprise Music planına geçmek ya da müziği yeni
kopyalardan çıkarmak gerekir. Pro "yalnızca bireysel kullanım" planıdır: bir şirket kurarsanız, şirket olarak
uygun planı (Scale / Business) almanız gerekir.

**Sizden tek soru (2 dakika):** aşağıdaki kart (§6).

## 1. What the terms say (read 2026-11-27, Music Terms "last updated 09 October 2026")

Dated copy: `docs/legal/terms/2026-11-27_elevenlabs_music_terms.txt` (from `https://elevenlabs.io/music-terms`;
the URL `…/eleven-music-model-specific-terms` serves identical text).

- **§4.8(j) Studio Game**: "a video game or other interactive or playable experience made available to the public
  … and commercialized by sale, advertising, or any other form of monetization, **but does not include an Indie
  Game**".
- **§4.8(c) Indie Game**: "a game that, together with all of its versions, editions, and downloadable content, has
  generated revenue of less than $500,000 since its first commercial release, and that is developed or published by
  an entity whose revenue from all games was less than $1,000,000 in its most recently completed financial year, in
  each case measured net of platform, storefront, and distribution fees and of refunds and chargebacks, and including
  revenue of that entity's affiliates and revenue from all forms of monetization".
- **§4.7 Indie Games**: the developer determines and monitors qualification; "If a game ceases to qualify as an Indie
  Game, you have 60 days from that date to obtain a plan that permits use of Output in a Studio Game, after which you
  must stop using Output in that game, except that Output embodied in copies of the game distributed before the end
  of that period may continue to be used and distributed in those copies."
- **Exhibit A, Media Rights**: Free, Starter, Creator, Pro, Scale, Business, Enterprise Music Lite: "All online and
  offline commercial use permitted, except film, TV, radio, and Studio Games"; Enterprise Music: "All online and
  offline commercial use permitted".
- **Exhibit A, eligibility**: Free…Pro "For Individual Use Only"; Scale < 10 employees; Business < 50.
- **Exhibit A, downloads**: Free "Not permitted"; lossless ("High-Quality Downloads (lossless WAV …)") only Pro and
  above. **Attribution**: required on Free only. **Concurrency**: Free 0, Starter/Creator/Pro 2, Scale/Business/EML 5.
- **§1.5**: after a downgrade or cancellation, "Output remains subject to the plan in effect when that Output was
  created".
- **§2.1** prohibits prompts naming artists, songs, labels. The eleven prompts (`pipeline/audio/sounds.json`) name
  instruments, keys, tempos and places only — checked 2026-11-27.
- General Terms of Use §1(c) (09 Oct 2026): Free users non-commercial only; paid users may use the services
  commercially; §4(c) "you retain all rights in and to your Output".

**Reading:** the "Studio Game" exclusion is the risk the audit named, but the definition itself carves out Indie
Games, and nothing limits Indie Game use to a particular plan. On any **paid** individual plan, music output may go into
this game while it qualifies as an Indie Game. The page does not say so in one sentence; it is an inference from the
two definitions, which a reviewer should check against the text above.

## 2. Which plan made the eleven pieces (evidence, not the owner's word yet)

| Evidence | Points to |
|---|---|
| Every music file was requested and returned as `pcm_44100` (lossless; `audio_manifest.json` → `generator.format`) | Pro or above (lossless downloads are "No" on Free, Starter, Creator) |
| The account allowed exactly **2** concurrent requests (`audio__audio_elevenlabs.md`: "The account allows only 2 concurrent requests"; `generate.py:565` "the pro tier allows 2 concurrent requests") | Starter, Creator or Pro (Scale and above allow 5) |
| The account's `character_count` went 382,720 → 412,326 in the billing period (report) | above Creator's monthly allowance; consistent with Pro |
| Date: the files entered git in `d5a1521`/`ac9980c`, 2026-11-27 12:34–13:01 UTC | generated 2026-11-27, under the terms dated 09 Oct 2026 |

**Inference: Pro, on 2026-11-27.** The subscription endpoint would say it directly, but the environment's ElevenLabs key
still answers 401 (header saved as `Authorization`, the API wants `xi-api-key`; HANDOFF §5) — checked 2026-11-27 with
`GET /v1/user/subscription`, no credits spent. The owner's answer replaces this inference.

## 3. Why the eleven do not ship even though they could

| Piece | Written for | Refused by |
|---|---|---|
| `mus_kap_theme`, `mus_nil_theme`, `mus_prg_theme`, `mus_jpn_theme`, `mus_kzy_theme` | the retired world-journey chapters | QUALITY_BAR §0 item 5 ("nothing of the retired world journey"); the Nil prompt asks for "hijaz-tinged" colour (§0b "Hicaz-as-East") |
| `mus_cmn_menu`, `mus_cmn_postcard`, `mus_cmn_arrival` | "travel journal", "picture book", "postcard" | §0b children's/"cozy" signals: "music box", "cosy", "playful" |
| `mus_cmn_light_caught` | a "magical swell of wonder" with "glass harmonica", "celesta and small high bells shimmer" | §0b "kalimba / music box / glass-sparkle", "celebratory stings, sparkle on success" |
| `mus_pro_theme`, `mus_fin_theme` | the old prologue and finale ("like a child humming", "festival bunting") | DIRECTION_V2 / STORY_V3 tone; the finale's "hand claps" and bloom tell the player what to feel (§0b "music that tells the player what to feel") |

Also: nobody has listened to them (HANDOFF §3). The audio package Q10 owns the new direction and the theme.

## 4. Recommendation

1. **The eleven pieces: "do not ship; replace."** Keep them in the repository as reference until Q10 retires them; they are
   already listed in `GENERATIONS.md`.
2. **Future ElevenLabs music: "usable under the Indie Game clause on a paid individual plan (Pro), with these conditions":**
   - (a) the owner publishes as an individual, or the publishing entity is on a plan whose eligibility fits it
     (Scale < 10 employees, Business < 50) — Pro is "individual use only";
   - (b) a revenue watch: the director writes the game's net revenue and the entity's yearly game revenue into
     `docs/legal/LICENSES.md` every quarter after launch; at $400,000 game revenue the upgrade to Enterprise Music is
     priced and decided (the 60-day clock starts the day the $500,000 line is crossed);
   - (c) each generation's plan and date are recorded in `GENERATIONS.md` (§1.5 ties output to the plan of its day);
   - (d) no prompt names an artist, song, label or publisher (§2.1);
   - (e) music files never ship loose or as a soundtrack album: a soundtrack release is "Music Streaming
     Distribution" (permitted on Creator and above) and must be checked again before it happens.
3. **Default until the owner answers: (b) "not usable" for any public build** (technology-production P02). The owner's own
   test zips are not public builds and are not "commercialized"; they may contain the music for now.
4. A **composer** remains the safest route for the theme and score (no plan, no revenue watch, no AI disclosure line
   for music). That is Q10's decision (money is the owner's).

## 5. What the maquette zip contains

`DefaultGame.ini` always cooks `/Game/Sunturn/Gen`, which on the owner's PC holds all 239 imported sounds, music included.
The M0 dry-run zip therefore **contains the eleven pieces**. That is acceptable only because the zip stays with the owner.
**Before any zip goes to a friend** (AD-61, M3), the music must be out of the cook: either Q10's retirement removes
them from `audio_manifest.json` (so the setup does not import them), or a cook exclusion is added. `m0_pc_round.md` §9
says so; `docs/RISKS.md` R-03 tracks it.

## 6. The owner's question (for `docs/handoff/KARAR_KARTI.md`, 2 minutes)

> **ElevenLabs — hangi plan?** ElevenLabs hesabınıza girip **Ayarlar → Abonelik** (Subscription) sayfasına bakın ve
> bize iki şey yazın: **planın adı** (Free / Starter / Creator / **Pro** / Scale / Business) ve **o plana ne zaman
> geçtiğiniz** (yaklaşık tarih yeter). Kayıtlarımız "Pro" diyor; doğruysa sadece "Pro, şu tarihten beri" yazmanız yeter.
> Ayrıca: oyunu bir **şirket** adına mı yayınlamayı düşünüyorsunuz, yoksa kendi adınıza mı?
> **Cevap gelmezse varsayılan:** Pro kabul edilir, bu 11 parça zaten kullanılmayacağı için hiçbir şey değişmez; yeni
> müzik yapılmadan önce soru tekrar sorulur.

*English: open ElevenLabs → Settings → Subscription; tell us the plan name and since when; and whether you will publish
as a company or as yourself. Default if unanswered: Pro is assumed; nothing changes for these eleven (they are retired);
the question is asked again before any new music is generated.*

Signed: the creative director (the director's session)   Date: 2026-11-28 — the eleven existing pieces are not shipped and leave the cook before any build goes to another person (DIRECTOR_NOTES §14.4). Not legal advice.
