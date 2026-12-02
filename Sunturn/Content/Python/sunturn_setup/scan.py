# -*- coding: utf-8 -*-
"""Find source files and decide which ones need (re)importing.

SourceAssets/meshes/**/*.glb          -> mesh, id = file name without extension (folders named "_*" or ".*" skipped)
SourceAssets/audio/**/*.wav|*.ogg     -> sound, id = file name without extension
SourceAssets/bodies/<id>.fbx|.glb     -> body (body stage 2): one skinned figure, its files are its routes

A run of named sets (runner: run_blocking(sets=[...])) walks only SourceAssets/meshes/<set>/ for each named set, and
no sounds and no bodies.

Each file gets a SHA-1 of its bytes. Saved/SunturnImportState.json remembers the
hash of every file that was imported successfully; a file is imported again only
when it is new, its bytes changed, its Unreal asset disappeared, or force=True.

This module does not import unreal (pure Python): existence checks are passed in.
"""
from __future__ import annotations

import hashlib
import os
import re

from . import config
from .fileio import read_json, write_json_atomic

_ID_RE = re.compile(r"^[a-z0-9_]+$")


class SourceFile(object):
    """One importable file."""

    def __init__(self, kind, asset_id, abs_path, rel, category):
        self.kind = kind            # "mesh" or "audio"
        self.id = asset_id
        self.abs_path = abs_path
        self.rel = rel              # posix path relative to SourceAssets/, e.g. "meshes/cal/cal_cube.glb"
        self.category = category    # mesh set ("cal") or audio category ("sfx")
        self.sha1 = ""
        self.loop = None            # audio only: True/False/None (unknown)
        self.reason = ""            # why it is (re)imported
        self.routes = []            # body only: [(route, abs path)] in config.BODY_ROUTES order

    def __repr__(self):
        return "SourceFile(%s %s %s)" % (self.kind, self.id, self.rel)


def sha1_of(path):
    h = hashlib.sha1()
    with open(path, "rb") as fh:
        while True:
            chunk = fh.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def _walk(root, exts):
    """Yield absolute paths of files under root with one of exts (sorted, stable). A folder whose name starts with
    "_" or "." is never entered: a round's working folders (the git-ignored raw downloads of a generator such as
    meshes/tripo_enemies/_raw/<task>/model.glb, whose every file is called "model"; a round's _tools and _cfg) and the
    audio's _archive_storybook of retired sounds (docs/audio/TRIAGE.md) are not game assets (the PC's phase 1 round,
    2026-12-01: three "mesh id 'model' appears twice" errors and one "model" imported into Gen/Meshes)."""
    if not os.path.isdir(root):
        return
    for folder, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if not d.startswith(("_", ".")))
        for name in sorted(files):
            if name.startswith("."):
                continue
            if os.path.splitext(name)[1].lower() in exts:
                yield os.path.join(folder, name)


def _rel(path, base):
    return os.path.relpath(path, base).replace(os.sep, "/")


def _audio_loop_table(paths, log):
    """id -> loop flag from SourceAssets/audio/audio_manifest.json (optional)."""
    data, err = read_json(paths.audio_manifest)
    if err:
        log.warn("audio_manifest.json unreadable (%s); loop flags from folder names" % err)
    table = {}
    if isinstance(data, dict):
        for entry in data.get("sounds") or []:
            if isinstance(entry, dict) and isinstance(entry.get("id"), str) and "loop" in entry:
                table[entry["id"]] = bool(entry.get("loop"))
    return table


def _mesh_roots(paths, sets, errors):
    """The folders a scan walks for meshes: all of SourceAssets/meshes, or SourceAssets/meshes/<set>/ per named set
    (a named set without its folder is an error line: nothing is imported for it)."""
    if sets is None:
        return [paths.mesh_source_dir]
    roots = []
    for name in sets:
        folder = os.path.join(paths.mesh_source_dir, name)
        if os.path.isdir(folder):
            roots.append(folder)
        else:
            errors.append("set %s: no folder %s (nothing imported for it)" % (name, _rel(folder, paths.source_dir)))
    return roots


