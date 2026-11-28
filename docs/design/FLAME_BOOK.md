# Alev Kitabı · The Flame Book

*Paket Q02 `flame-book` (GAP_PLAN 2. sıra), brief `docs/handoff/briefs/quality/flame-book.md`. 28 Kasım 2026 gecesi.
Bağlayıcı üst belgeler: `QUALITY_BAR.md` §7 (FX-1…FX-3, FX-8), `MECHANIC.md` R1, R2, R7, §2.2; `ACTION.md` A6, A8.2;
`LALE.md` §5.7, §7; `ART_DIRECTION.md` §5.3, §9; `SAATLI.md` §2.2. Bu kitap onlarla çelişmez; çeliştiği iki yer
§8'de açıkça yazılıdır ve yönetmenin imzasını bekler.*

---

## Sahip için özet (Türkçe)

**Sorun.** Oyunun yıldızı ateş, ama şimdiye kadarki her resimde alev ya patlamış bir leke (KF1'de dedenin feneri),
ya beyaz bir top (motorda Lokum'un mumu, ampul gibi), ya da hiç yok (Lale'nin sırığında alev yoktu). Saatli'de
elektrikli sokak lambaları da var; oyunun kuralı alevle ampulü bir bakışta ayırmaya dayanıyor.

**Bu gece ne yapıldı.**
1. **Her alevin bir yüzü var.** Fitilin çevresinde karanlık bir bölge, dipte küçük mavi bir taban, ortada beyaza
   yakın sıcak bir çekirdek (`#FFE2B0`), dışa ve yukarı doğru turuncu (`#FFB46B`), yumuşak bir uç. Sekiz alev türü
   (Lokum'un mumu, ince mum, sırığın fitili, dedenin feneri, kule yolunun altı kandili, fırının ağzı, kibrit,
   tutmayan çakmak) ve karşı örnek olarak ampul ile belediyenin floresanı tek tek tanımlandı: boy, renk bölgeleri,
   titreme, eğilme, rüzgârda sönmeye yaklaşma, duman, cam, hale, ses.
2. **Alev hiç durmaz ama sakin yanar.** Durgun havada alev neredeyse sabittir: yavaş bir dalgalanma (0.5–3 Hz,
   en çok %8). Hızlı titreme yalnız bir olaydır (rüzgâr, kapı, yanından koşan biri) ve 0.8 saniyede geçer; alev
   %60'ın altına düşmez, kendiliğinden asla sönmez. Taşıyan durunca alev bir kez ileri salınır, 0.6 saniyede durulur.
3. **Her durum değişikliği çizildi**: tutuşma (fitilde mavi boncuk, sonra alev tırmanır), veren alevin
   "çiçeklenmesi" (1 → 0.3 → 1.25 → 1), reddedilen ateş (fitil tükürür, alev yok), kapak (kapak ve ışık 0.22 s'de
   kapanır, yarıktan duman), kısma, üfleme (sert eğilir, kopar, duman kıvrılır), parmakla söndürme (alev 0.18 s'de
   ezilip söner, fitil 1–2 s kızıl kalır, sonra beyaz-gri bir duman ipliği yükselir), kibrit çakma (baş 0.10 s'de
   tutuşur, parlar, durulur). İlk sürümde parmakla söndürme (0.08 s), kapak (0.15 s) ve kibrit (tek karede tam
   parlama) kendi ölçerimle **kesmeydi**. Süreler uzatıldı; on şeridin hepsi 30 kare/s'de yeniden çizilip ölçüldü:
   en büyük tek kare adımı her şeritte değişimin yarısının altında (0.11–0.48; eşik 0.5, benim). Rüzgâr (0.48) ve
   kibrit (0.48) eşiğe yakın: ikisi de doğası gereği hızlı olaylar (§7).
4. **Işık, alevin şekli, cam ve ses tek bir sinyalden** gelir: alev parlayınca uzar, duvar aydınlanır, camın rengi
   güçlenir, sesi yükselir. Işık, alevin eğildiği yana 2–3 cm kayar: gölgeler nefes alır.
5. **Leke neden oluyordu**: üç neden bulundu, en büyüğü bu gece. (a) Blender'daki ışık kaynağının kendisi — 2 cm'lik
   parlak bir küre — KF1 önizlemesinde camın arkasından görünüyordu: alevin yerinde beyaz bir top (Lokum'un önizlemedeki beyaz küpü de buydu; motordaki "ampul" ise ayrı bir hata: alev yerine konmuş parlak bir küre).
   Işık artık camın ve yansımanın içinden görünmüyor; yerinde alevin kendisi var. (b) Ekranın parlama (bloom) ayarı
   altı piksellik alevi kocaman bir lekeye çeviriyordu: yeni "alev-güvenli parlama". (c) Cam her yerinden eşit ve
   fazla parlıyordu (12 nit): artık alevin yanında hafif, uzaklaştıkça sönen bir renk (3.5 nit) (§6).
6. **Motor ekibi ve çekirdek ekibi için tek sözleşme**: `lean`, `height`, `intensity`, `state`, `state_t`
   (§5). Blender'daki kart düzeneği ile motorun malzemesi aynı fonksiyonu aynı adlarla çalıştırır.

**Ne kanıtlandı, ne kanıtlanmadı** §7 ve §9'da. Kısaca: ölçerler (titreme, ışık–şekil bağıntısı, sıçrama) bu
gecenin şeritlerinde koşturuldu; kör tur paketi hazır ama bu oturumda yeni ajan açma aracı yok, turu yönetmen
çalıştıracak. Gerçek motorda hiçbir şey denenmedi; motor kopyası ve yüksek kaliteli son sayfalar için PC brifi
yazıldı.

---

## 1. The anatomy every flame shares (FX-1)

A flame is a thin shell of burning vapour round a dark core of unburnt vapour. What the eye uses to tell it from a
bulb, in order of distance:

| Distance | What reads | Rule |
|---|---|---|
| ≥ 80 px tall (close-up) | the **dark zone** round a black wick; the **blue base**, a thin cup under the luminous body; the **luminous body**, near-white cream at its core (`#FFE2B0`) going to `#FFB46B` and a deeper orange at the rim; the **soft tip** that thins and fades, never a cut point | all four zones present; the outline breathes (edge noise ±10 %), never a clean sprite edge |
| 20–80 px | a teardrop: round bottom, widest at a third of its height, pointed soft top; a warm gradient from core to rim; the black wick under it | height : width ≈ 3 : 1 (candle), 1.3 : 1 (flat oil wick) |
| **≈ 6 px (the game camera)** | an **upright warm sliver**, taller than wide, brighter at its lower middle, orange at its edges; above it nothing (no disc of glare); round it the coloured glass of its hour; on the nearest surface its pool | the flame must not be wider than 4 px nor bloom past 2 px; the glass must be dimmer than the flame body (§6) |
| motion | a slow, irregular drift (0.5–3 Hz, ≤ 8 %), a lean that trails motion and overshoots once | never constant shimmer (`vfx-atmosphere` §4: the cheapest tell there is) |

**The fire is fire** (ART §9.2, MECHANIC R7.2): the flame's own colours never take the band. The glass round it
takes the band. A flame with no glass (a match, the oven) carries no visible hour.

**Never**: a sphere, a disc, a cone of one colour, a hard-edged sprite, a halo larger than 0.6 m (or 0.4 × reach),
a sparkle, a star, a lens flare, a ring, constant flicker, a white flash on any state change (QUALITY_BAR §0b).

### 1.1 Zone values (the card, at intensity 1)

| Zone | Where (normalised height y from base 0 to tip 1; d = distance from the axis / half width) | Colour (linear) | Emission |
|---|---|---|---|
| dark zone | y < 0.36 and d < 0.62, strongest at the wick | `(0.10, 0.12, 0.35)`, 15 % coverage | 2.5 % of core nits |
| blue base | y < 0.30, d > 0.25: a cup under the body, reaching slightly below the wick top | `(0.04, 0.14, 1.0)` | 13 % of core nits, 45 % coverage |
| core | d < 0.55, 0.22 < y < 0.85 | `#FFE2B0` | 100 % (lantern 45 nits) |
| body | the rest of the teardrop | `#FFB46B` | 10–40 % |
| rim and tip | d > 0.75 or y > 0.62 | deep orange `(1.0, 0.26, 0.045)` | falls to ~5 % and fades out (tip fade from y 0.62 to 1.05) |
| mantle (second card, 2 mm behind) | a 18 % wider envelope | deep orange / body | 10 % of core nits, 35 % coverage: the soft edge and the "air" round the flame |
| wick | a black cotton stub, 1–3 mm wide | `#1A1310` | 0.8 nits while burning (the hot tip in the dark zone); 6 nits red when pinched |

## 2. The flames of Saatli, one by one

Sizes are wick-top-to-tip at rest. Pixels at the game camera (117 px/m at 1080p). Light in candela at intensity 1
(`TECH_SPEC` §7 units, as KF1). "Glass nits" is the peak band emission next to the flame (it falls off, §6).

| Type | Where in the game | Size H × width | px at game camera | Core nits | Light | Glass (takes the band) | Idle drift (in-band amplitude) |
|---|---|---|---|---|---|---|---|
| **Lokum'un mumu** · Lokum's candle | the square brass lantern on the tortoise's shell (`cmn_lokum_lantern`) | 40 × 14 mm (asset: 27 mm, **too small**: 3 px) | 4.7 × 1.6 | 42 | 6 cd, shadowed | four panes, peak 2.2 nits, falloff 16 cm, floor 45 % | 2.3 % |
| **Mum** · the taper | in her hand (morning tool); the tin by the door | 34 × 10 mm | 4.0 × 1.2 | 40 | 4 cd | the paper collar (drip guard) 11 cm under the flame: 2.5 nits, falloff 12 cm | 2.5 % |
| **Sırığın fitili** · the pole's wick | the brass cup at the pole's head, under its hinged slotted lid (LALE §7) | 55 × 21 mm (an oil-fed cotton wick: the biggest hand flame) | 6.4 × 2.4 | 46 | 9 cd; a drawing light on her (≈ 1 m, LALE §5.7) | the glass collar under the lid: 4 nits, falloff 5 cm, floor 40 % | 2.3 % |
| **Dedenin feneri** · grandfather's lantern, 18:47 | over the workshop door (KF1), fixed flame (R1.6) | 50 × 17 mm (asset ✔) | 5.9 × 2.0 | 45 | 14 cd, radius 2.25 m | six panes + the soldered one: peak 3.5 nits (was a flat 12), falloff 16 cm, floor 45 %; the pierced cap throws honey dots | 2.3 % |
| **Kule yolunun kandilleri** · the six oil bracket lamps (x 8 … 54) and the door lamps | iron brackets at 2.6 m; kerosene with a flat wick under a glass chimney; the pierced-tin numeral crown throws the numeral on the wall after civil dusk (SAATLI R16.1) | 40 × 24 mm, a broad flat-topped fan | 4.7 × 2.8 | 40 | 6 cd (10 cd washed the wall behind it white and hid the flame at 6 px) | the chimney: 2 nits, falloff 9 cm, floor 35 % | 1.6 % (a chimney steadies a flame) |
| *Sevim'in lambası* · Sevim's lamp (03:00, fixed; Rahmi pinches it) | the trough shelf in the kneading room | as the oil lamp, small (30 mm) | — (interior) | 38 | 6 cd | its chimney, night band | 1.6 % |
| **Fırının ağzı** · the bakery oven through its door | the oven hall; seen through the door's mouth and seams | a wood fire: **one** fire rooted in the ember bed — three broad, overlapping fire sheets (≈ 0.24 m wide each) that break upward into ragged tongues of different heights (up to ≈ 0.2 m); not a count of separate flames | — | 14 (tongues), embers 0.2–9 | 25 cd, deep `#FF8A3D` | **none** — not a flame prop (R1.1): no hour, no motes | 4–7 %, and faster tongues: it must look like a *fire*, not an hour flame |
| **Kibrit** · a match | her pocket (his matches, 5 October, on credit); the cover image | 24 × 10 mm after a 0.35 s flare to 1.9 × | 2.8 | 38 | 2.5 cd | none | 3 % |
| **Çakmak** · the failing plastic lighter | her own, 2004, cheap; fails twice in the cover image | 22 mm, mostly blue, weak when it holds | 2.6 | 20 | 1.5 cd | none | 5 % |
| *Ampul* · the electric bulb (counter-example) | the bakery, a few street lamps | a 6 cm pear of glass under an enamel shade | 7 | 40, **constant** | 15 cd spot, `#FFD1A0` | none | **0 %** — a bulb hums, a flame flickers |
| *Floresan* · the municipal tube (counter-example) | cold tubes on high poles (SAATLI §2.2; two dead since the spring storm) | 0.6 m tube | 70 × 3 | 25, constant | area light, `#E2EEE4` greenish-white | none | 0 % |

**Lokum's flame**: the asset's 27 mm flame is 3 px at the game camera and cannot read as a flame at any exposure;
the book sets it to 40 mm (a 12 mm stearin stub with a thicker wick), which the lantern's glass box holds. The asset
change belongs to the Lokum package (`lokum` brief); this book records the number.

**The pole's flame** (LALE §5.7, ACTION 2.4): leans against the head's velocity up to 60°, stretches 1.0–1.6× with
speed (`height × (1 + 0.6 · min(|v| / 3 m/s, 1))`), drops to a bead on a fast strike and recovers in 0.3 s (a gutter
event with amplitude 1); it never goes out from motion. In the trail carry it is at hip height behind her: at
4.5 m/s the lean saturates at 60° and the card rotates rigidly beyond tan 0.8 (§5.2), so the flame streams back as
a long sliver, not a comet.

**The six oil lamps and the door lamps**: a flat wick makes a broad fan, not a teardrop — the one flame in the town
that is wider than tall; its chimney steadies it (half the candle's drift). **Measured state (not the intent):** at
30 cm from lime wash its flame vanished at 6 px into the wall it lights (§6, §9); the look-dev now holds it 35 cm
off the wall, and whether its flat warm bar then reads as a flame is for the blind round. Their tin crowns project the numeral; this look-dev has not cut
the piercings (§9).

## 3. Behaviour (FX-2): one signal

Everything below is computed per flame per fixed 1/120 s step by `pipeline/previz/flame/flame_model.py`
(`FlameSim`), the reference the core's `st_flame_fx` (FX3) ports. It uses no clock and no global random: a seed per
flame and the step inputs.

**Idle drift.** `n(t) = Σ a_k · g(r_k · t + 17.3 k; seed·7 + k)` with gradient noise `g` (an integer hash —
lowbias32 — on the lattice, quintic fade; the same bits in C++ and HLSL), octaves `(r, a)` = (2.6, 0.50),
(4.4, 0.32), (7.0, 0.18). `intensity = 1 + A · n / 0.30` with A per type (§2: lantern 0.045). Measured on 20 s of
signal, three seeds: peak frequency **0.77–1.35 Hz**, in-band (0.5–3 Hz) amplitude **1.2–2.4 %** for candles,
excursions within **±8 %** (lantern 0.917–1.081). Gradient noise was chosen over value noise because value noise
put the peak at 0.21–0.29 Hz (a breathing, not a flicker).

**Which amplitude the contract means.** The numbers above are the **signal** (`intensity`, what the core emits;
FX-1's "≤ 8 %" is checked on it). What a picture shows is smaller: the wall's displayed flicker is the signal × the
flame's share of the wall's light, compressed by the tone curve. In the idle strip (lantern, 0.25 lux ambient) the
signal's 2.3 % shows as **1.3 % on the wall and 0.4 % on the (clipped) flame** (§7). A displayed ≥ 2 % would need
≈ 3.5 % in-band signal, and this noise's excursions would then pass ± 8 % (the lantern already reaches 0.917–1.081):
the ceiling binds first. So at six pixels the flame-vs-bulb call rests mostly on shape and colour, not flicker;
in motion the drift is visible on the mp4 but quiet. A livelier drift needs a narrower-band noise (more energy in
0.5–3 Hz for the same peak) — the next step of the model, not done tonight.

**One signal.** `height = 1 + 1.25 · (intensity − 1)` (a brighter flame is a taller flame); the light's candela,
the glass's emission (`0.15 + 0.85 · intensity`), and the flame sound's gain all read `intensity`. Nothing has its
own noise except the card's internal waver (a slow travelling bend near the tip, ≤ 10 % of the height, presentation
only).

**Lean.** `lean` is tan of the angle, + toward +X. Target `0.55 · (wind_x − carrier_vx)` (m/s), ± tan 60°, plus
gutter and blow-out pushes; a damped spring ω = 11 rad/s, ζ = 0.42. Measured on a 1 m/s step: **50 % at 0.092 s,
one overshoot of 23 %, settled within 5 % at 0.62 s** (bar: trails within 0.1 s, one overshoot, 0.4–0.8 s).

**The light follows the lean**: the point light sits at the flame's centroid `(0.8 · H · sin θ · height,
0.42 · H · height / √(1 + 0.4 lean²))` above the wick: ±2.4 cm for a 5 cm flame at 60°, ±1.3 cm at the 0.55 lean of
a walking Lokum. Shadows breathe with it.

**Gutter** (a gust, a door, a body passing within 0.6 m faster than 3 m/s): envelope
`e = amp · min(1, 1.32 · smoothstep(0, 0.06 s, t) · exp(−t / 0.22 s))` — a 0.06 s attack (the first version dipped
in one frame and the judge kit's strip showed it as a pop: 78–81 % of the whole change in one frame);
intensity × `1 − 0.40 · e · (0.75 + 0.25 · sin(2π · 10 Hz · t))` (floor **0.60**), height × `1 − 0.45 · e`, lean
pushed by `0.35 · e`. Measured in the signal: minimum **0.67** at 0.09 s, largest 30 fps step 0.15, back to idle
(1.006) at 0.8 s. It always recovers.

**Hit-stop** (ACTION A8.2): the flame's step keeps running while the world's is frozen — the core advances
`st_flame_fx` on the render clock during a freeze (FX3 owns the call). A kept hour (R6.7) does not stop a flame.

## 4. Every state change (FX-3), with its frames

`state` is a `uint8`; `state_t` is seconds since the state was entered. Times at 30 fps (frames) and in core steps
(1/120 s). None is a cut: every change of `intensity` and `height` is a smoothstep or a spring.

| state | value | When | Timeline (s) | Frames @30 | What is drawn | Smoke | Sound hook |
|---|---|---|---|---|---|---|---|
| OUT | 0 | no flame | — | — | wick cold | — | — |
| KINDLE | 1 | struck fresh, or a wick that takes in a meeting | 0–0.10 a blue bead on the wick; 0.10–0.42 the flame climbs (height 0.12 → 1, intensity 0.25 → 1); then BLOOM | 0–3 bead, 3–13 climb | bead: a small blue-violet point; the climbing flame is mostly blue while it is small (height < 0.6 makes it blue) | — | `catch` (taper *fwip*, lamp *fwump*) at 0.10 |
| BURN | 2 | steady | — | — | §1 | — | flame bed gain = intensity |
| BLOOM | 3 | the giver first in every meeting (A6, R2); every kindle ends in it | 1 → 0.3 by 0.12, → 1.25 by 0.40, → 1 by 0.80 (MECHANIC §2.2) | 0–4 dip, 4–12 swell, 12–24 settle | height and intensity follow; the glass takes the band at the swell | — | glass shimmer at the band's pitch at 0.12 |
| REFUSE | 4 | a refused catch (`catch_if`, `light_by`) | 0–0.45: 2–4 sparks spit from the wick, ballistic, each fading in 0.3 s; no flame | 0–14 | orange points, no streak, no star | — | wooden *tock* + spit |
| CAP | 5 | Kapa: the pole's hood closes | hood 0 → closed and light and flame out together in 0.22 s (was 0.12 / 0.15 s: a cut at 30 fps); the wick glows 3 nits to 1.0 s | 0–7 | the lid swings down over the cup | a thread from the slot from 0.12 s, 2.2 s | lid click, a small *pff* |
| SNUFF | 6 | an oil lamp turned down, a lid set on a flame | 0–0.55: the flame shrinks to a blue bead and goes (height → 0.10, intensity → 0) | 0–17 | goes blue as it shrinks | thin, from 0.35 s, 1.6 s | wick-wheel creak |
| BLOWOUT | 7 | the breath out (F, R1.6 cup-and-breathe), a draft that a script allows | 0–0.12 lean hard (+1.6) and stretch to 1.35; 0.12–0.30 the tear: the upper part lifts and fades, the root dies; wick glows 4 nits to 1.1 s | 0–4 lean, 4–9 tear | | a curl from 0.22 s, 2.6 s | breath, then nothing (no *pop*) |
| PINCH | 8 | fingers at a wick (Lale at the cot; Rahmi at Sevim's; the households' `on_wake`) | 0–0.18 pressed flat and out (height → 0.3, intensity → 0; was 0.08 s: a cut at 30 fps — MECHANIC gives no number); wick red 6 nits fading to 1.6 s | 0–5 out, 5–48 glow | | a white-grey thread from 0.30 s, rising 0.3–0.45 m, curling, 3.4 s | a damp *ts* |
| FLARE | 9 | a match struck (from an unlit match) | 0–0.10 the head catches (intensity 0 → ≈ 1.5, height 0.25 → ≈ 1.7; was: full flare in one frame, a cut); 0–0.35 height 1.9 → 1, intensity 1.6 → 1; 2 sparks | 0–3 catch, 3–11 settle | the sulphur flare, then a small steady flame creeping on the stick | a puff, 0.9 s | strike scratch + flare hiss |
| FAIL | 10 | the lighter's flint sparks, no flame | 0–0.25: 3–6 sparks | 0–8 | | — | thumb wheel *tsk* |

**The meeting** (R2, A6): the giver enters BLOOM; the taker enters KINDLE 0.40 s later (the giver's swell starts
the taker's climb), so the taker's bead sits inside the giver's swell. After it, `shared breathing` (A6.2): for 2 s
the two flames' intensities are driven by the giver's idle noise (one seed), so the two pools brighten and dim
together. The core owns which flame is younger; the picture only shows who blooms first.

**The cap on the evening side** (ACTION A6 rev 2 versus LALE §7's table): ACTION says a capped pole is *unlit* and
takes the next flame's hour; LALE's old table says the closed slot "still shows a line of light". ACTION gives the
mechanics, so here a capped pole is out; the slot shows only the dying wick (3 nits to 1.0 s) and the smoke thread.
The glass collar stays dark while capped. **For the director to confirm** (§8).

## 5. The contract: one set of names (for the core and the engine)

### 5.1 `FlameView` (core → shell, per lit flame, per frame) — adopt these names

| Field | Type | Unit / range | Meaning | Read by |
|---|---|---|---|---|
| `id` | u32 | — | the flame prop's id | all |
| `pos` | vec3 | m, scene space | the wick top | card, light, sound |
| `lean` | f32 | tan θ, [−1.73, 1.73] (± 60°), + toward +X | the flame's lean | card material, light offset |
| `height` | f32 | × rest height, [0, 2.2] | the flame's length (idle, bloom, gutter, speed stretch, states) | card material |
| `intensity` | f32 | × rest, [0, 1.6] | **the one signal**: emission, light, glass, sound | card, light, glass, audio |
| `light_offset` | vec2 | m (x, y) above `pos` | the light's place: the flame's centroid, following the lean | light |
| `state` | u8 | 0–10 (§4) | the drawn state | card material, wick, hood, smoke |
| `state_t` | f32 | s since `state` began | the state's clock | card material, wick, smoke |
| `smoke_kind`, `smoke_t` | u8, f32 | the state that emitted smoke; s since emission (negative before it starts) | the smoke request | smoke ribbon / flipbook |
| `seed` | u32 | per flame | the card's waver and spark positions | card material |

Per-type constants (data, not per frame): `H` (m), `R` (half width / H), `core_nits`, `light_cd`, `glass_kind`,
`glass_nits`, `glass_falloff`, `idle_amp`, `kind` (candle / oilwick / flatwick / fire / match / lighter), `wick_r`
— §2's table. They belong in the core's `fx.json` (FX3) with validator rules.

### 5.2 The card material (FX4) — `ST_FlameCard`

Two camera-facing cards per flame, pivot at the wick: **body** and **mantle** (2 mm behind, 18 % wider, 10 % of the
nits, 35 % coverage). Card extent in flame units: x ∈ [−1, 1] · H, y ∈ [−0.25, 2.0] · H. Inputs: `lean`, `height`,
`intensity`, `state`, `state_t`, `seed`, `time_s` (the material's own time, only for the waver) and the type
constants. Output: emission (nits, linear) and coverage. Blending: background × (1 − 0.55 · coverage) + emission
(light only adds). For a lean beyond tan 0.8 the card rotates rigidly about the wick by
`atan(lean) − atan(0.8)` and the shader bends the rest (`x −= lean · h · y²`).

The function is `shade_card()` in `pipeline/previz/flame/flame_model.py`; the same function for the engine is
`pipeline/previz/flame/ST_FlameCard.ush` (HLSL for a Custom node, **written, not compiled**: the PC round compiles
it, §9). Blender uploads `shade_card`'s output as the card's texture every frame, so the look-dev and the engine
share one function, not two lookalikes.

### 5.3 Light, glass, smoke, sound

- **Light**: one point light per flame at `pos + light_offset`, candela = `light_cd × intensity`, colour **at most
  50 % band** over candle warm `#FFB46B` when the flame has glass, **30 % for the cold bands** (blue, night,
  predawn), candle warm without (R7: the glass takes the band, the fire stays fire; 70 % made the blue lamp an
  electric wall light, close-out 2026-11-28); source radius = the flame's own width `2 · R · H` (a point source
  threw the hard cones under and over the lantern that strangers called "a decal"); attenuation radius as the pool (`st_hourlight`). Shadowed for the lantern, Lokum and the
  pole; at most three shadowed flame lights per camera zone (ART 9.2).
