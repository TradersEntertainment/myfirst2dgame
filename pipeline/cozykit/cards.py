"""Backdrop CARDS: the street picture tiles as flat assets (DIRECTION_V2 4.6d: "far cards with baked pictures").

usage (from pipeline/, with the venv's python: needs pillow):
  python -m cozykit.cards [--json backdrop/gurup/backdrop.json] [--street gurup] [--copy-from <artist backdrop.json>]
                          [--out <root>] [--no-catalog]
    --copy-from F  first copy F and every tile it names into the folder of --json (the artist's
                   previews/street/backdrop/backdrop.json -> pipeline/backdrop/gurup/), then build
    --append-from E  then append the tiles of E (pass S2a: previews/street/east/east.json, the east end) after
                   the tiles already there, copying their pictures (ids already given do not change)
    --out R        write meshes / previews under R instead of the repository (tests)
    --no-catalog   do not merge the bkd_* entries into Content/Sunturn/Data/assets.json

For every tile of backdrop.json ({"tiles": [{"file", "layer", "rect": [x0, x1, y0, y1], "z", "ppm", "px"}]})
one asset bkd_<street>_<layer>_<n> (n counts from 0 per layer in file order) in
Sunturn/SourceAssets/meshes/bkd/:
  - one quad of the tile's size in metres, origin at the middle of its lower edge (x -w/2..w/2, y 0..h,
    z 0), its front toward the camera (-Z in S), single-sided;
  - one slot emit_card: base colour black (factor 0), emissive = the picture (factor 1, strength 1 nit:
    the game sets the real strength per card, probe_feel.json "backdrop" nits), roughness 1, metallic 0,
    KHR_materials_specular factor 0 (no specular);
  - a layer whose picture has alpha (the house row) is alphaMode MASK (cut-out at 0.5, never BLEND): the
    picture is then also the base colour texture (glTF reads alpha only from there; the factor keeps the
    colour black); an opaque layer (the far town and sky) has only the emissive texture;
  - the picture's bytes unchanged when its sides are multiples of 4 and <= 4096 px; otherwise it is padded
    to a multiple of 4 with its own edge pixels (the UVs leave the padding out: no resampling) and, only
    above 4096 px, scaled down to fit (block compression wants 4-pixel blocks; profile "backdrop").
The sidecar (profile "backdrop", category "backdrop"), a preview JPG (the picture on a grey checker) and
the assets.json entries follow the contract like every other set. Pure Python + pillow, no bpy: the
GLB is written by cozykit.glb.write_glb, byte-stable for the same input.
"""
import hashlib
import io
import json
import os
import shutil
import sys

from . import KIT_VERSION
from . import glb as glbmod
from . import paths, sidecar
from . import profile as profmod

SET = 'bkd'
PROFILE = 'backdrop'
CATEGORY = 'backdrop'
SLOT = 'emit_card'
LAYER_OF = {'front': 'close', 'far': 'distant', 'strip': 'close'}   # vocab.LAYERS by the tile's layer (strip: pass S)
DEFAULT_JSON = os.path.join(paths.PIPELINE_DIR, 'backdrop', 'gurup', 'backdrop.json')


class CardError(Exception):
    pass


def card_id(street, layer, n):
    if layer == 'strip':          # pass S: the strip's own faces (cozykit/strip.py): bkd_serit_<n>
        return '%s_%s_%d' % (SET, street, n)
    return '%s_%s_%s_%d' % (SET, street, layer, n)


def plan(doc, street):
    """[(asset id, tile dict)] in file order; n counts per layer from 0."""
    out = []
    count = {}
    for t in doc.get('tiles', []):
        layer = t.get('layer')
        if layer not in LAYER_OF:
            raise CardError('tile %r: layer %r is not one of %s' % (t.get('file'), layer, sorted(LAYER_OF)))
        r = t.get('rect')
        if not (isinstance(r, list) and len(r) == 4 and r[1] > r[0] and r[3] > r[2]):
            raise CardError('tile %r: rect must be [x0, x1, y0, y1] with x1 > x0, y1 > y0' % t.get('file'))
        n = count.get(layer, 0)
        count[layer] = n + 1
        out.append((card_id(street, layer, n), t))
    if not out:
        raise CardError('backdrop.json has no tiles')
    return out


