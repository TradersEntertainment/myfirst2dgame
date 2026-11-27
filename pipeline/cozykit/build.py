"""Build asset sets: generate -> export -> sidecar -> validate -> preview -> contact sheet.

usage (from pipeline/):
  python -m cozykit.build <set> [ids...] [--preview] [--force] [--out <root>] [--night] [--list]
    --preview   render previews that are missing or older than their .glb, then refresh _sheet.jpg
                (with --force: re-render all of the selected assets)
    --force     rebuild even when the generator and kit sources are unchanged
    --out R     write meshes / previews under R instead of the repository (tests, reviewers)
    --list      list the registered assets of the set and exit
Incremental: an asset is skipped when its sidecar's source_hash matches and the .glb on disk
still has the recorded SHA-1. Output files are only written when their bytes change.
Exit status 0 when every asset built and validated, 1 otherwise.
"""
import hashlib
import os
import random
import sys
import time
import traceback
import zlib

from . import paths, registry
from .sidecar import socket_to_s


class Ctx:
    """What a generator's build function receives."""

    def __init__(self, spec):
        from . import materials  # noqa: F401  (bpy)
        self.spec = spec
        self.id = spec.id
        self.materials = {}          # slot -> bpy Material, in declaration order
        self.images = {}             # blender image name -> file path
        self.sockets = {}            # name -> S-space dict

    # -- painting / materials -------------------------------------------------------------------
    def atlas(self, name='atlas', px=512, masked=False, **kw):
        from .paint import Atlas
        return Atlas('%s_%s' % (self.id, name), px=px, masked=masked, **kw)

    def material(self, slot, atlas=None, color=(0.8, 0.8, 0.8), rough=None, metal=0.0, emit=0.0, emit_color=None,
                 normal=None, orm=None, occlusion=True):
        """Declare a slot (declaration order = glTF material order). atlas: paint.Atlas or None.
        normal / orm: paint.Atlas (or a file path) holding a tangent-space normal map / an
        occlusion-roughness-metallic map; only profiles that allow them (cinematic) will validate."""
        from . import materials
        if slot in self.materials:
            raise ValueError('%s: slot %r declared twice' % (self.id, slot))

        def img(src, colorspace):
            if src is None:
                return None
            path = src.file() if hasattr(src, 'file') else os.path.abspath(src)
            name = os.path.splitext(os.path.basename(path))[0]
            self.images[name] = path
            return materials.load_image(path, name, colorspace)
        image = img(atlas, 'sRGB')
        m = materials.slot_material(slot, image=image, color=color, rough=rough, metal=metal, emit=emit,
                                    emit_color=emit_color, normal=img(normal, 'Non-Color'), orm=img(orm, 'Non-Color'),
                                    occlusion=occlusion)
        self.materials[slot] = m
        return m

    # -- sockets ------------------------------------------------------------------------------
    def socket(self, name, pos, **kw):
        """Named local transform, authored in Blender space (front -Y). Stored in S."""
        self.sockets[name] = socket_to_s(name, pos, **kw)

    def light(self, pos, color='#ffc070', cd=20.0, radius=8.0, name='light'):
        self.socket(name, pos, color=color, cd=float(cd), radius=float(radius))

    # -- helpers ------------------------------------------------------------------------------
    def rng(self, salt=0):
        return random.Random(zlib.crc32(('%s/%s' % (self.id, salt)).encode()))

    def merge(self, parts, sink=0.0):
        """Join parts into the asset object. For origin 'ground' the lowest point is snapped to
        z = -sink (sink > 0 buries the base a little, e.g. tufts and rocks)."""
        from . import geo
        ob = geo.merge(parts, self.id, self.materials)
        if self.spec.origin == 'ground':
            geo.ground(ob, -sink)
        return ob


def _sha1(path):
    with open(path, 'rb') as f:
        return hashlib.sha1(f.read()).hexdigest()


