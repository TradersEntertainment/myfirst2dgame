"""python -m judge <tool> [args]   (run from pipeline/)

tools: frame, strip, blind, fx, motion, audio, ux, text, selftest, stubs
"""
import importlib
import sys

TOOLS = {"frame": "frame", "strip": "cli_strip", "blind": "blind", "fx": "fx", "motion": "motion", "audio": "audio",
         "ux": "ux", "text": "text", "selftest": "selftest", "stubs": "stubs"}


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in TOOLS:
        print(__doc__)
        return 2
    mod = importlib.import_module("judge." + TOOLS[sys.argv[1]])
    return mod.main(sys.argv[2:]) or 0


if __name__ == "__main__":
    sys.exit(main())
