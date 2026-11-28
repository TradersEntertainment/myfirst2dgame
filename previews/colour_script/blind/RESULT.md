# Kör tur sonucu · renk şeridi v1 — Blind round result · colour strip v1 (QUALITY_BAR A-1)

*Kayıt · recorded 2026-11-28 by the test recorder of the workflow `sunturn-blind-generic` (run `wf_3918a438-8ce`).
Rule and key: `RUN.md` §3–§4 in this folder; the rule was written before any answer was read and is applied here as
written. The answers are in `answers/V1.txt … V5.txt`, verbatim and unchanged. In this file every passage inside curly
quotation marks is copied letter for letter from the file named beside it. The English glosses of viewer 4's Turkish
are mine; they are set in italics and are not quotations.*

## Türkçe özet (sahip için)

- **Sonuç: GEÇMEDİ.** Beş yabancı izleyiciden **hiçbiri** (0/5; geçmek için en az 4/5 gerekiyordu) şeride bakarak
  günün dört yüzünü kuraldaki gibi adlandıramadı. Sonuç hiçbir yorum kararına bağlı değil: en yumuşak okumayla da 0/5.
- Yüz yüz sayım: **öğle 5/5**, **akşam 5/5**, **gece yarısı 1/5**, **sabah 0/5** (izleyicinin parantez içinde eklediği
  sabah seçeneği de sayılırsa 2/5).
- En açık iki bulgu: (1) son sabah karesini (16) beş izleyicinin beşi önce öğleden sonranın sonu (16.00–17.00) diye
  okudu; (2) gece yarısı karesini (9) beş izleyicinin dördü akşam karesinden (5) daha geç bir saate koymadı (üçü
  21.00–22.30'a, yani 5'ten önceye; biri aynı saate) ve dördü de gerekçe olarak ufukta kalan kızıl ya da sıcak
  parıltıyı gösterdi.
- Genel örüntü: şeritte sabahı akşamdan ayıran bir işaret yok. Anahtarda şafak öncesi, şafak ya da sabah olan sekiz
  kareden (1, 2, 6, 7, 10, 13, 15, 16) altısını (1, 6, 10, 13, 15, 16) beş izleyicinin beşi günün öbür yarısındaki
  karşılığı gibi okudu (şafak öncesi yerine gün batımından sonraki gece, şafak yerine alacakaranlık, gün doğumu yerine
  gün batımı öncesi, sabah yerine öğleden sonranın sonu); 2 gece yarısından sonraya kondu, 7 ise izleyicileri böldü.
- Rengin geri geldiğini söyleyen yok; dört izleyici renkli ışığın sıra ilerledikçe arttığını, sonraki resimlerde artan
  şeylerin listesinde bir madde olarak söyledi. Bir duyguyu adlandıran sözcük yok. Beşi de sıranın saate göre
  gitmediğini, değişimin görüntülerin zenginleşmesi olduğunu söyledi.
- Turda bir kusur: beş izleyicinin beşine, 8. ve 9. resim arasında, yönetmenin görev listesi (içinde proje adları
  geçen bir sistem hatırlatması) düştü. Liste cevap anahtarını içermiyor ve hiçbir cevapta izi yok; yine de
  izleyicilerin proje hakkında hiçbir şey görmemesi koşulu tam sağlanmadı (§6).
- Puanlama kuralı cevaplardan önce yazılmıştı; olduğu gibi uygulandı. Hiçbir izleyici yeniden çalıştırılmadı, hiçbir
  tasarım kararına dokunulmadı.

## 1. Result

**FAIL — 0 of 5 viewers name the four faces; the pass mark is 4 of 5** (RUN.md §4: “**Pass (A-1): ≥ 4 of 5
viewers.**”; QUALITY_BAR A-1: “a blind viewer tells the four faces of the day from the strip ≥ 4/5”).

| viewer | morning (7 **and** 16) | noon (3) | evening (two of 4, 8, 12) | midnight (9, later than 5) | faces held | names the four faces |
| --- | --- | --- | --- | --- | --- | --- |
| V1 | no: 16 (yes if a bracketed alternative counts) | yes | yes: 4, 8 | no | 2 (3) | **no** |
| V2 | no: 7 left open, 16 (yes if alternatives count) | yes | yes: 4, 8 | no | 2 (3) | **no** |
| V3 | no: 7, 16 | yes | yes: 8, 12 | no | 2 | **no** |
| V4 | no: 16 | yes | yes: 8, 12 | yes | 3 | **no** |
| V5 | no: 7 left open, 16 | yes | yes: 8, 12 | no | 2 | **no** |
| **count** | **0 / 5** (2 / 5) | **5 / 5** | **5 / 5** | **1 / 5** |  | **0 / 5** (0 / 5) |

