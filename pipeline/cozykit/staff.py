"""Her staff (the lamp-lighter's staff with the clock and the lantern) as an asset of the project: the kit's road.

usage (from pipeline/, with the venv's python: numpy and pillow; Blender's bpy only for --preview):
  python -m cozykit.staff build [--out <root>] [--preview] [--no-catalog]
  python -m cozykit.staff check [<root>]

In: the chosen try of figure round 3b, fig4-s-2 (pipeline/_explore/lale_round3/manifest.json "chosen_for_the_owner"
r3_staff): pipeline/_explore/lale_round3/r3_staff/model_retry.glb, as the generator gave it (meshopt and quantized,
normalised to a 1-unit box, its long axis the file's +Y with the butt at -0.5, the clock's two dials looking along the
file's +X and -X: seen in Blender renders of the decoded file, 2026-12-01). It is decoded by the ingest's decoder
(cozykit/ingest.py, tools/gltf_decode.mjs).
Out (the road of the kit's meshes, cozykit/kit.py: the editor setup imports SourceAssets/meshes/kit/ into
/Game/Sunturn/Gen/Kit/<id>/, which is cooked, and lists it in gen_manifest.json "meshes" under its id):
  Sunturn/SourceAssets/meshes/kit/pk_staff_r3.glb          the staff, id pk_staff_r3 (the name the shell asks the
                                                           manifest for: SunturnProbeDemo.cpp)
  Sunturn/SourceAssets/meshes/kit/pk_staff_r3.asset.json   its sidecar (cozykit-sidecar/1) with a "grip" block
  Sunturn/Content/Sunturn/Data/body/pk_staff_r3.asset.json a byte copy of the sidecar: the game reads the tip there
                                                           (Shell/SunturnBody.cpp; Data is staged with the game)
  previews/assets/kit/pk_staff_r3.jpg                      --preview: the staff as the game holds it, beside her
  previews/character/staff/pk_staff_r3_sheet.jpg           --preview: that view, the head, the grip with its axes
and the kit's entries of Content/Sunturn/Data/assets.json (cozykit/kit.py merge_catalog), unless --no-catalog.

What is done to the generator's file (pure Python; byte-stable for the same input):
  - one uniform scale: the whole staff LENGTH_M long at her full size (the lab's pole, st_lab_figure.cpp pole_len),
    so the head keeps the proportions the owner chose from the generator's preview (the shaft is not stretched);
  - the shaft's axis (a line fitted through the middles of its slices) is turned onto +Y exactly; the clock's face
    stays on +X;
  - the origin is the grip: the point of the shaft's axis GRIP_FROM_BUTT_M above the butt (the lab's carry grip,
    st_lab_figure.cpp carry_grip), where her right fist closes;
  - its one material is the slot opaque_staff with the generator's own colour, ORM and normal pictures re-encoded
    at TEX_PX (the normal as a JPEG, as the ingest does); the picture names keep their prefixes (NormalGL_, ORM_:
    the setup's KIT_DATA_TEXTURES clears their sRGB);
  - 19 844 triangles kept (the kit profile's category hero_prop: the staff is seen at hand's length in the macro
    stills; decimating its cage and dial would spoil what the owner chose).
Axes. Scene S = (xg, yg, -zg) of the glTF and Unreal = 100 (x, -z, y) of S (the kit's mapping, proved on the PC in
round Kit). In Unreal the staff's local +Z runs along the shaft from the grip toward the lantern and its local +X
looks out of the clock's face: the shell (SunturnBody.cpp) turns +Z onto the axis of her fist and +X toward the
camera. The sidecar's "front" is the contract's [0, 0, -1] (V18); for this asset the camera side is set by the shell.
The game draws the staff, like her body, at her picture scale (Data/body.json picture.scale, 0.78): the sidecar
notes it; every length in the sidecar is at her full size.
"""
import hashlib
import io
import json
import math
import os
import sys

