# Gündöndü · Sunturn

Dünyayı gezen sıcacık bir 2.5D macera-bulmaca oyunu. Lale ve sırtında mum fenerli yaşlı
kaplumbağası Lokum, dedesinin durmuş kasaba saatini yeniden çalıştırmak için günün on iki
saatini dünyanın on iki köşesinden toplar. İmza mekanik: usturlapla **gökyüzünü çevirip saati
ileri geri almak**.

Unreal Engine 5 projesi (`Sunturn/`). Oyun mantığı taşınabilir bir C++ çekirdeğinde, içerik
kodla (Blender) üretiliyor.

## Durum
Proje yapım aşamasında — **henüz oynanabilir değil.** Tasarım, ses seti, sanat stili kararı ve
çekirdeğin temeli hazır. Unreal kabuğunun deneme sahnesi ("probe") yazıldı, taklit derleyici ve
üç ayrı incelemeyle doğrulandı; şimdi ilk gerçek derleme senin bilgisayarında yapılıyor.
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
| İlk görseller (stil denemeleri) | `previews/_explore/` |
| Müzikler ve sesler | `Sunturn/SourceAssets/audio/` · rapor: `docs/AUDIO.md` |
| Teknik mimari | `docs/TECH_SPEC.md` |
| Deneme sahnesinin durumu ve riskleri (İngilizce) | `docs/SHELL_PROBE_STATUS.md` |

## Yeni bir Claude oturumunda devam etmek
Bu depoyu ve `claude/quirky-pascal-11u958` dalını seçip yeni oturuma şunu yaz:

> HANDOFF.md dosyasını oku ve kaldığın yerden devam et. Büyük bir adıma başlamadan önce bana
> kaç ajan çalışacağını ve ne kadar süreceğini söyle.

Önceki oturumların konuşma geçmişi taşınmaz; gereken her şey bu depoda yazılıdır.

---

*English: Sunturn is a cozy 2.5D world-journey adventure built as an Unreal Engine 5 C++ project
with a portable, natively tested core. Not playable yet. State and next steps: `HANDOFF.md`;
owner's setup guide (Turkish): `docs/KURULUM.md`.*
