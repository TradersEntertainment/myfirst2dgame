"""Shared helpers: paths, decoding of generator files, colour science (OKLab / OKLCh), fonts.

No bpy here: this module is imported by the compositor and the comparison as well.
"""
import hashlib
import json
import os
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

# Paths are built with pathlib and handed on as str; nothing here is Linux-only. The two scratch
# folders default to the system temp folder (/tmp on Linux, %TEMP% on Windows).
PKG_DIR = str(Path(__file__).resolve().parent)
PIPELINE_DIR = str(Path(PKG_DIR).parent)
REPO = str(Path(PIPELINE_DIR).parent)
PREVIEWS = str(Path(REPO) / 'previews' / 'character')
SCRATCH = os.environ.get('SUNTURN_CHARACTER_SCRATCH') or str(Path(tempfile.gettempdir()) / 'sunturn-character')
POSES_DIR = str(Path(PKG_DIR) / 'poses')
TOOLS = os.environ.get('SUNTURN_TRIPO_TOOLS') or str(Path(tempfile.gettempdir()) / 'sunturn-tripo-tools')
# the kit's decoder is used read-only (it is a plain Node script; we only run it)
DECODER = str(Path(PIPELINE_DIR) / 'cozykit' / 'tools' / 'gltf_decode.mjs')
ROUND1 = str(Path(REPO) / 'docs' / 'design' / 'character' / 'lale_round1.json')

# the test subjects of tonight (used for the silhouette line-up and as defaults)
EXPLORE = os.path.join(PIPELINE_DIR, '_explore')
TORTOISE = os.path.join(EXPLORE, 'tripo_test3', 'cmn_tortoise', 'model.glb')
LANTERN = os.path.join(EXPLORE, 'tripo_test3', 'cmn_lokum_lantern', 'model.glb')
PEERS = [
    {'id': 'chr_neighbour', 'label': 'komşu (oturan, 70)', 'glb': os.path.join(EXPLORE, 'tripo_test3', 'chr_neighbour', 'model.glb'),
     'height': 1.24},
    {'id': 'v2_woman', 'label': 'v2 kadın', 'glb': os.path.join(EXPLORE, 'tripo_test2', 'v2_woman', 'model.glb'),
     'height': 1.66},
    {'id': 'chr_lale', 'label': 'taslak Lale', 'glb': os.path.join(EXPLORE, 'tripo_test3', 'chr_lale', 'model.glb'),
     'height': 1.66},
]

# Fonts: the OFL fonts in the repository (pipeline/ui/fonts: EB Garamond 400 as ui.ttf, 500 as
# title.ttf; licence OFL_EBGaramond.txt there), so a fresh checkout on any OS renders the same board.
# They carry the whole Turkish set (ş ğ ı İ ö ü ç; checked by font_check()). System fonts are only a
# fallback.
UI_FONTS = str(Path(PIPELINE_DIR) / 'ui' / 'fonts')
FONT_DIRS = [UI_FONTS, '/usr/share/fonts/truetype/liberation', '/usr/share/fonts/truetype/dejavu',
             str(Path(os.environ.get('WINDIR', 'C:/Windows')) / 'Fonts')]
FONTS = {
    'serif': ['ui.ttf', 'LiberationSerif-Regular.ttf', 'georgia.ttf'],
    'serif_italic': ['ui.ttf', 'LiberationSerif-Italic.ttf', 'georgiai.ttf'],
    'serif_bold': ['title.ttf', 'LiberationSerif-Bold.ttf', 'georgiab.ttf'],
    'sans': ['ui.ttf', 'LiberationSans-Regular.ttf', 'arial.ttf'],
    'mono': ['ui.ttf', 'DejaVuSansMono.ttf', 'consola.ttf'],
}
TURKISH = 'şŞğĞıİöÖüÜçÇ'


def ensure_dir(d):
    os.makedirs(d, exist_ok=True)
    return d


def font_path(kind='serif'):
    for name in FONTS[kind]:
        for d in FONT_DIRS:
            p = Path(d) / name
            if p.exists():
                return str(p)
    raise FileNotFoundError(FONTS[kind])


def font_check(kind='serif'):
    """True when the font has a glyph for every Turkish letter (reads the cmap through PIL)."""
    from PIL import ImageFont
    f = ImageFont.truetype(font_path(kind), 40)
    try:
        from fontTools.ttLib import TTFont  # optional
        cmap = TTFont(font_path(kind)).getBestCmap()
        return all(ord(c) in cmap for c in TURKISH)
    except ImportError:
        # fallback: a missing glyph renders as the same .notdef box for every missing letter
        notdef = f.getmask('￿').getbbox()
        return all(f.getmask(c).getbbox() != notdef for c in TURKISH)


# ---------------------------------------------------------------------------------------------
# generator files
# ---------------------------------------------------------------------------------------------