import numpy as np

from . import KIT_VERSION
from . import glb as glbmod
from . import paths, sidecar

AID = 'pk_staff_r3'
SET = 'kit'
PROFILE = 'kit'
CATEGORY = 'hero_prop'
SLOT = 'opaque_staff'
SOURCE = os.path.join(paths.PIPELINE_DIR, '_explore', 'lale_round3', 'r3_staff', 'model_retry.glb')
SOURCE_KEY = 'fig4-s-2'            # the generator task of the chosen try (pipeline/_explore/lale_round3/manifest.json)
LENGTH_M = 1.80                    # butt to the top ring, at her full 1.66 m (the lab's pole_len)
GRIP_FROM_BUTT_M = 0.80            # her right hand's place on the shaft (the lab's carry_grip)
TEX_PX = 2048
SLICE = 0.01                       # slices of the generator's unit length (its file is 1.0 long)
SHAFT_RADIUS_FACTOR = 1.6          # a slice is still the shaft while its widest point is under this x the shaft's radius
CLOCK_RADIUS = 0.07                # a slice of the clock's case reaches at least this far from the axis (file units)
RING_RADIUS = 0.035                # the ring on top stays inside this (file units)
LANTERN_LIGHT = {'color': '#FFB76B', 'cd': 6.0, 'radius': 2.5}   # the socket's light for the studio's night view
DATA_COPY = os.path.join('Sunturn', 'Content', 'Sunturn', 'Data', 'body', AID + '.asset.json')
BODY_JSON = os.path.join('Sunturn', 'Content', 'Sunturn', 'Data', 'body.json')
SHEET = os.path.join('previews', 'character', 'staff', AID + '_sheet.jpg')
GENERATOR = 'pipeline/cozykit/staff.py'


class StaffError(Exception):
    pass


def _read(path):
    with open(path, 'rb') as f:
        return f.read()


def _write_if_changed(path, data):
    if isinstance(data, str):
        data = data.encode('utf-8')
    if os.path.exists(path) and _read(path) == data:
        return False
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + '.tmp%d' % os.getpid()
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, path)
    return True


def _r(x, nd=4):
    v = round(float(x), nd)
    return 0.0 if v == 0 else v


def picture_scale(root=None):
    """Her picture scale from the game's body data (Data/body.json "picture" "scale"); 1.0 when it is not there."""
    p = os.path.join(paths.out_root(root), BODY_JSON)
    if not os.path.exists(p):
        p = os.path.join(paths.REPO, BODY_JSON)
    try:
        with open(p, encoding='utf-8') as f:
            pic = json.load(f).get('picture') or {}
        return float(pic.get('scale', 1.0))
    except (OSError, ValueError, TypeError, AttributeError):
        return 1.0


# ------------------------------------------------------------------------------------------------
# measuring the generator's staff (its own units: 1.0 long, the long axis +Y)
# ------------------------------------------------------------------------------------------------

def read_mesh(g):
    """(pos (n,3), nrm (n,3), uv (n,2), idx (m,3)) of the one primitive, glTF space."""
    meshes = g.json.get('meshes', [])
    if len(meshes) != 1 or len(meshes[0].get('primitives', [])) != 1:
        raise StaffError('expected one mesh with one primitive')
    p = meshes[0]['primitives'][0]
    a = p['attributes']
    pos = np.asarray(g.accessor(a['POSITION'])[0], np.float64).reshape(-1, 3)
    nrm = np.asarray(g.accessor(a['NORMAL'])[0], np.float64).reshape(-1, 3)
    uv = np.asarray(g.accessor(a['TEXCOORD_0'])[0], np.float64).reshape(-1, 2)
    idx = np.asarray(g.accessor(p['indices'])[0], np.int64).reshape(-1, 3)
    return pos, nrm, uv, idx


