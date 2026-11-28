export const meta = {
  name: 'sunturn-blind-generic',
  description: 'Run prepared blind rounds: strangers with no project context answer each round\'s exact prompt, then a recorder files every answer verbatim and scores each round by its own written protocol',
  phases: [
    { title: 'Strangers', detail: 'viewers with no project context' },
    { title: 'Record', detail: 'file the answers verbatim, score by the written rule' },
  ],
}
// args: { rounds: [ { name, viewers, prompt, protocol } ] }
//   prompt   = the exact text a stranger gets (must name a neutral /tmp folder, never the project)
//   protocol = what the recorder does with the answers: which file holds the rule and the key, where the answers
//              and the tallies are written
const R = '/home/user/myfirst2dgame'
const rounds = (args && args.rounds) || []
if (!rounds.length) { log('no rounds given'); return { ok: false } }
const FORBIDDEN = /sunturn|g[uü]nd[oö]nd[uü]|saatli|\blale\b|lokum|karalt|myfirst2dgame|scratchpad/i

phase('Strangers')
const results = []
for (const r of rounds) {
  if (FORBIDDEN.test(r.prompt)) { log(`round ${r.name} NOT run: its prompt names the project`); results.push({ round: r.name, not_run: true, answers: [] }); continue }
  const n = Math.min(6, Math.max(1, r.viewers || 5))
  const answers = await parallel(Array.from({ length: n }, (_, i) => () =>
    agent(r.prompt, { agentType: 'Explore', label: `blind:${r.name}:V${i + 1}`, phase: 'Strangers' })))
  results.push({ round: r.name, protocol: r.protocol, answers: answers.map((a, i) => ({ viewer: i + 1, answer: a })) })
}
log(results.map(x => `${x.round}: ${x.answers.filter(a => a.answer).length} answers`).join('; '))

phase('Record')
const SCHEMA = { type: 'object', properties: { rounds: { type: 'array', items: { type: 'object', properties: {
  round: { type: 'string' }, files: { type: 'string' }, tallies: { type: 'string' }, pass: { type: 'string' }, telling_words: { type: 'string' }, most_useful_change: { type: 'string' } },
  required: ['round', 'files', 'tallies', 'pass', 'telling_words', 'most_useful_change'] } }, notes: { type: 'string' } }, required: ['rounds'] }
const rec = await agent(`You are the test recorder on SUNTURN (repository ${R}). Blind rounds were just run with strangers who had no project context. Your job is clerical and exact: for each round, file every answer VERBATIM where its protocol says (never corrected, translated or summarised inside the file; first line of each answer file: "viewer N, Explore agent, <today's date from the 'date' command>"), then score strictly by the rule its protocol names (read the rule and the key in the named files; if the rule was fixed before the answers, do not bend it; where a tally depends on a judgement call, say which and give both counts), write the tallies and PASS or FAIL where the protocol says, and quote the clause behind every count. Do not re-run a viewer. Do not edit design decisions. No git command that changes state. If a scorer tool is named, run it AND read the answers yourself; where they differ, say so and trust the answers.

THE ROUNDS AND THE RAW ANSWERS (JSON):
${JSON.stringify(results, null, 1)}

Return the structured result: per round the files you wrote, the tallies, pass or fail, the three or four most telling phrases (quoted), and the single most useful change the answers point to. In notes: anything that went wrong.`, { label: 'recorder', phase: 'Record', schema: SCHEMA })
return { results, recorder: rec }
