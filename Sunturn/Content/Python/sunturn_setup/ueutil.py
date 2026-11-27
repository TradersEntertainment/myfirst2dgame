# -*- coding: utf-8 -*-
"""Small defensive wrappers around the Unreal Python API.

Rule of this package: every engine call can fail (renamed property, older engine
version, missing plugin). These helpers turn failures into a log line and a
default value, so one failed call never stops the whole setup.

Every unreal name used here is listed in docs/UE_API_FACTS.md.
"""
from __future__ import annotations

import unreal

from .log import LOG


def setp(obj, name, value, quiet=False):
    """obj.set_editor_property(name, value) -> True/False, never raises.

    facts: unreal._ObjectBase.set_editor_property (VERIFIED)."""
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as exc:
        if not quiet:
            LOG.warn("could not set %s.%s: %s" % (type(obj).__name__, name, exc))
        return False


def getp(obj, name, default=None, quiet=False):
    """obj.get_editor_property(name) with a default, never raises.

    facts: unreal._ObjectBase.get_editor_property (VERIFIED)."""
    try:
        return obj.get_editor_property(name)
    except Exception as exc:
        if not quiet:
            LOG.warn("could not read %s.%s: %s" % (type(obj).__name__, name, exc))
        return default


def setp_checked(obj, name, value):
    """Set and read back. True only if the read-back value equals what we set."""
    if not setp(obj, name, value):
        return False
    back = getp(obj, name, default=None, quiet=True)
    if back != value:
        LOG.warn("%s.%s read back as %r (wanted %r)" % (type(obj).__name__, name, back, value))
        return False
    return True


def enum_value(enum_name, member):
    """unreal.<enum_name>.<member> or None (enum spellings differ per version)."""
    try:
        return getattr(getattr(unreal, enum_name), member)
    except Exception:
        return None


def call(desc, fn, *args, **kwargs):
    """Run fn(*args) and log failures. Returns (ok, result)."""
    try:
        return True, fn(*args, **kwargs)
    except Exception as exc:
        LOG.warn("%s failed: %s: %s" % (desc, type(exc).__name__, exc))
        return False, None


def to_str(value):
    """str() of a Name/str/None; '' for None."""
    if value is None:
        return ""
    try:
        return str(value)
    except Exception:
        return ""


# ---------------------------------------------------------------------------
# Asset registry helpers
# ---------------------------------------------------------------------------

def asset_registry():
    """facts: unreal.AssetRegistryHelpers.get_asset_registry (VERIFIED)."""
    return unreal.AssetRegistryHelpers.get_asset_registry()


def _asset_class_name(ad):
    """Class short name of an AssetData ("StaticMesh", "SoundWave", ...).

    5.1+: asset_class_path.asset_name (VERIFIED); older: asset_class (VERIFIED,
    deprecated)."""
    path = getp(ad, "asset_class_path", default=None, quiet=True)
    if path is not None:
        name = to_str(getp(path, "asset_name", default=None, quiet=True))
        if name and name != "None":
            return name
    return to_str(getp(ad, "asset_class", default=None, quiet=True))


def assets_in(package_path, recursive=True, rescan=True):
    """List assets under a content folder as dicts.

    Returns [{"object_path", "package_name", "asset_name", "class"}...] sorted by
    object path. Never raises; returns [] on failure.
    facts: AssetRegistry.scan_paths_synchronous / get_assets_by_path (VERIFIED),
           AssetData.package_name / asset_name (VERIFIED)."""
    out = []
    try:
        reg = asset_registry()
    except Exception as exc:
        LOG.warn("asset registry unavailable: %s" % exc)
        return out
    if rescan:
        try:
            reg.scan_paths_synchronous([package_path], True)
        except Exception as exc:
            LOG.warn("scan_paths_synchronous(%s) failed: %s" % (package_path, exc))
    try:
        found = reg.get_assets_by_path(package_path, recursive) or []
    except Exception as exc:
        LOG.warn("get_assets_by_path(%s) failed: %s" % (package_path, exc))
        return out
    for ad in found:
        pkg = to_str(getp(ad, "package_name", default=None, quiet=True))
        name = to_str(getp(ad, "asset_name", default=None, quiet=True))
        if not pkg or not name:
            continue
        out.append({
            "object_path": "%s.%s" % (pkg, name),   # object_path was removed in 5.1
            "package_name": pkg,
            "asset_name": name,
            "class": _asset_class_name(ad),
        })
    out.sort(key=lambda a: a["object_path"])
    return out


def asset_exists(object_path):
    """facts: EditorAssetLibrary.does_asset_exist (VERIFIED)."""
    if not object_path:
        return False
    try:
        return bool(unreal.EditorAssetLibrary.does_asset_exist(object_path))
    except Exception as exc:
        LOG.warn("does_asset_exist(%s) failed: %s" % (object_path, exc))
        return False


def load(object_path):
    """facts: EditorAssetLibrary.load_asset (VERIFIED). None on failure."""
    try:
        return unreal.EditorAssetLibrary.load_asset(object_path)
    except Exception as exc:
        LOG.warn("load_asset(%s) failed: %s" % (object_path, exc))
        return None


def path_of(obj):
    """facts: unreal._ObjectBase.get_path_name (VERIFIED)."""
    try:
        return to_str(obj.get_path_name())
    except Exception:
        return ""