def scan_sources(paths, log, sets=None):
    """Walk SourceAssets. Returns (files, errors). Hashes every file.

    sets: None walks everything; a list of set folder names (a run of named sets) walks only
    SourceAssets/meshes/<set>/ for each, and no sounds and no bodies."""
    files = []
    errors = []
    seen_mesh = {}
    for root in _mesh_roots(paths, sets, errors):
        for p in _walk(root, config.MESH_EXTS):
            rel = _rel(p, paths.source_dir)
            asset_id = os.path.splitext(os.path.basename(p))[0]
            if asset_id in seen_mesh:
                errors.append("mesh id %r appears twice (%s and %s); second one ignored"
                              % (asset_id, seen_mesh[asset_id], rel))
                continue
            if not _ID_RE.match(asset_id):
                log.warn("mesh id %r is not lowercase [a-z0-9_]; importing anyway" % asset_id)
            parts = rel.split("/")
            category = parts[1] if len(parts) > 2 else ""
            seen_mesh[asset_id] = rel
            files.append(SourceFile("mesh", asset_id, p, rel, category))
    if sets is not None:
        _hash_all(files, errors)
        return [f for f in files if f.sha1], errors

    loops = _audio_loop_table(paths, log)
    by_id = {}
    for p in _walk(paths.audio_source_dir, config.AUDIO_EXTS):
        rel = _rel(p, paths.source_dir)
        asset_id = os.path.splitext(os.path.basename(p))[0]
        ext = os.path.splitext(p)[1].lower()
        parts = rel.split("/")
        category = parts[1] if len(parts) > 2 else ""
        sf = SourceFile("audio", asset_id, p, rel, category)
        if asset_id in loops:
            sf.loop = loops[asset_id]
        elif category in config.LOOPING_CATEGORIES:
            sf.loop = True
        else:
            sf.loop = False
        prev = by_id.get(asset_id)
        if prev is not None:
            prev_ext = os.path.splitext(prev.abs_path)[1].lower()
            if prev_ext != ext and ".wav" in (prev_ext, ext):
                # A WAV twin of an OGG: WAV is always importable, so it wins.
                keep = sf if ext == ".wav" else prev
                drop = prev if keep is sf else sf
                log.info("audio %s: using %s, ignoring twin %s" % (asset_id, keep.rel, drop.rel))
                by_id[asset_id] = keep
            else:
                errors.append("audio id %r appears twice (%s and %s); second one ignored"
                              % (asset_id, prev.rel, rel))
            continue
        if not _ID_RE.match(asset_id):
            log.warn("audio id %r is not lowercase [a-z0-9_]; importing anyway" % asset_id)
        by_id[asset_id] = sf
    files.extend(sorted(by_id.values(), key=lambda f: f.rel))

    _hash_all(files, errors)
    files = [f for f in files if f.sha1]
    files.extend(scan_bodies(paths, log, errors))
    return files, errors


def _hash_all(files, errors):
    """The SHA-1 of every file ("" and an error line for one that cannot be read)."""
    for f in files:
        try:
            f.sha1 = sha1_of(f.abs_path)
        except Exception as exc:
            errors.append("cannot read %s: %s" % (f.rel, exc))
            f.sha1 = ""


