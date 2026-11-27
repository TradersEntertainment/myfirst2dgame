"""Where things live. Every output location can be redirected so tests and reviewers can build
into /tmp: `--out <root>` on the build CLI, or the COZYKIT_OUT environment variable.

Layout under an output root R (the repository by default):
  R/Sunturn/SourceAssets/meshes/<set>/<assetId>.glb + <assetId>.asset.json
  R/previews/assets/<set>/<assetId>.jpg, _sheet.jpg
Scratch (never in the repo): COZYKIT_CACHE, default /tmp/sunturn-cozykit/ (texture cache, renders).
"""
import os

KIT_DIR = os.path.dirname(os.path.abspath(__file__))
PIPELINE_DIR = os.path.dirname(KIT_DIR)
REPO = os.path.dirname(PIPELINE_DIR)
ASSETS_SRC = os.path.join(PIPELINE_DIR, 'assets')          # generators: pipeline/assets/<set>/*.py
SCHEMAS = os.path.join(PIPELINE_DIR, 'schemas')
CATALOG_FRAGMENT = os.path.join(KIT_DIR, 'catalog', 'assets.cozykit.json')
GAME_CATALOG = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')


def out_root(root=None):
    return os.path.abspath(root or os.environ.get('COZYKIT_OUT') or REPO)


def mesh_dir(set_name, root=None):
    return os.path.join(out_root(root), 'Sunturn', 'SourceAssets', 'meshes', set_name)


def preview_dir(set_name, root=None):
    return os.path.join(out_root(root), 'previews', 'assets', set_name)


def preview_rel(set_name, asset_id):
    """Repository-relative preview path written into sidecars (independent of the output root)."""
    return 'previews/assets/%s/%s.jpg' % (set_name, asset_id)


def cache_dir(sub=''):
    d = os.path.join(os.environ.get('COZYKIT_CACHE', '/tmp/sunturn-cozykit'), sub)
    os.makedirs(d, exist_ok=True)
    return d


def rel_to_repo(path):
    return os.path.relpath(os.path.abspath(path), REPO).replace(os.sep, '/')