def slices(pos):
    """Per slice of SLICE along y: (y0, y1, centre x, centre z, widest reach from that centre), the centre the middle
    of the slice's box (the shaft's few vertices per slice make a mean lean toward the denser side)."""
    y_lo, y_hi = float(pos[:, 1].min()), float(pos[:, 1].max())
    n = int(math.ceil((y_hi - y_lo) / SLICE))
    out = []
    for k in range(n):
        y0 = y_lo + k * SLICE
        y1 = y_hi + 1e-9 if k == n - 1 else y0 + SLICE
        m = (pos[:, 1] >= y0) & (pos[:, 1] < y1)
        if not m.any():
            out.append((y0, y1, None, None, 0.0))
            continue
        q = pos[m]
        cx = 0.5 * (q[:, 0].min() + q[:, 0].max())
        cz = 0.5 * (q[:, 2].min() + q[:, 2].max())
        out.append((y0, y1, cx, cz, float(np.sqrt((q[:, 0] - cx) ** 2 + (q[:, 2] - cz) ** 2).max())))
    return out


def measure(pos):
    """The staff's parts along its axis, in the generator's units: the shaft's run of slices, the axis line fitted
    through their middles, the shaft's radius, the clock's band and the lantern's cage above it."""
    sl = slices(pos)
    y_lo = float(pos[:, 1].min())
    y_hi = float(pos[:, 1].max())
    reach = np.array([s[4] for s in sl])
    lower = reach[: len(reach) // 2]
    shaft_r = float(np.median(lower[lower > 0]))
    # the shaft: the longest run of slices no wider than SHAFT_RADIUS_FACTOR x its radius
    best, run = (0, 0), None
    for k, r in enumerate(reach):
        ok = 0 < r <= SHAFT_RADIUS_FACTOR * shaft_r
        if ok and run is None:
            run = k
        if (not ok or k == len(reach) - 1) and run is not None:
            end = k + 1 if ok else k
            if end - run > best[1] - best[0]:
                best = (run, end)
            run = None
    if best[1] - best[0] < 20:
        raise StaffError('no shaft found (the longest thin run is %d slices)' % (best[1] - best[0]))
    shaft = [sl[k] for k in range(best[0], best[1]) if sl[k][2] is not None]
    ys = np.array([0.5 * (s[0] + s[1]) for s in shaft])
    cx = np.array([s[2] for s in shaft])
    cz = np.array([s[3] for s in shaft])
    ax, bx = np.polyfit(ys, cx, 1)[::-1]
    az, bz = np.polyfit(ys, cz, 1)[::-1]
    shaft_top = shaft[-1][1]
    # the clock: the slices above the shaft whose case reaches CLOCK_RADIUS; the cage: from the clock's top to the ring
    clock = [s for s in sl if s[0] >= shaft_top and s[4] >= CLOCK_RADIUS]
    if not clock:
        raise StaffError('no clock found above the shaft (y > %.3f)' % shaft_top)
    clock_lo, clock_hi = clock[0][0], clock[-1][1]
    ring = [s for s in sl if s[0] >= clock_hi and 0 < s[4] < RING_RADIUS]
    if not ring:
        raise StaffError('no ring found above the clock (y > %.3f)' % clock_hi)
    cage_lo, cage_hi = clock_hi, ring[0][0]
    if cage_hi - cage_lo < 0.03:
        raise StaffError('the lantern cage between the clock and the ring is only %.3f long' % (cage_hi - cage_lo))
    band = (pos[:, 1] >= clock_lo) & (pos[:, 1] < clock_hi)
    clock_d = float(pos[band, 2].max() - pos[band, 2].min())       # the dial's diameter: across z (it looks along x)
    return {'y_butt': y_lo, 'y_top': y_hi, 'axis': (ax, bx, az, bz), 'shaft': (shaft[0][0], shaft_top),
            'shaft_radius': float(np.median([s[4] for s in shaft])), 'clock': (clock_lo, clock_hi),
            'clock_diameter': clock_d, 'cage': (cage_lo, cage_hi)}


def _rotation_onto_y(d):
    """The rotation (3x3) turning the unit vector d onto +Y by the shortest way."""
    d = d / np.linalg.norm(d)
    y = np.array([0.0, 1.0, 0.0])
    v = np.cross(d, y)
    c = float(d @ y)
    s = float(np.linalg.norm(v))
    if s < 1e-12:
        return np.eye(3)
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]) / s
    ang = math.atan2(s, c)
    return np.eye(3) + math.sin(ang) * k + (1 - math.cos(ang)) * (k @ k)


