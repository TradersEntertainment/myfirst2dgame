"""Asset registration. Generators live in pipeline/assets/<set>/<name>.py and register assets:

    from cozykit.registry import asset

    @asset('cmn_crate_a', category='prop_small', layer='play', tags=['wood', 'crate'])
    def crate_a(k):                 # k: build context (cozykit.build.Ctx)
        ...
        return k.merge(parts)       # ONE mesh object, 1..3 slots

Options: profile ('storybook' default | 'cinematic' | any profiles/*.json), category (a key of the
profile's budgets), layer (fore / play / close / mid / distant), sway (none / canopy /
tuft / cloth), tags, budget (defaults to the category budget; may only be lower), origin
('ground' | 'custom'), size_reason (needed above 400 KB), notes. Sockets are declared inside the
build function with k.socket(...) / k.light(...), in Blender space, next to the geometry they
belong to.

This module does not import bpy. The set name is the generator's folder name; asset ids must
start with '<set>_'.
"""
import hashlib
import importlib.util
import os
import sys

from . import paths, vocab
from . import profile as profmod

REGISTRY = {}           # id -> AssetSpec
_LOADED = {}            # module path -> module


class AssetSpec:
    def __init__(self, id, fn, set, module_path, category, layer, sway, tags, budget, origin, size_reason, notes,
                 profile=profmod.DEFAULT):
        self.id = id
        self.profile = profile
        self.fn = fn
        self.set = set
        self.module_path = module_path
        self.category = category
        self.layer = layer
        self.sway = sway
        self.tags = list(tags)
        self.budget = budget
        self.origin = origin
        self.size_reason = size_reason
        self.notes = notes

    def __repr__(self):
        return 'AssetSpec(%s, %s, %s)' % (self.id, self.category, os.path.basename(self.module_path))


class RegistryError(Exception):
    pass


def asset(id, category, layer='play', sway='none', tags=(), budget=None, origin='ground', size_reason=None,
          notes=None, profile=profmod.DEFAULT):
    def deco(fn):
        mod_path = os.path.abspath(sys.modules[fn.__module__].__file__)
        set_name = os.path.basename(os.path.dirname(mod_path))
        errs = []
        if not vocab.ID_RE.match(id):
            errs.append('id %r is not [a-z0-9_]' % id)
        if not id.startswith(set_name + '_'):
            errs.append('id %r must start with the set prefix %r' % (id, set_name + '_'))
        P = profmod.get(profile)
        if category not in P.budgets:
            errs.append('category %r unknown in profile %s (%s)' % (category, P.name, ', '.join(P.categories)))
        if layer not in vocab.LAYERS:
            errs.append('layer %r not in %s' % (layer, vocab.LAYERS))
        if sway not in vocab.SWAY:
            errs.append('sway %r not in %s' % (sway, vocab.SWAY))
        if origin not in ('ground', 'custom'):
            errs.append('origin %r must be ground or custom' % origin)
        b = P.budgets.get(category, 0) if budget is None else budget
        if category in P.budgets and b > P.budgets[category]:
            errs.append('budget %d above the %s budget %d' % (b, category, P.budgets[category]))
        if id in REGISTRY and REGISTRY[id].module_path != mod_path:
            errs.append('id %r registered twice (%s and %s)' % (id, REGISTRY[id].module_path, mod_path))
        if errs:
            raise RegistryError('; '.join(errs))
        REGISTRY[id] = AssetSpec(id, fn, set_name, mod_path, category, layer, sway, tags, b, origin, size_reason,
                                 notes, profile)
        return fn
    return deco


def set_dir(set_name, src_root=None):
    return os.path.join(src_root or paths.ASSETS_SRC, set_name)


def generator_files(set_name, src_root=None):
    d = set_dir(set_name, src_root)
    if not os.path.isdir(d):
        raise RegistryError('no generator folder %s' % d)
    return [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith('.py') and not f.startswith('_')]


def load_set(set_name, src_root=None):
    """Import every generator module of a set (once) and return its specs sorted by id."""
    d = set_dir(set_name, src_root)
    import bpy  # noqa: F401  generators may import mathutils / bmesh first; the bpy wheel needs bpy loaded before them
    if d not in sys.path:
        sys.path.insert(0, d)       # set-local helpers: files starting with '_' import as modules
    if paths.PIPELINE_DIR not in sys.path:
        sys.path.insert(0, paths.PIPELINE_DIR)
    for f in generator_files(set_name, src_root):
        if f in _LOADED:
            continue
        modname = 'cozyassets_%s_%s' % (set_name, os.path.basename(f)[:-3])
        spec = importlib.util.spec_from_file_location(modname, f)
        mod = importlib.util.module_from_spec(spec)
        sys.modules[modname] = mod
        spec.loader.exec_module(mod)
        _LOADED[f] = mod
    return sorted((s for s in REGISTRY.values() if s.set == set_name), key=lambda s: s.id)


def list_sets(src_root=None):
    root = src_root or paths.ASSETS_SRC
    return sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)) and not d.startswith('_')
                  and d != 'cal' and any(f.endswith('.py') for f in os.listdir(os.path.join(root, d))))


# Kit files whose bytes are part of every asset's source hash (they shape the exported bytes).
KIT_BUILD_SOURCES = ('__init__.py', 'vocab.py', 'profile.py', 'profiles/storybook.json', 'profiles/cinematic.json', 'paint.py', 'geo.py', 'foliage.py', 'materials.py', 'export.py',
                     'glb.py', 'sidecar.py', 'registry.py', 'build.py', 'paths.py')


def kit_hash():
    h = hashlib.sha1()
    for f in KIT_BUILD_SOURCES:
        with open(os.path.join(paths.KIT_DIR, f), 'rb') as fh:
            h.update(f.encode() + b'\0' + fh.read())
    return h.hexdigest()


def source_hash(spec):
    """Generator file + the set's shared '_*.py' helpers + kit sources + the asset id."""
    h = hashlib.sha1()
    h.update(spec.id.encode() + b'\0')
    with open(spec.module_path, 'rb') as f:
        h.update(f.read())
    d = os.path.dirname(spec.module_path)
    for f in sorted(os.listdir(d)):
        if f.startswith('_') and f.endswith('.py'):
            with open(os.path.join(d, f), 'rb') as fh:
                h.update(f.encode() + b'\0' + fh.read())
    h.update(kit_hash().encode())
    return h.hexdigest()