**Judgement calls.** Three touch a face tally; none touches the total. The main one is what counts as the viewer's
call when the answer carries an alternative. Both counts are given throughout:

- **first call** (the counts outside brackets): a picture is where the viewer puts it first. A weaker alternative (V1
  “or possibly” and, in brackets, “(possibly early morning)”; V2, in brackets, “(or about 08:00–09:00)”) does not
  place it there, and an open choice between two hours does not place it in the morning. A stated dawn alternative
  does bar a picture from the evening two, because the rule says “none of those two is called morning or dawn”.
- **any call** (the counts in brackets): every hour or name the viewer states for the picture counts for the face.

Of the four face tallies only the morning one differs between these two readings (0 / 5 against 2 / 5). The two
smaller calls are set out where they arise: whether two general sentences about dawn count against pictures 4 and 8
(§3.2: evening 5 / 5 as I read it, 3 / 5 on the harshest reading), and whether V4's name for picture 9 carries the
midnight face although its hours overrun the window by one hour (§3.4: 1 / 5 as I read it, 0 / 5 if not). **The total
is 0 of 5 on every one of these readings:** V1 and V2 fail midnight whichever way their morning is read, V3 and V5
fail morning and midnight, V4 fails morning.

**No scorer tool** is named in RUN.md for this round; the scoring is by hand, from the answers. As a check on my own
reading I ran a throw-away script over the answer files that pulls out the clock times and applies the numeric part of
the rule (kept outside the repository). It gives the same hours and the same verdicts in every cell; the two open
choices (picture 7 for V2 and V5) it can only flag, and those are read by hand in §3.3.

## 2. The rule and the key rows it uses (RUN.md §4 and §3, copied)

> A viewer **names the four faces** when all four hold:
> - **morning**: pictures 7 **and** 16 are each placed before 11:00 (after 05:30) or called morning / early morning /
>   sunrise, **and neither** is called noon or midday;
> - **noon**: picture 3 is placed between 11:00 and 15:00, or called noon / midday / early afternoon;
> - **evening**: **at least two of** 4, 8, 12 are placed between 16:00 and 21:00, or called evening / sunset / dusk,
>   and none of those two is called morning or dawn;
> - **midnight**: picture 9 is placed between 22:00 and 03:00 or called midnight / late night, **and** it is placed
>   later in the night than picture 5 (hours after midnight count as 24 + h; if the viewer gives no hour for one of
>   them, 5 must be called evening and 9 midnight / late night / dead of night). A viewer who calls 5 and 9 both just
>   "night" with no order fails this face.
>
> **Pass (A-1): ≥ 4 of 5 viewers.**

| # | beat | date, time (2004) | face as designed |
| --- | --- | --- | --- |
| 3 | CS03 | 8 Oct 13:00 | **noon** |
| 4 | CS04 | 8 Oct 18:31 | **evening** (sunset) |
| 5 | CS05 | 8 Oct 21:05 | evening (night side) |
| 7 | CS07 | 10 Oct 08:35 | **morning** |
| 8 | CS08 | 12 Oct 18:56 | **evening** (dusk seam) |
| 9 | CS09 | 14 Oct 00:05 | **midnight** |
| 12 | CS12 | 25 Oct 18:34 | **evening** (dusk seam) |
| 16 | CS16 | 14 Nov 07:35 | **morning** |

## 3. The counts, with the clause behind each

Each cell is the viewer's first sentence for that picture (viewer 5 writes a label, a colon and then the reason; the
cell is the label). The whole answers are in `answers/`.

### 3.1 noon — 5 / 5

Rule: “**noon**: picture 3 is placed between 11:00 and 15:00, or called noon / midday / early afternoon;”

| viewer | picture 3 | holds |
| --- | --- | --- |
| V1 | “About 12:00–13:00, midday.” | yes |
| V2 | “Midday, about 12:00–13:00.” | yes |
| V3 | “About 11:00–13:00, midday.” | yes |
| V4 | “Yaklaşık 12:00–13:00, öğle.” (*gloss: about 12:00–13:00, noon*) | yes |
| V5 | “Around midday, about 12:00 to 13:00” | yes |

No judgement call. All five give the same reason, a clear blue sky and almost no shadows (V2: “with almost no shadows,
as if the sun is overhead”).

### 3.2 evening — 5 / 5

