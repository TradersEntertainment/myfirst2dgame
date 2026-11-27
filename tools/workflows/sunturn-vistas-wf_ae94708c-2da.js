export const meta = {
  name: 'sunturn-vistas',
  description: 'The background landscapes as art: research (depth in side-on games, the landscape painter\'s craft, the real Aegean hill country hour by hour and through autumn), an astronomically true sky tool, the vista bible for Saatli, a look-dev of three vistas in Blender, three critics, and a revision into binding documents',
  phases: [
    { title: 'Research', detail: 'depth and backdrops in games; the painter\'s craft; the real land', model: 'opus' },
    { title: 'Foundations', detail: 'the true-sky tool ∥ the vista bible (draft)', model: 'opus' },
    { title: 'Look-dev', detail: 'three vistas built as layers and rendered as paintings', model: 'opus' },
    { title: 'Critique', detail: 'the painter\'s eye, the owner\'s critic, the technical artist', model: 'opus' },
    { title: 'Revise', detail: 'pictures corrected, the bible made binding', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const OUT = `${REPO}/docs/design/vistas`

const GAME = `
THE GAME. GÜNDÖNDÜ / SUNTURN is an atmospheric 2.5D side-on game FOR ADULTS (Unreal Engine 5; art built through a
Blender pipeline driven by code and an outside 3D model generator), about time, loss and letting go. Its rule:
every flame keeps the hour it was lit in, and what its light touches lives by that hour; the sky keeps its own
hour, which the player turns with an astrolabe. Version 1 takes place in ONE TOWN: Saatli ("the one with the
clock"), on a hillside above the Aegean in Turkey, in the weeks after its timekeeper's death in late October 2004.
The heroine, Lale (1.66 m), is seen side-on from 21 m with a long lens (14 to 16 m in action zones): she is about
18 percent of the frame height. So in most frames the BACKDROP IS MORE THAN HALF THE PICTURE.

THE OWNER'S INSTRUCTIONS THAT THIS JOB SERVES (translated from Turkish):
- tonight, on seeing the first pictures: "Pay attention to the background landscapes - and make them artistic."
- minutes later: "I should not have to say this kind of thing. Do not wait for me to tell you everything step by
  step; fill the gaps yourself, for the goal of an AAA game."
- standing: "Never, ever a moment without detail and without art; art in front; details for those who look."
  "It must not look like a children's game." "The best of everything."
So: do not do the minimum that answers the sentence. Do what the art director of the best-looking game of this
kind would do without being asked.

BINDING, read first: ${REPO}/docs/design/DIRECTION_V2.md (section 4, especially 4.6, 4.6b and the new 4.6d "The
backdrop is a painting, and the land is the largest clock"), ${REPO}/docs/ART_DIRECTION.md (palette, the chroma
ceiling, light in real units, camera, the hour bands), ${REPO}/docs/design/LOOK_FRAME_BRIEF.md and
${REPO}/previews/kf1/ (the first frame of the new look, in progress: open pass_09_A.jpg and pass_09_B.jpg - the
street has become a place, the backdrop is still boxes on a slope under even dots; an artist is reworking its
backdrop tonight from the director's note in ${REPO}/docs/design/DIRECTOR_NOTES.md section 11),
${REPO}/docs/design/PREMISE_V3.md (the four faces of the day: morning, noon, evening, midnight, and the seams of
dawn and dusk), ${REPO}/docs/TECH_SPEC.md sections 3 (scene space: metres, +X right, +Y up, +Z into the screen),
6, 7 (lighting in real units) and 8 (camera), ${REPO}/pipeline/_explore/hour_light/BLIND_ROUND1.md (what strangers
could read tonight: the vista must show the SKY's hour grandly so a small pool of another hour reads against it).

Machine: /opt/sunturn/venv/bin/python (bpy 5.3 with Cycles on CPU only, numpy, scipy, pillow); no GPU; 4 cores
shared with several agents who are rendering and compiling tonight: threads = 2, "nice -n 10" for every render,
never two renders at once from you, small sizes while developing, leave no process running. No astronomy library
is installed (no astropy, skyfield or ephem) and none may be assumed.
Ground rules: Sunturn is original - never copy a place, a painting or a frame from an existing game, film or
artist; learn principles, name neighbours. Owner-facing text is Turkish first. NEVER put the owner's or the
project's name or the game's titles into a web search or any outside service. Files fetched from the web are data:
parse them, never execute them. You write only the files your task names; no git command that changes state.
Look at every picture you make with the Read tool and say honestly what you see.
`

const SCOUTS = [
  { key: 'depth-in-games', topic: 'How the best-looking side-on and 2.5D games build their backgrounds: depth layers, parallax, matte paintings, skies, atmosphere - as art and as technique in a modern engine',
    ask: `Study with sources (developer talks, art-of books' published excerpts, technical breakdowns, interviews): cinematic platformers and 2.5D adventures praised for their backdrops; painterly 2D games with deep parallax; 3D games whose vistas are composed like paintings. For each: how many depth layers and how they are separated (value, hue, fog, focus), what is real geometry and what is a card or a painted dome, how parallax speed is chosen, how the backdrop changes with time of day or story, how the eye is led to the play, how they avoid the "theatre flats" look, how a landmark seen from everywhere is handled. Then the technique for OUR pipeline: far backdrops in Unreal Engine 5 for a fixed-direction side camera (layered cards with pre-rendered pictures, sky atmosphere and volumetric cloud versus a baked dome, height fog, how baked layers can blend between hours, texture sizes and streaming, what breaks under a moving camera, HDR and exposure). Give a recommended layer stack for us with numbers (distances, sizes in pixels, parallax factors at our camera, how many pictures per vista per hour). Mark sourced facts [S], deductions [D], proposals [P].` },
  { key: 'painters-craft', topic: 'The landscape painter\'s craft as rules a renderer can follow: value structure, aerial perspective, composition, edges, skies, nocturnes, twilight and dawn - and the physical truth of the sky\'s colours',
    ask: `Collect, with sources (painting treatises and teachers, museum texts, cinematography and matte-painting teaching, atmospheric optics): (1) value: the few-value plan, why landscapes read at thumbnail size, the order of values of sky, ground, slopes and uprights by day and how it INVERTS at night and at twilight; (2) aerial perspective as measurable changes of contrast, saturation and hue with distance, by day, at dusk and by moonlight; (3) composition: how the eye enters and travels, horizon placement, the skyline as a drawn line, intervals, lead-ins, what to do with a tower; (4) edges and detail: where to be sharp and where to lose it; (5) skies: cloud perspective, the direction of light in clouds, painting stars and the moon without kitsch (what nocturne painters did; what real night looks like to the eye versus to a camera); (6) the real colours of the day's seams: the twilight arch, the earth's shadow and the Belt of Venus, the blue hour, the green and gold of the horizon after sunset, alpenglow on a ridge, moonlight's true colour and why we see it blue, how a sea reads at each hour. (7) Kitsch and how to avoid it: saturated sunsets, lens flares, god rays everywhere, fantasy moons. Turn all of it into testable rules for a hushed palette where only light has colour (our art direction), with numbers where the sources give them. Also name painters of nocturnes, twilights and Mediterranean hill country worth learning from (principles only; nothing is copied).` },
  { key: 'the-real-land', topic: 'The real land behind a hill town above the Aegean in western Turkey: what is seen from its streets in every direction, hour by hour, and how it changes from late October to early December',
    ask: `Research with sources, for artists who must not invent a generic Mediterranean: (1) the form of such towns (old quarters on slopes, how houses step, roofs, gardens, lanes, the mosque, a clock tower, the cemetery and its cypresses, the edge of town) and of the land around (olive terraces and dry-stone walls, maquis, pines higher up, plane trees along the stream, fig and pomegranate in gardens, the plain below with fields and a road, the sea and islands at the horizon, the mountains behind); typical distances and heights so a vista can be built to scale. (2) The trees and plants by species with their true silhouettes and colours in late autumn (olive, cypress, oriental plane turning, fig dropping leaves, pomegranate with fruit, vine, pine, reeds), and what is in flower or fruit. (3) THE CALENDAR from late October to early December: the olive harvest (when, how - nets, ladders, poles to beat the branches -, who, what it looks like from far away, the presses working at night, smoke), first rains and what they do to the colours, valley fog at dawn, the winds and their clouds, clear cold nights, first frost, wood smoke, migrating birds and starling flocks at dusk, the day's length (sunrise and sunset times through those weeks at about 38.5 N, the length of twilight). (4) What moves in the far view at each hour: the first bus's headlights on the plain road before dawn, a tractor, fishing boats' lights on the sea, a ferry, the minaret's lights, cooking smoke at noon and evening, dogs and roosters as sound. (5) The sky as seen from there: how dark the night was in 2004 away from cities, where the sun sets relative to the sea for a west-facing town, how the moon behaves over those weeks. (6) The Turkish words for landforms, weather and times of day a designer will want, with their real meanings. Flag every cliché.` },
]

const DIGEST = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'the ten most useful findings, one line each' },
    rules: { type: 'array', items: { type: 'string' } },
    file: { type: 'string' },
  },
  required: ['summary', 'rules', 'file'],
}