def scan_bodies(paths, log, errors):
    """Body stage 2: SourceAssets/bodies/<id>.<route> -> one SourceFile per id (kind "body"), its routes in the order
    of config.BODY_ROUTES. rel is "bodies/<id>" (the state's key for all its files); the hash covers every route's
    bytes, so a change to either file imports the figure again."""
    groups = {}
    exts = tuple("." + r for r in config.BODY_ROUTES)
    for p in _walk(paths.body_source_dir, exts):
        aid = os.path.splitext(os.path.basename(p))[0]
        groups.setdefault(aid, {})[os.path.splitext(p)[1].lower().lstrip(".")] = p
    out = []
    for aid in sorted(groups):
        if not _ID_RE.match(aid):
            log.warn("body id %r is not lowercase [a-z0-9_]; importing anyway" % aid)
        routes = [(r, groups[aid][r]) for r in config.BODY_ROUTES if r in groups[aid]]
        f = SourceFile("body", aid, routes[0][1], "%s/%s" % (config.BODY_DIR, aid), config.BODY_DIR)
        f.routes = routes
        h = hashlib.sha1()
        try:
            for r, p in routes:
                h.update(("%s:%s;" % (r, sha1_of(p))).encode("ascii"))
        except Exception as exc:
            errors.append("cannot read body %s: %s" % (aid, exc))
            continue
        f.sha1 = h.hexdigest()
        out.append(f)
    return out


# ---------------------------------------------------------------------------
# Import state (Saved/SunturnImportState.json)
# ---------------------------------------------------------------------------

def empty_state():
    return {"version": 1, "setup_version": config.SETUP_VERSION, "files": {}, "materials": {}}


def load_state(path, log):
    data, err = read_json(path)
    if err:
        log.warn("import state %s unreadable (%s); starting fresh" % (path, err))
        return empty_state()
    if not isinstance(data, dict) or data.get("setup_version") != config.SETUP_VERSION:
        if data is not None:
            log.info("import state is from another setup version; everything will be re-imported")
        return empty_state()
    data.setdefault("files", {})
    data.setdefault("materials", {})
    if not isinstance(data["files"], dict):
        data["files"] = {}
    if not isinstance(data["materials"], dict):
        data["materials"] = {}
    return data


def save_state(path, state, log):
    err = write_json_atomic(path, state)
    if err:
        log.warn("could not write import state %s: %s" % (path, err))


def plan_imports(files, state, force, exists):
    """Return the files that need importing (each with .reason set).

    The import state (Saved/SunturnImportState.json) is the source of truth: it
    is saved after EVERY finished import, while gen_manifest.json is only
    written at certain points. So a file is up to date when its state record has
    the same SHA-1 and the asset that record names still exists - even if the
    manifest does not list it (e.g. the editor was closed in the middle of the
    first import; the next run then continues instead of starting over).

    exists(object_path) -> bool is supplied by the caller (asset registry check).
    """
    todo = []
    for f in files:
        rec = state["files"].get(f.rel)
        if force:
            f.reason = "forced"
        elif not isinstance(rec, dict):
            f.reason = "new"
        elif rec.get("sha1") != f.sha1:
            f.reason = "changed"
        elif not rec.get("path") or not exists(rec.get("path")):
            f.reason = "asset missing in project"
        else:
            continue
        todo.append(f)
    return todo


def priority_sound_ids(paths, log):
    """Sound ids the probe scene plays, from Content/Sunturn/Data/probe.json.

    Reads only the string values of its "ambience" and "ui_sounds" objects, in
    file order. These sounds are imported right after the meshes so the probe
    works early. The file is optional: missing or odd -> [] (normal order).
    """
    if not os.path.isfile(paths.probe_path):
        return []
    data, err = read_json(paths.probe_path)
    if err or not isinstance(data, dict):
        log.warn("probe.json unreadable (%s); sounds are imported in plain order" % (err or "not an object"))
        return []
    out = []
    for key in ("ambience", "ui_sounds"):
        section = data.get(key)
        if not isinstance(section, dict):
            continue
        for value in section.values():
            if isinstance(value, str) and value and value not in out:
                out.append(value)
    return out


def order_jobs(todo, first_sound_ids):
    """Meshes (and bodies) first, then the sounds named in first_sound_ids (in that order),
    then every other sound (stable: keeps the path order of scan_sources)."""
    rank = dict((sid, i) for i, sid in enumerate(first_sound_ids))

    def key(f):
        if f.kind in ("mesh", "body"):
            return (0, 0)
        if f.id in rank:
            return (1, rank[f.id])
        return (2, 0)
    return sorted(todo, key=key)       # sorted() is stable
