# Feel lab round Body (the heroine's body in the game): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. Kadın kahraman artık oyunda kendi bedeniyle duruyor: dik, sağa bakıyor, ayakları taşın üstünde; ilk vuruşta direği lambaya uzatan uzun eğilişi Blender'daki referansla aynı.
2. İçeri alma ekransız ve temiz; derlemede tek bir isim çakışması çıktı, bir kelimelik düzeltmeyle geçti.
3. Kayıt (gösteri) birebir tuttu. Geri kalan ölçümler ve zip bu dosyanın sonraki güncellemesinde.

**This push: items 1 and 2 of the director's list (the import and the axes).** The rest follows in later pushes.
HEAD before this push was `51fd4cd`. Every start used the silent path (hidden, off-screen, `-nosound`); the
watchdog never fired. No Python or Blender process of the other helper was running before any GPU start.

## 1. The headless import: the FBX route made the SkeletalMesh

`run_blocking()`, hidden, under the watchdog (clean): exit 0, 21 s. The body's lines, in order:

```
body body_r3_e: routes fbx (body_r3_e.fbx), glb (body_r3_e.glb) (tried in this order)
body body_r3_e (bodies/body_r3_e): strategy fbx (new)
body body_r3_e: route fbx made a SkeletalMesh with 104 bones (/Game/Sunturn/Gen/Body/body_r3_e/body_r3_e.body_r3_e); skeleton /Game/Sunturn/Gen/Body/body_r3_e/body_r3_e_Skeleton.body_r3_e_Skeleton; 2 textures (Color_01a22802-5c9c-7981-b2be-b3e75176d6b1, NormalGL_01a22802-5c9c-7981-b2be-b3e75176d6b1), 1 materials (tripo_material_01a22802-5c9c-7981-b2be-b3e75176d6b1); colour yes, normal yes, ORM no (roughness and metal: the importer's defaults)
body body_r3_e: bone count AnimPoseExtensions.get_bone_names(get_reference_pose(skeleton))
body body_r3_e: in the folder: MaterialInstanceConstant x1, PhysicsAsset x1, SkeletalMesh x1, Skeleton x1, Texture2D x2
kit textures body_r3_e: NormalGL_01a22802-5c9c-7981-b2be-b3e75176d6b1 (compression TC_NORMALMAP, srgb False, flip_green False; wanted TC_NORMALMAP, srgb False, flip_green True)
body body_r3_e (bodies/body_r3_e): imported as /Game/Sunturn/Gen/Body/body_r3_e/body_r3_e.body_r3_e by route fbx
manifest written: ...gen_manifest.json (158 meshes, 239 sounds, 3 of 8 enhancements built, 0 errors, skeletal body_r3_e)
Sunturn setup finished: 158 meshes, 239 sounds, 0 errors, 1 skeletal (body_r3_e) (4 s)
SunturnSetup: blocking run done, 1 imported, 0 failed
```

- **Route: fbx** (the glb route was not needed). **The engine's bone count: 104** = the file's 103 plus the armature's
  own bone `rig` (the brief's table said 80 + 1; the file in this pull has 103: the game logs `skirt yes, braid bones 2`).
- **ORM no**, as expected for the FBX route: her roughness and metal are the importer's defaults.
- **Her NormalGL_ picture has `flip_green False`** (the kit's rule wants True). Whether that shows is section 6
  question 5 (next push).
- The material instance's parent path is not printed by the setup; I will give it in the next push if I can read it
  without the editor.

**Build:** first attempt **failed**, one error (unity build):
`Engine\Source\Runtime\Core\Public\Templates\Atomic.h(295,21): error C4459: declaration of 'Map' hides global declaration`,
with the note `Shell\SunturnBody.cpp(39,11): see declaration of 'anonymous-namespace'::Map'`. **Fix (separate commit):**
the file-scope `FBodyMap Map;` in `SunturnBody.cpp` renamed `BodyMap`, every use with it (a pure rename, no number or
rule changed). Second build: **Succeeded, 0 errors, 0 warnings**, 24 s.

## 2. The axes: right, no yaw needed

Both replays of the showpiece: **RESULT OK**, 29 marks, 128/128, digest `8425b391d40eb753`.

The game's lines (both starts; the rest start adds the `-SunturnBodyRest` note):
```
feel lab: body.json names r3_e (asset body_r3_e, rest file .../Data/body/rest_r3_e.json: 33405 bytes)
feel lab: body: the lab wears r3_e (body_r3_e, 103 bones, skirt yes, braid bones 2); her measures in the lab
body: body_r3_e, mesh /Game/Sunturn/Gen/Body/body_r3_e/body_r3_e.body_r3_e, 104 bones (rig, root, pelvis, spine_01, spine_02, spine_03 ...), yaw 0 (-SunturnBodyYaw)
body: mesh 104 bones, the lab names 103, 103 found; lab bones not in the mesh: none; mesh bones the lab does not name: rig (follows its parent; reference location X=0.000 Y=0.000 Z=0.000 scale X=100.000 Y=100.000 Z=100.000)
```
(The rest file is 33405 bytes, not the brief's 21615: the newer export.)

**The reference pose: every bone within 0.1 cm of the table.**

| bone | expected | engine |
|---|---|---|
| pelvis | 2.3, -0.3, 87.2 | 2.270, -0.324, 87.215 |
| head | 3.6, -0.3, 148.8 | 3.566, -0.324, 148.816 |
| thigh_l | 2.3, -11.3, 85.9 | 2.270, -11.348, 85.918 |
| thigh_r | 2.3, 10.1, 85.9 | 2.270, 10.051, 85.918 |
| hand_r | -2.2, 37.8, 96.8 | -2.238, 37.787, 96.768 |
| foot_l | -1.0, -25.0, 15.2 | -0.973, -24.965, 15.238 |

**The rest still** (`body_rest.jpg`, `body_rest_vs.jpg`, engine left):
- She **stands upright**, head up, **facing +X** (screen right): we see her side, the face and the coat's buttoned
  front toward the right, the hair's bun behind.
- The A-pose of the unposed mesh: arms hanging slightly out, the pole beside her. The same figure as `pcref_rest.jpg`.
- **Her soles stand on the lane's slabs**, at the stone's top or just under its edge; not floating.

**The posed still** (`body_128.jpg`, `body_128_vs.jpg`: engine | `pcref_128` | `pcref_126`):
- **The reference's long bow:** body leaning forward, **the right hand forward and high on the pole at the lamp**,
  the left arm thrown back, the trailing leg long behind, the coat flying back.
- **The pole's head is at the lamp,** the flame and its sparks there.
- One difference: the reference's pole is drawn bent; the engine's is straight (the game's own pole).

**No `-SunturnBodyYaw` start was needed.**

## Still to come (next pushes)

The fallback test, her brightness, the coat and ponytail, the hands, the materials, the normal map, the other three
replays, the frame rate, the stills at the marks, and the zip (she is whole and upright, so it will be made).