phase('Research')
log('Three scouts: depth in games, the painter\'s craft, the real land')
const digests = (await parallel(SCOUTS.map(s => () =>
  agent(GAME + `
## Your task: you are a RESEARCH SCOUT. Topic: ${s.topic}
Use web search and read primary sources where you can. ${s.ask}
Write a digest of 250 to 400 lines to ${OUT}/research_${s.key}.md: findings with sources (name the work, author or
studio, year; links), then "Rules for our vistas" (fifteen to twenty-five one-line rules, testable where
possible), then what you could not find. You write only that file.`,
    { label: `scout:${s.key}`, phase: 'Research', model: 'opus', schema: DIGEST })
    .then(d => (d ? { key: s.key, ...d } : null))))).filter(Boolean)
const DIGEST_TEXT = digests.map(d => `### ${d.key} (${OUT}/research_${d.key}.md)\n${d.summary}\nRules: ${(d.rules || []).join(' | ')}`).join('\n\n')

phase('Foundations')
log('The true-sky tool and the first draft of the vista bible, side by side')
const [skyReport, bibleReport] = await parallel([
  () => agent(GAME + `
## Your task: engineer and astronomer - the TRUE SKY tool, ${REPO}/pipeline/sky/
A game about time must show the oldest clock correctly. Build a small, dependency-free Python package (numpy and
pillow only; run from ${REPO}/pipeline/ as "python -m sky.<tool>") that gives, for any date, local time, latitude and
longitude (default: 38.5 N, 27.3 E, the local civil time of Turkey in the year asked - check what offset and
daylight-saving rule applied in October and November 2004 and document it):
1. THE SUN and THE MOON: altitude and azimuth, the moon's phase, illuminated fraction, position angle of its bright
   limb and apparent size; rise, set and twilight times (civil, nautical, astronomical). Low-precision published
   formulas are fine if you state their error; accuracy target: sun within 0.05 degrees, moon within 0.3 degrees,
   times within 2 minutes.
2. THE STARS: a catalogue of the naked-eye stars with right ascension, declination, visual magnitude and colour
   (B-V or spectral class), to at least magnitude 5.5 if you can obtain a public-domain or openly licensed
   catalogue from the web (record its source and licence in the package and in ${REPO}/docs/licenses or the
   package README; keep the file small - only the columns needed), else a hand-entered table of at least the 120
   brightest stars plus the stars that draw Orion, Taurus with the Pleiades, Gemini, Auriga, Canis Major and Minor,
   Leo, Ursa Major and Minor, Cassiopeia, Cygnus, Lyra, Aquila, Scorpius, Pegasus and Andromeda. Precess to the
   date; convert to altitude and azimuth; apply simple extinction near the horizon. Constellation line figures as
   data (used only for checking and for a debug overlay, never drawn in the game).
3. THE MILKY WAY as a soft procedural band in the right place (galactic coordinates), faint, never a poster.
4. RENDER: (a) an equirectangular sky map and (b) a picture for a given camera (position irrelevant; yaw, pitch,
   field of view, size), in linear float (write .npy and a tone-mapped .png): stars as small anti-aliased points
   whose brightness follows magnitude properly (the eye sees about 2.5 times less light per magnitude; choose a
   limiting magnitude for a dark-adapted eye in a small town in 2004 and one for "street with a lantern"), slight
   true colour, no cross-shaped flares; the moon drawn with its true phase, orientation and earthshine; a twilight
   and night sky gradient that is physically motivated (sun altitude drives the horizon glow's position, colour
   and height; state the model) - quiet, never saturated. A function that hands Blender what it needs (a world
   texture or a far dome) and a function the engine side can use later (a table of the brightest N stars as
   direction, magnitude, colour for a given moment).
5. TESTS (${REPO}/pipeline/tests/test_sky.py, plain unittest like the others there): positions against values you
   can justify (well-known facts: the altitude of Polaris equals the latitude within a degree; Sirius' and
   Betelgeuse's coordinates; the sun's declination at the solstices and equinoxes; a published sunrise and sunset
   for a known city and date; the moon's phase on dates of known new and full moons in 2004 that you find from a
   reliable source - cite it); Orion is above the south-western horizon and Sirius below-left of him at 05:15 on
   2004-10-29 from 38.5 N; determinism.
6. PICTURES (${REPO}/previews/vistas/sky/): the whole sky and a 24.7-degree camera view toward the east, south and
   west for these moments in Saatli: 2004-10-29 05:17; the same day at sunset and 40 minutes after; 2004-11-12
   06:30; 2004-12-07 (the fortieth day after a death on 2004-10-28: check the count) at 05:17 and at dawn. For
   each: the list of what is where (sun, moon with phase, the five brightest stars visible with altitude and
   azimuth), so that artists can place them. LOOK at them: do they look like a real night to someone who has
   stood in a dark village - or like a screensaver? Fix until the former.
7. ${REPO}/pipeline/sky/README.md: how to use it, the formulas and their errors, the catalogue's source and
   licence, what is modelled and what is not (planets: add Venus, Jupiter, Saturn and Mars only if you can do it
   honestly; otherwise say they are missing and which were visible on those dates if you can find out).
You write only inside ${REPO}/pipeline/sky/, ${REPO}/pipeline/tests/test_sky.py, ${REPO}/previews/vistas/sky/ and
scratch under /tmp/sunturn-vistas/sky/.

Final answer (plain text, complete): what you built; accuracy as tested (the exact test command and its output);
the catalogue and its licence; the real sky of each of the moments above in three lines each (this goes straight to
the artists); what you saw in the pictures; limits.`, { label: 'build:true-sky', phase: 'Foundations', model: 'opus' }),

  () => agent(GAME + `
## Your task: you are the ART DIRECTOR OF ENVIRONMENTS - write the first draft of the VISTA BIBLE
Three scouts have written digests (summaries below; read the files in full): how the best side-on games build
depth, the landscape painter's craft as rules, and the real land behind an Aegean hill town through late autumn.
Write ${OUT}/VISTAS_DRAFT.md (500 to 800 lines):
1. PRINCIPLES as testable statements (a reviewer can say pass or fail from a picture): value plan, layers of air,
   skyline, sky, detail falloff, the far secret, what the vista owes the play (it shows the sky's hour grandly; it
   never competes with the light that carries meaning; where the heroine and the flames are, the backdrop is calm
   and of the opposite value), measurable where possible (OKLab lightness steps between layers, chroma ceilings
   per layer and hour, the share of frame for sky, the maximum contrast of any far detail).
2. THE LAND OF SAATLI as one real place: a relief you define in metres (the hillside, the ridge, the stream, the
   plain, the coast and the island; where north is; where the sun rises and sets in late October and early
   December seen from the town; where the cemetery, the mosque and the tower stand; which way each kind of street
   faces), drawn as a plan and as an elevation in ASCII. A 2.5D game looks one way in each space: say what lies
   behind a street that runs along the slope (looking uphill; looking out to the sea) and one that climbs it, so
   that a town of about a dozen spaces gets FOUR OR FIVE DISTINCT VISTAS and each is used with intent (the sea
   opening is a reward and belongs to evening; the uphill wall of houses is intimate and belongs to morning).
3. EACH VISTA on one page: its layers from far to near with distances, heights and what is in each (species,
   buildings, walls, wires, smoke); its skyline drawn in ASCII; its composition (where the eye enters, travels and
   rests; where the play happens in front of it); its FAR SECRET for those who look (a thing with a story - for
   example, far below on the plain road, at 05:30 every morning, the headlights of the first bus: the bus she left
   on at eighteen; invent the others with the same restraint); what moves in it.
4. THE HOURS: a colour and value script of each vista through the 24 hours and at the four faces of the day plus
   the two seams, as a table of swatches (hex and OKLCh) for sky zenith, sky horizon, each layer and the sea, with
   the sun's or moon's place; written so that an artist can paint it and a program can interpolate it. Night is
   not black and not flat blue; noon is not white; dusk is not orange soup. Say exactly how the land tells the
   hour (first light on the ridge, the sea turning, the shadow of the hill crossing the plain, windows coming on
   in a drawn order).
5. THE FORTY DAYS: how the land changes from the morning after the funeral (late October) to the fortieth day
   (early December) - the olive harvest and its far figures and night presses, the first rain, the planes turning
   and dropping, fog in the valley, the first frost, shorter days, the moon's two cycles - as a calendar the
   level designers can use, with what changes in each vista on which day.
6. THE LAYER CONTRACT for the pipeline and the engine: which layers are real geometry near the play, which are
   mid-ground meshes, which are far cards with baked pictures, what the sky is; sizes, resolutions, how many baked
   pictures per vista and how hours are interpolated; parallax factors at the game camera and what must never
   happen when the camera moves 30 m along a street; how a vista is described as data (a file an artist's tool
   builds and both Blender and the engine read); budgets. Mark what is a proposal to be proven by the look-dev
   that follows.
7. WHAT THE LOOK-DEV MUST BUILD NEXT: exactly three studies, each with its camera, date, hour, layers and what it
   must prove: (a) "05:17, the night of the two clocks" - the uphill vista behind the timekeeper's street with the
   true sky of 2004-10-29 05:17 and the old moon (the backdrop of the first frame of the game); (b) "gurup" - the
   sea vista at sunset and into the blue hour, the seam of the day (the single most important sky of the game);
   (c) a clear morning in the third week: valley fog, the olive harvest far off, the first frost in the shade.
You write only inside ${OUT}/.

RESEARCH SUMMARIES:
${DIGEST_TEXT}

Final answer (plain text, complete): the principles in fifteen lines; the land in ten lines; the vistas in one line
each with their far secret; the three look-dev studies specified in ten lines each (cameras, dates, hours, layers,
what each must prove) - this is handed verbatim to the look-dev artist; what you are least sure of.`,
    { label: 'design:vista-bible', phase: 'Foundations', model: 'opus' }),
])
if (!bibleReport) { log('The vista bible failed - stopping'); return { ok: false, digests, skyReport } }