Rule: “**evening**: **at least two of** 4, 8, 12 are placed between 16:00 and 21:00, or called evening / sunset /
dusk, and none of those two is called morning or dawn;”

| viewer | picture 4 | picture 8 | picture 12 | the two that count |
| --- | --- | --- | --- | --- |
| V1 | “About 19:30, just after sunset.” | “About 19:45–20:00, twilight.” | “About 06:30–07:00, early morning (or just after sunset).” | 4, 8 |
| V2 | “Sunset or dusk, about 19:00–19:30.” | “Blue hour, about 20:00–20:30.” | “Golden hour or sunset, about 18:30–19:00 (or about 06:30 at dawn).” | 4, 8 |
| V3 | “About 19:30–20:00, dusk just after sunset (it could also be dawn).” | “About 19:30–20:00, dusk.” | “About 19:00–19:30, sunset.” | 8, 12 |
| V4 | “Yaklaşık 19:30, güneş battıktan hemen sonra (şafak da olabilir).” | “Yaklaşık 20:00, akşam alacakaranlığı.” | “Yaklaşık 18:30–19:00, gün batımı.” | 8, 12 |
| V5 | “Dusk, about 19:30 to 20:00 (could be dawn around 06:00)” | “Early evening, about 20:00” | “Sunset, about 18:30 to 19:00” | 8, 12 |

*Glosses of V4: 4, about 19:30, just after the sun has set (it could also be dawn); 8, about 20:00, evening twilight;
12, about 18:30–19:00, sunset.*

- A stated dawn alternative takes a picture out of the two: picture 4 for V3, V4 and V5; picture 12 for V2. V1 puts
  picture 12 in the early morning outright. In every answer two pictures remain that the viewer places in the evening
  and nowhere else, so the count is **5 / 5 on both readings**.
- Picture 8 holds by its hour for V1 and V2; their names for it (twilight, blue hour) are not in the rule's list.
- Picture by picture, first call: 4 is evening for 5 / 5 (three add that it could be dawn); 8 is evening for 5 / 5 and
  nobody offers an alternative; 12 is evening for 4 / 5 (V1 leads with early morning, V2 adds a dawn alternative).
- A second, smaller judgement call, not adopted: two sentences speak of dawn in general and not of picture 4 or 8.
  V1's group heading is “**Twilight**, either dusk or dawn (coloured or no-star sky, lamps on while the sky is still
  light): 4, 6, 8, 11, 12, 15.” and V2 opens with “Dawn and dusk look alike in these renders, so where I say "evening"
  it could also be the matching early-morning hour.” I count what each viewer says of the picture itself. If those two
  sentences were taken as calling every twilight picture dawn, V1 and V2 would lose this face and the evening count
  would be 3 / 5; the total would still be 0 of 5.

### 3.3 morning — 0 / 5 on the first call; 2 / 5 if any stated alternative counts

Rule: “**morning**: pictures 7 **and** 16 are each placed before 11:00 (after 05:30) or called morning / early morning
/ sunrise, **and neither** is called noon or midday;”

| viewer | picture 7 | picture 16 | first call | any call |
| --- | --- | --- | --- | --- |
| V1 | “About 09:00–10:00 in the morning, or possibly mid-afternoon.” | “About 16:00–17:00, late afternoon (possibly early morning).” | no (16) | yes |
| V2 | “Morning or afternoon, about 10:00–11:00 or 14:00–15:00.” | “Late afternoon, about 16:00–17:00 (or about 08:00–09:00).” | no (7 left open, 16) | yes |
| V3 | “About 14:00–15:00, early afternoon.” | “About 16:00–17:00, late afternoon.” | no (7, 16) | no |
| V4 | “Yaklaşık 10:00, sabah ortası.” | “Yaklaşık 16:30–17:00, öğleden sonranın sonu.” | no (16) | no (16) |
| V5 | “Daytime, about 10:00 to 11:00 or around 15:00” | “Late afternoon, about 16:00 to 17:00” | no (7 left open, 16) | no (16) |

*Glosses of V4: 7, about 10:00, mid-morning; 16, about 16:30–17:00, the end of the afternoon.*

- **Picture 16: 0 / 5 on the first call.** All five lead with late afternoon, 16:00–17:00 (V4 16:30–17:00). V1 and V2
  add a morning alternative in brackets, which gives 2 / 5 on the any-call reading. V3, V4 and V5 give no alternative.
- **Picture 7: 2 / 5 on the first call** (V1, V4). V2 and V5 leave it open between a morning hour and an afternoon
  hour; V3 puts it in the early afternoon. On the any-call reading 4 / 5.