def picture(path, max_px):
    """(bytes, mime, w, h, w_pad, h_pad, has_alpha, note) of the picture as it goes into the card."""
    from PIL import Image
    with open(path, 'rb') as f:
        raw = f.read()
    im = Image.open(io.BytesIO(raw))
    im.load()
    fmt = im.format
    has_alpha = im.mode in ('RGBA', 'LA', 'PA') and im.getchannel('A').getextrema()[0] < 255
    w, h = im.size
    notes = []
    if max(w, h) > max_px:
        k = max_px / float(max(w, h))
        w, h = max(4, int(w * k)), max(4, int(h * k))
        im = im.resize((w, h), Image.LANCZOS)
        notes.append('scaled to %dx%d (the %d px limit)' % (w, h, max_px))
    wp, hp = (w + 3) // 4 * 4, (h + 3) // 4 * 4
    if (wp, hp) != im.size or notes:
        mode = 'RGBA' if has_alpha else 'RGB'
        src = im.convert(mode)
        pad = Image.new(mode, (wp, hp))
        pad.paste(src, (0, 0))
        if wp > w:
            pad.paste(src.crop((w - 1, 0, w, h)).resize((wp - w, h)), (w, 0))
        if hp > h:
            pad.paste(pad.crop((0, h - 1, wp, h)).resize((wp, hp - h)), (0, h))
        buf = io.BytesIO()
        if has_alpha or fmt == 'PNG':
            pad.save(buf, 'PNG', optimize=True)
            mime = 'image/png'
        else:
            pad.save(buf, 'JPEG', quality=95, subsampling=0, optimize=True)
            mime = 'image/jpeg'
        raw = buf.getvalue()
        notes.append('padded %dx%d -> %dx%d with its edge pixels (UVs exclude the padding)' % (w, h, wp, hp))
    else:
        mime = 'image/png' if fmt == 'PNG' else 'image/jpeg'
    return raw, mime, w, h, wp, hp, has_alpha, '; '.join(notes)


FACINGS = ('front', 'up', 'west', 'east')


def card_glb(aid, width, height, img, mime, u1, v1, masked, facing='front'):
    """The card's GLB bytes. Positions in glTF space (S = (G.x, G.y, -G.z)); front = +Z in G.
    Pass S2a round 2, facing (the tile's "facing", default front; the picture's corners BL, BR, TR, TL):
      front: upright toward the camera, origin the middle of the lower edge (x -w/2..w/2, y 0..h);
      up:    flat toward the sky, origin the middle of the NEAR edge, x -w/2..w/2, S z 0..h (the picture's top row
             is the far edge);
      west:  upright side-on toward -x, origin its near foot, S z 0..w (the picture's left column is the far edge
             as the camera, standing west of it, sees it), y 0..h;
      east:  the same toward +x (its left column is the near edge)."""
    hw = width / 2.0
    if facing == 'up':
        pos = [-hw, 0.0, 0.0, hw, 0.0, 0.0, hw, 0.0, -height, -hw, 0.0, -height]
        nrm = [0.0, 1.0, 0.0] * 4
    elif facing == 'west':
        pos = [0.0, 0.0, -width, 0.0, 0.0, 0.0, 0.0, height, 0.0, 0.0, height, -width]
        nrm = [-1.0, 0.0, 0.0] * 4
    elif facing == 'east':
        pos = [0.0, 0.0, 0.0, 0.0, 0.0, -width, 0.0, height, -width, 0.0, height, 0.0]
        nrm = [1.0, 0.0, 0.0] * 4
    elif facing == 'front':
        pos = [-hw, 0.0, 0.0, hw, 0.0, 0.0, hw, height, 0.0, -hw, height, 0.0]
        nrm = [0.0, 0.0, 1.0] * 4
    else:
        raise CardError('%s: facing %r is not one of %s' % (aid, facing, FACINGS))
    uv = [0.0, v1, u1, v1, u1, 0.0, 0.0, 0.0]          # glTF UV: v = 0 at the top of the image
    mat = {'name': SLOT,
           'pbrMetallicRoughness': {'baseColorFactor': [0.0, 0.0, 0.0, 1.0], 'metallicFactor': 0.0,
                                    'roughnessFactor': 1.0},
           'emissiveTexture': {'index': 0},
           'emissiveFactor': [1.0, 1.0, 1.0],
           'extensions': {'KHR_materials_emissive_strength': {'emissiveStrength': 1.0},
                          'KHR_materials_specular': {'specularFactor': 0.0}},
           'alphaMode': 'OPAQUE', 'doubleSided': False}
    if masked:
        mat['pbrMetallicRoughness']['baseColorTexture'] = {'index': 0}
        mat['alphaMode'] = 'MASK'
        mat['alphaCutoff'] = 0.5
    raw = glbmod.write_glb(aid, [{'pos': pos, 'nrm': nrm, 'uv': uv, 'idx': [0, 1, 2, 0, 2, 3], 'material': 0}],
                           [mat], images=[(aid + '_picture', mime, img)], generator='cozykit cards')
    g = glbmod.read_glb(raw)
    js = g.json
    js['extensionsUsed'] = ['KHR_materials_emissive_strength', 'KHR_materials_specular']
    js['samplers'] = [{'magFilter': 9729, 'minFilter': 9729, 'wrapS': 33071, 'wrapT': 33071}]   # linear, clamp: no mips needed at 1:1
    return glbmod.pack_glb(js, g.bin)