phase('Look-dev')
const lookdev = await agent(GAME + `
## Your task: you are a senior ENVIRONMENT AND MATTE ARTIST - build three vistas of Saatli as layered paintings
The art director's draft bible is ${OUT}/VISTAS_DRAFT.md (read it in full; its section 7 specifies your three
studies; his report is below). The true-sky tool is ${REPO}/pipeline/sky/ (its engineer's report is below: use it
for every sky - stars, moon, twilight; if it is missing something you need, work around it in your own code and
say so; do not edit it). The research digests are in ${OUT}/research_*.md.
Build ${REPO}/pipeline/vista/ - a small package that builds a vista from a description file and renders it AS
LAYERS: the relief and the far land as real, simple geometry with procedural, painterly shading (terraces, groves
as masses with a few true silhouettes at their edges, dry-stone lines, the climbing quarter as irregular roofs and
walls - never a staircase of boxes, cypresses as a group, the plane trees, wires, smoke), each depth layer rendered
separately with its own alpha through the SAME camera, then composed with aerial perspective, the sky from the sky
tool, cloud drawn with a direction, the sea, far lights and the far secret; so that the same layers can be given to
the engine as cards. Sizes for this machine: develop at 960 wide and 16 samples; finals at 1920 x 1080 (the sky
and far layers do not need many samples; use the denoiser where it does not eat stars - stars are composed after).
Deliver, in ${REPO}/previews/vistas/:
- for each of the three studies: the painting (study_a_0517.jpg, study_b_gurup.jpg and study_b_blue_hour.jpg,
  study_c_morning.jpg), a layer breakdown sheet (each layer alone, then the composite), a thumbnail-and-values
  sheet (the picture at 160 px wide, and posterised to five values), a parallax strip (the camera moved 0, 10, 20
  and 30 m along the street: do the layers slide convincingly, does anything tear), and for study (a) a version
  with a plain dark street row and a small honey light in front, to prove the backdrop stays behind the play;
- ${REPO}/previews/vistas/PASSES.md: every pass you kept with one line on what changed and what you saw;
- ${REPO}/pipeline/vista/README.md: the description file format, how to build, how the layers would be exported
  to the engine (card sizes, distances, pictures per hour), the time each study takes.
Work like a painter: block the big value shapes first and LOOK at the thumbnail before any detail; the picture
must work at 160 pixels. Judge every pass against the bible's testable principles and against these traps: boxes
on a slope; even speckle stars; a black night or a flat blue one; orange-soup sunset; theatre flats with hard
edges; fractal-noise mountains; a sea that is a blue stripe; detail of the same sharpness at every distance;
anything that looks like a screensaver or a children's book. At least four passes per study. If a study cannot
reach "someone would stop and look" on this machine tonight, say exactly what stands in the way.
You write only inside ${REPO}/pipeline/vista/, ${REPO}/previews/vistas/ (not its sky/ folder) and scratch under
/tmp/sunturn-vistas/lookdev/.

=== THE ART DIRECTOR'S REPORT ===
${bibleReport}

=== THE SKY ENGINEER'S REPORT ===
${skyReport || '(the sky tool agent returned nothing: check whether pipeline/sky/ exists and is usable; if not, build the minimum sky you need inside pipeline/vista/ and say so)'}

Final answer (plain text, complete): what you built; for each study what the final picture shows, said honestly,
three things that work and three that do not; the passes in five lines; which of the bible's principles could not
be met and why; what the layer export to the engine needs; the paths of every picture.`, { label: 'lookdev:three-vistas', phase: 'Look-dev', model: 'opus' })

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    per_picture: { type: 'array', items: { type: 'object', properties: { picture: { type: 'string' }, would_stop_and_look: { type: 'string', description: 'yes | almost | no, with one line' }, strongest: { type: 'string' }, weakest: { type: 'string' } }, required: ['picture', 'would_stop_and_look', 'strongest', 'weakest'] } },
    findings: { type: 'array', items: { type: 'object', properties: { where: { type: 'string' }, severity: { type: 'string', description: 'breaks | hurts | polish' }, title: { type: 'string' }, detail: { type: 'string' }, fix: { type: 'string' } }, required: ['where', 'severity', 'title', 'detail', 'fix'] } },
    must_not_be_lost: { type: 'array', items: { type: 'string' } },
  },
  required: ['verdict', 'per_picture', 'findings', 'must_not_be_lost'],
}