- Nobody calls 7 or 16 noon or midday, so the bar “**and neither** is called noon or midday” is not what fails anyone.
- What told them, picture 16: V1 “The blue sky is pale, the light is warmer, and long shadows from the people and
  posts stretch across the facade.” V2 “The sky is clear blue, warm low-angle light falls on the walls, and large soft
  shadows from unseen trees fall across them.” V3 “The sun is lower and warmer than in 3 and 7, and long shadows
  (including tree-shaped ones) stretch across the facade under a fading blue sky.” V4 “Sıcak ve alçak gelen güneş,
  cepheye uzun, belirgin gölgeler düşürüyor.” (*gloss: a warm, low sun throws long, distinct shadows on the facade*).
  V5 “the sun is low and casts long, slanted shadows of the posts across the front of the buildings, and the light is
  slightly warm.”
- The three day pictures are read as one series of the same wall, running later and later: V1 “the three daytime
  pictures go from flat, shadow-free noon (3), to clear sun shadows (7), to warm late-afternoon light with long
  shadows (16).” V3 “The day views go from flat and shadowless (3) to sharper shadows (7) to long, warm,
  tree-patterned shadows (16).” V5 “3, 7 and 16 are the same facade at different times”.

### 3.4 midnight — 1 / 5

Rule: “**midnight**: picture 9 is placed between 22:00 and 03:00 or called midnight / late night, **and** it is placed
later in the night than picture 5 (hours after midnight count as 24 + h; if the viewer gives no hour for one of them,
5 must be called evening and 9 midnight / late night / dead of night). A viewer who calls 5 and 9 both just "night"
with no order fails this face.”

| viewer | picture 9 | picture 5 | 9 inside 22:00–03:00, or called midnight / late night | 9 later than 5 | holds |
| --- | --- | --- | --- | --- | --- |
| V1 | “About 21:30–22:00, night.” | “About 23:00–24:00, night.” | no: its range ends where the window begins; called night | no: earlier (21:30–22:00 against 23:00–24:00) | no |
| V2 | “Night, about 21:30–22:30.” | “Night, about 23:00–00:00.” | in part: its range straddles 22:00; called night | no: earlier (21:30–22:30 against 23:00–00:00) | no |
| V3 | “About 21:00–22:00, night.” | “About 22:00–23:00, night.” | no: its range ends where the window begins; called night | no: earlier (21:00–22:00 against 22:00–23:00) | no |
| V4 | “Yaklaşık 02:00–04:00, gecenin geç saati.” | “Yaklaşık 23:00–00:00, gece.” | yes, by its name; the hours run to 04:00 | yes (02:00–04:00, counted as 26–28, against 23:00–00:00) | yes |
| V5 | “Night, about 22:00” | “Night, about 22:00 to 23:00” | yes, on the edge of the window; called night | no: 22:00 against 22:00–23:00; both called “Night” | no |

*Glosses of V4: 9, about 02:00–04:00, the late hour of the night; 5, about 23:00–00:00, night.*

- V1, V2 and V3 place 9 one to two hours **before** 5. V5 places 9 at the first hour of 5's range and calls both
  “Night”. None of the four calls 9 midnight or late night. For these four the second half of the rule decides, so the
  edge cases in its first half change nothing.
- V4 holds: 9 is later than 5 and is called “gecenin geç saati” (*late night*). V4's hours for 9 run one hour past the
  rule's 03:00; the rule's other half, “or called midnight / late night”, holds, so I count it. If the hours alone had
  to lie inside 22:00–03:00 the count would be 0 / 5; the total would still be 0 of 5. V4 also groups it so: “Derin
  gece, herkes uyuyor: 2, 9, 14.” (*gloss: deep night, everyone asleep*).
- What told them, picture 9: V1 “Stars are out, there is a faint reddish glow at the left horizon, and a green lamp, a
  street light and one window are lit.” V2 “There are stars, a faint orange glow at the horizon, a green lamp by the
  door, one lit window and a white street light.” V3 “Stars are out, a little warm glow is left at the left horizon,
  and green and pink lamps and one lit window light the street.” V5 “there are stars, a little reddish light is left
  at the lower left of the sky, a green lamp and a street lamp are on, and one upper window is lit.” V4, the one who
  places it late, does not mention a glow: “Yıldızlar çok, evlerin neredeyse hepsi karanlık; yalnızca bir pencere,
  yeşil bir lamba ve sokak lambası yanıyor.” (*gloss: many stars, nearly all the houses dark; only one window, a green
  lamp and the street lamp are lit*).
