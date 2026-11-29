# Laboratuvarın hareketi üretilmiş bedeni giyiyor (çalışma) / The lab's motion wears a generated body (study)

**Sahibine (üç satır):**
1. Evet: oyundaki hareket, üretilmiş Lale'yi (2. turun h1 figürü) taşıyor; koşu, zıplama, vuruş, sırıkla atlama ve
   iniş, kapsüllerin yanında aynı adımlarla çizildi (`previews/character/body/`).
2. Bozuk olanlar adlarıyla yazıldı: en büyüğü boylar (laboratuvarın bacakları figürünkinden 16 cm uzun: sırığın
   ucu lambanın altında kalıyor) ve palto eteği (bacaklara yapışık, koşarken tahta gibi kalkıyor).
3. Bir sonraki adım: laboratuvar figürün ölçülerini alsın, palto eteğine kendi kemiklerini ve yaylarını verelim;
   bunun için yeni üretim gerekmiyor.

*(English: yes, the motion carries the generated heroine; the faults are named below; the next step needs no new
generation.)*

Brief: `docs/handoff/briefs/body_wear_study.md`. Progress log: `docs/handoff/reports/body__wear_PROGRESS.md`.
Code: `pipeline/body/`. Strips: `previews/character/body/`.

## The one command that rebuilds the strips

```sh
cd /home/user/myfirst2dgame && nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/strips.py
```
(builds our dumper if missing, decodes the figure, writes its rest pose, renders every cell on one CPU thread and
lays out `previews/character/body/h1_<strip>_<game|close>.jpg`; about 30 min. `--strips strike --sizes close` for
one; `--tag h2 --source <abs path to rigged_export.glb>` for another figure; `--samples` sets the render quality.)
The solve's checks: `/opt/sunturn/venv/bin/python pipeline/body/test_solve.py`.

REPORT_BODY
