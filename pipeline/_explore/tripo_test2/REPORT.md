# Tripo test set 2 (new direction): NOT STARTED, waiting for the owner

**Status: no generation was made.** The first submission of set 2 (the batch `v2_woman`, `v2_tortoise`,
`v2_house_front`) was refused by this PC session's permission system, in the same way as the first attempt of set 1
(category "Destructive or Unwanted Actions": spending the owner's paid Tripo credits). The owner's earlier
approval ("Tripo denemesine devam et. Bu görev için 4.500 krediye kadar harcamana izin veriyorum.") was
given for set 1, and the check does not extend it to a new set. I did not try to get round the block, and no
Tripo call (not even a read) was made for set 2.

**Owner, please (Turkish):** 2. set için kredi harcamaya izin veriyorsanız bunu bu oturuma kendi
sözlerinizle yazın (ör. "Tripo 2. seti için X krediye kadar harcayabilirsin"); ayrıca Tripo Studio'daki
kredi geçmişine bakıp 1. setin (14 model) kaç kredi tuttuğunu bize söyler misiniz? Başka hiçbir yerden
öğrenemiyoruz.

What is ready for when the approval comes:
- `glb_stats.py`: the set-1 script, extended with **skins** (joint count, root, joint names) and **animation
  clips** (name, length in seconds, key-frame count, fps estimate, channel count). Tested on a set-1 GLB
  and on a small synthetic skinned and animated GLB (`2 joints, root 'Hips'`, `walk: 1.000 s, 3 keyframes`).
- The submission script for the brief (HD `v3.1-20260211`, texture + PBR, 2K, delight, `quad=false`, the given
  face limits, the given common tail and negative prompt), outside the repo.
- Rig and motion tools as listed by the server in set 1 (`tripo_tools.txt` there): `tripo_rig_model`
  (topology `biped`; skeleton spec enum `tripo, mixamo, actorcore, unity, unreal, vrm`, so an **`unreal`** spec
  exists), `tripo_list_motion_presets`, `tripo_text_to_motion`, `tripo_retarget_model`, and
  `tripo_export_model` (glb / fbx with `fbx_preset` blender / 3dsmax / mixamo).

Note: `docs/design/DIRECTION_V2.md`, named in the brief, is not on `origin/claude/quirky-pascal-11u958` (checked
after `git pull --rebase` and `git fetch`). The brief's own prompts were used as the reference.