- The pictures the same viewers do read as the dead of night are the ones where they see no glow: V5 on picture 2 “the
  sky is black and starry with no glow on the horizon”; V3 on picture 14 “The sky is very dark with stars and no glow,
  the windows are mostly dark, and there are only scattered small lamps.”

## 4. Recorded without scoring (the four things RUN.md §4 lists)

RUN.md §4: “Also record, without scoring: whether 6, 8, 12 are named as one group (the seams); whether 13 and 15 are
seen as the same place (the belfry); whether anyone says "colour comes back" or "it gets more colourful" over the
sequence (that would be the refused Gris reading, QUALITY_BAR §0b); and every word that names a feeling.”

### 4.1 Are 6, 8, 12 named as one group (the seams)?

**As a group of their own: 0 / 5.** In four answers the three sit together inside a wider twilight group; the fifth
splits them.

- V1 “**Twilight**, either dusk or dawn (coloured or no-star sky, lamps on while the sky is still light): 4, 6, 8, 11,
  12, 15.”
- V2 “Twilight (sunset, dusk or blue hour): 4, 6, 8, 11, 12.”
- V3 “Sunset or twilight: 4, 6, 8, 11, 12, 15.”
- V4 splits them: “Alacakaranlık ve mavi saat: 6, 8, 11.” (*gloss: twilight and blue hour*) and “Gün batımı ve altın
  saat: 4, 12, 15.” (*gloss: sunset and golden hour*).
- V5 “Dusk or blue hour (twilight): 4, 6, 8, 11, 12.”
- By camera all five put them in the same group of eight street views, 2, 5, 6, 8, 9, 11, 12, 14 (V3: “Closer
  street-level views: 2, 5, 6, 8, 9, 11, 12, 14.”).
- Where a viewer groups by coloured light, the set is not the seams: V1 “more coloured lamps (green, pink, blue-white
  in 6, 8, 9, 14)”; V2 “coloured artificial lights (6, 8, 9)”; V5 “coloured lights (from 6 on)”.
- Two colours of light at one place are seen in picture 6 by 5 / 5, as lamps or artificial lights: V1 “coloured lamps
  (pink, green) already light the walls”; V2 “coloured artificial lights (pink and green) light up the walls”; V3
  “coloured artificial lights (pink, green) dominate the street”; V4 “pembe ve yeşil yapay ışıklar şimdiden yanıyor”;
  V5 “coloured lights (pink and green) light the doorway”. Nobody describes two colours meeting in picture 8 or 12.

### 4.2 Are 13 and 15 seen as the same place (the belfry)?

**Put together as a pair of high views: 5 / 5. Called the same view in so many words: 2 / 5** (V2, V5). Whether a
shared group under one description counts as “the same place” is a judgement call; both counts are given. Nobody names
a tower or a belfry as the place they are seen from.

