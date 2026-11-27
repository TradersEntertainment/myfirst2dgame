# -*- coding: utf-8 -*-
"""Logger for the setup: Saved/Logs/SunturnSetup.log (UTF-8) + Unreal Output Log.

Every line goes to two places:
  1. our own file Saved/Logs/SunturnSetup.log (the previous run is kept as
     SunturnSetup-prev.log), and
  2. Unreal's Output Log through unreal.log / log_warning / log_error, prefixed
     with "[sunturn]" so it is easy to filter.
Logging must never raise: a logging failure must not break the setup.
"""
from __future__ import annotations

import datetime
import io
import os
import traceback

PREFIX = "[sunturn] "


def _unreal_sink(level, text):
    try:
        import unreal
        if level == "ERROR":
            unreal.log_error(PREFIX + text)
        elif level == "WARN":
            unreal.log_warning(PREFIX + text)
        else:
            unreal.log(PREFIX + text)
    except Exception:
        pass


class SetupLog(object):
    def __init__(self):
        self.path = None
        self.lines = []          # in-memory copy of this run (for status() and tests)
        self.counts = {"INFO": 0, "WARN": 0, "ERROR": 0}

    # -- file handling --------------------------------------------------
    def begin(self, path):
        """Start a new log file for a run. Keeps the previous file as -prev."""
        self.lines = []
        self.counts = {"INFO": 0, "WARN": 0, "ERROR": 0}
        self.path = None
        try:
            folder = os.path.dirname(path)
            if folder and not os.path.isdir(folder):
                os.makedirs(folder, exist_ok=True)
            if os.path.isfile(path):
                prev = path[:-4] + "-prev.log" if path.endswith(".log") else path + ".prev"
                try:
                    os.replace(path, prev)
                except OSError:
                    pass
            with io.open(path, "w", encoding="utf-8", newline="\n") as fh:
                fh.write("")
            self.path = path
        except Exception as exc:
            _unreal_sink("WARN", "cannot open setup log file %r: %s" % (path, exc))

    def _write(self, level, text):
        stamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        line = "%s %-5s %s" % (stamp, level, text)
        self.lines.append(line)
        if len(self.lines) > 5000:
            del self.lines[:1000]
        self.counts[level] = self.counts.get(level, 0) + 1
        if self.path:
            try:
                with io.open(self.path, "a", encoding="utf-8", newline="\n") as fh:
                    fh.write(line + "\n")
            except Exception:
                pass
        _unreal_sink(level, text)

    # -- public API -------------------------------------------------------
    def info(self, text):
        self._write("INFO", u"%s" % (text,))

    def warn(self, text):
        self._write("WARN", u"%s" % (text,))

    def error(self, text):
        self._write("ERROR", u"%s" % (text,))

    def exception(self, text):
        """Error line plus the current traceback (indented) for diagnosis."""
        self._write("ERROR", u"%s" % (text,))
        try:
            for tb_line in traceback.format_exc().rstrip().splitlines():
                self._write("ERROR", u"    " + tb_line)
        except Exception:
            pass


LOG = SetupLog()
