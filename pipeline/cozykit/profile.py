"""Contract PROFILES: the numbers of the asset contract, as data (pipeline/cozykit/profiles/*.json).

The rules themselves (one mesh, identity transform, slot vocabulary, MASK on foliage, sidecar
agreement, bounds, origin, front, sockets...) are style-agnostic and live in validate.py. The
LIMITS live in a profile: triangle budgets per category, maximum material count, texture size,
which texture kinds are allowed ('allow' / 'warn' / 'error'), base-colour formats, file-size
warning and hard cap, allowed glTF extensions.

Shipped: 'storybook' (TECH_SPEC 6.1 numbers; provisional style-B content, calibration set) and
'cinematic' (normal + ORM maps, 2048 px, ~10x budgets, 4 materials). A new profile is a new JSON
file with the same keys; nothing else changes. An asset names its profile in its sidecar
("profile"); the validator uses that unless --profile overrides it.
"""
import json
import os

DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'profiles')
DEFAULT = 'storybook'
KEYS = ('name', 'max_slots', 'budgets', 'tex_max_px', 'texture_kinds', 'opaque_base_formats', 'data_formats',
        'size_guide_kb', 'size_hard_kb', 'allowed_extensions')
TEXTURE_KINDS = ('baseColorTexture', 'emissiveTexture', 'metallicRoughnessTexture', 'normalTexture',
                 'occlusionTexture')
_CACHE = {}


class Profile:
    def __init__(self, d):
        missing = [k for k in KEYS if k not in d]
        if missing:
            raise ValueError('profile %r lacks %s' % (d.get('name'), missing))
        for k in KEYS:
            setattr(self, k, d[k])
        for kind in TEXTURE_KINDS:
            if self.texture_kinds.get(kind) not in ('allow', 'warn', 'error'):
                raise ValueError('profile %s: texture kind %s must be allow / warn / error' % (self.name, kind))
        self.size_guide_bytes = int(self.size_guide_kb) * 1024
        self.size_hard_bytes = int(self.size_hard_kb) * 1024
        self.categories = tuple(self.budgets)

    def __repr__(self):
        return 'Profile(%s)' % self.name


def names():
    return sorted(f[:-5] for f in os.listdir(DIR) if f.endswith('.json'))


def get(name=None):
    name = name or DEFAULT
    if name not in _CACHE:
        path = os.path.join(DIR, name + '.json')
        if not os.path.exists(path):
            raise ValueError('unknown profile %r (known: %s)' % (name, ', '.join(names())))
        with open(path, encoding='utf-8') as f:
            _CACHE[name] = Profile(json.load(f))
    return _CACHE[name]


def categories():
    out = []
    for n in names():
        for c in get(n).budgets:
            if c not in out:
                out.append(c)
    return tuple(out)