def fit(pos, nrm, m):
    """(pos, nrm) of the asset (glTF space, metres) and its frame: the grip at the origin, the shaft along +Y."""
    ax, bx, az, bz = m['axis']
    length = m['y_top'] - m['y_butt']
    scale = LENGTH_M / length
    y_grip = m['y_butt'] + GRIP_FROM_BUTT_M / scale
    grip = np.array([ax + bx * y_grip, y_grip, az + bz * y_grip])
    rot = _rotation_onto_y(np.array([bx, 1.0, bz]))
    p = ((pos - grip) @ rot.T) * scale
    n = nrm @ rot.T
    ln = np.linalg.norm(n, axis=1, keepdims=True)
    n = n / np.where(ln > 0, ln, 1.0)

    def at(y):
        """The axis point at the generator's height y, in the asset's frame (metres)."""
        q = np.array([ax + bx * y, y, az + bz * y])
        return ((q - grip) @ rot.T) * scale
    frame = {'scale': scale, 'tilt_deg': math.degrees(math.atan(math.hypot(bx, bz))),
             'butt': at(m['y_butt']), 'top': at(m['y_top']),
             'tip': at(0.5 * (m['cage'][0] + m['cage'][1])),
             'clock_centre': at(0.5 * (m['clock'][0] + m['clock'][1])),
             'shaft_top': at(m['shaft'][1]), 'face_after': rot @ np.array([1.0, 0.0, 0.0])}
    return p, n, frame


# ------------------------------------------------------------------------------------------------
# the asset
# ------------------------------------------------------------------------------------------------

def encode(raw, kind):
    from .ingest import encode_texture
    data, ext = encode_texture(raw, TEX_PX, kind)
    return data, ('image/png' if ext == 'png' else 'image/jpeg')


def pack(src, pos, nrm, uv, idx):
    """The GLB: our geometry, the source's material renamed to the slot, its three pictures re-encoded."""
    js = src.json
    mats = js.get('materials', [])
    if len(mats) != 1:
        raise StaffError('the generator file has %d materials (expected 1)' % len(mats))
    mat = json.loads(json.dumps(mats[0]))
    mat['name'] = SLOT
    for key in ('extras', 'doubleSided', 'alphaMode', 'extensions'):
        mat.pop(key, None)
    images = []
    kinds = {}
    pbr = mat.setdefault('pbrMetallicRoughness', {})

    def take(holder, key, kind):
        if key not in holder:
            return
        t = holder[key]['index']
        if t not in kinds:
            kinds[t] = len(images)
            si = js['textures'][t]['source']
            im = js['images'][si]
            data, mime = encode(src.image_bytes(si), kind)
            images.append((im.get('name', '%s_%s' % (AID, kind)), mime, data))
        holder[key]['index'] = kinds[t]
        holder[key].pop('texCoord', None)
    take(pbr, 'baseColorTexture', 'base')
    take(pbr, 'metallicRoughnessTexture', 'orm')
    take(mat, 'normalTexture', 'normal')
    take(mat, 'occlusionTexture', 'orm')
    if 'emissiveTexture' in mat:
        raise StaffError('the generator file has an emissive picture (the kit profile allows none)')
    prim = {'pos': [float(v) for v in np.round(pos.astype(np.float32), 6).ravel()],
            'nrm': [float(v) for v in nrm.astype(np.float32).ravel()],
            'uv': [float(v) for v in uv.astype(np.float32).ravel()],
            'idx': [int(v) for v in idx.ravel()], 'material': 0}
    return glbmod.write_glb(AID, [prim], [mat], images=images,
                            generator='cozykit staff (figure round 3b, %s)' % SOURCE_KEY)