def up_to_date(spec, out_root):
    from .export import read_sidecar
    d = paths.mesh_dir(spec.set, out_root)
    sc = read_sidecar(os.path.join(d, spec.id + '.asset.json'))
    glb = os.path.join(d, spec.id + '.glb')
    if not sc or not os.path.exists(glb):
        return False
    return sc.get('source_hash') == registry.source_hash(spec) and sc.get('glb_sha1') == _sha1(glb)


def build_one(spec, out_root=None):
    """Generate and export one asset in a fresh scene. Returns the export result dict."""
    from . import export, geo
    geo.reset_scene()
    k = Ctx(spec)
    ob = spec.fn(k)
    return export.export_asset(ob, spec, k.images, k.sockets, out_root)


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    out_root = None
    if '--out' in argv:
        i = argv.index('--out')
        out_root = argv[i + 1]
        del argv[i:i + 2]
    flags = {a for a in argv if a.startswith('--')}
    args = [a for a in argv if not a.startswith('--')]
    if not args:
        print(__doc__)
        return 2
    set_name, ids = args[0], args[1:]
    specs = registry.load_set(set_name)
    if '--list' in flags:
        for s in specs:
            print('%-24s %-12s %-6s %-7s %s' % (s.id, s.category, s.layer, s.sway, os.path.basename(s.module_path)))
        return 0
    if ids:
        unknown = [i for i in ids if i not in {s.id for s in specs}]
        if unknown:
            print('unknown asset ids: %s' % ', '.join(unknown))
            return 2
        specs = [s for s in specs if s.id in ids]
    from .validate import check_file
    failed = []
    rebuilt = []
    t_all = time.time()
    for spec in specs:
        if '--force' not in flags and up_to_date(spec, out_root):
            print('skip  %-24s (unchanged)' % spec.id)
            continue
        t0 = time.time()
        try:
            r = build_one(spec, out_root)
        except Exception:
            traceback.print_exc()
            print('FAIL  %-24s build error' % spec.id)
            failed.append(spec.id)
            continue
        rep = check_file(r['glb'])
        a = r['analysis']
        state = 'wrote' if (r['wrote_glb'] or r['wrote_sidecar']) else 'same '
        print('%s %-24s %6d tris  %6.1f KB  %-36s %4.1fs%s' % (
            state, spec.id, a['triangles'], r['bytes'] / 1024.0, ','.join(a['materials']), time.time() - t0,
            ('  [%s]' % '; '.join(r['notes'])) if r['notes'] else ''))
        for c, m in rep.errors:
            print('      error %s %s' % (c, m))
        for c, m in rep.warnings:
            if not (c == 'V13' and 'preview' in m):
                print('      warn  %s %s' % (c, m))
        if rep.errors:
            failed.append(spec.id)
        rebuilt.append(spec)
    if '--preview' in flags:
        from . import studio
        def stale(s):
            jpg = os.path.join(paths.preview_dir(s.set, out_root), s.id + '.jpg')
            glb = os.path.join(paths.mesh_dir(s.set, out_root), s.id + '.glb')
            return not os.path.exists(jpg) or os.path.getmtime(jpg) < os.path.getmtime(glb)
        todo = [s for s in specs if s.id not in failed and ('--force' in flags or stale(s))]
        for spec in todo:
            t0 = time.time()
            try:
                outs = studio.preview(spec, out_root, night='--night' in flags or None)
                print('prev  %-24s %s  %4.1fs' % (spec.id, ', '.join(os.path.basename(o) for o in outs), time.time() - t0))
            except Exception:
                traceback.print_exc()
                print('FAIL  %-24s preview error' % spec.id)
                failed.append(spec.id)
        sheet = studio.contact_sheet(set_name, out_root)
        print('sheet %s' % paths.rel_to_repo(sheet) if sheet else 'sheet: no previews')
    print('build %s: %d assets, %d rebuilt, %d failed, %.0fs' % (set_name, len(specs), len(rebuilt), len(failed),
                                                               time.time() - t_all))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
