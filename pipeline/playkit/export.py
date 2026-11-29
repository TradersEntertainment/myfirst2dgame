"""Step 4: the hand-over for the engine: one GLB per fitted asset and one manifest.

    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.export        (from pipeline/; needs _cache/kit.blend, fit.json)

Each asset is decimated (collapse, UVs kept) to what its size on the screen needs: a post, gallows, sign post or
door lamp at most 15,000 triangles; a lantern, bell, board or bollard about 5,000; a ground tile 12,000. Its
textures (the pieces' own colour, ORM and normal maps) are scaled to 1024 px; every file stays under 8 MB.
Writes pipeline/playkit/out/meshes/<asset>.glb and pipeline/playkit/out/manifest.json.

Axes: glTF is +Y up, metres; the exporter turns Blender (x, y, z) into glTF (x, z, -y): a piece's front (Blender
-Y, toward the game camera) is glTF +Z. In the game's scene frame the asset stands at its origin with +X right,
+Y up and its front toward -Z (the camera): scene = (glTF x, glTF y, -glTF z). Unreal = 100 * (x, -z, y) of the
scene (CLAUDE.md), so the importer's glTF -> Unreal conversion must be checked once on the PC (see the report).
"""
import json
import os

from . import bl
from . import common as C

BUDGET = dict(lamp_post=15000, lamp_post_plain=15000, bell_gallows=15000, sign_post=15000, door_lamp_post=15000,
              lantern=5000, bell=5000, sign_board=5000, bollard=5000, wall_tile=12000, top_tile=6000, coping_tile=6000)
TEX = 1024


def licence_rows():
    kit = C.load_json(C.KIT_MANIFEST)
    rows = {}
    for e in kit['entries']:
        if e.get('chosen'):
            p = e['params']
            rows[e['asset']] = dict(generator='Tripo %s (%s), %s' % (e.get('tool'), p.get('model_version'), p.get('family')),
                                    key=e.get('key'), file='pipeline/_explore/street_kit/round1/' + (e.get('copy_2k_in_git') or ''),
                                    licence='docs/legal/LICENSES.md, row "Tripo": paid-plan outputs, commercial use allowed '
                                            '(second-hand; provisionally usable until the Terms are saved and re-read)')
    return rows


def main():
    bpy = bl.bpy_()
    fit = C.load_json(C.FIT_JSON)
    ground = C.load_json(os.path.join(C.CACHE, 'ground.json')) if os.path.exists(os.path.join(C.CACHE, 'ground.json')) else None
    table = C.load_json(C.TABLE_JSON)
    lic = licence_rows()
    outdir = os.path.join(C.OUT, 'meshes')
    os.makedirs(outdir, exist_ok=True)
    assets = dict(fit['assets'])
    sources = [('kit.blend', list(fit['assets']))]
    if ground:
        assets.update(ground['assets'])
        sources.append(('ground.blend', list(ground['assets'])))
    rows = []
    for blend, names in sources:
        for aid in names:
            a = assets[aid]
            bpy.ops.wm.open_mainfile(filepath=os.path.join(C.CACHE, blend))
            ob = bpy.data.objects[aid]
            for o in list(bpy.data.objects):
                if o is not ob:
                    bpy.data.objects.remove(o, do_unlink=True)
            if ob.name not in bpy.context.scene.collection.objects:
                bpy.context.scene.collection.objects.link(ob)
            ob.location = (0, 0, 0)
            tris = bl.decimate(ob, BUDGET.get(a['kind'], 15000))
            for img in bpy.data.images:
                if img.size[0] > TEX:
                    img.scale(TEX, TEX)
            path = os.path.join(outdir, aid + '.glb')
            bpy.ops.object.select_all(action='DESELECT')
            ob.select_set(True)
            bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True, export_yup=True,
                                      export_apply=True, export_image_format='AUTO')
            mb = os.path.getsize(path) / 1e6
            rows.append(dict(asset=aid, file='pipeline/playkit/out/meshes/%s.glb' % aid, kind=a['kind'], moving=a['moving'],
                             pivot=a['pivot'], pivot_note='the asset origin; scene metres (x right, y up) relative to the foot '
                                                         '(statics) or the hanging pivot (moving parts)',
                             size_m=a['size'], rule_points=a['rule'], fitted_features=a['fitted'], triangles=tris,
                             triangles_before=a['tris_full'], megabytes=round(mb, 2),
                             sources=[dict(piece=p, **lic.get(p, {})) for p in a['sources']], note=a.get('note', '')))
            print('export', aid, tris, 'tris', '%.2f MB' % mb, flush=True)
    from . import scene as SC
    items, lamps = SC.placements(table, fit)
    place = [dict(asset=a, at=[round(v, 4) for v in p], thing=t, role=r) for a, p, t, r in items]
    man = dict(about='playkit stage 1 hand-over: the play line from generated pieces (docs/handoff/reports/playkit__fit_study.md)',
               axes='glTF +Y up, metres; front of every asset toward glTF +Z = scene -Z (the camera). Scene (x, y, z) = '
                    '(gltf.x, gltf.y, -gltf.z); Unreal = 100 * (x, -z, y) of the scene.',
               variants_seed=SC.SEED, assets=rows, placements=place,
               ground=(ground or {}).get('placements', []), sign_posts=fit['sign_posts'])
    C.save_json(os.path.join(C.OUT, 'manifest.json'), man)
    print('wrote manifest', len(rows), 'assets')


if __name__ == '__main__':
    main()
