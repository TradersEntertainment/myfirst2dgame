# Report: Lale design round (workflow `sunturn-lale-design-1`: designer → three critics → revision), 2026-11-27

Five Opus agents, 30 minutes. The three critics returned 41 findings (6 that break). The text below is the
designer's report after the revision, unchanged. The critics' full findings are in the workflow journal; the
decisions on every one of them are in `docs/design/character/LALE.md` §12.

---

LALE IN TEN LINES
1. Lale is 31, a night nurse from Istanbul, 1.66 m, lean and wiry. Her exact build and face are left open on purpose: round 1 decides them.
2. She wears a man's 1970s overcoat from the Kadıköy flea market, a little wide in the shoulder. On her it falls just below the knee (hem 0.42 m from the ground), with a deep back vent and the sleeves turned back once to show a narrow grey-and-cream striped lining.
3. Under it: an open linen collar, a grey pullover, a bare neck, and grey-brown trousers one value lighter than the coat so her legs read when she runs. Her boot heels are worn on the outside edge, exactly like his.
4. Her one tell is the steel fob watch pinned upside down on her lapel; the back of the case is worn smooth by her thumb. Her unguarded habits are a real yawn and cracking sunflower seeds while she waits for Lokum.
5. Things that are only hers: a cheap büfe lighter that fails at the first dusk (she then uses his matches), a hospital ID with a photo of her at 22 with a perm, seed husks in her pocket, and a folded white tülbent she is never seen wearing.
6. The red scarf always stays at her throat, in three states (morning high, evening loosened, cold pulled up to the nose). It travels only once, onto Lokum's forelegs. The moving line in the evening is the flame.
7. The braid is doubled and tied with lamp wick, a heavy loop of about 0.25 m that swings like a pendulum, never a whip. In the morning it is tucked into the collar; in the evening she pulls it out because it is in the way, not as a symbol of letting go.
8. The pole is his, 1.95 m of ash with three polished grip zones. The head is now a forged iron hook plus a pierced brass wick cup with a slotted lid, instead of the old snuffer design. It is never spun; her strikes are tool gestures: beat, hook-pull, plant.
9. Movement: only the coat's back tails and the braid make big arcs. The cloth is keyed in the animation clips and the springs only add lag, because that is all the current core can do. Added joints drop from 49 to 29, the whole character mirrors when she turns, and the bag stays home in the evening.
10. The cover image: at the first dusk she kneels on one knee, back straight, cupping a match to Lokum's lantern; the spent lighter lies on the cobbles beside her. Every variant is judged in this frame, not in A-pose.

