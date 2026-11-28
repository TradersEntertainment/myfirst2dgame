"""The beats of the colour script, version 0 (provisional strip, 16 beats).

Sources: docs/design/saatli/STORY_V3.md (beat numbers in `story`), STORY_REVIEW.md section 1 (the beat board),
docs/design/CANON.md (dates: day N = 5 Oct + N; clocks back 31 Oct 02:00 -> 01:00), MECHANIC.md R7.1 (band
colours), SAATLI.md R16 (numeral hours; seams: morning flame + evening flame at a threshold at tan or gurup).
Every sky colour comes from hourkeys.py (the vista round's north table at the true sun altitude of the date).

Blender coordinates of the block-out set (scene metres): x east = screen right, y north = into the screen,
z up. The street front (facades) is the plane y = 3; the camera of the game looks north.

Fields
  id, act, story            beat id (CS-xx), act, STORY_V3 beat
  date, time                Turkish civil time 2004 (pipeline/sky gives the sun and moon)
  face                      the face of the day in play (PREMISE_V3 section 2)
  sky_override              a vista key forced when the seam's sky is turned by the astrolabe, not by the clock
  camera                    game | poster | high | east (see build.py)
  pools                     hour-light pools: (band, x, z, power, reach)   band names in BANDS
  practicals                electric or flame light that is not hour-light: (kind, x, y, z, power)
  windows                   fraction of far/near windows lit, and their kind (warm | tv | none)
  figures                   (kind, x, y)  lale | girl | girl_colour | karalti | sleeper | neighbour | bus
  wall_L                    the displayed median L of the lime wall in shade/ambient (ART_DIRECTION 5.4) - sets exposure
  mean_target               (lo, hi) target mean L of the displayed frame
  key, key_hex              what lights the frame and its colour (one readable key, ART 5.1)
  feel_tr, feel_en          one line of feeling
  caster                    (name, distance m toward the sun, shade height z at the facades): a NAMED near mass on
                            the sun's line, shadow only (one terrain for every frame: CANON's 1.05 deg east ridge,
                            which shades nothing once the sun is up; SAATLI 2.1/2.4 give the near masses)
  figs                      the parapet's fig branches on the near side of the street (SAATLI 2.1), shadow only
  door_sun                  keep the fig shadows off the blue door (the door catches the sun)

v1 (closing the review, 2026-11-28): CS08 is now the yedisi seam and CS09 Hayri's midnight patrol (STORY 10.1,
his hour 24:00) in place of the sleepwalker (5.2 is ~22:00 in the story, not midnight; it goes to phase 2 with
Cevdet's door lamp ROSE, R7.1: 08:00 is in the 05:45-08:30 band); CS15 and CS13 share the belfry camera (STORY
27.2, 40.6); CS16 is 07:35 (STORY 40.6-40.9: sunrise 06:58, the chime at 07:00, the bus, then the door); the
slope's street lamps are cold fluorescent tubes and no electric light stands near a seam (SAATLI 2.3, V37).
"""

BANDS = {  # MECHANIC R7.1
    "night": "#8AFFC8", "lavender": "#B4A8F0", "rose": "#FFA8B8", "whitegold": "#FFF2B0",
    "honey": "#FFB347", "blue": "#7EA2FF", "vermilion": "#FF5E3A",
}
PRACT = {  # ART_DIRECTION 5.3
    "flame": "#FFB46B", "bulb": "#FFD1A0", "window": "#FFC27E", "tv": "#A9BCFF", "fluor": "#E4F0E6",
    "tail": "#FF2A1A", "headlamp": "#FFF1D8", "lokma_fire": "#FF9A4A",
}

# anchors on the block-out set (x of a thing on the facade row y = 3)
LANTERN_X, LANTERN_Z = -1.3, 2.55      # Sabri's lantern (18:47) beside his blue door (x 0)
BLUE_DOOR_X = 0.0
SHOP_LAMP_X = 6.0                      # Cevdet's door lamp (8)
BAKERY_DOOR_X = -11.0                  # Rahmi's kneading-room door (4)
LANDING_X, LANDING_Z = 12.4, 3.9       # Meliha's landing lamp (9)
BRACKETS = (-13.5, -6.5, 4.4, 14.6)    # Sabri's bracket lamps on Muvakkit Yokusu (z 3.4)
BUS_STOP_X = 15.5
POLE = ("fluor", 9.0, 1.2, 4.6)          # the slope's street lamp: a cold tube on a pole (SAATLI 2.3, 2004)

