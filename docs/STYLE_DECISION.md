# Üslup kararı / Style decision — 2026-11-27

**Türkçe.** Bu sabah verilen karar şuydu: oyunun görünümü B tekniği, "masal kartları" olacaktı.
Yuvarlak, tombul, eğri büğrü katı biçimler; elle boyanmış dokular; kartlardan yapılmış kabarık
ağaçlar; iri başlı, nokta gözlü, top eklemli tahta kuklalar; masadaki bir maketi andıran büyük
sensörlü alan derinliği; A tekniğinden de kaya biçimleri, çayır süsü ve uzak katman renkleri
alınacaktı (`previews/_explore/style_b_fluffy/`, teknik rapor:
`docs/handoff/reports/style__style_b_fluffy.md`).

Aynı akşam sahip, üretim sırasında aldığı bir eleştiri üzerine yönü değiştirdi: oyun çocuk
oyununa benzememeli; hikâye de dünya da yetişkinler için. Bu karar o yüzden **emekliye
ayrıldı**. Oyuncak görünüm, kaybı, yası ve zamanı anlatan bir hikâyeyi taşıyamazdı: iri baş ve
nokta göz, yüzü ve duruşu konuşturmaz; şeker renkler, rengi ışığa bırakan bir dünyada Işığın
Saati'ni boğar; maket bulanıklığı her kareyi küçük ve oyuncak gösterir.

B tekniğinden kalan iş boşa gitmedi: dışa aktarma kanıtı, sıkı glTF sözleşmesi, doku önbelleği ve
yaprak kartı tekniği `pipeline/cozykit` içinde üsluptan bağımsız altyapı olarak yaşıyor
(`docs/COZYKIT.md`). Bu üslupla üretilmiş varlıklar yalnızca boru hattı kanıtıdır, oyunun içeriği
değildir.

Görünüm artık şu belgelerde: `docs/design/DIRECTION_V2.md` §4 (bağlayıcı yön), `docs/ART_DIRECTION.md`
(kurallar, sayılar, renk dizileri, on anahtar kare, denetim listeleri) ve ilk sınama karesinin
ayrıntısı `docs/design/LOOK_FRAME_BRIEF.md`.

**English.** Decided this morning: technique B, "storybook cards" — soft, chunky, wonky solids with
hand-painted textures, fluffy card foliage, big-headed rigid-part puppets with ball joints and dot
eyes, a large-sensor depth of field that read as a miniature — with grafts from technique A (rock
sculpting, meadow dressing, far-layer colour).

Retired the same evening, after the owner's instruction that the game must not look like a game for
small children: story and world are for adults. A toy look cannot carry a story of loss and time:
big heads and dot eyes take emotion away from posture; candy colour drowns the hour-light in a
world whose colour should belong to the light; the miniature depth of field makes every frame a
model on a table.

What survives is infrastructure, not style: the export proof, the glTF contract, the texture cache
and the card-foliage technique live on in `pipeline/cozykit` (`docs/COZYKIT.md`); assets made in the
old style are pipeline proofs only.

The look now lives in `docs/design/DIRECTION_V2.md` §4 (binding), `docs/ART_DIRECTION.md` (the rules,
numbers, palettes, key frames and checklists) and `docs/design/LOOK_FRAME_BRIEF.md` (the first frame
in the new look).