ROUND-1 VARIANTS
Costume variants, all on one common face:
- lale_r1_a "Vardiya sonu": the baseline costume above (man's coat just below the knee, lean body).
- lale_r1_b "Onun paltosu": the man's coat clearly too big and down to mid-calf; this one tests the long tails against whether her legs read in a run.
- lale_r1_c "Uykusuz": a thinner body in a thick hand-knit jumper under the same coat.
- lale_r1_d "Kendi paltosu": her own plain 2004 city coat just above the knee, as the fallback if the man's coat reads as costume.

Face and body variants, all in the baseline costume:
- lale_r1_e "Oyuk": gaunt and hollow-cheeked, could pass for forty.
- lale_r1_f "Sağlam": solid, broad-jawed, heavy-browed.
- lale_r1_g "Keskin": narrow, sharp, long-necked.
- lale_r1_h "Sade": plain, wide-mouthed, heavier lower face.

All eight prompts are under 1024 characters (933–1018). Every variant is also auto-rigged.

Image routes ("from_image"):
- lale_r1_a_img: the draft mesh re-posed, its coat cut to length, scarf and knot removed, colours graded, then three views into multi-view-to-3D. Judged for the body only.
- lale_r1_face_graft_img: whichever face wins is grafted onto whichever costume wins, then multi-view; this is the first call of round 2.

Round 1 is 21 Tripo calls (8 text, 8 rig, 3 pole heads, 2 bags) plus 1 multi-view.

DECISIONS ON THE FINDINGS
Owner's critic:
- No image of her: accepted. The cover is defined in LALE.md and built as stage 0 by the character studio; I could not render it, since this task only allowed writing documents.
- Flying evening scarf: accepted. The scarf chain and its bones are deleted.
- Every object about him or death: accepted. The tally marks and the let-down hem are cut; the darn stays as a plain darn with no meaning attached; the lighter, ID card and seeds are added.
- Watch tally marks: accepted. The back is blank, worn by her thumb.
- Same face on eight variants: accepted. Four costumes plus four faces, and the face hand-pass is now a named stage.
- Stoic sad heroine: accepted. The watch is her only tell, the yawn and seeds are added, and pose 9 now has her rubbing her knee with a tea glass beside her.
- Hair let down at dusk: accepted in part. The reason is now practical and the braid is doubled and tucked, not lost-grips loose; the loose-hair karaltı is dropped.
- Pale ring of skin: accepted, deleted.
- Missing basket, overbooked hands: accepted. The basket rides on the left forearm with the pole sloped over the right shoulder.
- Everything moves equally: accepted. There is now a motion hierarchy.
- v5 and v7: accepted, both dropped.

Animator:
- Skirt weighted to the thighs: accepted. A "strip leg influence" step and a 0.3 check are added.
- Cloth system the core lacks: accepted. I chose path (b), cloth keyed in clips; the spring values are restated as stiffness, and set_spring_weight is requested from the core.
- Coat bones stop short: accepted. Four chains of four bones from the hip line, 16 joints.
- Mid-calf coat hides the run: accepted in part. The hem is set at 0.42 m (just below the knee), not the suggested 0.48–0.52 m, which is at the knee; mid-calf survives only as variant b.
- Generated scarf fused to the neck: accepted. No scarf in any prompt; ours comes in three meshes.
- Generated knot and strands: accepted. Prompts ask for flat hair, and a nape close-up is a required check.
- Collar up/down: accepted. Collar-up is dropped.
- Facing undefined: accepted. The whole character mirrors.
- Pole sockets without IK: accepted. Four attachment variants, the left hand keyed, cross-fades of 0.1 s or less.
- Impossible vault: accepted. A third grip zone at 1.60–1.70 m and a push-over pose.
- Bag clipping the coat: accepted. The bag is morning-only.
- Flame, braid and scarf stacking behind her: accepted. The flame trails at hip height.
- Rest pose baking in attitude: accepted.
- Round 1 shows only still poses: accepted. All eight are rigged and given motion sheets.
- Budget: accepted. Worst frame is about 57k triangles with face_limit 42k; the character profile and skinned ingest are prerequisites before round 2.
- Morning carry vs pockets: accepted.

Truth and originality:
- Kuruş coins: accepted. Old-lira coins in P, with YTL kuruş beside them in F.
- "Pz": accepted, now "Paz 23.45 / 17".
- Nurses and wristwatches: accepted. She has had a bare wrist since eighteen.
- Pole head: accepted. Hook plus wick cup.
- "Only bare-headed woman": accepted, rewritten.
- Journey and Mikasa: accepted. The scarf no longer flies and is not her mother's.
- Lara, Aloy and Rey: accepted. Doubled braid, pole never spun.
- v4: accepted, dropped. The suggested leather apron is rejected: the sleeve-covers in F are enough of his clothes.
- v2: accepted. His clothes are removed; only the slightly wide shoulders survive.
- v7: accepted, dropped. His hırka as a cold-weather layer is rejected; the cold layer stays the wool cap and mittens.
- Tally marks as a kill count: accepted.
- Mourning household: accepted. Nebahat looks at the red once; the tülbent goes in her pocket.
- Night bus: accepted. Mud on boots and hems only, the strap line on the shoulder, the kolonya sheen.
- Lining: accepted, striped sleeve lining.

QUESTIONS ONLY THE OWNER CAN ANSWER (my recommendation in brackets)
1. Should the scarf never fly and always stay at her throat? (Yes.)
2. Should the coat end just below the knee, with the run silhouettes making the final call? (Yes.)
3. Should the braid be doubled and heavy rather than a long single braid? (Yes.)
4. May Lale crack sunflower seeds and yawn openly? (Yes.)
5. Should the whole character mirror when she turns, so the glove changes hands in play? (Yes.)
6. Should all eight round-1 models be rigged, at the cost of eight extra Tripo calls? (Yes.)
7. Should the grandfather stay "Sabri Efendi" as in the bible, rather than "Sabri Usta" from the task text? (Yes, Efendi.)
8. Should the cover frame be built before you see any of the models? (Yes.)

What changed in the files:
- LALE.md is rewritten as the binding v2. It adds "The cover" at the top and a new §12, "Decisions after critique", covering all 41 findings.
- lale_round1.json uses the ids lale_r1_a … lale_r1_h. pipeline/character/common.py round1_variant() still resolves them.
- ROUND1_PROTOCOL.md is new. It specifies the cover shot, eleven sheets per variant, the blind-viewer questions and scoring, the gates and weights for picking two finalists, and the nine steps of round 2.
- LALE_TR.md is rewritten as plain Turkish for the owner and includes the questions above.

Files are in /home/user/myfirst2dgame/docs/design/character/:
- LALE.md
- lale_round1.json
- ROUND1_PROTOCOL.md
- LALE_TR.md