BEATS = [
    dict(id="CS01", sky_gain=0.9, act="P", story="P1-P2", date="2004-10-07", time="05:17", face="gece (tan öncesi)",
         title_tr="Varış, 05.17", title_en="Arrival, 05:17", camera="poster",
         pools=[("honey", LANTERN_X, LANTERN_Z, 60, 3.2), ("lavender", -2.6, 0.35, 10, 1.2)],
         practicals=[("bulb", BAKERY_DOOR_X + 1.5, 2.6, 1.6, 25)],
         windows=(0.10, "warm"), figures=[("lale", -0.8, 1.6)],
         wall_L=0.23, mean_target=(0.20, 0.26), key="ay ve gök kubbesi / moon and sky dome (ART #8FA3C8, see 6.1)",
         key_hex="#678CCF",
         feel_tr="Uyku ile uyanıklık arası; her şey bekliyor, yalnız onun feneri sıcak.",
         feel_en="Between sleep and waking; everything waits, only his lantern is warm."),
    dict(id="CS02", sky_gain=0.7, act="P", story="Son Tur", date="2004-10-07", time="05:31", face="gece (tan öncesi)",
         title_tr="Son Tur: binilmeyen otobüs", title_en="Son Tur: the bus not taken", camera="game",
         pools=[("honey", b, 3.4, 22, 2.2) for b in BRACKETS] + [("honey", LANTERN_X, LANTERN_Z, 40, 3.0)],
         practicals=[("fluor", 21.0, -3.0, 1.9, 120), ("headlamp", 15.2, -3.0, 0.8, 300),
                     ("bulb", BUS_STOP_X, -1.0, 2.6, 40)],
         windows=(0.04, "warm"), figures=[("lale", 13.4, -1.2), ("bus", 21.6, -3.0)],
         wall_L=0.11, mean_target=(0.13, 0.19), key="pratikler / practicals (his six lamps)", key_hex="#FFB347",
         feel_tr="İki kapı arasında: evin kapısı ve otobüsün kapısı. Henüz değil.",
         feel_en="Between two doors, the house's and the bus's. Not yet."),
    dict(id="CS03", act="I", story="3.1", date="2004-10-08", time="13:00", face="öğle",
         title_tr="Mevlit, öğle: örtülü tabaklar", title_en="The mevlit at noon: covered plates", camera="game",
         pools=[], practicals=[], windows=(0.0, "none"),
         figures=[("lale", -2.2, 1.0), ("neighbour", BAKERY_DOOR_X + 0.6, 2.4)],
         wall_L=0.80, mean_target=(0.55, 0.65), key="güneş, yüksek / the sun, high", key_hex="#FFF3E2",
         feel_tr="Sert, kısa gölgeler; kimse saklanamaz. Yas gündüz, herkesin önünde.",
         feel_en="Hard short shadows; nobody can hide. Grief by day, in front of everyone."),
    dict(id="CS04", act="I", story="3.3 (cover)", date="2004-10-08", time="18:31", face="akşam (gün batımı)",
         title_tr="İlk akşam, kapak: onun kibriti", title_en="The first dusk, the cover: his match",
         camera="poster", caster=("the house up the hill to the west (SAATLI 2.1, 2.4)", 25.0, 2.4),
         pools=[("honey", LANTERN_X, LANTERN_Z, 70, 3.2)], practicals=[("flame", -0.9, 2.2, 1.55, 6)],
         windows=(0.03, "warm"), figures=[("lale", -0.8, 1.7)],
         wall_L=0.40, mean_target=(0.40, 0.52), key="gök, batıdan alçak altın / sky, low gold from the west",
         key_hex="#F3BF91",
         feel_tr="Kapılar batıdaki evin gölgesinde, üst cepheler altın; ilk kez kendi eliyle yaktığı ateş.",
         feel_en="The doorways in the shade of the house to the west, the upper fronts gold; the first fire she strikes herself."),
    dict(id="CS05", act="I", story="3.4", date="2004-10-08", time="21:05", face="akşam",
         title_tr="Akşam koşusu: fırının dış merdiveni", title_en="Evening run: the bakery's outside stair",
         camera="game",
         pools=[("honey", -12.2, 3.2, 26, 2.0), ("honey", BRACKETS[1], 3.4, 26, 2.2)],
         practicals=[POLE + (70,), ("window", BAKERY_DOOR_X, 2.95, 1.2, 30)],
         windows=(0.35, "tv"), figures=[("lale", -12.6, 1.8), ("karalti", -14.2, 2.4)],
         wall_L=0.15, mean_target=(0.20, 0.26), key="pratikler + mavi gök / practicals + blue sky",
         key_hex="#FFD1A0",
         feel_tr="Ayak sesleri, nefes; karaltı ışığı yutuyor. Akşam koşulur.",
         feel_en="Footsteps, breath; the karaltı swallows the light. Evening is run."),
    dict(id="CS06", act="I", story="4.2 (seam 1)", date="2004-10-09", time="21:30", face="tan dikişi",
         sky_override="N3",
         title_tr="İlk dikiş: ikinci yoğurma sesi", title_en="The first seam: the second rhythm of kneading",
         camera="game",
         pools=[("lavender", BAKERY_DOOR_X - 1.1, 1.5, 1200, 2.6), ("night", BAKERY_DOOR_X + 1.1, 1.5, 1200, 2.6)],
         practicals=[],   # no electric light within reach of a seam (SAATLI V37); the pools are the only colour
         windows=(0.0, "none"), figures=[("lale", BAKERY_DOOR_X - 2.4, 1.6), ("karalti", BAKERY_DOOR_X + 1.6, 2.2)],
         wall_L=0.14, sky_gain=0.45, mean_target=(0.28, 0.36), key="çevrilmiş gök, şafak / the turned sky, dawn", key_hex="#958EA2",
         feel_tr="Durgun bir ürperti: iki ışık eşikte değiyor, un tozu havada asılı.",
         feel_en="A still shiver: two lights touch at the threshold, flour dust hangs in the air."),
    dict(id="CS07", act="I", story="4.1 / 5.1", date="2004-10-10", time="08:35", face="sabah",
         title_tr="Ana caddede sabah: kepenkler açılıyor", title_en="Morning on the main street: shutters up",
         camera="game", sun_hex="#FFF0DC", figs=True, pools=[], practicals=[], windows=(0.0, "none"),
         figures=[("lale", 3.2, 1.2), ("neighbour", SHOP_LAMP_X + 1.0, 2.5)],
         wall_L=0.70, mean_target=(0.50, 0.60), key="güneş, doğudan yalayarak; incir gölgesi sokakta / raking sun from the east; fig shade on the street",
         key_hex="#EDD3B0",
         feel_tr="Serin, berrak, iş başı: düşünmenin saati.",
         feel_en="Cool, clear, everyone at work: the hour for thinking."),
    dict(id="CS08", act="I", story="7.1 (yedisi)", date="2004-10-12", time="18:56", face="gurup dikişi",
         title_tr="Yedisi: lokma dumanında dikiş", title_en="The seventh day: a seam in the lokma smoke",
         camera="game",
         pools=[("rose", SHOP_LAMP_X - 1.1, 1.4, 200, 2.4), ("blue", SHOP_LAMP_X + 1.1, 1.4, 200, 2.4)],
         practicals=[("lokma_fire", -3.0, 0.0, 0.5, 70)],   # no electric light near a seam (SAATLI V37)
         windows=(0.12, "warm"), figures=[("lale", SHOP_LAMP_X - 2.6, 1.4), ("karalti", SHOP_LAMP_X + 1.4, 2.2),
                                          ("neighbour", -3.6, 0.6)],
         smoke=True,
         wall_L=0.32, mean_target=(0.32, 0.42), key="gurup göğü, Venüs kuşağı / dusk sky, the Belt of Venus",
         key_hex="#887B8C",
         feel_tr="Komik ve sıcak: kızgın yağ, kalabalık, iki dondurma borcu.",
         feel_en="Funny and warm: hot oil, a crowd, two ice creams owed."),
    dict(id="CS09", sky_gain=0.75, act="I", story="10.1 (Hayri's patrol)", date="2004-10-14", time="00:05", face="gece yarısı",
         title_tr="Devriye, 24.00: bekçinin yeşili", title_en="The patrol, 24:00: the watchman's green", camera="game",
         pools=[("night", -2.4, 1.55, 40, 2.4), ("rose", SHOP_LAMP_X, 2.6, 220, 2.8)],
         practicals=[POLE + (35,)],
         windows=(0.02, "warm"), figures=[("lale", -2.0, 1.4), ("karalti", -6.5, 2.4)],
         wall_L=0.09, mean_target=(0.14, 0.19), key="Hayri'nin yeşil feneri / Hayri's green lantern (24:00)",
         key_hex="#8AFFC8",
         feel_tr="En derin saat: yeni ay, kapalı panjurlar; elinde bir ölünün devriyesi, kapıda unutulmuş bir sabah.",
         feel_en="The deepest hour: new moon, shutters shut; a dead man's round in her hand, a morning left burning at a door."),
    dict(id="CS10", act="II", story="10.1 (Ramazan)", date="2004-10-15", time="03:50", face="gece (sahur)",
         title_tr="İlk sahur: davul ve mutfaklar", title_en="The first sahur: the drum and the kitchens",
         camera="poster",
         pools=[("night", 2.5, 1.6, 30, 2.4)],
         practicals=[POLE + (40,)],
         windows=(0.85, "warm"), figures=[("neighbour", 1.6, 0.6), ("neighbour", 3.0, 0.4)],
         wall_L=0.21, mean_target=(0.20, 0.26), key="mutfak pencereleri / kitchen windows", key_hex="#FFC27E",
         feel_tr="Kasaba içeriden yanıyor; karanlıkta bir sofra kuruluyor.",
         feel_en="The town is lit from inside; a table is being laid in the dark."),
    dict(id="CS11", act="II", story="day 16, first rain", date="2004-10-21", time="18:20", face="akşam (yağmur)",
         title_tr="İlk yağmur: fener alacakaranlıktan ayrıldı", title_en="The first rain: the lantern stands apart",
         camera="game", rain=True,
         pools=[("honey", LANTERN_X, LANTERN_Z, 50, 3.0)],
         practicals=[POLE + (60,)],
         windows=(0.10, "warm"), figures=[("lale", 3.5, 0.6)],
         wall_L=0.23, mean_target=(0.28, 0.34), key="bulutlu gök, dağınık / overcast sky, diffuse",
         key_hex="#6E7380",
         feel_tr="Islak taş, kurşuni hava; onun saati artık akşama uymuyor ve kimse söylemiyor.",
         feel_en="Wet stone, lead-grey air; his hour no longer matches the dusk and nobody says so."),
    dict(id="CS12", act="II", story="Meliha (seam, shiver 3)", date="2004-10-25", time="18:34", face="gurup dikişi",
         title_tr="Beyaz: makasın tek kesişi", title_en="White: one snip of the shears", camera="game",
         pools=[("whitegold", LANDING_X - 1.1, LANDING_Z, 120, 2.8), ("vermilion", LANDING_X + 1.1, LANDING_Z, 120, 2.8)],
         practicals=[], cloths=True,
         windows=(0.0, "none"), figures=[("lale", LANDING_X - 2.6, 1.4), ("karalti", LANDING_X + 1.2, 2.4)],
         wall_L=0.37, mean_target=(0.38, 0.45), key="gurup göğü + iki saat / dusk sky + two hours",
         key_hex="#DFAB7F",
         feel_tr="Ağır ve doymuş: oyunun en yoğun rengi, en sessiz anı.",
         feel_en="Grave and saturated: the game's most intense colour, its quietest moment."),
    dict(id="CS13", sky_gain=0.75, act="III", story="27.2", date="2004-10-31", time="05:17", face="gece (saatler geri)",
         title_tr="Saatler geri: kuleden, durakta bir kız", title_en="Clocks back: from the belfry, a girl at the stop",
         camera="belfry",
         pools=[], practicals=[("bulb", BUS_STOP_X, -1.0, 2.45, 400)],
         windows=(0.85, "warm"), figures=[("girl", BUS_STOP_X - 0.4, -1.1)],
         wall_L=0.26, mean_target=(0.25, 0.31), key="ay, gümüş / the moon, silver (ART #B7C3D9, see 6.1)",
         key_hex="#809FD7",
         feel_tr="Tekinsiz ve soğuk: oyunun en soğuk karesi; mutfaklarda sahur, aşağıda kendi on sekiz yaşı.",
         feel_en="Uncanny and cold: the coldest frame; sahur in the kitchens, below, her own eighteenth year."),
    dict(id="CS14", sky_gain=0.75, act="III", story="39.3-39.5", date="2004-11-13", time="19:10", face="akşam (söndürme)",
         title_tr="Feneri söndürme, 19.10", title_en="Putting out the lantern, 19:10", camera="game",
         # his lantern closing; two of Feride's five wedding lamps on their brackets (HOUSEHOLDS F1: 06.00 by the
         # bakery = rose, 20.00 lit from Cevdet's door = blue); seven door flames lit at the real sunset 17:00
         # (honey band 15:30-19:30) in the thresholds' niches (STORY 39.3)
         pools=[("honey", LANTERN_X, LANTERN_Z, 22, 1.8), ("rose", BAKERY_DOOR_X + 1.6, 3.0, 140, 3.0),
                ("blue", 11.6, 3.0, 900, 3.6)],
         practicals=[("flame", x, 2.95, 2.35, 3) for x in (-12.4, -8.8, -5.2, 2.2, 5.0, 8.6, 11.8)],
         windows=(0.04, "warm"), figures=[("lale", -0.9, 2.2)],
         wall_L=0.07, mean_target=(0.13, 0.18), key="onun feneri, kapanan / his lantern, closing", key_hex="#FFB347",
         feel_tr="Nefes verir gibi: en karanlık, en sade kare; yedi kapı alevi yerinde, düğün fenerleri uzakta.",
         feel_en="Like a breath let out: the darkest, plainest frame; seven door flames where they belong, the wedding lamps away."),
    dict(id="CS15", act="IV", story="40.6", date="2004-11-14", time="07:00", face="şafak (ilk gün doğumu)",
         title_tr="İlk gün doğumu: güneş durağa ulaşıyor", title_en="The first sunrise: the sun reaches the bus stop",
         camera="belfry", pools=[], practicals=[],
         windows=(0.12, "warm"), figures=[("girl", BUS_STOP_X - 0.4, -1.1), ("bus", 8.5, -3.0)],
         wall_L=0.60, mean_target=(0.40, 0.50), key="güneş, sırtı yeni aşmış, arkadan / the sun just over the ridge, behind",
         key_hex="#FFB27A",
         feel_tr="Kırk günden sonra ilk güneş, kuleden: damlar ve durak altın, gölgeler upuzun; teselli, ama tatlı değil.",
         feel_en="The first sun after forty days, from the belfry: roofs and the bus stop gold, shadows very long; consolation without sweetness."),
    dict(id="CS16", act="IV", story="40.9", date="2004-11-14", time="07:35", face="sabah (Bayram)",
         title_tr="Bayram sabahı: mavi kapı açık", title_en="Bayram morning: the blue door open", camera="game",
         figs=True, door_sun=True,
         pools=[], practicals=[], door_open=True,
         windows=(0.0, "none"), figures=[("lale", 1.2, 2.4), ("neighbour", -4.5, 1.6), ("neighbour", 5.5, 1.0)],
         wall_L=0.44, mean_target=(0.38, 0.46), key="ilk güneş, alçak, incir gölgesinin üstünde / the first sun, low, over the fig shade",
         key_hex="#FFD9B0",
         feel_tr="Sıradan bir sabah, ilk kez: üst cepheler ışıkta, sokak hâlâ serin; kapı açık, saat işliyor.",
         feel_en="An ordinary morning, for the first time: the upper fronts in the sun, the street still cool; the door open, the clock ticking."),
]