- **Glass**: emission = `glass_nits × (0.15 + 0.85 · intensity) × (floor + (1 − floor) · exp(−(d / falloff)²))`
  with d the distance from the shading point to the flame's centroid. Band colour from the flame's hour (R7.2).
  **The glass is lit by its flame; it is not a lamp shade.** It is never brighter than the flame's body.
- **Halo**: ≤ 0.6 m and ≤ 0.4 × reach; a scattering term on the flame's own light in the height fog (engine) or the
  post halo (previz), never a sprite sphere.
- **Smoke**: a ribbon (or flipbook) from `smoke_path(kind, smoke_t, seed, wind)`: rises 0.16 m/s, 0.30–0.45 m long,
  widens from 2.5 mm to 25 mm, curls (gradient noise), opacity 0.55 at the root fading with height and with its
  life; bends with the one wind (FX-7). Grey-white, lit by the scene, never emissive.
- **Sound** (V34; the audio director, `audio.md`): the flame's bed gain in dB = `20 · log10(max(intensity, 0.05)) ·
  0.6`; a gutter plays a flutter grain whose envelope is the gutter `e`; each state's one-shot fires on the step of
  its row in §4. No flame sound is a loop with its own amplitude curve.

## 6. Why the blob, and the display rules

Measured on KF1 (pass 10, `post.py`, `build_kf1.py`): the lantern's flame was a 5 cm lathe at 45 nits (correct), but
1. **the bloom** blooms everything above an exposed 1.0 with kernels of 4, 13 and 38 px at 1080p and intensity 0.35:
   a 45-nit flame at exposure 0.3 is 13.5, so the bloom laid a disc of ~10 px over a 6 px sliver. **Flame-safe
   bloom** (`flame_grade.py`, proposed for the engine's post): threshold 3.0, kernels 1.3 / 4.3 / 13 px, intensity
   0.10. The flame keeps its shape; very bright practicals still glow.
2. **the glass** emitted 12 nits evenly over six panes: at exposure 0.3 a honey pane displays near white, so the
   lantern read as a lit box (a bulb). Glass peak **6 nits** next to the flame, falling with distance (floor 20 %),
   × the flame's intensity. ART §9.2's "8–16 nits" displays near-white at the game exposure; the book asks the director to
   amend it to "peak 2–4 nits, a broad gradient (falloff 9–16 cm), never brighter than the flame body" (§8).
   A tight falloff (5–7 cm, tried first) paints a round glowing spot on the pane in front of the flame: a ball.
3. **the light's own sphere, seen through the glass** — the largest cause, found tonight. A Cycles point light is
   hidden from camera rays but not from rays that pass through a transparent or glossy surface. KF1's lantern
   light has a 2 cm radius (`source_radius` 0.02) and sits behind six panes: the camera sees a 4 cm sphere of
   enormous radiance through the glass, i.e. a white ball where the flame should be (Lokum's lantern the same at
   1 cm). Experiment (Lokum's lantern, four renders): hiding the flame cards leaves the ball; hiding the light from
   transmission and glossy rays removes it and the flame appears. **Rule: a flame's light is never visible through
   its glass or in a reflection** (Blender: `visible_transmission = visible_glossy = False`; the engine's point
   lights have no visible sphere, but its emissive stand-in meshes do: Lokum's "bulb" in the engine is the same
   fault, an emissive sphere). Reflections show the flame card instead.
4. **the halo** was a post glow of 1.2 nits: acceptable (≤ 0.6 m); kept.

Rules for every frame with a flame (each one learnt from a picture tonight):
- the flame's core may clip; its body must not be covered by bloom wider than 2 px at 1080p;
- the flame's light is never seen through its own glass or mirrored in it (light linking in Blender; in the engine
  the glass takes the flame as emission, and no emissive sphere stands in for a flame);
- the glass displays darker than the flame body, as a broad gradient, never a spot;
- **the wall directly behind a flame displays darker than the flame body** (≤ about 0.85 L): a 10 cd oil lamp
  28 cm from lime wash washed the wall white and the flame vanished into it at 6 px; 6 cd at 30 cm still loses
  most of it. The rule as a distance: a lit wall of albedo ρ is brighter than the flame body inside
  `d_min = √(ρ · cd / (π · core_nits))` — for lime wash (ρ 0.8): taper 16 cm, Lokum 19 cm, oil lamp 20 cm, pole
  22 cm, lantern 28 cm (its cap and base shade the wall above and below). Below that a flame throws a round disc
  on the wall (the game-camera sheet's taper at 8 cm and pole at 12 cm did). Brackets hold oil lamps ≥ 35 cm off;
  a taper or the pole rests ≥ 25 cm off; a lantern hangs off its bracket's 0.3–0.4 m arm. **Measured in the
  close-out: d_min in nits is not enough at the game exposure** — the tone curve squeezes a 0.8 L wall and a clipped
  flame together: the pole 25 cm off (d_min 22 cm) displayed its wall at 245 / 255 beside the flame's 255; at 45 cm,
  217 / 255. Use **2 × d_min** for set dressing;
- by day a flame lights almost nothing (ART 9.3): its light × 0.08 in the day look-dev; the band reads from the
  glass alone;
- a close shot exposes for the flame (the look-dev uses 0.06, one fifth of KF1's 0.3); at the game exposure a
  taper or a match seen from 20 cm clips white with its wax and its wall.

## 7. Pictures and meters (this night)

Every picture below was opened and looked at. Development renders: Cycles on 2 CPU threads, nice 10, one at a
time, 16–64 samples; the PC brief (`docs/handoff/briefs/flame_book_pc_finals.md`) re-renders the finals on the GPU.

**Pictures** (`previews/fx/flame/`; all re-rendered in the close-out, 28 November morning)
- `closeup_sheet.jpg` — 26 cells at 450 × 600, close-shot exposure 0.06. Each cell prints its flame height in px,
  measured from the card's own mask (alpha > 0.5); the smallest burning type is the oven at 90 px, the others
  99–134 px; state cells (a kindle's bead, a bloom's dip) are small on purpose and carry their own number. The smoke
  cells carry a small rim light that lights only the smoke (labelled "yan ışık"), as a street lamp would.
  `closeup_sheet_measures.json` has the numbers. **The sheet for the director to sign (row 1: one cell per type).**
- `strips/<name>/` for kindle, meeting, cap, pinch, blow-out, gutter, snuff, refuse, **flare** (60 or 120 frames at
  30 fps) and idle (240 frames, 8 s): `<name>_frames.jpg` (every frame), `<name>.mp4`, the judge kit's strip,
  flicker, pop and **flash** sheets (`*_report.jpg` + `.json`), `<name>_flameview.json` (the FlameView per frame:
  what the core must reproduce), `<name>_measures.json`.
- `sixpx/sixpx_{night,day}_{a,b}.png` — the game camera (KF1 A's lens at 21 m, 117 px/m at 1080p): set a = the
  seven band lanterns + bulb + tube + oil lamp + taper + Lokum; set b = the seven bands on oil lamps + bulb + match +
  pole + Lokum + tube + **the failing lighter + the oven through its mouth**. Every type has a night and a day cell.
  `blind/sheet_*.png` — each lamp cropped at its native pixels (64 × 96; the crop centre now includes the camera's
  perspective), ×5 nearest-neighbour beside 1:1, lettered and shuffled (`blind/KEY_not_for_viewers.json`).
- `kf1/kf1_before_after.jpg` — KF1 A pass 10 | the first flame-book render | the close-out render, same crop;
  `kf1/kf1_game_camera_all_flames.jpg` — KF1 A at 1080p with the lantern, Lokum, a taper in a bottle on the cobbles,
  the pole against the chairs and an oil bracket lamp (a test sheet, not a game frame).

**Meters.** Judge kit `fx flicker` / `fx pop` / `fx flash` / `strip`, plus two of my own for what the kit does not
measure. (1) **FX-3 "none is a cut"**: the share of the whole change made in the single largest frame step (a cut is
≈ 1.0; threshold 0.5, mine) and the frames from 10 % to 90 % of the change. The kit's pop ratio divides by a steady
clip's median step and flags every frame of any state change by construction, so it is not used as the verdict.
(2) **FX-2 shape vs light**: the flame card's own mask (covered area and height, the texture the render used) per
frame against the wall patch's displayed luminance. (The first version correlated the flame region's brightness with
the wall's — light against light, near-tautological; replaced.) For the meeting the shape is the sum of both
tapers' cards.

| Strip | frames @ fps | shape (card area) vs wall light, FX-2 ≥ 0.8 | largest step share flame / wall | 10–90 % frames | flashes / s (≤ 3) | Read by eye |
|---|---|---|---|---|---|---|
| idle (lantern, 8 s) | 240 @ 30 | **0.97** | 0.24 / 0.24 | 28 / 28 | 0 | steady and alive; displayed in-band flicker **0.4 % flame (clipped) / 1.3 % wall** (signal 2.3 %, §3) |
| kindle (taper) | 60 @ 30 | 0.95 | 0.22 / 0.23 | 20 / 19 | 0 | blue bead (8–13), climb, bloom dip (22–25), swell, settle |
| meeting (taper → taper) | 60 @ 30 | 0.95 (both cards) | 0.23 / 0.21 | 35 / 34 | 0 | the giver dips and swells first (12–24); the taker catches at ≈ 0.9 s and blooms; no wax brighter than a flame |
| gutter (lantern) | 60 @ 30 | 0.99 | 0.48 / 0.46 | 1 / 2 | 0 | a press, a flutter, a recovery; **near the threshold** (a gust is fast by nature) |
| snuff (oil lamp) | 60 @ 30 | 0.99 | 0.11 / 0.12 | 8 / 8 | 0 | shrinks to a blue bead and goes; the chimney dims with it |
| cap (pole) | 60 @ 30 | 1.00 | 0.30 / 0.22 | 5 / 4 | 0 | the lid swings shut (13–16) as the light dies over 0.22 s; a faint thread from the slot |
| pinch (taper) | 120 @ 30 | 1.00 | 0.27 / 0.28 | 4 / 4 | 0 | pressed out over 0.18 s, the red wick, then the grey thread rising and curling |
| blow-out (lantern) | 120 @ 30 | 0.95 | 0.34 / 0.27 | 19 / 4 | 0 | the hard lean, the tear, the root dies over ~6 frames; **the smoke curl inside the lantern is still not visible** in the strip (no rim light there) |
| flare (match) | 60 @ 30 | 0.88 | 0.48 / 0.46 | 1 / 1 | 0 | from an unlit match: the head catches over 0.10 s, flares, settles; first version 0.55 / 0.84 (a cut) → attack added; **near the threshold** |
| refuse (oil lamp) | 60 @ 30 | — (no flame) | 0.38 / (wall range 0.0001: no light, the share is noise) | — | 0 | two orange spits from the wick, no flame |

Signal-level numbers (`flame_model.py`, 8 tests in `test_flame_model.py`, all pass after the close-out's changes):
idle peak 0.77–1.35 Hz, in-band 1.2–2.4 % (candles), excursions within ±8 %; oven in-band 4.1 %; lean 50 % at
0.092 s, one overshoot 23 %, settled (5 %) at 0.62 s; gutter minimum 0.67, back to idle at 0.8 s; byte-identical
FlameView dumps for the same seed and events.

**Six pixels (my reading; the blind round decides).** At night every band reads at once from the glass and the wall;
the bulb (a point under a dark shade throwing a cone down) and the tube (a white bar over a flat white wall) read as
electric; the oven reads as a fire in an arched mouth; the oil lamp's flame shows as a small warm point under its
coloured chimney, now 35 cm off the wall. By day the band reads from the glass alone. Weak at six pixels: the taper
and the match are a pale stick with a dot (the stick, not the flame, is the shape); the lighter is a dark box with a
spark; Lokum's lantern is a lavender box with a small flame visible inside only at ×5.

**The blind round is still not run.** No tool in this session starts a fresh agent (the reviewer's session had
none either). Two packets are ready for the director:
- **Round 1, six pixels**: neutral folder `/tmp/v7fff5e/` (the four sheets, re-encoded, numbered 1–4); prompt, key
  and run sheet in `previews/fx/flame/blind/round1/` (`PROMPT.txt`, `key.json`, `RUN.md`; the judge kit's `fx`
  questions: what is in each square and what kind of light, then flame or bulb, then the colour in one word). Pass:
  ≥ 4/5 "flame" for each flame type, ≥ 4/5 "bulb/electric" for bulb and tube, the colour word on the right side of
  each cross-side pair, 0/5 "sparkle", "magic", "fireflies". If the folder is gone: `cd pipeline &&
  /opt/sunturn/venv/bin/python -m judge blind prepare --discipline fx --item ../previews/fx/flame/blind/sheet_night_a.png
  --item ../previews/fx/flame/blind/sheet_day_a.png --item ../previews/fx/flame/blind/sheet_night_b.png --item
  ../previews/fx/flame/blind/sheet_day_b.png --viewers 5 --results ../previews/fx/flame/blind/round1 --seed 11`
  (it writes a new folder name into `key.json` and `PROMPT.txt`).
- **Round 2, close-ups, one question "fire, or a glowing shape?"**: neutral folder `/tmp/q7m3k2/` (one picture,
  15 lettered cells: every burning type, six burning states, bulb and tube as controls); `previews/fx/flame/blind/round2/`
  (`PROMPT.txt`, `KEY_not_for_viewers.json`, `RUN.md`, `sheet_closeups.png`). Regenerate with the command in its
  `RUN.md`.

**KF1 A, before and after** (`kf1/kf1_before_after.jpg`, three panels). Pass 10: the lantern a glowing box, Lokum's
lantern a white cube. First flame-book render: a glazed lantern with honey panes and a small flame — **but KF1's own
hard 2 cm lantern light was still in the scene** (the copy removed lights by exact name, and KF1 names the light
`lantern.001` beside the mesh `lantern`), which is why the hard cones above and below the lantern did not change.
Close-out: KF1's flame lights removed (the log prints which), the flame-book light with a 6 cm source (old smoked
glass scatters: the wall sees the pane, not the flame): the cones are softer and the pool is one light, not two;
Lokum's panes 0.6 nits: a lavender box with the flame visible inside at ×5, still a box at sheet size. The motes are
unchanged (they belong to hour-look-2; strangers called them fireflies).

**Every flame in place** (`kf1/kf1_game_camera_all_flames.jpg`). The blue-band oil lamp's light is now warm-white
(30 % band tint; the chimney carries the blue) and no longer reads as an electric wall light to my eye. Its pool and
the pole's are round: a bare flame 35–45 cm off lime wash lights a round pool by inverse square; that is the light,
not a halo sphere (the previz post halo is drawn only round grandfather's lantern). The pole now stands 45 cm off the
facade (wall beside it 217 / 255 vs 245 / 255 at 25 cm), but its open flame at 9 cd blooms into a small warm ball at
1080p: **the open pole flame is the one most at risk of "a glowing ball" at game size.** The lantern's wall beside its
flame displays 243 / 255 — KF1's composition (14 cd, 30 cm), not changed here; it breaks the wall rule and is logged
for KF1 / hour-look.

## 8. For the director to sign or amend

1. **ART §9.2 glass nits**: "8–16 nits" → "peak 2–4 nits beside the flame, a broad gradient; never brighter than
   the flame body" (§6).
2. **The capped pole is out** (ACTION A6) and its slot shows no band line (LALE §7 table superseded).
3. **Lokum's flame 40 mm** (asset 27 mm).
4. **Flame-safe bloom** for every frame with a flame (KF1 and the engine's post settings).
5. **One picture per type**: the contact sheet `previews/fx/flame/closeup_sheet.jpg` (§7) is the sheet to sign.
6. **The flame's light never seen through or mirrored in its own glass** and **the wall behind a flame darker than
   its body** (§6) as rules for every scene.
7. **The light's band tint** at most 50 %, 30 % for blue, night and predawn (§5.3; changed in the close-out, the
   glass carries the band).
8. **FX-3 timings**: pinch 0.18 s, cap 0.22 s (the book's own earlier 0.08 / 0.15 s were cuts at 30 fps; MECHANIC
   names no number). No exemption is asked.
9. **The wall distance rule** `d_min = √(ρ · cd / (π · core_nits))` (§6) for the set-dressing and kit packages,
   **used at 2 × d_min** at the game exposure (measured in the close-out).
10. **FX-1's flicker figure is the signal** (`intensity`, ≤ 8 %), not the displayed wall (§3); the displayed wall in
    the idle strip is 1.3 %.
11. **The match flare** starts from an unlit match and catches over 0.10 s (§4).

## 9. Short of the bar, and what comes next

What is **not** at the bar, most important first (close-out, 28 November morning):

1. **No blind round has been run** (0 viewers). FX-1's "≥ 4/5 flame at 6 px", the band naming and "0/5 magic" are
   unproven; every six-pixel claim here is the author's reading. Both packets are ready (§7).
2. **The open pole flame blooms into a small warm ball** in the game-camera frame; and the taper and the match read
   at 6 px as a pale stick with a dot. These are the first candidates for "bulb" or "glowing ball".
3. **Lokum's lantern at game size is still a lavender box**; the flame shows inside only when enlarged. Next: a 45 mm
   flame higher in the box, partly sooted panes.
4. **Idle flicker displays quietly** (1.3 % on the wall); raising it is bounded by the ±8 % ceiling (§3); a
   narrower-band noise is the next model change.
5. **Smoke inside a lantern is invisible** (the blow-out strip); the close-up sheet shows smoke only with a rim light
   that lights nothing else. Baked flipbooks (FX8 `air-kit`) are the real fix.
6. **Nothing has been seen in the engine** (QUALITY_BAR §0.1). `ST_FlameCard.ush` is written, not compiled (its oven
   branch was re-ported in the close-out); sparks are not ported; no parity harness (FX14).
7. **Props are code stand-ins** (taper, match, pole head, oil lamp, lighter, oven); the pole head is not yet LALE's
   forged hook and pierced cup. The flames on them are look-dev quality; the props are not.
8. **Two state strips sit near my cut threshold** (gutter 0.48, flare 0.48): fast by nature; the threshold is mine.
9. **The KF1 lantern's wall** breaks the wall rule (243 / 255 beside the flame) in KF1's own composition.
10. **The oven** reads as one fire in close-up and at six pixels, but has no depth cues (heat shimmer, smoke at the
    lip) and its interior is a box.
11. **Shared breathing** (A6.2) is specified, not in the reference model.
12. In the Blender rig a lantern's own light does not light its own candle and cage (light linking; a previz
    compromise, not an engine rule).

**The next change that would raise it most:** run the two blind rounds (the director: five fresh agents each, §7).
Then fix what the viewers call a bulb or a ball, in this order — the pole's bloom at game size, Lokum's box, the
taper's stick — and port `ST_FlameCard` to the engine with one flame (grandfather's lantern) for the first engine
capture.
