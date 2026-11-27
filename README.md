# Gündöndü · Sunturn

Yetişkinler için, zaman, kayıp ve bırakabilmek üzerine atmosferik bir 2.5D yolculuk ve bulmaca
oyunu. Lale, kendisini büyüten dedesi — kasabanın muvakkiti — öldükten sonra Saatli'ye döner.
Atölyenin kapısındaki fener hâlâ onun son akşamıyla yanmaktadır. Lale o ateşi, dedesinin yaşlı
kaplumbağası Lokum'un sırtındaki fenere alır ve dedesinin defterindeki on iki borcu ödemek için
dünyanın on iki saatine doğru yola çıkar.

İmza mekanik: **"Ateş, yakıldığı saati unutmaz."** Gökyüzünü usturlapla çevirirsin; ama her
alev kendi saatini taşır ve ışığının değdiği yer o saatte yaşar. Yön belgesi:
[`docs/design/DIRECTION_V2.md`](docs/design/DIRECTION_V2.md).

Unreal Engine 5 projesi (`Sunturn/`). Oyun mantığı taşınabilir bir C++ çekirdeğinde, içerik
kodla (Blender) üretiliyor.

## Durum
Proje yapım aşamasında — **henüz oynanabilir değil.** Unreal kabuğunun deneme sahnesi senin
bilgisayarında gerçek motorla derlendi ve fotoğraflandı; çekirdeğin gökyüzü ve animasyon
modülleri bitti; yeni mekaniğin tasarımı yazıldı. 27 Kasım akşamı yön değişti: oyun artık
yetişkinlere yönelik, sinematik bir görünümle yapılıyor (eski "oyuncak" görünüm bırakıldı).
Ayrıntılı durum ve sıradaki adımlar: [`HANDOFF.md`](HANDOFF.md).

## Bilgisayarında denemek
Adım adım Türkçe rehber: **[`docs/KURULUM.md`](docs/KURULUM.md)** (Unreal Engine 5.8 ve Visual
Studio 2022 kurulumu, projeyi indirmek, `Sunturn\Derle.bat` ile derlemek, Play, bana
gönderilecek dosyalar).

## Nereye bakmalı
| Ne | Nerede |
|---|---|
| Oyunun tamamı (hikâye, bölümler, bulmacalar) | `docs/GAME_BIBLE.md`, `docs/chapters/` |
| Kurulum ve ilk deneme rehberi | `docs/KURULUM.md` |
| Eski stil denemeleri ve Tripo denemeleri | `previews/_explore/` |
| Müzikler ve sesler | `Sunturn/SourceAssets/audio/` · rapor: `docs/AUDIO.md` |
| Teknik mimari | `docs/TECH_SPEC.md` |
| Deneme sahnesinin durumu ve riskleri (İngilizce) | `docs/SHELL_PROBE_STATUS.md` |

## Yeni bir Claude oturumunda devam etmek
Bu depoyu ve `claude/quirky-pascal-11u958` dalını seçip yeni oturuma şunu yaz:

> HANDOFF.md dosyasını oku ve kaldığın yerden devam et. Büyük bir adıma başlamadan önce bana
> kaç ajan çalışacağını ve ne kadar süreceğini söyle.

Önceki oturumların konuşma geçmişi taşınmaz; gereken her şey bu depoda yazılıdır.

---

*English: Sunturn is an atmospheric 2.5D journey for adults (time, loss, letting go) built as an Unreal Engine 5 C++ project
with a portable, natively tested core. Not playable yet. State and next steps: `HANDOFF.md`;
owner's setup guide (Turkish): `docs/KURULUM.md`.*
