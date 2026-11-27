# Yapay zekâ içerik beyanı (taslak) / AI-content disclosure (draft)

*For the Steam Content Survey section 3 ("Pre-Generated" AI content that ships and is consumed by players; excerpt in
`terms/2026-11-27_steam_content_survey_ai_excerpt.txt`) and any store or press page that asks. Draft of 2026-11-27 by
the technical director. The owner approves it before it is published (technology-production §6, M4): it is his
statement. Rule: say exactly what is true **at the time of submission**; update this file whenever a generator's role
changes; never claim less than the build contains.*

## Türkçe (önce)

**Önceden üretilmiş içerik.** Bu oyunun bazı içerikleri geliştirme sırasında yapay zekâ araçlarının yardımıyla
üretildi ve oyunun içinde yer alıyor:

- **3B modeller:** Bazı eşyaların ve karakterlerin ilk kaba biçimi bir metinden-3B'ye aracıyla (Tripo) üretildi; ardından
  biz yeniden ölçeklendirdik, sadeleştirdik, yeniden dokulandırdık, iskelet ekledik ve oyunun ışığına göre düzenledik.
  Binalar, sokak, arazi ve bitkiler kodla ve elle yapıldı.
- **Ses efektleri ve ortam sesleri:** Bir kısmı bir yapay zekâ ses aracıyla (ElevenLabs) üretildi; ardından biz kestik,
  döngüledik, ses düzeyini ayarladık. Akortlu sesler ve arayüz sesleri kodla sentezlendi.
- **Müzik:** [Karara göre doldurulacak — bugün: "Oyunun müziği yapay zekâ ile üretilmemiştir." YA DA "Müziğin bir kısmı
  bir yapay zekâ müzik aracıyla (ElevenLabs) üretildi ve düzenlendi."]
- **Metin, hikâye, karakterler, oyun tasarımı ve kod:** yapay zekâ destekli araçlarla birlikte yazıldı; her satır
  geliştiricinin yönetiminde ve onayıyla oyuna girdi. [Bu satırın mağazada yer alıp almayacağına sahibi karar verir; Steam
  formu verimlilik araçlarını değil oyuncunun tükettiği içeriği soruyor.]

**Oyun çalışırken üretilen içerik:** Yok. Oyun çalışırken hiçbir yapay zekâ hizmetine bağlanmaz ve hiçbir içerik üretmez.

Bütün üretilmiş içerik, diğer içerikle aynı biçimde gözden geçirildi; üçüncü kişilerin eserlerini, adlarını ya da
markalarını taklit etmek için kullanılmadı.

## English

**Pre-generated content.** Some content in this game was created with the help of AI tools during development and
ships with the game:

- **3D models:** the rough first form of some props and characters was generated with a text-to-3D tool (Tripo), then
  rescaled, simplified, re-textured, rigged and adjusted to the game's lighting by us. Buildings, the street, terrain and
  plants were made in code and by hand.
- **Sound effects and ambience:** some were generated with an AI audio tool (ElevenLabs), then cut, looped and levelled
  by us. Tuned sounds and interface sounds were synthesised in code.
- **Music:** [per the verdict — today: "The game's music was not generated with AI." OR "Some of the music was generated
  with an AI music tool (ElevenLabs) and arranged by us."]
- **Text, story, characters, game design and code** were written with AI-assisted tools; every line entered the game
  under the developer's direction and approval. [The owner decides whether this line appears on the store; the Steam
  form asks about content players consume, not efficiency tools.]

**Live-generated content:** none. The game never connects to an AI service and generates nothing while it runs.

All generated content was reviewed like any other content and was not used to imitate third parties' works, names or
brands.

## Facts behind each line (keep in step with the build)

| Line | Fact | Source |
|---|---|---|
| 3D | 7 of 63 shipped meshes start from a Tripo HD base (`chr_lale`, `chr_lale_bag`, `chr_neighbour`, `cmn_street_cat_loaf`, `cmn_tortoise`, `sat_shop_clock`, `sat_workshop_door`); the other 56 are Blender code | `Sunturn/SourceAssets/meshes/*/*.asset.json` → `generator` |
| Sound | 123 of 239 audio files are ElevenLabs sound generation; 105 synthesised; 11 music (retired) | `audio_manifest.json` |
| Music | the 11 ElevenLabs pieces are retired (`MUSIC_VERDICT.md`); new music source not decided (Q10) | — |
| Live | the shell links no network module (`Sunturn.Build.cs`: Core, CoreUObject, Engine, InputCore, SlateCore) | `Sunturn/Source/Sunturn/Sunturn.Build.cs` |
