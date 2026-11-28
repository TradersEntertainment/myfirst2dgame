"""Render one direction's frames at FINAL quality into a separate folder, so the draft frames stay as they are.

Run from pipeline/_explore/lale_surreal (the folder that holds kit/ and the four direction packages):

    python -m sheet.final_frames ters_lale            [--out DIR] [--only F1,F2,...] [--dry-run]
    python -m sheet.final_frames serbest | boya | mermer | baseline

Default out: previews/character/surreal/final/<direction>/  (the same file names as the drafts).
On the owner's PC set SUNTURN_RENDER_DEVICE=GPU first (kit/README.md "Quality, device, Windows").
Each direction's own code is used unchanged; this file only points its output somewhere else:
  ters_lale  F1-F8 through build.run_frames, then F9 (the baker) and the contact sheet
  serbest    F1-F8 through the kit, then the idea frames F10, F10b, F11 and F9 (extra.py)
  boya       F1-F8 through build.main, then F9 and F9b (baker.py)
  mermer     F1-F8 through build.main, then F9 (baker.py)
  baseline   F1-F8 of the realistic model through kit/baseline.py (needs SUNTURN_TRIPO_TOOLS, as the studio)
Written 2026-11-28 on Linux; not run at final quality here (no GPU). --dry-run only imports and prints the plan.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent                                 # pipeline/_explore/lale_surreal
REPO = HERE.parents[3]
sys.path.insert(0, str(ROOT))

ALL = ['F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7', 'F8']


def run(direction, out, only, dry):
    out = Path(out)
    names = only or ALL
    print('[final] %s -> %s  %s' % (direction, out, ','.join(names)), flush=True)
    if direction == 'ters_lale':
        from ters_lale import build as B
        from kit import frames
        if dry:
            return
        out.mkdir(parents=True, exist_ok=True)
        B.run_frames([n for n in names] + ([] if only else ['F9']), 'final', out)
        frames.contact_sheet(str(out), B.KEY['label'])
    elif direction == 'serbest':
        from serbest import build as B
        B.OUT = out
        from serbest import extra as E
        from kit import frames
        E.OUT, E.PARTS = out, out / 'parts'
        if dry:
            return
        E.PARTS.mkdir(parents=True, exist_ok=True)
        frames.render_all(B.build, B.KEY, str(out), quality='final', only=names)
        if not only:
            E.save(E.frame_two_shadows('final'), 'F10_two_shadows.jpg')
            E.save(E.frame_two_shadows('final', pose='run', name='F10b_run_shadows', lantern=(1.75, -2.5), cam_x=0.4),
                   'F10b_run_shadows.jpg')
            E.save(E.frame_cover_shadow('final'), 'F11_kneel_shadow.jpg')
            E.save(E.frame_two_shadows('final', name='F9_with_baker', lens_k=1.6, cam_x=-0.2, baker=True),
                   'F9_with_baker.jpg')
    elif direction == 'boya':
        from boya import build as B
        B.OUT = out
        from boya import baker as K
        K.OUT = out
        if dry:
            return
        B.main(['--out', str(out), '--quality', 'final', '--only', ','.join(names)])
        if not only:
            K.frame_f9(out_dir=out, quality='final')
            K.frame_f9_atelier(out_dir=out, quality='final')
    elif direction == 'mermer':
        from mermer import build as B
        from mermer import baker as K
        if dry:
            return
        B.main(['--out', str(out), '--quality', 'final', '--only', ','.join(names)])
        if not only:
            K.render_f9(str(out), 'final')
    elif direction == 'baseline':
        from kit import baseline as K
        if dry:
            return
        K.main(['--out', str(out), '--quality', 'final', '--only', ','.join(names)])
    else:
        raise SystemExit('direction: ters_lale | serbest | boya | mermer | baseline')


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('direction')
    ap.add_argument('--out', default='')
    ap.add_argument('--only', default='')
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args(argv)
    out = a.out or str(REPO / 'previews' / 'character' / 'surreal' / 'final' / a.direction)
    run(a.direction, out, [s for s in a.only.split(',') if s], a.dry_run)


if __name__ == '__main__':
    main()