def glb_json(path):
    with open(path, 'rb') as f:
        head = f.read(20)
        n = struct.unpack('<I', head[12:16])[0]
        return json.loads(f.read(n))


def decode(src):
    """Return a GLB path Blender can import: meshopt / quantisation removed by the kit's Node decoder.
    Decoded copies are cached by content hash under the scratch folder. The file is parsed only."""
    with open(src, 'rb') as f:
        raw = f.read()
    js = glb_json(src)
    used = js.get('extensionsUsed', [])
    if not any(e in used for e in ('EXT_meshopt_compression', 'KHR_mesh_quantization')):
        return src
    out = os.path.join(ensure_dir(os.path.join(SCRATCH, 'decoded')), hashlib.sha1(raw).hexdigest()[:20] + '.glb')
    if not os.path.exists(out):
        node = shutil.which('node')
        if not node:
            raise RuntimeError('node is needed to decode %s' % src)
        if not os.path.isdir(os.path.join(TOOLS, 'node_modules', '@gltf-transform')):
            raise RuntimeError('install the decoder: npm install --prefix %s @gltf-transform/core '
                               '@gltf-transform/extensions @gltf-transform/functions meshoptimizer' % TOOLS)
        env = dict(os.environ, SUNTURN_TRIPO_TOOLS=TOOLS)
        r = subprocess.run([node, DECODER, str(src), str(out)], capture_output=True, text=True, timeout=300, env=env)
        if r.returncode != 0 or not os.path.exists(out):
            raise RuntimeError('decode failed: %s' % (r.stderr or r.stdout)[-2000:])
    return out


def resolve_subject(path):
    """A folder or a .glb -> (static model glb or None, rigged glb or None)."""
    p = Path(path)
    if p.is_dir():
        model = p / 'model.glb'
        rig = next((p / n for n in ('rigged.glb', 'rigged_export.glb') if (p / n).exists()), None)
        return (str(model) if model.exists() else None), (str(rig) if rig else None)
    return str(p), None


def round1_variant(vid):
    """The variant's record from lale_round1.json when the id (or its prefix) matches, else None."""
    try:
        with open(ROUND1, encoding='utf-8') as f:
            d = json.load(f)
    except (OSError, ValueError):
        return None
    for v in d.get('variants', []):
        i = v.get('id') or '\0'
        if vid == i or vid.startswith(i + '_') or vid == i.split('_')[0]:
            return v
    return None


# ---------------------------------------------------------------------------------------------
# colour (OKLab, Björn Ottosson's matrices)
# ---------------------------------------------------------------------------------------------

def srgb_to_linear(c):
    import numpy as np
    c = np.asarray(c, dtype=np.float64)
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def linear_to_srgb(c):
    import numpy as np
    c = np.clip(np.asarray(c, dtype=np.float64), 0, 1)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055)


def linear_to_oklab(rgb):
    import numpy as np
    rgb = np.asarray(rgb, dtype=np.float64)
    M1 = np.array([[0.4122214708, 0.5363325363, 0.0514459929],
                   [0.2119034982, 0.6806995451, 0.1073969566],
                   [0.0883024619, 0.2817188376, 0.6299787005]])
    M2 = np.array([[0.2104542553, 0.7936177850, -0.0040720468],
                   [1.9779984951, -2.4285922050, 0.4505937099],
                   [0.0259040371, 0.7827717662, -0.8086757660]])
    lms = rgb @ M1.T
    lms = np.cbrt(lms)
    return lms @ M2.T


def oklab_to_linear(lab):
    import numpy as np
    lab = np.asarray(lab, dtype=np.float64)
    M2i = np.array([[1.0, 0.3963377774, 0.2158037573],
                    [1.0, -0.1055613458, -0.0638541728],
                    [1.0, -0.0894841775, -1.2914855480]])
    M1i = np.array([[4.0767416621, -3.3077115913, 0.2309699292],
                    [-1.2684380046, 2.6097574011, -0.3413193965],
                    [-0.0041960863, -0.7034186147, 1.7076147010]])
    lms = (lab @ M2i.T) ** 3
    return lms @ M1i.T


def srgb8_to_oklch(rgb8):
    import numpy as np
    lab = linear_to_oklab(srgb_to_linear(np.asarray(rgb8, dtype=np.float64) / 255.0))
    L, a, b = lab[..., 0], lab[..., 1], lab[..., 2]
    C = np.hypot(a, b)
    h = (np.degrees(np.arctan2(b, a)) + 360.0) % 360.0
    return np.stack([L, C, h], -1)


def hexstr(rgb8):
    return '#%02X%02X%02X' % tuple(int(round(v)) for v in rgb8)


def hex_to_rgb8(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def hex_to_linear(h):
    import numpy as np
    return tuple(float(v) for v in srgb_to_linear(np.array(hex_to_rgb8(h)) / 255.0))
