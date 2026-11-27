# -*- coding: utf-8 -*-
"""Runs automatically when the Unreal Editor starts (Python plugin feature).

It only schedules the Sunturn setup for later and returns at once:
  1. register a post-tick callback (runs after every editor frame),
  2. wait until the editor has ticked a while AND the asset registry finished
     its first scan,
  3. unregister itself and start sunturn_setup (which runs over the next ticks).

Nothing in this file may ever raise: an exception here would show up as a red
error at editor start-up. Set the environment variable SUNTURN_SETUP_DISABLE=1
to skip the automatic run (you can still run it by hand, see docs/SETUP_SCRIPT.md).
"""
try:
    import os as _os
    import unreal as _unreal
except Exception:          # not inside Unreal: do nothing at all
    _unreal = None

_MIN_TICKS = 60            # ~1 s of editor frames after start-up
_MAX_WAIT_TICKS = 36000    # give up waiting for the registry after ~10 min, start anyway
_state = {"handle": None, "busy": False, "ticks": 0}


def _say(level, text):
    try:
        fn = {"error": _unreal.log_error, "warning": _unreal.log_warning}.get(level, _unreal.log)
        fn("[sunturn] " + text)
    except Exception:
        pass


def _unregister():
    handle, _state["handle"] = _state["handle"], None
    if handle is not None:
        try:
            _unreal.unregister_slate_post_tick_callback(handle)
        except Exception as exc:
            _say("warning", "could not unregister start-up callback: %s" % exc)


def _registry_loading():
    try:
        return bool(_unreal.AssetRegistryHelpers.get_asset_registry().is_loading_assets())
    except Exception:
        return False


def _tick(delta_seconds):
    if _state["busy"] or _state["handle"] is None:
        return
    _state["busy"] = True          # re-entrancy guard (imports pump Slate)
    try:
        _state["ticks"] += 1
        if _state["ticks"] < _MIN_TICKS:
            return
        if _registry_loading() and _state["ticks"] < _MAX_WAIT_TICKS:
            return
        _unregister()              # run once
        try:
            import sunturn_setup
        except Exception as exc:
            _say("error", "setup package could not be imported, nothing was done: %s: %s"
                 % (type(exc).__name__, exc))
            return
        try:
            sunturn_setup.run(force=False)
        except Exception as exc:
            _say("error", "setup failed to start: %s: %s" % (type(exc).__name__, exc))
    except Exception as exc:
        _say("error", "start-up callback error: %s" % exc)
        _unregister()
    finally:
        _state["busy"] = False


def _is_editor():
    """unreal.is_editor() (VERIFIED). Startup scripts may also run in a -game /
    standalone process, where importing must never happen. If the call itself
    fails, assume the editor (the safe default for the owner's normal case)."""
    try:
        return bool(_unreal.is_editor())
    except Exception:
        return True


def _schedule():
    if _unreal is None:
        return
    try:
        if _os.environ.get("SUNTURN_SETUP_DISABLE", "").strip() in ("1", "true", "yes"):
            _say("info", "automatic setup disabled by SUNTURN_SETUP_DISABLE")
            return
        if not _is_editor():
            _say("info", "not the editor (-game / standalone): setup not scheduled")
            return
        _state["handle"] = _unreal.register_slate_post_tick_callback(_tick)
        _say("info", "setup scheduled (runs when the editor has finished loading)")
    except Exception as exc:
        _say("error", "could not schedule setup: %s" % exc)


try:
    _schedule()
except Exception:
    pass