class _Spec:
    def __init__(self, notes, size_reason, budget):
        self.id = AID
        self.set = SET
        self.profile = PROFILE
        self.category = CATEGORY
        self.tags = ['kit', 'staff', 'held']
        self.layer = 'play'
        self.sway = 'none'
        self.origin = 'custom'
        self.budget = budget
        self.notes = notes
        self.size_reason = size_reason


def _v(a):
    return [_r(x) for x in a]


def build(out_root=None, catalog=True, log=print):
    """Ingest the chosen staff. Returns its sidecar."""
    from . import profile as profmod
    from .ingest import decode_if_needed
    from .validate import check_file
    src_bytes = _read(SOURCE)
    plain, ext_before, _after = decode_if_needed(SOURCE)
    src = glbmod.read_glb(plain)
    pos0, nrm0, uv, idx = read_mesh(src)
    m = measure(pos0)
    pos, nrm, frame = fit(pos0, nrm0, m)
    scale = frame['scale']
    pic = picture_scale(out_root)
    P = profmod.get(PROFILE)
    if CATEGORY not in P.budgets:
        raise StaffError('the %s profile has no category %s' % (PROFILE, CATEGORY))
    raw = pack(src, pos, nrm, uv, idx)
    size_reason = ('her staff at hand\'s length: the generator\'s own colour, ORM and normal pictures at %d px' % TEX_PX
                   if len(raw) > P.size_guide_bytes else None)
    tip_s = (frame['tip'][0], frame['tip'][1], -frame['tip'][2])
    notes = ('her staff (figure round 3b, %s, the owner\'s choice: pipeline/_explore/lale_round3/r3_staff/model_retry.glb), '
             'decoded, one uniform scale to %.2f m (x %.4f of the generator\'s unit), the shaft\'s axis turned onto +Y '
             '(%.2f degrees), the origin the grip %.2f m above the butt; in Unreal local +Z runs from the grip to the '
             'lantern and local +X looks out of the clock\'s face; drawn at her picture scale %.2f (Data/body.json)'
             % (SOURCE_KEY, LENGTH_M, scale, frame['tilt_deg'], GRIP_FROM_BUTT_M, pic))
    spec = _Spec(notes, size_reason, P.budgets[CATEGORY])
    mesh_dir = paths.mesh_dir(SET, out_root)
    glb_path = os.path.join(mesh_dir, AID + '.glb')
    wrote = _write_if_changed(glb_path, raw)
    with open(os.path.abspath(__file__), 'rb') as f:
        tool = f.read()
    h_src = hashlib.sha1(tool + src_bytes + json.dumps([LENGTH_M, GRIP_FROM_BUTT_M, TEX_PX]).encode()).hexdigest()
    an = sidecar.analyse(glbmod.read_glb(raw))
    sockets = {'light_lantern': {'pos': _v(tip_s), 'color': LANTERN_LIGHT['color'], 'cd': LANTERN_LIGHT['cd'],
                                 'radius': LANTERN_LIGHT['radius']}}
    sc = sidecar.make_sidecar(spec, glb_path, raw, an, paths.preview_rel(SET, AID), GENERATOR, h_src, KIT_VERSION, sockets)

    def s_of(v):
        return _v((v[0], v[1], -v[2]))
    sc['grip'] = {
        'about': ('Her grip on the staff, scene metres at her full size (S: +X right, +Y up, +Z away from the camera). '
                  'origin: the point of the shaft\'s axis where her right fist closes. axis: from the grip toward the '
                  'lantern (Unreal local +Z). face: out of the clock\'s face (Unreal local +X; the shell turns it toward '
                  'the camera). tip: the lantern\'s middle, where the game puts the flame (= sockets.light_lantern). '
                  'The game draws the staff at picture_scale with her body (Data/body.json "picture" "scale"); '
                  'SunturnBody.cpp reads this block from the copy in Data/body/.'),
        'origin': 'grip',
        'axis': [0, 1, 0],
        'face': s_of(frame['face_after']),
        'length_m': _r(LENGTH_M),
        'grip_from_butt_m': _r(GRIP_FROM_BUTT_M),
        'butt': s_of(frame['butt']),
        'top': s_of(frame['top']),
        'tip': _v(tip_s),
        'clock_centre': s_of(frame['clock_centre']),
        'clock_diameter_m': _r(m['clock_diameter'] * scale),
        'shaft_radius_m': _r(m['shaft_radius'] * scale),
        'shaft_top': s_of(frame['shaft_top']),
        'picture_scale': _r(pic),
        'source': paths.rel_to_repo(SOURCE),
        'source_key': SOURCE_KEY,
        'source_sha1': hashlib.sha1(src_bytes).hexdigest(),
        'source_extensions': list(ext_before),
    }
    text = sidecar.dumps(sc)
    _write_if_changed(os.path.join(mesh_dir, AID + '.asset.json'), text)
    _write_if_changed(os.path.join(paths.out_root(out_root), DATA_COPY), text)
    rep = check_file(glb_path, expect_set='pk')
    log('%s %s: %d tris, %.2f MB, scale %.4f, tilt %.2f deg, tip %s, clock %.3f m across, shaft radius %.4f m%s' % (
        'wrote' if wrote else 'same ', AID, an['triangles'], len(raw) / 1e6, scale, frame['tilt_deg'], _v(tip_s),
        m['clock_diameter'] * scale, m['shaft_radius'] * scale, '' if rep.ok else ' [INVALID]'))
    for c, msg in rep.errors:
        log('      error %s %s' % (c, msg))
    for c, msg in rep.warnings:
        if not (c == 'V13' and 'preview' in msg) and c != 'V04':
            log('      warn  %s %s' % (c, msg))
    if not rep.ok:
        raise StaffError('%s does not pass the contract' % AID)
    if catalog:
        from .kit import merge_catalog
        merge_catalog(out_root, log)
    return sc


