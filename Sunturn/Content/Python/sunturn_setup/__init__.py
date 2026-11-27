# -*- coding: utf-8 -*-
"""Sunturn editor setup: imports SourceAssets into /Game/Sunturn/Gen and writes
Content/Sunturn/Data/gen_manifest.json for the game.

In the Unreal Editor's Python console (Output Log -> "Python"):

    import sunturn_setup; sunturn_setup.run(force=True)    # re-import everything
    import sunturn_setup; sunturn_setup.run()              # only new / changed files
    sunturn_setup.status()                                 # where is it?

The work happens over the next editor ticks; the log is
<Project>/Saved/Logs/SunturnSetup.log. See docs/SETUP_SCRIPT.md.
"""
from __future__ import annotations

from .config import PACKAGE_VERSION as __version__  # noqa: F401
from . import runner as _runner


def run(force=False):
    """Start the setup. Returns True if it started (False if already running)."""
    return _runner.start(force=force)


def status():
    """Dict with phase, progress and errors of the current / last run."""
    return _runner.status()
