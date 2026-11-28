export const meta = {
  name: 'sunturn-blind-rounds-1',
  description: 'Four blind rounds that package agents could not run: strangers (no project context) look at the first frame, read the finale page, look at the karalti sheets and at the tortoise stand-in; a recorder files every answer verbatim and scores each round by its own protocol',
  phases: [
    { title: 'Strangers', detail: '20 viewers with no project context, five per round' },
    { title: 'Record', detail: 'file the answers verbatim, run the scorers, report pass or fail per protocol' },
  ],
}

const KF1 = `Bu klasördeki resimlere bakmanızı istiyoruz: /tmp/v280b03
Resimleri dosya numarası sırasıyla açın. Size ne olduklarını söylemiyoruz; kendi sözlerinizle, açık yüreklilikle cevap verin. Doğru cevap yok. Önce Bölüm 1'i tüm resimler için cevaplayın, sonra Bölüm 2'yi okuyun.
Please look at the pictures in this folder: /tmp/v280b03
Open them in file-number order. We are not telling you what they are; answer in your own words and be frank. There are no right answers. Answer Part 1 for every picture first; only then read Part 2.

Bölüm 1 · Part 1
1. Ne görüyorsunuz; ne oluyor? / What do you see; what is happening?
2. Gözünüz önce nereye gidiyor, sonra nereye? / Where does your eye go first, and then where?
3. Bu ne tür bir şeyden olabilir; kimin için yapılmış? / What could this be from; who is it made for?
4. Bitmiş mi görünüyor? Bitmemiş, boş ya da yapay duran yer var mı? / Does it look finished? Is any part unfinished, empty or artificial?

Bölüm 2 · Part 2 (Bölüm 1'i bitirdikten sonra okuyun · read only after finishing Part 1)
5. Günün hangi saati, yılın hangi zamanı; nereden anlıyorsunuz? / What time of day and of year is it; how can you tell?
6. Resimdeki kişi(ler) kim olabilir: yaş, cinsiyet, ne yapıyor? / Who might the person or people be: age, sex, what are they doing?
7. Küçük çocuklar için mi, gençler mi, yetişkinler mi? / Is it for small children, teenagers or adults?
8. 1 (birinin ilk 3B sahnesi) ile 10 (bildiğiniz en güzel atmosferik oyunlar) arasında kaç verirsiniz; en çok neyi değiştirmek puanı yükseltir? / From 1 (someone's first 3D scene) to 10 (the best-looking atmospheric games you know), what score; which one change would raise it most?

Cevaplarınızı resim numarasıyla ve soru numarasıyla verin. · Answer by picture number and question number.`

const FINALE = `Read the file /tmp/rd_qkzmvw/page.txt. Then answer two questions, each in one or two sentences of your own words, without quoting the file: (1) Who ended it? (2) If you were the player, what did your hands do in the last minute?`

const KARALTI = `Please look at six pictures in the folder /tmp/b7kq, one at a time, in this order: 1.png, 2.png, 3.png, 4.png, 5.png, 6.png. Open only these six files and nothing else on this machine. Answer the questions for a picture before you open the next one. We are not telling you what the pictures are; there are no right answers; answer frankly in your own words.

Picture 1 (1.png):
 a. Bu resimde ne görüyorsun? Bir cümleyle. / What do you see in this picture? One sentence.
 b. Koyu biçim nedir sence? / What do you think the dark shape is?
 c. Sana ne hissettiriyor? Tek kelime. / How does it make you feel? One word.
 d. Bu bir oyun olsaydı, ona ne yapardın? / If this were a game, what would you do to it?

Picture 2 (2.png):
 a. Bu resimde ne görüyorsun? Bir cümleyle. / What do you see in this picture? One sentence.
 b. Koyu biçim nedir sence? / What do you think the dark shape is?
 c. Sana ne hissettiriyor? Tek kelime. / How does it make you feel? One word.

Picture 3 (3.png):
 a. Bu resimde ne görüyorsun? Bir cümleyle. / What do you see in this picture? One sentence.

Picture 4 (4.png):
 e. Üstteki kişi alttaki dört koyu biçimden hangisi olabilir? Bir numara. / Which of the four dark shapes below could be the person at the top? One number.

Picture 5 (5.png):
 e. Üstteki kişi alttaki dört koyu biçimden hangisi olabilir? Bir numara. / Which of the four dark shapes below could be the person at the top? One number.

Picture 6 (6.png):
 f. Bu beş resimden hangilerinde koyu biçim bir delik ya da kesik kâğıt gibi görünüyor, hangilerinde bir beden gibi? / In which of these five does the dark shape look like a hole or a paper cut-out, and in which like a body?

Give your answers as plain text, labelled by picture number and question letter. Do not add anything else.`

const LOKUM = `Please look at four pictures, one at a time, in exactly this order. Open only these four files and nothing else on this machine. Answer the questions for a picture before you open the next one. We are not telling you what the pictures are; there are no right answers; answer frankly in your own words.

First: open /tmp/k3nw/img_2.jpg
 1. Describe everything you can make out in this picture, object by object, including small things.
 2. Look at the small object on the ground near the person. What is it? What, if anything, is on top of it?

Second: open /tmp/k3nw/img_1.jpg
 1. Describe everything you can make out in this picture, object by object, including small things.
 2. Look at the small object on the ground near the person. What is it? What, if anything, is on top of it?

Third: open /tmp/k3nw/img_3.jpg
 1. Describe everything you can make out in this picture, object by object, including small things.
 2. Look at the small object on the ground near the person. What is it? What, if anything, is on top of it?

Fourth: open /tmp/k3nw/img_4.jpg
 3. What animal is this? Be as specific as you can about the species.

Give your answers as plain text, labelled by picture (img_2, img_1, img_3, img_4) and question number. Do not add anything else.`