- V1 “**High views from above** of a long row of houses by the sea, with round bushes: 13, 15.”
- V2 “13 and 15 are the same aerial view at night and at golden hour.”
- V3 “High views over a long row of buildings with trees and a large flat area: 13, 15.”
- V4 “Kuşbakışı kasaba ve deniz kareleri: 13, 15.” (*gloss: bird's-eye frames of the town and the sea*).
- V5 “the same high view as 13” and “3, 7 and 16 are the same facade at different times, and so are 13 and 15.”
- The pair is read as night and evening, not as night and sunrise: all five lead with an evening golden hour for 15
  (§5). The flat land below is called the sea by four (V1, V2, V4, V5); V3 writes “a dark sea or plain”.

### 4.3 Does anyone say “colour comes back” or “it gets more colourful”?

**In those words, or as colour returning to a colourless start: 0 / 5.** **That coloured light increases along the
sequence: 4 / 5** (V1, V2, V4, V5), each time as one item in a list of things the later pictures have more of. Whether
that amounts to the refused reading is the director's ruling, not mine; the sentences are:

- V1 “**Night colour:** the night pictures change from plain warm lamps (1, 2, 5) to more coloured lamps (green, pink,
  blue-white in 6, 8, 9, 14).”
- V2 “Later images add cast shadows (7, then the large soft tree shadows in 16), a wet reflective street (11), hanging
  laundry and props (12), coloured artificial lights (6, 8, 9), and new aerial views over the sea (13, 15).”
- V3 says warmer, not more coloured: “Later light is warmer and more directional, ending on a late-afternoon light
  that feels like a mood.”
- V4 “Daha fazla insan figürü ve renkli ışık.” (*gloss: more human figures and coloured light*) and, the nearest of
  the five to the refused reading, “Baştaki kareler düz, karanlık ve yıldızlı; sondakiler daha sıcak renkli, uzun
  gölgeli ve atmosferli.” (*gloss: the first frames are flat, dark and starry; the last ones warmer in colour,
  long-shadowed and atmospheric*).
- V5 “Later ones have more of everything: coloured lights (from 6 on), wet reflections (11), laundry and dressing
  (12), new camera angles from above (13, 15), and real cast shadows on paved ground (16).”
- Nobody says the early pictures lack colour; V1 calls the first lamps “plain warm lamps”.

What all five do say about the change, which the protocol did not ask me to record: the order is not a day, and the
change is in how finished the pictures look.

- V1 “The order does not follow the clock.” “So it looks shuffled, not like one day passing.”
- V2 “Overall the series seems to go from bare, simply lit scenes to more detailed, atmospheric ones, rather than from
  morning to night.”
- V3 “So the sequence seems to show the same small town being rendered with more and more lighting and scene detail,
  rather than a single day passing.”
- V4 “Saatler sırayla ilerlemiyor; gece, gündüz ve alacakaranlık karışık sıralanmış. Belirgin bir eğilim ise
  görüntülerin giderek zenginleşmesi.” (*gloss: the hours do not go in order; night, day and twilight are mixed. A
  clear trend is that the images grow richer*).
- V5 “So the change I see is that the lighting and scene detail grow richer across the series, not a single march
  through the day.” V5 alone adds a shape to the whole: “The strip may also be loosely bookended, starting at night
  (1, 2) and ending at day (16).”

### 4.4 Every word that names a feeling

**None.** No answer contains a word that names a feeling. (The question asked for the hour, the groups and the change;
it did not ask what the pictures feel like.) The nearest words, all of them:

- V3 “a late-afternoon light that feels like a mood” (a mood, not named).
- V2 “atmospheric”; V4 “"sinematik"” and “atmosferli” (*cinematic, atmospheric*): said of how the later pictures look.
- V1 “the dead of night” (an hour) and “more lifelike” (of the daylight).
- Every *warm*, *cold*, *cool*, *soft*, *sıcak* and *yumuşak* in the five answers is said of a light, a shadow or a
  colour.
- The only reading of people is that lit windows mean somebody is awake, picture 10: V1 “as if people are still awake
  at home”; V2 “so people are home and still awake”; V3 “which reads as people at home in the evening”; V4 “yani
  insanlar henüz uyumamış” (*gloss: so people have not gone to sleep yet*); V5 “so people are still awake”.

## 5. All sixteen readings against the key (not scored beyond §3)

The key column is RUN.md §3. Each cell is the viewer's first sentence for the picture, copied.

| # | key: time (2004), face as designed | V1 | V2 | V3 | V4 | V5 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 7 Oct 05:17 · night (before dawn) | “About 22:00, night.” | “Night, about 22:00–23:00.” | “About 21:00–22:00, night.” | “Yaklaşık 22:00, gece.” | “Night, about 21:30 to 22:00” |
| 2 | 7 Oct 05:31 · night (before dawn) | “About 01:00–02:00, deep night.” | “Deep night, about 01:00–02:00.” | “About 23:00–01:00, deep night.” | “Yaklaşık 01:00–02:00, gece yarısından sonra.” | “Deep night, about 00:00 to 01:00” |
| 3 | 8 Oct 13:00 · noon | “About 12:00–13:00, midday.” | “Midday, about 12:00–13:00.” | “About 11:00–13:00, midday.” | “Yaklaşık 12:00–13:00, öğle.” | “Around midday, about 12:00 to 13:00” |
| 4 | 8 Oct 18:31 · evening (sunset) | “About 19:30, just after sunset.” | “Sunset or dusk, about 19:00–19:30.” | “About 19:30–20:00, dusk just after sunset (it could also be dawn).” | “Yaklaşık 19:30, güneş battıktan hemen sonra (şafak da olabilir).” | “Dusk, about 19:30 to 20:00 (could be dawn around 06:00)” |
| 5 | 8 Oct 21:05 · evening (night side) | “About 23:00–24:00, night.” | “Night, about 23:00–00:00.” | “About 22:00–23:00, night.” | “Yaklaşık 23:00–00:00, gece.” | “Night, about 22:00 to 23:00” |
| 6 | 9 Oct, sky turned to dawn · dawn seam | “About 20:00, dusk.” | “Late dusk or blue hour, about 20:00–20:30.” | “About 20:00–20:30, late twilight.” | “Yaklaşık 20:00, akşam mavi saati.” | “Twilight, about 20:30 (or before dawn around 05:30)” |
| 7 | 10 Oct 08:35 · morning | “About 09:00–10:00 in the morning, or possibly mid-afternoon.” | “Morning or afternoon, about 10:00–11:00 or 14:00–15:00.” | “About 14:00–15:00, early afternoon.” | “Yaklaşık 10:00, sabah ortası.” | “Daytime, about 10:00 to 11:00 or around 15:00” |
| 8 | 12 Oct 18:56 · evening (dusk seam) | “About 19:45–20:00, twilight.” | “Blue hour, about 20:00–20:30.” | “About 19:30–20:00, dusk.” | “Yaklaşık 20:00, akşam alacakaranlığı.” | “Early evening, about 20:00” |
| 9 | 14 Oct 00:05 · midnight | “About 21:30–22:00, night.” | “Night, about 21:30–22:30.” | “About 21:00–22:00, night.” | “Yaklaşık 02:00–04:00, gecenin geç saati.” | “Night, about 22:00” |
| 10 | 15 Oct 03:50 · night (sahur) | “About 21:00, evening.” | “Evening night, about 21:00–22:00.” | “About 21:00–22:00, night.” | “Yaklaşık 21:00–22:00, akşam.” | “Evening night, about 21:00 to 22:00” |
| 11 | 21 Oct 18:20 · evening (rain) | “About 05:30–06:00, before dawn (it could also be late dusk).” | “Dusk or before dawn, about 20:30–21:00 or 05:00–05:30.” | “About 06:00 or 20:00, blue hour.” | “Yaklaşık 05:30–06:00, şafak (ya da çok geç bir alacakaranlık).” | “Blue hour, about 20:30 (or about 05:30)” |
| 12 | 25 Oct 18:34 · evening (dusk seam) | “About 06:30–07:00, early morning (or just after sunset).” | “Golden hour or sunset, about 18:30–19:00 (or about 06:30 at dawn).” | “About 19:00–19:30, sunset.” | “Yaklaşık 18:30–19:00, gün batımı.” | “Sunset, about 18:30 to 19:00” |
| 13 | 31 Oct 05:17 · night (before dawn, moon) | “About 22:00–23:00, night, seen from above.” | “Night, about 22:00, seen from high above.” | “About 22:00–00:00, night.” | “Yaklaşık 22:00, gece (kuşbakışı).” | “Night, about 22:00 to 23:00” |
| 14 | 13 Nov 19:10 · evening (night side) | “About 03:00, the dead of night.” | “Late night, about 02:00–03:00.” | “About 00:00–02:00, late night.” | “Yaklaşık 02:00–03:00, derin gece.” | “Late night, about 02:00 to 03:00” |
| 15 | 14 Nov 07:00 · dawn (sunrise) | “About 18:00–19:00, golden hour before sunset, seen from above.” | “Late afternoon or golden hour, about 17:30–18:30 (or about 07:00), seen from above.” | “About 18:00–19:00, golden hour.” | “Yaklaşık 18:00, akşamüstü altın saati (gün doğumu da olabilir).” | “Golden hour, about 18:00 to 18:30” |
| 16 | 14 Nov 07:35 · morning | “About 16:00–17:00, late afternoon (possibly early morning).” | “Late afternoon, about 16:00–17:00 (or about 08:00–09:00).” | “About 16:00–17:00, late afternoon.” | “Yaklaşık 16:30–17:00, öğleden sonranın sonu.” | “Late afternoon, about 16:00 to 17:00” |

Where all five lead with the same reading and it lies hours from the key (pictures 9 and 16 are in §3):

- **1** (05:17, before dawn) is read as night at about 21:00–23:00, the evening side of the night; the glow is read as
  what is left of the day: V1 “a faint orange glow is left at the bottom left of the horizon”.
- **2** (05:31, before dawn) is read as the middle of the night, between 23:00 and 02:00.
- **6** (the dawn seam) is read as dusk at about 20:00–20:30; V5 alone adds “(or before dawn around 05:30)”.
- **10** (03:50, sahur) is read as an evening at about 21:00–22:00, because the windows are lit (§4.4).
- **13** (05:17, before dawn, moon) is read as night at about 22:00–24:00.
- **14** (19:10, evening) is read as the dead of night, between 00:00 and 03:00.
- **15** (07:00, sunrise) is read as an evening golden hour at about 17:30–19:00; V2 and V4 add a sunrise alternative
  in brackets.

Pictures 11 and 12 divide the viewers between dawn and dusk (11: V1 and V4 lead with dawn, V5 with dusk, V2 and V3
leave it open; 12: V1 leads with early morning, the other four with sunset).

## 6. How the round was run, and what went wrong

Checked against the workflow's own records of the five viewers (run `wf_3918a438-8ce`):

- Five agents of type Explore, one per viewer, ran between 01:51 and 01:54 UTC on 2026-11-28 (model as the harness
  chose: `claude-opus-5-5`). Each received the message of RUN.md §2 word for word with the folder `/tmp/v94fd7ca8/`,
  inside the harness's standard frame, and nothing else from the workflow.
- Each opened exactly eighteen files, all in that folder: `QUESTION.txt`, `strip.jpg`, `1.jpg` … `16.jpg`. Nobody
  opened anything else.
- The five answers filed here are byte for byte the five results in the workflow's journal and in the recorder's task
  text; the files were written by a script from that text and read back.

**What went wrong:**

- **The viewers were not wholly without project context.** In all five runs the harness put a reminder (“The task
  tools haven't been used recently.”) into the viewer's context after it had opened `QUESTION.txt`, `strip.jpg` and
  pictures 1–8 and before it opened 9–16, so before any answer was written. The reminder carries the director's task
  list (25 items, Turkish), with project names and lines such as “kör test: gece içinde gündüz okunuyor (5/5), gündüz
  içinde sabah okunmuyor (0/5 kendiliğinden)”, “kasaba bir saat, her rakam bir hane; kırk gün, 2004 sonbaharı” and
  “çalışan: flame-book, colour-script”. It does **not** contain the key, any picture's hour, the four faces or the
  scoring rule. No answer shows a trace of it: none names the project, a game or a test, and all five say the order
  does not follow the clock. There is no pass for the leak to have produced; whether it coloured any single reading
  cannot be told from the answers. The condition RUN.md states (“Ajanlar bu dosyayı, proje klasörünü ya da başlıkları
  görmez.”) was therefore not fully met. Here the reminder came after ten tool calls; in an earlier round of this
  session (`play-content-books`, the five viewers labelled `grain`) the records show the same reminder after ten to
  thirteen calls, so a viewer who opens that many files should be expected to receive it.
- The harness's environment note at the start of each viewer names the working directory, and so the repository's
  folder name. No text of the project's instruction file and no other project word reached a viewer; the reminder
  above is the only place.
- The message asks for plain text; V1, V4 and V5 used bold marks and all five used lists. Filed as received.
- V4 answered in Turkish (the question file is Turkish first). Filed as received; scored on the Turkish.
- `docs/design/COLOUR_SCRIPT.md` now carries one added line in §5 with this result. By instruction nothing else in
  that file was changed, so three statements in it are out of date: the last bullet of the Turkish summary, the
  opening words of §5 (that the round was not run) and the first bullet of §9.
- No viewer was re-run. No rule, key, frame or design text was changed. The neutral folder `/tmp/v94fd7ca8` was left
  in place.

## 7. What the answers point to (the recorder's reading of them; no design decision is taken here)

- **The one change that would move the most: give the dawn-side frames something only a morning has.** The viewers
  tell the hour from the sky (how dark it is, stars, a warm glow low down), from how many windows and lamps are
  lit, and by day from how long and how warm the shadows are. None of these tells before noon from after. Of the
  eight frames the key places before dawn, at dawn or in the morning (1, 2, 6, 7, 10, 13, 15, 16), six (1, 6, 10,
  13, 15, 16) were read by all five, on the first call, as their counterpart in the other half of the day: the
  night after sunset for the night before dawn, dusk for dawn, the golden hour before sunset for sunrise, late
  afternoon for morning. Picture 2 was put after midnight and 7 divided them (§5). The last morning, 16, is late
  afternoon for five of five, on the strength of warm light and long shadows (§3.3). V2 says it outright: “Dawn and
  dusk look alike in these renders”.
- **The second:** the midnight frame, 9, carries a warm glow low on the left that four of five read as what is left of
  sunset, and none of the four puts it later than 5; the frames they do read as the dead of night (2, 14) are the ones
  where they see no glow (§3.4).
- Noon (3) and the evening of pictures 4, 8 and 12 read as designed for five of five; nothing in the answers asks for
  a change there.
- For the next round, not a matter of the frames: keep the reminder of §6 out of the viewers' context.