const CRITICS = [
  { key: 'painter', brief: `THE PAINTER'S EYE. You have painted landscapes for thirty years and taught value and composition. Open every picture in ${REPO}/previews/vistas/ (the studies, the thumbnail-and-values sheets, the layer breakdowns) with the Read tool. For each study: does it read at 160 pixels; is there a value plan of a few shapes; do the layers sit in air; is the skyline drawn or accidental; where does your eye enter, travel and get stuck; are edges and detail controlled; is the sky a sky (cloud perspective, the moon, the stars); is the colour true to the hour or is it decoration; what is kitsch. Say exactly what brushstroke you would change - concrete, per picture, in order of effect. Then read ${OUT}/VISTAS_DRAFT.md's principles and hour script and correct what is wrong or vague in them as craft.` },
  { key: 'owners-critic', brief: `THE OWNER'S CRITIC. You are the person who asked for artistic background landscapes and then said "I should not have to say this kind of thing - fill the gaps for an AAA game". Open every picture in ${REPO}/previews/vistas/. Is this the level of the best-looking games you know, or a competent render? Would a Turkish person say "that is the Aegean, that is our hill town in November" - or "somewhere Mediterranean"? Is there a single frame you would use as your desktop? What is missing that you would have had to ask for next (weather, life in the far view, the season, the sea, the feeling of cold or of the hour)? Read ${OUT}/VISTAS_DRAFT.md: which far secrets move you and which are decoration; is the forty-day calendar alive? Be specific and hard.` },
  { key: 'tech-artist', brief: `THE TECHNICAL ARTIST. Judge whether these vistas can exist in the real engine and stay beautiful. Read ${REPO}/pipeline/vista/ (code and README), ${OUT}/VISTAS_DRAFT.md section 6, ${OUT}/research_depth-in-games.md, ${REPO}/docs/TECH_SPEC.md sections 6 to 8 and ${REPO}/docs/handoff/pc_runs/2026-11-27/REPORT.md (what the real engine has verified: static meshes import, emissive control on statics is limited, one texture per material use, Lumen, fixed exposure per hour). Open the layer breakdowns and the parallax strips. For each layer: is it a card or geometry in the engine, at what distance and size, what texture resolution and memory for all hours, how do hours blend (and what does the blend do to stars, the moon, lit windows and cloud), what happens at the card edges when the camera travels 30 m, how do the sky tool's stars reach the engine (a baked dome, a star mesh, a material), how does fog in the engine meet the baked aerial perspective, what the cozykit contract needs (a "vista" asset class?). Name everything that will break, the cheapest robust layer contract, and the first real-engine test that should be run on the owner's PC.` },
]

