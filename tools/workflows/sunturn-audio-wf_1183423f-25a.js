export const meta = {
  name: 'sunturn-audio',
  description: 'Sunturn audio production: ElevenLabs music, ambience and foley; synthesised tuned bells and UI sounds; independent audio QA',
  phases: [
    { title: 'Produce', detail: 'generated music / ambience / SFX and synthesised tuned sounds', model: 'opus' },
    { title: 'QA', detail: 'independent measurement, loop-seam checks, fixes, final manifest', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'

const PREAMBLE = `
You are the audio lead on SUNTURN (Gündöndü), a cozy 2.5D side-scrolling world-journey adventure (an Unreal Engine 5
project whose content is produced on this Linux machine). FIRST read in full ${REPO}/docs/GAME_BIBLE.md (every
chapter brief in §6 and the audio notes in §7 — you are scoring THIS game) and ${REPO}/docs/TECH_SPEC.md (§2
environment, §6.3 audio contract, §11 working agreements). Never run state-changing git commands.
Python: /opt/sunturn/venv/bin/python (numpy, scipy, soundfile, pillow). ffmpeg and ffprobe are installed.
You cannot hear. So you verify with measurements and by LOOKING: render spectrogram / waveform images and inspect
them with the Read tool. Be rigorous about that — a sound nobody inspected is not done.
Tone of the whole soundtrack: warm, patient, tender, curious, a little funny. Never spooky, never frantic.
`

const ELEVEN_PROMPT = PREAMBLE + `
## Your task: generate the recorded-style audio with ElevenLabs and master it

### The service
api.elevenlabs.io is reachable; the network proxy injects the real credentials, so send any dummy value in the
xi-api-key header. The machine-readable API description is at https://api.elevenlabs.io/openapi.json — read the
entries for sound generation (POST /v1/sound-generation: text, duration_seconds, prompt_influence, loop, model,
output_format ...) and music (POST /v1/music: prompt, music_length_ms, instrumental options, output_format ...)
before you start, and use the best quality output format the account allows (it is a "pro" tier account;
fall back gracefully). Both endpoints were smoke-tested today and work.
BUDGET (hard): this is the owner's personal account. Read GET /v1/user/subscription (character_count) before
you start and after every 10 requests; the counter can lag by a minute. Stop generating if this run has consumed
more than 45,000 credits and report what is missing. Observed today: music about 15 credits per second, sound
effects about 12 per second. Never regenerate something whose final file already exists unless it failed QA.
Never send anything but sound descriptions to the service (no project or owner details).
Prompts must describe original instrumental music and sounds; never name artists, bands, films or games.

### What to produce (v1 scope: Prologue, chapters I, IV, IX, X, XII, Finale, plus shared sounds)
Design the list yourself from the bible; the director's minimum expectations:
1. MUSIC — one instrumental theme per chapter, 150–180 s (prologue and finale about 120 s), each with its own
   regional colour used with taste and restraint, slow, melodic, mostly acoustic, lots of air:
   prologue (pre-dawn, a single hesitant instrument, the clock is silent), Kapadokya dawn, Nile noon, Prague
   blue hour, snowy Japanese evening, arctic midnight, finale sunrise (the prologue melody blooming, full and
   joyful but still gentle). Plus: a main-menu / journal theme (about 90 s), the "light is caught" swell (10–12 s,
   glass and bells, a sigh of wonder), a postcard sting (5–6 s), a chapter-arrival motif (6–8 s).
   Music does not need to loop seamlessly (the game leaves silence between plays) but must begin and end
   gracefully: trim, add fades, no cut-off tails.
2. AMBIENCE LOOPS — 3 or 4 layers per chapter that the game cross-fades by hour and place, each 20–30 s and
   SEAMLESSLY looping (use the service's loop option if it exists AND ALSO verify / repair the seam yourself
   with an equal-power cross-fade of tail into head). Examples: pre-dawn town hush with far sea; dawn chorus;
   valley wind; village waking; river lapping; palm rustle and midday insects; cool stone interior air;
   evening city murmur; river under a bridge; quiet night street; snow-muffled wind; steaming stream; bamboo
   creaking under snow; arctic wind; fjord water and creaking boats; distant seabirds; town morning bustle.
3. POSITIONAL LOOPS — fountain, small fire, gas burner roar, stream, pouring water, clock ticking mechanism,
   turning gears, lapping at a wooden pier, steam vent, lantern flame. 8–15 s, seamless.
4. FOLEY AND ONE-SHOTS (0.3–4 s each, tight starts, clean tails) — footsteps for Lale on cobble, packed earth,
   grass, sand, temple stone, wooden planks, snow (4 variants each; generate a short walking take and slice
   individual steps if that gives better results) and tiny tortoise steps; hop and land; pick up, put down;
   wooden door, heavy stone door, gate latch, key turn; lever, crank, rope release, cart roll, pottery clink;
   match strike, candle catching, burner ignite, balloon fabric inflating; rooster crow, cat meow, cat purr,
   pigeon wing flurry, donkey, ibis, swans, snow monkey chatter, reindeer snort, puffin, whale blow; mirror
   pivot creak, water pour, shaduf creak and splash, sail flap, boat creak; gas lamp ignite, tram bell passing,
   gear click into place, clockwork ratchet, automaton whirr; snow sliding off a roof, bamboo shaking off snow,
   fruit splash, incense catching, heavy log swing, lighthouse mechanism rumble, lens wipe squeak, bucket-lift
   crank, distant fishing-boat horn; journal page turn, pencil scribble, paint brush on paper.
   (Tuned bells, chimes, clock strikes, astrolabe sounds and UI blips are being SYNTHESISED by a colleague —
   do not generate those.)

### Mastering (TECH_SPEC §6.3)
- Long loops and music: OGG Vorbis q6, 44.1 kHz stereo. Short sounds: WAV 16-bit 44.1 kHz (mono unless stereo
  matters). Music −18 LUFS integrated, ambience −24 LUFS, one-shots peak-normalised to −3 dBFS.
- Trim leading silence to under 10 ms on one-shots; fade tails; remove DC; gentle high-pass at 30 Hz.
- Files go to ${REPO}/Sunturn/SourceAssets/audio/<category>/<id>.ogg|.wav with categories music, ambience,
  loops, sfx. Ids are lowercase [a-z0-9_], prefixed mus_, amb_, loop_, sfx_; chapter-specific ones carry the
  chapter tag (pro, kap, nil, prg, jpn, kzy, fin), shared ones cmn.

### Engineering
- ${REPO}/pipeline/audio/sounds.json — the single source of truth: one entry per sound with id, category,
  prompt, duration, loop flag, variants, mastering target, chapter tag, and a short note on where the game uses it.
- ${REPO}/pipeline/audio/generate.py — idempotent CLI: reads sounds.json, skips sounds whose final file exists,
  calls the service with retries and backoff, keeps raw downloads in /tmp/sunturn-audio/raw/ (not in the repo),
  masters with ffmpeg, writes the files and updates ${REPO}/Sunturn/SourceAssets/audio/audio_manifest.json
  (id, file, category, loop, duration_s, lufs, peak_db, suggested base gain, chapter, note). Options to
  regenerate one id, to list, and --dry-run that prints the estimated credits.
- ${REPO}/pipeline/audio/analyze.py — measures duration, integrated LUFS (ffmpeg ebur128), true peak, leading
  silence, tail level, DC offset, and for loops a SEAM SCORE (level and spectral continuity between the last
  and first 50 ms, and click detection at the wrap point); renders a spectrogram + waveform PNG per sound into
  /tmp/sunturn-audio/inspect/ and contact sheets of them.
- Look at the contact sheets with the Read tool. Regenerate (budget permitting) or re-master anything that is
  silent, clipped, truncated, noisy in the wrong way, obviously the wrong kind of sound (e.g. a "footstep" that
  lasts 3 seconds, music where a one-shot was asked) or whose loop seam is audible in the numbers.
- Do not write to ${REPO}/Sunturn/Content/ (another team owns the runtime catalogue format; the manifest above
  will be converted later).
You write only inside: ${REPO}/pipeline/audio/ (not the synth/ subfolder), ${REPO}/Sunturn/SourceAssets/audio/
(not the synth category folders "tuned" and "ui"), /tmp/sunturn-audio/.
If the manifest file already exists (a colleague is adding synthesised sounds to it concurrently), merge by id —
read, update your entries, write back; never drop entries you do not own.

Final answer: counts per category, total duration, credits consumed (before / after numbers), the list of
anything missing or below standard with the reason, and notes for the game team on how the layers of each
chapter are meant to be mixed by hour.
`

const SYNTH_PROMPT = PREAMBLE + `
## Your task: SYNTHESISE the tuned and designed sounds with numpy (no external service)
These are the sounds where exact pitch, exact timing or perfect looping matters, so we build them from maths:
physical-ish models and careful sound design, not beeps. Aim for sounds that would not embarrass a professional:
inharmonic bell partials with individual decay times and slow beating, soft mallet transients, body resonances,
a little stereo width and a short tasteful early-reflection tail baked in, 24-bit internal precision rendered to
16-bit with dither.

### Instruments (each as individual note files across the range given; MIDI note in the manifest)
- bell_small     — small bright brass hand-bells / shop bells: C5–C7, pentatonic + full diatonic (C major).
- chime_glass    — soft glass / crystal chimes for the astrolabe and UI: C5–C7 diatonic.
- kalimba        — warm thumb piano for puzzle feedback: C4–C6 diatonic.
- music_box      — a busker's music box comb: C5–C7 diatonic.
- bell_bronze    — the great temple bell (deep, C2-ish fundamental with a long 12–15 s bloom and slow beating)
                   in three strike strengths, and its soft "log touch" pre-strike.
- bell_town      — the home town clock bell (mid-size tower bell, G3-ish), single strike and a quarter-chime
                   phrase, plus the clock's tick and tock (two distinct ticks) and a 10 s seamless ticking loop.
- bell_lokum     — Lokum's tiny shell bell: 6 slightly different tinkles.
- incense_chime  — the small weight-drop chimes of the incense clock: 5 notes of a pentatonic scale.
- astrolabe      — raise (a soft brass unfolding with a rising shimmer, 0.8 s), lower, a ratchet tick in 5 round-
                   robin variants, a seamless 4 s "turning" loop of soft ratchet + shimmer designed to be pitched
                   between 0.7x and 1.5x by the game, an "arc limit" soft stop, and "window found" (a held chord
                   that tells the player the hour is right).
- lens_caught    — the signature moment: a 9 s glass-harmonica-like swell opening into a major chord with bell
                   sparkles; also a 2.5 s short version.
- ui             — menu move, select, back, page turn shimmer, title-card whisper, error-less "not yet" (a gentle
                   wooden tock — the game has no fail sound), checkpoint.
- aurora_pad     — a 30 s seamless airy pad (slowly drifting partials) for the arctic sky.
- beam_hum       — a 6 s seamless warm hum / shimmer for sunbeams and the lighthouse beam.
- wind_gust      — 4 soft noise-based gust swells (filtered noise with moving formants), 3–5 s.

### Engineering
- ${REPO}/pipeline/audio/synth/ — a small library (oscillators, modal bell model, envelopes, filters, reverb,
  dither, writing) and one render script that regenerates everything deterministically.
- Output: ${REPO}/Sunturn/SourceAssets/audio/tuned/<id>.wav and .../ui/<id>.wav (WAV 16-bit 44.1 kHz; the two
  long seamless pads as OGG q6). Ids lowercase [a-z0-9_], e.g. tun_bell_small_c5, tun_bell_bronze_strike_2,
  ui_menu_move, tun_astrolabe_turn_loop.
- Manifest: merge your entries by id into ${REPO}/Sunturn/SourceAssets/audio/audio_manifest.json (a colleague
  is writing other entries concurrently: read, update yours, write back, never drop others'). Fields: id, file,
  category (tuned | ui), loop, duration_s, lufs, peak_db, midi_note (when tuned), suggested base gain, note.
- VERIFY and report: fundamental pitch of every tuned note by FFT / autocorrelation within ±5 cents; no clipping;
  tails reach silence (below −70 dB) before the file ends; loops are seamless (sample-accurate periodicity or a
  measured seam score); loudness consistent across a set (a scale must not have one loud note).
  Render spectrogram contact sheets into /tmp/sunturn-synth/inspect/ and LOOK at them with the Read tool:
  do the bells show distinct decaying partials? does the swell bloom? is the pad smooth? Iterate on the
  design at least three times for the bronze bell, the lens swell and the astrolabe set — they are signature
  sounds of the game.
You write only inside: ${REPO}/pipeline/audio/synth/, ${REPO}/Sunturn/SourceAssets/audio/tuned/,
${REPO}/Sunturn/SourceAssets/audio/ui/, the shared manifest (your entries), /tmp/sunturn-synth/.

Final answer: the inventory, the pitch-accuracy table summary, what you saw in the spectrograms, and honest
notes on which sounds you believe are strong and which are merely acceptable.
`

const QA_PROMPT = PREAMBLE + `
## Your task: independent AUDIO QA and finalisation
Two colleagues have produced audio: generated music / ambience / loops / sfx (pipeline/audio/generate.py,
sounds.json) and synthesised tuned / ui sounds (pipeline/audio/synth/). Everything is under
${REPO}/Sunturn/SourceAssets/audio/ with a shared audio_manifest.json. Trust nothing.

1. Write your OWN measurement script (${REPO}/pipeline/audio/qa.py) — do not reuse their analysis code:
   for every file: container / codec / sample rate / channels / bit depth, duration, integrated LUFS and true
   peak (ffmpeg ebur128), leading silence, tail level, DC offset, clipping count, spectral centroid and
   bandwidth, crest factor; for loops: seam score (waveform and spectral continuity across the wrap, click
   energy at the seam versus the neighbourhood) measured on a file that is concatenated with itself; for tuned
   notes: pitch error in cents; for footsteps and other one-shots: number of onsets (a single footstep must
   contain one event).
   Cross-check the manifest: every file listed exists; every file on disk is listed; ids unique and well-formed;
   fields consistent with measurements.
2. Produce spectrogram contact sheets (by category) under ${REPO}/previews/audio/ (JPG, modest size) and LOOK at
   them with the Read tool. Identify anything suspicious: silence, truncation, wrong kind of sound, loops with a
   visible discontinuity, music that starts or ends abruptly, harsh resonances, low-frequency rumble, vocals in
   music (formant bands that look like speech), sounds far longer or shorter than their purpose.
3. Fix what can be fixed by re-mastering (trim, fades, cross-fade repair of seams, loudness, filtering) using
   the colleagues' pipelines where sensible. For generated sounds that are simply wrong, regenerate with a
   better prompt through pipeline/audio/generate.py — hard budget for you: 8,000 credits on the owner's
   ElevenLabs account (check GET https://api.elevenlabs.io/v1/user/subscription before and after; any dummy
   xi-api-key header works, the proxy injects credentials). For synthesised sounds that fail (pitch, tails,
   seams), fix the synth code and re-render.
4. Check coverage against the bible: for each v1 chapter list the music, ambience layers, positional loops and
   foley its puzzles and set pieces need (walk through every beat and puzzle) and mark what exists. Missing
   essentials: generate them if the budget allows, otherwise list them.
5. Write ${REPO}/docs/AUDIO.md: the inventory by chapter, the intended mix (which ambience layers at which hours,
   suggested gains), how to add or regenerate a sound, credits consumed in total, and known weak spots.
6. Final manifest must be complete and consistent; total size of SourceAssets/audio reported (keep it lean:
   flag anything unusually large).
You may write inside: ${REPO}/pipeline/audio/, ${REPO}/Sunturn/SourceAssets/audio/, ${REPO}/previews/audio/,
${REPO}/docs/AUDIO.md, /tmp/sunturn-audioqa/.

Final answer: pass / fixed / still-failing counts, credits consumed, total size, coverage gaps per chapter,
and your honest assessment of overall quality risk given that nobody has listened to any of it.
`

phase('Produce')
log('Generating music / ambience / foley with ElevenLabs and synthesising tuned bells and UI sounds')
const [eleven, synth] = await parallel([
  () => agent(ELEVEN_PROMPT, { label: 'audio:elevenlabs', phase: 'Produce', model: 'opus' }),
  () => agent(SYNTH_PROMPT, { label: 'audio:synth', phase: 'Produce', model: 'opus' }),
])

phase('QA')
const qa = await agent(QA_PROMPT, { label: 'audio:qa', phase: 'QA', model: 'opus' })

return { eleven, synth, qa }