class _Spec:
    """What sidecar.make_sidecar reads from a registry spec."""

    def __init__(self, aid, layer, street, notes, size_reason):
        self.id = aid
        self.set = SET
        self.profile = PROFILE
        self.category = CATEGORY
        self.tags = ['backdrop', layer, street]
        self.layer = LAYER_OF[layer]
        self.sway = 'none'
        self.origin = 'ground'
        self.budget = profmod.get(PROFILE).budgets[CATEGORY]
        self.notes = notes
        self.size_reason = size_reason


def preview(img_bytes, out_path, w, h):
    from PIL import Image
    im = Image.open(io.BytesIO(img_bytes)).convert('RGBA').crop((0, 0, w, h))
    k = 512.0 / max(w, h)
    im = im.resize((max(1, int(w * k)), max(1, int(h * k))), Image.LANCZOS)
    bg = Image.new('RGBA', im.size, (96, 96, 96, 255))
    px = bg.load()
    for y in range(im.size[1]):
        for x in range(im.size[0]):
            if ((x // 16) + (y // 16)) % 2:
                px[x, y] = (128, 128, 128, 255)
    bg.alpha_composite(im)
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    buf = io.BytesIO()
    bg.convert('RGB').save(buf, 'JPEG', quality=88)
    from .export import write_if_changed
    write_if_changed(out_path, buf.getvalue())


def build(json_path, street='gurup', out_root=None, catalog=True, log=print):
    """Build every card of json_path. Returns (ids, errors)."""
    from .export import write_if_changed
    from .validate import check_file
    with open(json_path, encoding='utf-8') as f:
        doc = json.load(f)
    P = profmod.get(PROFILE)
    folder = os.path.dirname(os.path.abspath(json_path))
    with open(os.path.abspath(__file__), 'rb') as f:
        tool_bytes = f.read()
    mesh_dir = paths.mesh_dir(SET, out_root)
    ids = []
    errors = []
    for aid, t in plan(doc, street):
        src = os.path.join(folder, t['file'])
        if not os.path.exists(src):
            raise CardError('%s: tile file %s is missing' % (aid, src))
        img, mime, w, h, wp, hp, alpha, note = picture(src, P.tex_max_px)
        x0, x1, y0, y1 = [float(v) for v in t['rect']]
        width, height = x1 - x0, y1 - y0
        facing = t.get('facing', 'front')
        raw = card_glb(aid, width, height, img, mime, w / float(wp), h / float(hp), alpha, facing)
        if facing == 'front':
            notes = ('%s tile %s: rect x %.2f..%.2f y %.2f..%.2f m at z %.2f behind the lane, %s px/m, %dx%d px%s%s'
                     % (t['layer'], t['file'], x0, x1, y0, y1, float(t.get('z', 0.0)), t.get('ppm'), w, h,
                        ', cut-out alpha' if alpha else ', opaque', ('; ' + note) if note else ''))
        else:
            notes = ('%s tile %s, lying %s: rect %.2f..%.2f x %.2f..%.2f m (%s), %s px/m, %dx%d px%s%s'
                     % (t['layer'], t['file'], facing, x0, x1, y0, y1,
                        'x by z, at y %.3f' % float(t.get('y', 0.0)) if facing == 'up' else 'z by y, at x %.3f' % float(t.get('x', 0.0)),
                        t.get('ppm'), w, h, ', cut-out alpha' if alpha else ', opaque', ('; ' + note) if note else ''))
        size_reason = None
        if len(raw) > P.size_guide_bytes:
            size_reason = 'one picture tile at the artist\'s pixels per metre (no rescaling)'
        spec = _Spec(aid, t['layer'], street, notes, size_reason)
        glb_path = os.path.join(mesh_dir, aid + '.glb')
        wrote = write_if_changed(glb_path, raw)
        h_src = hashlib.sha1(tool_bytes + json.dumps(t, sort_keys=True).encode() + img).hexdigest()
        a = sidecar.analyse(glbmod.read_glb(raw))
        sc = sidecar.make_sidecar(spec, glb_path, raw, a, paths.preview_rel(SET, aid),
                                  'pipeline/cozykit/cards.py', h_src, KIT_VERSION, {})
        write_if_changed(os.path.join(mesh_dir, aid + '.asset.json'), sidecar.dumps(sc))
        preview(img, os.path.join(paths.preview_dir(SET, out_root), aid + '.jpg'), w, h)
        rep = check_file(glb_path)
        state = 'wrote' if wrote else 'same '
        log('%s %-22s %7.2f x %6.2f m  %4dx%-4d px  %-5s %7.1f KB%s' % (state, aid, width, height, w, h,
                                                                       'MASK' if alpha else 'OPAQ', len(raw) / 1024.0,
                                                                       ('  [%s]' % note) if note else ''))
        for c, m in rep.errors:
            log('      error %s %s' % (c, m))
            errors.append('%s %s %s' % (aid, c, m))
        for c, m in rep.warnings:
            if not (c == 'V13' and 'preview' in m):
                log('      warn  %s %s' % (c, m))
        ids.append(aid)
    # cards of this street that the json no longer has
    if os.path.isdir(mesh_dir):
        prefix = '%s_%s_' % (SET, street)
        for f in sorted(os.listdir(mesh_dir)):
            stem = f.split('.', 1)[0]
            if stem.startswith(prefix) and stem not in ids and (f.endswith('.glb') or f.endswith('.asset.json')):
                os.remove(os.path.join(mesh_dir, f))
                log('removed %s (no longer in backdrop.json)' % f)
        for f in sorted(os.listdir(paths.preview_dir(SET, out_root))) if os.path.isdir(paths.preview_dir(SET, out_root)) else []:
            stem = f[:-4]
            if f.endswith('.jpg') and stem.startswith(prefix) and stem not in ids:
                os.remove(os.path.join(paths.preview_dir(SET, out_root), f))
    if catalog and not errors:
        merge_catalog(out_root, log)
    return ids, errors


def merge_catalog(out_root=None, log=print):
    """Replace / add / remove the bkd_* entries of assets.json (every other entry is kept byte for byte)."""
    from . import catalog as cat
    from .export import write_if_changed
    ents = {aid: e for aid, e in cat.entries(out_root).items() if aid.startswith(SET + '_')}
    target = os.path.join(paths.out_root(out_root), 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')
    with open(target, encoding='utf-8') as f:
        text = f.read()
    merged, rep = cat.merge_text(text, ents, {SET})
    write_if_changed(target, merged)
    log('assets.json: %s' % ', '.join('%s %d' % kv for kv in sorted(rep.items())))


def copy_from(src_json, dst_json, log=print):
    """Copy the artist's backdrop.json and its tiles into the working folder (the folder is emptied of old tiles)."""
    with open(src_json, encoding='utf-8') as f:
        doc = json.load(f)
    sdir = os.path.dirname(os.path.abspath(src_json))
    ddir = os.path.dirname(os.path.abspath(dst_json))
    os.makedirs(ddir, exist_ok=True)
    keep = set(t['file'] for t in doc.get('tiles', []))
    for f in os.listdir(ddir):
        if f.lower().endswith(('.png', '.jpg', '.jpeg')) and f not in keep:
            os.remove(os.path.join(ddir, f))
    for name in sorted(keep):
        shutil.copyfile(os.path.join(sdir, name), os.path.join(ddir, name))
    shutil.copyfile(src_json, dst_json)
    log('copied %s and %d tiles into %s' % (src_json, len(keep), paths.rel_to_repo(ddir)))


def append_from(src_json, dst_json, log=print):
    """Pass S stage 2a: append the tiles of another artist's json (previews/street/east/east.json: the street's east
    end) to the working backdrop.json, after the tiles already there (a tile of the same file name is replaced in
    place), and copy their pictures. The ids of the tiles already there do not change (n counts per layer in file
    order, and the new tiles come last)."""
    with open(src_json, encoding='utf-8') as f:
        add = json.load(f)
    with open(dst_json, encoding='utf-8') as f:
        doc = json.load(f)
    sdir = os.path.dirname(os.path.abspath(src_json))
    ddir = os.path.dirname(os.path.abspath(dst_json))
    names = [t['file'] for t in add.get('tiles', [])]
    if not names:
        raise CardError('%s has no tiles' % src_json)
    tiles = doc.get('tiles', [])
    for t in add['tiles']:
        same = [i for i, u in enumerate(tiles) if u['file'] == t['file']]
        if same:
            tiles[same[0]] = t
        else:
            tiles.append(t)
        shutil.copyfile(os.path.join(sdir, t['file']), os.path.join(ddir, t['file']))
    doc['tiles'] = tiles
    with open(dst_json, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(doc, f, indent=1, ensure_ascii=False)
    log('appended %d tiles of %s to %s' % (len(names), src_json, paths.rel_to_repo(dst_json)))


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    json_path = opt('--json', DEFAULT_JSON)
    street = opt('--street', 'gurup')
    out_root = opt('--out')
    src = opt('--copy-from')
    more = opt('--append-from')
    catalog = '--no-catalog' not in argv
    try:
        if src:
            copy_from(src, json_path)
        if more:
            append_from(more, json_path)
        ids, errors = build(json_path, street, out_root, catalog)
    except (CardError, OSError, ValueError, KeyError) as e:
        print('cards: %s' % e)
        return 1
    print('cards %s: %d cards, %d errors' % (street, len(ids), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
