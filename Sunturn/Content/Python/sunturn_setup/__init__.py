# -*- coding: utf-8 -*-
"""Sunturn editor setup: imports SourceAssets into /Game/Sunturn/Gen and writes
Content/Sunturn/Data/gen_manifest.json for the game.

In the Unreal Editor's Python console (Output Log -> "Python"):

    import sunturn_setup; sunturn_setup.run(force=True)    # re-import everything
    import sunturn_setup; sunturn_setup.run()              # only new / changed files
    sunturn_setup.status()                                 # where is it?

The work happens over the next editor ticks; the log is
<Project>/Saved/Logs/SunturnSetup.log. See docs/SETUP_SCRIPT.md.

With no editor window (the commandlet never ticks, so run() would only write its
header there), the same import start to end in one call:

    UnrealEditor-Cmd.exe "<project>/Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()"

Its log ends with "SunturnSetup: blocking run done, N imported, M failed".

Only some sets (folders of SourceAssets/meshes), merged into the existing manifest with
nothing else touched (no other entry, no sound, no enhancement material, no card):

    import sunturn_setup; sunturn_setup.run_blocking(sets=["combatfx", "props", "foes", "kit"])

No run ever drops an entry it did not import, moves an id that already has a cooked
home, or replaces a backdrop card's own MI_<id>_Card (runner.py says how).
"""
from __future__ import annotations

from .config import PACKAGE_VERSION as __version__  # noqa: F401
from . import runner as _runner


def run(force=False, sets=None):
    """Start the setup. Returns True if it started (False if already running or the sets are wrong).
    sets: None for everything, or a list of folder names of SourceAssets/meshes to import and merge alone."""
    return _runner.start(force=force, sets=sets)


def run_blocking(force=False, sets=None):
    """The whole setup in one call, no tick callback (for -run=pythonscript, which never
    ticks). Returns 0 when clean, else the number of failures and errors (-1: not started).
    sets: None for everything, or a list of folder names of SourceAssets/meshes to import and merge alone."""
    return _runner.run_blocking(force=force, sets=sets)


def status():
    """Dict with phase, progress and errors of the current / last run."""
    return _runner.status()
