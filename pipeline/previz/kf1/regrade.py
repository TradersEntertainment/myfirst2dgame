"""Re-grade an existing EXR with the current scene.json grade (no re-render).
usage: python regrade.py <exr> <out.jpg> [camera] [--crop]"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import post  # noqa: E402

if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    with open(os.path.join(HERE, 'scene.json')) as f:
        scene = json.load(f)
    post.grade_file(a[0], a[1], scene, a[2] if len(a) > 2 else 'A', crop='--crop' in sys.argv)
    print('wrote', a[1])