def check(root=None):
    """The staff against its sidecar, the game's copy of the sidecar and her picture scale. Returns problems."""
    problems = []
    d = paths.mesh_dir(SET, root)
    glb_path = os.path.join(d, AID + '.glb')
    sc_path = os.path.join(d, AID + '.asset.json')
    if not os.path.exists(glb_path) or not os.path.exists(sc_path):
        return ['%s: not built (python -m cozykit.staff build)' % AID]
    raw = _read(glb_path)
    text = _read(sc_path)
    sc = json.loads(text.decode('utf-8'))
    if sc.get('glb_sha1') != hashlib.sha1(raw).hexdigest() or sc.get('fileBytes') != len(raw):
        problems.append('%s: the GLB differs from its sidecar' % AID)
    grip = sc.get('grip') or {}
    for key in ('axis', 'face', 'tip', 'length_m', 'picture_scale'):
        if key not in grip:
            problems.append('%s: the sidecar\'s grip block lacks %s' % (AID, key))
    if grip.get('tip') != (sc.get('sockets') or {}).get('light_lantern', {}).get('pos'):
        problems.append('%s: grip.tip is not the light_lantern socket' % AID)
    copy = os.path.join(paths.out_root(root), DATA_COPY)
    if not os.path.exists(copy):
        problems.append('%s: %s missing (the game reads the tip there)' % (AID, DATA_COPY))
    elif _read(copy) != text:
        problems.append('%s: %s is not a byte copy of the sidecar' % (AID, DATA_COPY))
    pic = picture_scale(root)
    if abs(float(grip.get('picture_scale', -1.0)) - pic) > 1e-4:
        problems.append('%s: the sidecar notes picture scale %s, Data/body.json says %s (build again)' %
                        (AID, grip.get('picture_scale'), pic))
    return problems