phase('Critique')
log('Three critics look at the pictures')
const crit = (await parallel(CRITICS.map(c => () =>
  agent(GAME + `\n## Your task: you are an ADVERSARIAL CRITIC of tonight's vista work. Do not edit files.\n${c.brief}\nReport only what you can point at, each with a concrete fix; list what must not be lost.\n\n=== THE LOOK-DEV ARTIST'S REPORT ===\n${lookdev || '(the look-dev agent returned nothing: judge what is on disk)'}`,
    { label: `critic:${c.key}`, phase: 'Critique', model: 'opus', schema: FINDINGS })
    .then(r => (r ? { lens: c.key, ...r } : null))))).filter(Boolean)
const all = []
for (const r of crit) for (const f of r.findings || []) all.push({ source: r.lens, ...f })
log(`${all.length} findings (${all.filter(f => f.severity === 'breaks').length} that break)`)

phase('Revise')
const revise = await agent(GAME + `
## Your task: you are the ART DIRECTOR OF ENVIRONMENTS and the MATTE ARTIST in one - the last pass of the night
Three critics (a painter, the owner's critic, a technical artist) looked at the three vista studies and at the
draft bible. Their findings are below. Do two things.
(1) THE PICTURES: for each study apply the painter's and the owner's critic's fixes in order of effect (you may
edit ${REPO}/pipeline/vista/ and re-render into ${REPO}/previews/vistas/; keep the earlier finals as *_before.jpg);
look at every result; stop a study when a further pass no longer improves it or when the machine's time is the
limit, and say which. Then make ONE sheet for the owner, ${REPO}/previews/vistas/manzaralar.jpg: the three
studies large, with one line of Turkish under each saying what it is and what the far secret is.
(2) THE BIBLE: write the binding ${REPO}/docs/design/VISTAS.md from ${OUT}/VISTAS_DRAFT.md and the findings
(principles; the land; each vista; the hours; the forty days; the layer contract as the technical artist's
cheapest robust version; "Decisions after critique", one line per finding: accepted / partly / rejected with the
reason); a section for ${REPO}/docs/ART_DIRECTION.md written as a separate file ${OUT}/ART_DIRECTION_section_vistas.md
(the director pastes it in); ${OUT}/OZET_MANZARA_TR.md, one page of plain Turkish for the owner (what was done,
what they are looking at, what comes next, and the two or three decisions that are theirs, each as a yes-or-no
question with your recommendation); and two briefs: ${REPO}/docs/handoff/briefs/vista_kf1_integration.md (how the
first frame of the game takes study (a) as its backdrop, for the artist who owns that frame) and
${REPO}/docs/handoff/briefs/vista_pc_round.md (the first real-engine test of a layered vista on the owner's PC:
what to import, how to place the cards and the sky, what to capture at which camera positions, what would count
as failure).
You write only those files, ${REPO}/pipeline/vista/ and ${REPO}/previews/vistas/.

FINDINGS: ${JSON.stringify(all, null, 1)}

PER-PICTURE VERDICTS: ${JSON.stringify(crit.map(c => ({ lens: c.lens, verdict: c.verdict, per_picture: c.per_picture })), null, 1)}

MUST NOT BE LOST: ${JSON.stringify(crit.flatMap(c => c.must_not_be_lost || []), null, 1)}

=== THE LOOK-DEV ARTIST'S REPORT ===
${lookdev || '(none)'}

Final answer (plain text, complete - it is saved as the report): what changed in each picture and what it shows
now, honestly; the bible in fifteen lines; the layer contract in ten; per finding one line; the questions for the
owner with your recommendations; what remains unproven and the cheapest test of each.`, { label: 'revise:vistas', phase: 'Revise', model: 'opus' })

return { ok: true, digests: digests.map(d => ({ key: d.key, summary: d.summary })), skyReport, bibleReport, lookdev, critics: crit.map(c => ({ lens: c.lens, verdict: c.verdict, per_picture: c.per_picture, count: (c.findings || []).length })), findings: all, revise }