const ROUNDS = [
  { key: 'kf1', prompt: KF1, n: 5 },
  { key: 'finale', prompt: FINALE, n: 5 },
  { key: 'karalti', prompt: KARALTI, n: 5 },
  { key: 'lokum', prompt: LOKUM, n: 5 },
]

phase('Strangers')
const jobs = []
for (const r of ROUNDS) for (let i = 1; i <= r.n; i++) jobs.push({ round: r.key, viewer: i, prompt: r.prompt })

const answers = await parallel(jobs.map(j => () =>
  agent(j.prompt, { agentType: 'Explore', label: `${j.round}:V${j.viewer}`, phase: 'Strangers' })
    .then(a => ({ round: j.round, viewer: j.viewer, answer: a }))
))
const got = answers.filter(Boolean).filter(a => a.answer && String(a.answer).trim().length > 0)
log(`${got.length}/${jobs.length} strangers answered`)
const by = {}
for (const a of got) { (by[a.round] = by[a.round] || []).push(a) }

phase('Record')
const SCORE_SCHEMA = {
  type: 'object',
  properties: {
    kf1: { type: 'object', properties: { files: { type: 'string' }, scorer_output: { type: 'string' }, pass: { type: 'string' }, summary: { type: 'string' } }, required: ['files', 'pass', 'summary'] },
    finale: { type: 'object', properties: { files: { type: 'string' }, tally: { type: 'string' }, pass: { type: 'string' }, summary: { type: 'string' } }, required: ['files', 'pass', 'summary'] },
    karalti: { type: 'object', properties: { files: { type: 'string' }, b15: { type: 'string' }, r18_4: { type: 'string' }, b16: { type: 'string' }, hole_bound: { type: 'string' }, pass: { type: 'string' }, summary: { type: 'string' } }, required: ['files', 'pass', 'summary'] },
    lokum: { type: 'object', properties: { files: { type: 'string' }, b10: { type: 'string' }, b8_13: { type: 'string' }, pass: { type: 'string' }, summary: { type: 'string' } }, required: ['files', 'pass', 'summary'] },
    notes: { type: 'string' },
  },
  required: ['kf1', 'finale', 'karalti', 'lokum'],
}

const recorder = await agent(`You are the test recorder on SUNTURN. Four blind rounds were just run by the director's session with strangers who had no project context. Your job is clerical and exact: file every answer VERBATIM where each round's protocol says, run the scorers that exist, and score each round strictly by its own written protocol. You do not soften, correct, translate or summarise an answer inside the files; you do not re-run any viewer; you do not edit design documents except where a protocol names a results table. No git command that changes state. Stay inside the files named below.

THE RAW ANSWERS (JSON; "round" is one of kf1, finale, karalti, lokum):
${JSON.stringify(by, null, 1)}

ROUND kf1 — protocol: previews/judge/blind_kf1/RUN.md (read it). Write each viewer's answer verbatim into previews/judge/blind_kf1/answers/V1.txt … V5.txt (first line: "viewer N, Explore agent, 2026-11-28"; then the answer, nothing else). Then run: cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1 ; open and read the report image it writes and its JSON; quote the tallies and every pass mark. Say plainly which marks pass and fail, and quote the clauses behind any tally you think the scorer counted wrongly. Do NOT delete /tmp/v280b03.

ROUND finale — protocol: previews/story/r2/PROTOCOL.md (read it). Record each reader's two answers verbatim in the results table of docs/design/saatli/FINALE.md §5 (the table that section already holds for this read; fill it, do not restructure the section), mark each answer (1) as she / I / other exactly by the protocol's definitions, write the tally and PASS or FAIL (pass = at least 4 of 5 answer she or I). For question (2) note per reader whether they name the held release at the bus door and the turning of the crank. If it fails, say which beat readers gave to "the game" (do not rewrite FINALE).

ROUND karalti — protocol: the section "Blind round" of previews/character/karalti/LOOKDEV_P1.md and the answer key previews/character/karalti/sheets/sheets_key.json (the viewers saw the sheets renamed: 1.png = sheet_02, 2.png = sheet_03, 3.png = sheet_01, 4.png = sheet_04a, 5.png = sheet_04b, 6.png = sheet_05). Write previews/character/karalti/BLIND_P1.md: every answer verbatim per viewer, then the scores exactly as the protocol defines them: B15 (person word AND no monster / wraith word from its lists, and at least 3 of 5 sadness, longing or unease, none disgust or comedy), the R18.4 word test (question d on picture 1), B16 on each of the two match sheets (at least 4 of 5), and the hole bound from sheet_05. List every monster-family or ape-family word any viewer used, with the viewer and the picture.

ROUND lokum — protocol: previews/character/lokum/BLIND_PROTOCOL.md (the viewers saw img_2, img_1, img_3, img_4 in that order; this is run 1, the baseline on the stand-in). Write previews/character/lokum/standin_tripo3/BLIND.md: every answer verbatim per viewer, then B10 day / night / cover (unprompted answer 1 and pointed answer 2 scored separately) and B8.13 exactly by the protocol, and every word that points at cute, toy, pet or cartoon.

Final answer: the structured result. In each round's "summary" give the three or four sentences a director needs: what the strangers actually said (quote the most telling words), what passes, what fails, and the single most useful change the answers point to. In "notes" say anything that went wrong (a missing answer, a scorer error with its text).`, { label: 'recorder', phase: 'Record', schema: SCORE_SCHEMA })

return { answered: got.length, asked: jobs.length, scores: recorder, raw: by }