# ------------------------------------------------------------------------------------------------
# the preview (Blender): the shipped file re-imported, as the game holds it
# ------------------------------------------------------------------------------------------------

def preview(out_root=None, log=print):
    """previews/assets/kit/pk_staff_r3.jpg (the staff at her picture scale beside her height, its clock's face toward
    the camera) and previews/character/staff/pk_staff_r3_sheet.jpg (that view, the head, the grip with its axes)."""
    import bpy
    from mathutils import Euler, Vector
    from PIL import Image, ImageDraw, ImageFont
    from . import geo, studio
    mesh_dir = paths.mesh_dir(SET, out_root)
    glb_path = os.path.join(mesh_dir, AID + '.glb')
    with open(os.path.join(mesh_dir, AID + '.asset.json'), encoding='utf-8') as f:
        sc = json.load(f)
    grip = sc['grip']
    pic = float(grip.get('picture_scale', 1.0)) or 1.0
    height = 1.66 * pic
    renders = []

    def setup(view):
        geo.reset_scene()
        ob = studio._import(glb_path)
        studio._render_settings(False)
        bpy.context.scene.render.resolution_x = bpy.context.scene.render.resolution_y = 512
        # as the game holds it: the clock's face (+X in the file and in Blender) toward the camera (-Y in Blender);
        # the glTF importer leaves its objects in quaternion mode, where an Euler angle is ignored
        ob.rotation_mode = 'XYZ'
        ob.rotation_euler = Euler((0.0, 0.0, -math.pi / 2), 'XYZ')
        ob.scale = (pic, pic, pic)
        butt = -float(grip['butt'][1]) * pic                       # the grip's height above the floor, butt on it
        ob.location = (0.0, 0.0, butt)
        floor = geo.box('floor', (40, 40, 0.2), loc=(0, 0, -0.1), bevel=0)
        floor.data.materials.append(studio._flat_mat('floor', (0.43, 0.41, 0.40), 0.95, checker=4.0))
        studio._world((0.74, 0.71, 0.70), (0.60, 0.57, 0.58), (0.58, 0.60, 0.70), 0.42)
        studio._sun((-0.5, -0.65, 0.58), (1.0, 0.92, 0.82), studio.STUDIO_SUN)
        studio._area('fill', (3.0, -3.0, 1.5), (0, 0, 0.8), 3.0, (0.75, 0.82, 1.0), 60.0)
        studio._area('rim', (2.0, 3.0, 2.5), (0, 0, 0.8), 2.5, (1.0, 0.95, 0.9), 70.0)
        azim = 0.0
        if view == 'game':
            # her height at her picture scale: the studio's mannequin (its meshes are baked about the floor's origin)
            for o in studio._mannequin(-0.45, 0.0, studio._flat_mat('mannequin', (0.30, 0.28, 0.36), 0.8)):
                o.scale = (height / studio.LALE_H,) * 3
            look, span = Vector((-0.2, 0.0, 0.75)), 1.75
        elif view == 'head':
            c = Vector(grip['clock_centre']) * pic
            look, span = Vector((0.0, 0.0, butt + (c.y + 0.12 * pic))), 0.62 * pic + 0.1
        else:
            # three-quarter view of the grip: a thin gold ring round the shaft at the origin's height and the face's
            # direction drawn from the axis (red, toward the camera in the game)
            look, span, azim = Vector((0.0, 0.0, butt)), 0.30, math.radians(35.0)
            r = float(grip['shaft_radius_m']) * pic
            for name, colour, (r1, depth, loc, rot) in (
                    ('axis_x', (0.9, 0.08, 0.05), (0.0025, 0.12, (0.0, -0.06, butt), (math.pi / 2, 0.0, 0.0))),
                    ('origin', (1.0, 0.85, 0.1), (r + 0.003, 0.003, (0.0, 0.0, butt), (0.0, 0.0, 0.0)))):
                part = geo.cyl(name, r1, r1, depth, loc=loc, segs=24, rot=rot)
                part.data.materials.append(studio._flat_mat(name, colour, 0.5))
        cd = bpy.data.cameras.new('cam')
        cd.sensor_fit = 'VERTICAL'
        cd.lens_unit = 'FOV'
        cd.angle_y = math.radians(22.0)
        cd.clip_start = 0.01
        cam = bpy.data.objects.new('cam', cd)
        bpy.context.scene.collection.objects.link(cam)
        dist = (span / 2) / math.tan(math.radians(11.0))
        elev = math.radians(8.0)
        cam.location = look + Vector((math.sin(azim) * math.cos(elev), -math.cos(azim) * math.cos(elev),
                                      math.sin(elev))) * dist
        cam.rotation_euler = (look - cam.location).to_track_quat('-Z', 'Y').to_euler()
        bpy.context.scene.camera = cam

    for view in ('game', 'head', 'grip'):
        setup(view)
        png = os.path.join(paths.cache_dir('render'), '%s_%s_%d.png' % (AID, view, os.getpid()))
        bpy.context.scene.render.filepath = png
        bpy.ops.render.render(write_still=True)
        renders.append((view, png))
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 13)
    except OSError:
        font = ImageFont.load_default()
    captions = {'game': '%s at her picture scale %.2f (%.2f m) beside her height %.2f m' % (AID, pic, grip['length_m'] * pic, height),
                'head': 'the head: clock %.0f cm across, lantern (the tip) %.2f m above the grip' % (
                    100 * grip['clock_diameter_m'], grip['tip'][1]),
                'grip': 'the origin (gold ring) = the grip on the shaft\'s axis; red: +X, the face'}
    tiles = []
    for view, png in renders:
        im = Image.open(png).convert('RGB')
        d = ImageDraw.Draw(im)
        d.rectangle([0, 490, 512, 512], fill=(30, 27, 34))
        d.text((7, 494), captions[view], fill=(236, 226, 208), font=font)
        tiles.append(im)
        os.remove(png)
    root = paths.out_root(out_root)
    main = os.path.join(paths.preview_dir(SET, out_root), AID + '.jpg')
    os.makedirs(os.path.dirname(main), exist_ok=True)
    buf = io.BytesIO()
    tiles[0].save(buf, 'JPEG', quality=90)
    _write_if_changed(main, buf.getvalue())
    sheet = Image.new('RGB', (512 * len(tiles), 512))
    for k, im in enumerate(tiles):
        sheet.paste(im, (512 * k, 0))
    out = os.path.join(root, SHEET)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    buf = io.BytesIO()
    sheet.save(buf, 'JPEG', quality=90)
    _write_if_changed(out, buf.getvalue())
    log('preview %s, %s' % (paths.rel_to_repo(main), paths.rel_to_repo(out)))
    return [main, out]


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] not in ('build', 'check'):
        print(__doc__)
        return 2
    cmd = argv.pop(0)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            return argv[i + 1]
        return default
    try:
        if cmd == 'build':
            out = opt('--out')
            build(out, catalog='--no-catalog' not in argv)
            if '--preview' in argv:
                preview(out)
            probs = check(out)
        else:
            rest = [a for a in argv if not a.startswith('--')]
            probs = check(rest[0] if rest else None)
    except (StaffError, OSError, ValueError, KeyError, glbmod.GlbError) as e:
        print('cozykit.staff: %s' % e)
        return 1
    for p in probs:
        print('cozykit.staff: ' + p)
    print('cozykit.staff: %s' % ('ok' if not probs else '%d problems' % len(probs)))
    return 0 if not probs else 1


if __name__ == '__main__':
    sys.exit(main())
