"""Run a cozykit command line inside Blender's own Python (the owner's PC: Blender 5.0, numpy, no Pillow).

    blender -b --factory-startup --python-exit-code 1 --python pipeline/cozykit/tools/blender_run.py -- \
        cozykit.parts fit <creature.glb> moth --front -z --up +y

Everything after "--" is the module to run (cozykit.<name>) and its own arguments. The pipeline folder goes on the
module path, the module's main(argv) runs, and Blender exits with its status (0 when it succeeded). It runs the same
under a plain Python ("python blender_run.py -- cozykit.parts ..."), which is how the tests try it.
"""
import importlib
import os
import sys


def run(argv):
    if '--' in argv:
        argv = argv[argv.index('--') + 1:]
    else:
        argv = argv[1:]
    if not argv or not argv[0].startswith('cozykit.'):
        print('blender_run: give a cozykit module after "--", e.g. -- cozykit.parts fit <file.glb> moth')
        return 2
    pipeline = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    if pipeline not in sys.path:
        sys.path.insert(0, pipeline)
    mod = importlib.import_module(argv[0])
    return int(mod.main(argv[1:]) or 0)


if __name__ == '__main__':
    code = run(sys.argv)
    sys.stdout.flush()
    sys.exit(code)
