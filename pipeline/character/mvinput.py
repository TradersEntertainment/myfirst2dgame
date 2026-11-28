"""character.mvinput: turn an image route's "steps" into the generator's four input pictures.

    cd pipeline
    python -m character.mvinput ../docs/design/character/lale_round2.json --route <route id>
        [--out DIR] [--sheet FILE.jpg] [--draft] [--without step,step] [--decisions FILE.json]
        [--blind] [--list]

The route's "steps" are data: each names a handler here; a step this tool does not know stops the run
before anything is loaded. A route may say "same_as" another route with exceptions; that is resolved
first. Numbers are read from each step's own sentence where it has them (the log says where every
number came from) and may be overridden by a "params" object in the step.

Written into <out> (default pipeline/_explore/<document's file name without .json>/<route>/input/):
    front.png left.png back.png right.png   orthographic, even neutral light, plain #808080 ground
    check_head.png                          the grafted head: front, three-quarter and profile; top row
                                            before the bone step, bottom row after
    corrected.glb                           the corrected figure (static), for the board and blind frames
    steps_log.json                          per step: what was measured, before and after, applied or not
and a contact sheet for the director (--sheet, default previews/character/<json stem>_inputs/...).

'left' is the view of HER left side (the camera stands on her left; she faces the picture's left
edge), 'right' the view of her right side.

Nothing here judges a face. Where a step says "if it reads as a different person, do not apply",
the tool renders before and after, measures what can be measured (creasing), and takes the verdict
from --decisions (a small JSON kept beside the inputs: {"<step>": {"apply": false, "why": "..."}}).
"""
import argparse
import json
import math
import os
import random
import re
import shutil
import string
import sys
import tempfile
import time

from . import common

ROUTE_STEPS_OFF = ('gate_before_credits',)      # named in the JSON, done by people after this tool
STUDIO_STEPS = [                                # not in the JSON: added by the studio, logged, can be turned off
    {'step': 'coat_waist_hint', 'after': 'coat_hem_vent_gap',
     'do': 'a hint of waist in the coat\'s side seams: 2.0 cm in on each side at 1.04 m, fading over 0.17 m above and below; '
           'the back seam 0.8 cm. A civilian man\'s coat worn by a woman, never a fitted coat.',
     'source': 'selection report 1 and 3: "the hips and the way the coat flares look female" (candidate d)'},
    {'step': 'coat_buttons', 'after': 'coat_waist_hint',
     'do': 'one row of 4 plain buttons, 2.1 cm, down the edge of the coat\'s right front from 1.13 m to 0.80 m, '
           'so the single row cannot be missed.',
     'source': 'round 1: six of eight coats came back double-breasted; the generator copies what it sees'},
]


# ---------------------------------------------------------------------------------------------
# the route as data
# ---------------------------------------------------------------------------------------------

def image_routes(doc):
    """{route id: image_route object} of a round document."""
    out = {}
    for f in doc.get('finalists', []):
        r = f.get('image_route')
        if isinstance(r, dict) and r.get('id'):
            out[r['id']] = r
    return out


def resolve_steps(doc, route_id, _seen=()):
    """The route's steps in order, with a "same_as" indirection carried out: every step of the route it
    names, except the steps it names in quotes after "except", which are replaced (in place) by the
    steps that follow the same_as entry. Steps whose "applies_to" names another route are left out."""
    routes = image_routes(doc)
    if route_id not in routes:
        raise KeyError('no image route "%s" in the document (routes: %s)' % (route_id, ', '.join(sorted(routes)) or 'none'))
    if route_id in _seen:
        raise ValueError('same_as goes in a circle: %s' % ' -> '.join(_seen + (route_id,)))
    steps = routes[route_id].get('steps')
    if not isinstance(steps, list) or not steps:
        raise ValueError('route "%s" has no steps' % route_id)
    for s in steps:
        if not isinstance(s, dict) or not isinstance(s.get('step'), str):
            raise ValueError('route "%s": a step without a name: %r' % (route_id, s))
    out = []
    if steps[0]['step'] == 'same_as':
        text = steps[0].get('do', '')
        ref = [r for r in routes if r != route_id and re.search(r'\b%s\b' % re.escape(r), text)]
        if len(ref) != 1:
            raise ValueError('route "%s": same_as must name exactly one other route; found %s in %r' % (route_id, ref or 'none', text))
        base = resolve_steps(doc, ref[0], _seen + (route_id,))
        m = re.search(r'\bexcept\b(.*)', text, flags=re.S)
        excepted = re.findall(r"'([A-Za-z0-9_]+)'", m.group(1)) if m else []
        rest = steps[1:]
        names = [b['step'] for b in base]
        for e in excepted:
            if e not in names:
                raise ValueError('route "%s": same_as excepts "%s", which "%s" does not have' % (route_id, e, ref[0]))
        if excepted and not rest:
            raise ValueError('route "%s": same_as excepts %s but gives no step to put in its place' % (route_id, excepted))
        if len(excepted) == len(rest):
            swap = {e: [r] for e, r in zip(excepted, rest)}
        elif len(excepted) == 1:
            swap = {excepted[0]: list(rest)}
        elif not excepted:
            swap = {}
        else:
            raise ValueError('route "%s": same_as excepts %d steps but %d follow; say which replaces which' % (route_id, len(excepted), len(rest)))
        for b in base:
            if b['step'] in swap:
                out += [dict(r, replaces=b['step']) for r in swap[b['step']]]
            else:
                out.append(dict(b))
        if not excepted:
            out += [dict(r) for r in rest]
        for o in out:
            o.setdefault('from_route', ref[0])
    else:
        if any(s['step'] == 'same_as' for s in steps[1:]):
            raise ValueError('route "%s": same_as must be the first step' % route_id)
        out = [dict(s) for s in steps]
    # a step that says it applies to another route only is not this route's
    return [s for s in out if not (s.get('applies_to') and route_id not in s['applies_to'])]


def plan_steps(doc, route_id, without=()):
    """resolve_steps plus the studio's own steps in their places. Fails loudly on a step no handler
    knows. Returns the list the tool will run."""
    steps = resolve_steps(doc, route_id)
    out = []
    for s in steps:
        out.append(s)
        for extra in STUDIO_STEPS:
            if extra['after'] == s['step']:
                out.append(dict(extra, studio=True))
    # an addition that follows another addition
    changed = True
    while changed:
        changed = False
        names = [s['step'] for s in out]
        for extra in STUDIO_STEPS:
            if extra['step'] not in names and extra['after'] in names:
                out.insert(names.index(extra['after']) + 1, dict(extra, studio=True))
                changed = True
                break
    unknown = [s['step'] for s in out if s['step'] not in HANDLERS]
    if unknown:
        raise ValueError('route "%s" has steps this tool does not know: %s (known: %s)' % (
            route_id, ', '.join(unknown), ', '.join(sorted(HANDLERS))))
    for s in out:
        s['off'] = s['step'] in without
    return out


def _num(text, pattern, default, cast=float, scale=1.0):
    """A number from a step's sentence: (value, where it came from)."""
    m = re.search(pattern, text or '', flags=re.I | re.S)
    if not m:
        return default, 'default'
    try:
        return cast(m.group(1)) * scale if cast is float else cast(m.group(1)), 'the step\'s text'
    except ValueError:
        return default, 'default'


def _hex(text, pattern, default):
    m = re.search(pattern, text or '', flags=re.I | re.S)
    return (m.group(1).upper(), 'the step\'s text') if m else (default, 'default')


def step_params(step):
    """The numbers a step runs with: defaults, overridden by what its sentence says, overridden by an
    explicit "params" object. Returns ({name: value}, {name: source})."""
    t = step.get('do', '')
    name = step['step']
    P, S = {}, {}

    def put(k, vs):
        P[k], S[k] = vs
    if name == 'decode':
        put('height_m', _num(t, r'scale each to ([\d.]+) m', 1.66))
    elif name == 'pose_arms':
        put('below_horizontal_deg', _num(t, r'(\d+(?:\.\d+)?) degrees below horizontal', 45.0))
        put('wrist_clear_m', _num(t, r'at least (\d+(?:\.\d+)?) cm between wrist and coat', 0.08, scale=0.01))
        put('feet_apart_m', _num(t, r'Feet ([\d.]+) m apart', 0.25))
        P['palm_turn_deg'], S['palm_turn_deg'] = 45.0, ('studio: the step says "palm facing the thigh" (0 deg), and the next step checks "four gaps '
                                                         'visible on both hands in the front view"; a palm that faces the thigh shows the front camera the '
                                                         'hand edge-on, so the hand is turned 45 deg about the forearm and front, back and side all see the gaps')
    elif name == 'arm_length':
        put('target_m', _num(t, r'is ([\d.]+) \+/- [\d.]+ m', 0.50))
        put('tolerance_m', _num(t, r'\+/- ([\d.]+) m', 0.01))
        put('upper_factor', _num(t, r'upperarm_l/r by ([\d.]+)', 1.03))
        put('lower_factor_in_text', _num(t, r'lowerarm_l/r along the bone by ([\d.]+)', 1.10))
        put('visible_stretch_ratio', (1.16, 'default'))
    elif name == 'spread_fingers':
        m = re.search(r'by\s+(-?\d+),\s*(-?\d+),\s*\+?(-?\d+),\s*\+?(-?\d+)\s+degrees', t)
        put('fan_deg', ([float(m.group(i)) for i in range(1, 5)], 'the step\'s text') if m else ([-12.0, -4.0, 4.0, 12.0], 'default'))
        put('thumb_deg', _num(t, r'thumb_01 abducted (\d+(?:\.\d+)?) degrees', 25.0))
        put('separate_fused', (True, 'studio: tried once, kept (the picture is better: see the contact sheet)'))
    elif name == 'graft_head':
        put('above_collar_m', _num(t, r'([\d.]+) cm above the top of the shirt collar', 0.015, scale=0.01))
        put('crown_to_chin_m', _num(t, r'crown to chin = ([\d.]+) m', 0.22))
        put('band_m', _num(t, r'with a (\d+(?:\.\d+)?) cm skin cylinder', 0.02, scale=0.01))
    elif name in ('age_in_the_bone', 'design_away_the_resemblance'):
        pushes = []
        m = re.search(r'gonial angles? inward (\d+(?:\.\d+)?) mm[^;.]*?radius (\d+(?:\.\d+)?) mm', t, flags=re.I)
        if m:
            pushes.append({'at': 'gonial', 'direction': 'inward', 'mm': float(m.group(1)), 'radius_mm': float(m.group(2))})
        m = re.search(r'mid-cheek outward (\d+(?:\.\d+)?) mm[^;.]*?radius (\d+(?:\.\d+)?) mm', t, flags=re.I)
        if m:
            pushes.append({'at': 'midcheek', 'direction': 'outward', 'mm': float(m.group(1)), 'radius_mm': float(m.group(2))})
        m = re.search(r'chin lengthened (\d+(?:\.\d+)?) mm downward[^;.]*?radius (\d+(?:\.\d+)?) mm', t, flags=re.I)
        if m:
            pushes.append({'at': 'chin', 'direction': 'down', 'mm': float(m.group(1)), 'radius_mm': float(m.group(2))})
        put('pushes', (pushes, 'the step\'s text' if pushes else 'none found in the step\'s text'))
        put('crease_limit_deg', (30.0, 'default'))
    elif name == 'hair_knot_and_nape':
        m = re.search(r'hair edge ([\d.]+)-([\d.]+) m', t)
        put('hair_edge_m', ((float(m.group(1)) + float(m.group(2))) / 2, 'the step\'s text (middle of the range)') if m else (1.51, 'default'))
        put('hair_edge_range_m', ([float(m.group(1)), float(m.group(2))], 'the step\'s text') if m else ([1.50, 1.52], 'default'))
        m = re.search(r'(\d+(?:\.\d+)?) x (\d+(?:\.\d+)?) x (\d+(?:\.\d+)?) cm', t)
        put('knot_m', ([float(m.group(i)) / 100 for i in (1, 2, 3)], 'the step\'s text') if m else ([0.07, 0.05, 0.04], 'default'))
        put('knot_above_edge_m', _num(t, r'centre (\d+(?:\.\d+)?) cm above the hair edge', 0.02, scale=0.01))
        put('hair_hex', _hex(t, r'near-black brown (#[0-9A-Fa-f]{6})', '#2A211C'))
        put('bare_neck_min_m', (0.02, 'what_to_check: at least 2 cm of bare neck from behind'))
    elif name == 'coat_hem_vent_gap':
        put('hem_m', _num(t, r'bisect at ([\d.]+) m', 0.42))
        put('vent_top_m', _num(t, r'vent from the hem to ([\d.]+) m', 0.70))
        put('vent_open_m', _num(t, r'opened (\d+(?:\.\d+)?) cm at the hem', 0.03, scale=0.01))
        put('lining_hex', _hex(t, r'lining plane (#[0-9A-Fa-f]{6})', '#2E2A26'))
        put('hip_line_m', _num(t, r'hip line \(([\d.]+) m\)', 0.88))
        put('flare', _num(t, r'outward ([\d.]+) about the vertical', 1.06))
        put('blend_m', _num(t, r'blended over (\d+(?:\.\d+)?) cm', 0.05, scale=0.01))
        put('air_min_m', _num(t, r'air gap of at least (\d+(?:\.\d+)?) cm', 0.015, scale=0.01))
    elif name == 'coat_waist_hint':
        put('waist_z_m', _num(t, r'at ([\d.]+) m', 1.04))
        put('side_m', _num(t, r'(\d+(?:\.\d+)?) cm in on each side', 0.02, scale=0.01))
        put('back_m', _num(t, r'back seam (\d+(?:\.\d+)?) cm', 0.008, scale=0.01))
        put('fade_m', _num(t, r'fading over ([\d.]+) m', 0.17))
    elif name == 'coat_buttons':
        put('count', _num(t, r'row of (\d+)', 4, cast=int))
        put('diameter_m', _num(t, r'buttons, (\d+(?:\.\d+)?) cm', 0.021, scale=0.01))
        put('top_m', _num(t, r'from ([\d.]+) m to', 1.13))
        put('bottom_m', _num(t, r'to ([\d.]+) m', 0.80))
        put('horn_hex', ('#6E5C48', 'default'))
    elif name == 'pullover':
        put('knit_hex', _hex(t, r'grey knit (#[0-9A-Fa-f]{6})', '#8A8784'))
        put('neck_band_m', _num(t, r'edge band (\d+(?:\.\d+)?) cm', 0.015, scale=0.01))
        put('linen_hex', _hex(t, r'linen (#[0-9A-Fa-f]{6})', '#D3CBBB'))
    elif name == 'regrade':
        for k, pat, d in (('coat_hex', r'coat (#[0-9A-Fa-f]{6})', '#3B3631'), ('trousers_hex', r'trousers (#[0-9A-Fa-f]{6})', '#4E4943'),
                          ('linen_hex', r'linen (#[0-9A-Fa-f]{6})', '#D3CBBB'), ('boots_hex', r'boots (#[0-9A-Fa-f]{6})', '#5A4434'),
                          ('iris_hex', r'irises darkened to (#[0-9A-Fa-f]{6})', '#2B1D16')):
            put(k, _hex(t, pat, d))
        m = re.search(r'OKLCh L ([\d.]+), C ([\d.]+), h ([\d.]+)', t)
        put('skin_LCh', ([float(m.group(i)) for i in (1, 2, 3)], 'the step\'s text') if m else ([0.68, 0.055, 70.0], 'default'))
    elif name == 'render':
        m = re.search(r'(\d{3,5}) x (\d{3,5}) px', t)
        put('size_px', ([int(m.group(1)), int(m.group(2))], 'the step\'s text') if m else ([1024, 1536], 'default'))
        put('background_hex', _hex(t, r'mid-grey (#[0-9A-Fa-f]{6})', '#808080'))
        put('camera_height_m', _num(t, r'camera at ([\d.]+) m height', 0.85))
        put('fill', _num(t, r'fills (\d+(?:\.\d+)?) % of the height', 0.90, scale=0.01))
        put('samples', (16, 'default'))
    for k, v in (step.get('params') or {}).items():
        P[k], S[k] = v, 'the step\'s "params"'
    return P, S


# ---------------------------------------------------------------------------------------------
# the run
# ---------------------------------------------------------------------------------------------

class Run:
    """Everything one route's run carries from step to step."""

    def __init__(self, doc, route_id, args):
        self.doc = doc
        self.route_id = route_id
        self.route = image_routes(doc)[route_id]
        self.args = args
        self.draft = bool(args.draft)
        self.B = None            # the body (mvinput_mesh.Fig)
        self.D = None            # the head donor
        self.mats = {}
        self.tex_head = None
        self.tex_body = None
        self.iris = None
        self.hair_patch = None
        self.frozen = False
        self.records = []
        self.notes = {}
        self.t0 = time.time()

    def decision(self, step):
        return (self.args.decisions_data or {}).get(step) or {}

    def source(self, key):
        """A source file of the route (body or head), from the route's "inputs_from"; a folder's
        rigged.glb or rigged_export.glb, whichever exists."""
        rel = self.route['inputs_from'][key]
        rel = rel.split(' (')[0].strip()
        p = os.path.normpath(os.path.join(common.REPO, *rel.replace('\\', '/').split('/')))
        if os.path.exists(p):
            return p
        d = os.path.dirname(p)
        for n in ('rigged.glb', 'rigged_export.glb'):
            q = os.path.join(d, n)
            if os.path.exists(q):
                return q
        raise FileNotFoundError('%s source not found: %s' % (key, p))


def _r(v, n=4):
    return round(float(v), n)


def need_frozen(R):
    """The first step that works on geometry freezes the pose; the rig is gone after that."""
    from . import mvinput_mesh as mm
    if R.frozen:
        return
    mm.bake_pose(R.B)
    shift, scale = mm.ground_and_scale(R.B)
    R.notes['freeze'] = {'ground_shift_m': _r(shift, 5), 'scale': _r(scale, 5)}
    R.frozen = True


def _wrist_clearance(R):
    """How far the cuff stands from the coat's body: the smallest distance between the arm's surface
    within 7 cm of the wrist and the coat that is not arm. Works before the pose is frozen."""
    import numpy as np
    from scipy.spatial import cKDTree
    from . import mvinput_mesh as mm, mvinput_scene as scn
    B = R.B
    co = scn.world_points([B.ob]) if B.arm is not None else mm.coords(B.ob)
    names, W = mm.weights(B.ob)
    arm = mm.family_weight(names, W, mm.ARM_KEYS)
    J = mm.joints_now(B) if B.arm is not None else B.joints
    zone, vm = mm.zone_masks(B.ob)
    body = vm['coat'] & (arm < 0.2)
    if body.sum() < 10:
        return None
    tree = cKDTree(co[body])
    out = {}
    for s in 'lr':
        w = np.asarray(J['hand_' + s])
        near = (arm > 0.6) & (np.linalg.norm(co - w, axis=1) < 0.07)
        if not near.any():
            continue
        d, _ = tree.query(co[near])
        out[s] = _r(d.min())
    return out


# --- step handlers: each returns a record with 'applied' (and 'why' when it is false)

def h_decode(R, step, P):
    import bpy
    from . import mvinput_mesh as mm, mvinput_scene as scn
    scn.reset()
    rec = {}
    body_src, head_src = R.source('body'), R.source('head')
    for key, src in (('body', body_src), ('head', head_src)):
        js = common.glb_json(src)
        used = js.get('extensionsUsed', [])
        rec[key] = {'file': os.path.relpath(src, common.REPO).replace(os.sep, '/'),
                    'compressed': [e for e in used if e in ('EXT_meshopt_compression', 'KHR_mesh_quantization')],
                    'decoded_with': 'cozykit/tools/gltf_decode.mjs (through character.common.decode)' if any(
                        e in used for e in ('EXT_meshopt_compression', 'KHR_mesh_quantization')) else 'not needed'}
    R.B = mm.load_rigged(body_src, P['height_m'], name='fig')
    zones = mm.name_surfaces(R.B)
    co = mm.coords(R.B.ob)
    rec['body'].update({'triangles': len(R.B.ob.data.polygons), 'joints': len(R.B.arm.data.bones),
                        'vertices_welded': R.B.notes['welded'], 'front': R.B.front,
                        'height_m': _r(co[:, 2].max() - co[:, 2].min()), 'surfaces_by_area': zones})
    R.D = mm.load_rigged(head_src, P['height_m'], name='donor')
    zones_d = mm.name_surfaces(R.D)
    cod = mm.coords(R.D.ob)
    rec['head'].update({'triangles': len(R.D.ob.data.polygons), 'joints': len(R.D.arm.data.bones),
                        'vertices_welded': R.D.notes['welded'], 'front': R.D.front,
                        'height_m': _r(cod[:, 2].max() - cod[:, 2].min()), 'surfaces_by_area': zones_d})
    mm.bake_pose(R.D)                      # the donor is used as it stands
    R.D.ob.hide_render = True
    # materials the steps share
    R.mats['skin'] = scn.mat_flat('skin_fill', '#B9795F', rough=0.6)
    R.mats['coat'] = scn.mat_flat('coat_fill', '#26221E', rough=0.9)
    R.mats['lining'] = scn.mat_flat('lining', '#2E2A26', rough=0.85)
    R.mats['band'] = scn.mat_vertex_colour('seam_band')
    R.B.notes['skin_fill'] = R.mats['skin']
    rec['applied'] = True
    return rec


def h_pose_arms(R, step, P):
    from . import mvinput_mesh as mm, mvinput_rig as rig
    B = R.B
    if B.arm is None:
        return {'applied': False, 'why': 'the pose is already frozen'}
    hip = B.notes['hip_joint_z']
    rec = {'skirt_taken_off_the_legs': rig.free_skirt(B, hip - 0.02)}
    rec['arms'] = rig.pose_arms(B, P['below_horizontal_deg'], palm_turn=P['palm_turn_deg'])
    rec['stance'] = rig.stance(B, P['feet_apart_m'])
    cl = _wrist_clearance(R)
    rec['cuff_to_coat_m'] = cl
    ok_angle = all(abs(rec['arms'][s]['after']['below_horizontal_deg'] - P['below_horizontal_deg']) < 0.5 and
                   rec['arms'][s]['after']['elbow_bend_deg'] < 0.5 for s in 'lr')
    ok_clear = cl is not None and all(v >= P['wrist_clear_m'] for v in cl.values())
    rec['shoulders'] = 'clavicles left as generated (no shrug added or removed); slope %s deg' % (
        ', '.join('%s %.1f' % (s, rec['arms'][s]['shoulder_slope_deg']) for s in 'lr'))
    rec['applied'] = bool(ok_angle and ok_clear and rec['stance'].get('applied'))
    if not rec['applied']:
        rec['why'] = 'angle ok: %s; cuff clear of the coat by %s m (needs %.2f): %s; stance: %s' % (
            ok_angle, cl, P['wrist_clear_m'], ok_clear, rec['stance'].get('why', rec['stance'].get('applied')))
    return rec


def h_arm_length(R, step, P):
    import numpy as np
    from . import mvinput_mesh as mm, mvinput_rig as rig, mvinput_scene as scn
    B = R.B
    if B.arm is None:
        return {'applied': False, 'why': 'the pose is already frozen'}
    before_co = scn.world_points([B.ob])
    saved = {n: tuple(B.arm.pose.bones[n].scale) for n in B.arm.pose.bones.keys() if 'arm' in n}
    rec = rig.arm_length(B, P['target_m'], P['upper_factor'], None, P['tolerance_m'])
    after_co = scn.world_points([B.ob])
    # does the sleeve stretch visibly? the longest edges of the arms, after over before
    tv, _ = mm.triangles(B.ob)
    names, W = mm.weights(B.ob)
    arm = mm.family_weight(names, W, ('upperarm', 'lowerarm'))
    f = arm[tv].min(1) > 0.6
    e0 = np.linalg.norm(before_co[tv[f][:, [1, 2, 0]]] - before_co[tv[f]], axis=2).reshape(-1)
    e1 = np.linalg.norm(after_co[tv[f][:, [1, 2, 0]]] - after_co[tv[f]], axis=2).reshape(-1)
    ratio = e1[e0 > 1e-5] / e0[e0 > 1e-5]
    st = {'edges': int(len(ratio)), 'p99': _r(np.percentile(ratio, 99), 3), 'largest': _r(ratio.max(), 3),
          'limit_p99': P['visible_stretch_ratio']}
    out = {'sides': rec, 'sleeve_stretch': st, 'cuff_to_coat_m_after': _wrist_clearance(R)}
    out['forearm_factor_used_vs_text'] = {s: [rec[s]['lower_factor'], P['lower_factor_in_text']] for s in rec}
    if st['p99'] > P['visible_stretch_ratio']:
        for n, sc in saved.items():
            B.arm.pose.bones[n].scale = sc
        import bpy
        bpy.context.view_layer.update()
        out.update({'applied': False, 'why': 'the sleeve stretches visibly (99th percentile edge ratio %.3f); the arms were put back' % st['p99']})
        return out
    out['applied'] = all(rec[s].get('applied') for s in rec)
    if not out['applied']:
        out['why'] = '; '.join('%s: %s' % (s, rec[s].get('why', 'ok')) for s in rec)
    return out


def h_spread_fingers(R, step, P):
    from . import mvinput_rig as rig
    B = R.B
    if B.arm is None:
        return {'applied': False, 'why': 'the pose is already frozen'}
    rec = {'before': {}, 'cut': {}, 'after': {}}
    for s in 'lr':
        st = rig.finger_state(B, s, joints=B.rest_joints)
        rec['before'][s] = {k: v for k, v in st.items() if not k.startswith('_')}
    fused_before = any(rec['before'][s]['fused_pairs'] or rec['before'][s]['joined_at_the_web'] for s in 'lr')
    if P['separate_fused'] and fused_before and not R.decision('spread_fingers').get('rotate_only'):
        from . import mvinput_cut as cut
        mi = cut.material_slot(B.ob, R.mats['skin'])
        for s in 'lr':
            rec['cut'][s] = rig.separate_fingers(B, s, mat_index=mi)
    else:
        rec['cut'] = 'not done' + (': nothing fused' if not fused_before else ': turned off')
    rec['fan'] = rig.spread_fingers(B, tuple(P['fan_deg']), P['thumb_deg'])
    need_frozen(R)
    for s in 'lr':
        st = rig.finger_state(B, s)
        rec['after'][s] = {k: v for k, v in st.items() if not k.startswith('_')}
    gaps = {s: rec['after'][s]['gaps_between_the_four_fingers'] + 1 for s in 'lr'}       # + the thumb's
    rec['gaps_of_four'] = gaps
    still = [s for s in 'lr' if rec['after'][s]['fused_pairs']]
    rec['fused'] = bool(still)
    rec['applied'] = not still
    if still:
        rec['why'] = 'fused: the fingers of hand %s still share a section after the step (%s)' % (
            ' and '.join(still), '; '.join('%s: %s' % (s, rec['after'][s]['fused_pairs']) for s in still))
    return rec


def h_graft_head(R, step, P):
    from . import mvinput_cut as cut
    need_frozen(R)
    rec = cut.graft_head(R.B, R.D, P['crown_to_chin_m'], P['above_collar_m'])
    if not rec.get('applied'):
        return rec
    rec['whole_figure_rescaled'] = cut.rescale_all(R.B)
    rec['band_over_the_seam'] = cut.build_bridge(R.B, R.mats['band'], band=P['band_m'])
    L = cut.head_landmarks(R.B, R.B.notes['donor'], R.B.notes['donor_joints']['head'])
    rec['head_after'] = {'crown_to_chin_m': L.get('crown_to_chin_m'), 'face_midline_off_the_joint_m': L.get('face_midline_off_the_joint_m')}
    return rec


def h_bone_step(R, step, P):
    from . import mvinput_cut as cut
    need_frozen(R)
    if R.B.head is None:
        return {'applied': False, 'why': 'no grafted head'}
    if not P['pushes']:
        return {'applied': False, 'why': 'no displacement could be read from the step\'s text'}
    dec = R.decision(step['step'])
    want = dec.get('apply', True)
    rec, co1 = cut.bone_step(R.B, P['pushes'], max_fold_deg=P['crease_limit_deg'], apply=bool(want))
    rec['judged_by_eye'] = dec.get('why') or 'not yet: look at check_head.png (top row before, bottom row after)'
    if co1 is not None and not want:
        rec['applied'] = False
        rec['why'] = 'turned off by the decisions file: %s' % (dec.get('why') or 'no reason given')
        # keep the displacement so check_head.png can still show what the step would do
        import numpy as np
        from . import mvinput_mesh as mm
        R.B.notes['bone_disp_unapplied'] = co1 - mm.coords(R.B.notes['donor'])
    return rec


def _head_tex(R):
    """The head's texture, tied to the whole donor's surface above the shoulders (built once, after
    the last change to the donor's triangles)."""
    from . import mvinput_mesh as mm, mvinput_paint as paint, mvinput_cut as cut
    if R.tex_head is None:
        src = R.B.notes['donor']
        tv, _ = mm.triangles(src)
        co = mm.coords(src)
        lo = float(R.B.notes['cut']['point'][2]) - 0.14
        R.tex_head = paint.Tex(src, co[tv][:, :, 2].mean(1) > lo)
        R.tex_head.name_texels(mm.get_face_int(src, 'zone'))
        # the irises are looked for now, while the skin still has the colour that tells it from an eye
        L = cut.head_landmarks(R.B, src, R.B.notes['donor_joints']['head'])
        if 'menton' in L:
            info, mask = paint.find_irises(R.tex_head, R.tex_head.positions(), L['menton'], L['crown_z'], L['x_mid'], L['pogonion'][1])
            R.iris = (info, mask)
        else:
            R.iris = ({'l': {'found': False, 'why': 'no chin'}, 'r': {'found': False, 'why': 'no chin'}}, None)
    return R.tex_head


def h_hair(R, step, P):
    from . import mvinput_cut as cut, mvinput_mesh as mm, mvinput_paint as paint
    need_frozen(R)
    B = R.B
    if B.head is None:
        return {'applied': False, 'why': 'no grafted head'}
    k = B.height / 1.66
    col = B.notes.get('collar', {})
    collar_top = col.get('coat_top_z') or col.get('shirt_top_z')
    old_edge = cut.hair_edge_measure(B)
    rec = {'before': None if old_edge is None or collar_top is None else
           dict(cut.geo.nape_measure(collar_top, old_edge), note='the hair edge of the head as grafted, the collar of the body')}
    edge = P['hair_edge_m'] * k
    rs = cut.reshape_nape(B, edge, fill_mat=R.mats['skin'])
    rec['reshape'] = rs
    if not rs.get('applied'):
        rec.update({'applied': False, 'why': rs.get('why')})
        return rec
    tex = _head_tex(R)
    pn, painted = cut.paint_nape(B, tex, edge)
    rec['paint'] = pn
    rec['normal_map_flattened_texels'] = paint.flatten_normal_map(B.notes['donor'], tex, painted)
    R.hair_patch = paint.hair_patch(tex, tex.zone == mm.ZONE_ID['hair'])
    rec['hair_colour'] = tex.regrade(mm.ZONE_ID['hair'], paint.hex_lab(P['hair_hex']), gain_l=0.8)
    tex.write()
    kn = cut.add_knot(B, size=(P['knot_m'][0] * k, P['knot_m'][1] * k, P['knot_m'][2] * k), above_edge=P['knot_above_edge_m'] * k,
                      uv_patch=R.hair_patch)
    rec['knot'] = kn
    rec['band_over_the_seam'] = cut.build_bridge(B, R.mats['band'])
    after_edge = cut.hair_edge_measure(B) or edge
    if collar_top is not None:
        rec['after'] = cut.geo.nape_measure(collar_top, after_edge, kn.get('bottom_z'))
        lo, hi = P['hair_edge_range_m']
        ok = rec['after']['bare_neck_m'] >= P['bare_neck_min_m'] and kn.get('applied') and kn.get('clear_of_collar_m', 0) > 0
        rec['hair_edge_in_range'] = bool(lo * k - 0.006 <= after_edge <= hi * k + 0.006)
        rec['applied'] = bool(ok)
        if not ok:
            rec['why'] = 'bare neck %.3f m (needs %.2f); knot: %s' % (rec['after']['bare_neck_m'], P['bare_neck_min_m'], kn.get('why', 'ok'))
    else:
        rec['applied'] = bool(kn.get('applied'))
    return rec


def _opening(R, zs=(0.55, 0.75)):
    """How wide the coat stands open at the front at a few heights (between the two front edges)."""
    import numpy as np
    from . import mvinput_mesh as mm, mvinput_cut as cut
    B = R.B
    ax = cut.body_axis(B)
    co = mm.coords(B.ob)
    zone, vm = mm.zone_masks(B.ob)
    front = vm['coat'] & (co[:, 1] < ax['y'] - 0.05) & (cut.arm_distance(B, co) > 0.09)
    out = {}
    for z in zs:
        m = front & (np.abs(co[:, 2] - z) < 0.015)
        l, r = co[m & (co[:, 0] > ax['x']), 0], co[m & (co[:, 0] < ax['x']), 0]
        if len(l) and len(r):
            out['%.2f' % z] = _r(l.min() - r.max())
    return out


def h_coat(R, step, P):
    from . import mvinput_cut as cut
    need_frozen(R)
    B = R.B
    k = B.height / 1.66
    hip = P['hip_line_m'] * k
    rec = {'front_open_before_m': _opening(R)}
    rec['hem'] = cut.coat_hem(B, P['hem_m'] * k, R.mats['coat'], hip)
    R.mats['lining'].node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*common.hex_to_linear(P['lining_hex']), 1)
    rec['vent'] = cut.coat_vent(B, P['hem_m'] * k, P['vent_top_m'] * k, P['vent_open_m'] * k, R.mats['lining'], hip, wall_mat=R.mats['coat'])
    rec['flare'] = cut.coat_flare(B, hip, P['flare'], P['blend_m'] * k, P['hem_m'] * k)
    rec['front_open_after_m'] = _opening(R)
    air = (rec['flare'].get('air_after') or {}).get('smallest_side_or_back_m')
    rec['air_side_or_back_m'] = air
    parts = {'hem': bool(rec['hem'].get('applied')), 'vent': bool(rec['vent'].get('applied')),
             'air': bool(air is not None and air >= P['air_min_m'])}
    rec['parts'] = parts
    rec['applied'] = all(parts.values())
    if not rec['applied']:
        rec['why'] = '; '.join('%s: %s' % (n, rec[n].get('why', 'not applied') if n in rec else 'air %s m, needs %.3f' % (air, P['air_min_m']))
                               for n, ok in parts.items() if not ok)
    R.notes['hem_z'] = P['hem_m'] * k
    R.notes['hip_z'] = hip
    R.notes['vent_top_z'] = P['vent_top_m'] * k
    return rec


def h_waist(R, step, P):
    from . import mvinput_cut as cut, mvinput_mesh as mm
    need_frozen(R)
    B = R.B
    k = B.height / 1.66
    before = mm.coords(B.ob).copy()
    rec = cut.coat_waist(B, P['waist_z_m'] * k, P['side_m'] * k, P['back_m'] * k, P['fade_m'] * k)
    if rec.get('applied'):
        R.notes['waist_undo'] = before
        w = rec['after']
        if w.get('waist') and w.get('hip') and w.get('chest'):
            rec['waist_over_hip'] = {'before': _r(rec['before']['waist']['width_m'] / rec['before']['hip']['width_m'], 3),
                                     'after': _r(w['waist']['width_m'] / w['hip']['width_m'], 3)}
    rec['added_by'] = step.get('source')
    return rec


def h_buttons(R, step, P):
    from . import mvinput_cut as cut, mvinput_scene as scn
    need_frozen(R)
    k = R.B.height / 1.66
    if 'horn' not in R.mats:
        R.mats['horn'] = scn.mat_flat('horn', P['horn_hex'], rough=0.5)
    rec = cut.coat_buttons(R.B, R.mats['horn'], count=int(P['count']), top_z=P['top_m'] * k, bottom_z=P['bottom_m'] * k,
                           radius=P['diameter_m'] / 2)
    rec['added_by'] = step.get('source')
    return rec


def _body_tex(R):
    from . import mvinput_mesh as mm, mvinput_paint as paint
    if R.tex_body is None:
        R.tex_body = paint.Tex(R.B.ob)
        R.tex_body.name_texels(mm.get_face_int(R.B.ob, 'zone'))
    return R.tex_body


def h_pullover(R, step, P):
    import numpy as np
    from . import mvinput_mesh as mm, mvinput_paint as paint
    need_frozen(R)
    B = R.B
    tb = _body_tex(R)
    rec, knit = paint.paint_pullover(B, tb, knit_hex=P['knit_hex'], band_m=P['neck_band_m'])
    if knit is None:
        return rec
    rec['normal_map_flattened_texels'] = paint.flatten_normal_map(B.ob, tb, knit, 1.0)
    # the shirt's placket, pockets and buttons must not show through the knit: relax the cloth there
    fk = np.zeros(len(B.ob.data.polygons), dtype=bool)
    fk[np.unique(tb.face[knit])] = True
    tv, _ = mm.triangles(B.ob)
    vk = np.zeros(len(B.ob.data.vertices), dtype=bool)
    vk[tv[fk].reshape(-1)] = True
    vnot = np.zeros(len(vk), dtype=bool)
    vnot[tv[~fk].reshape(-1)] = True
    rec['cloth_relaxed_under_the_knit_m'] = _r(mm.smooth_vertices(B.ob, vk & ~vnot, 12, 0.5, limit=0.008))
    rec['collar'] = 'the shirt above %.3f m is left as shirt and becomes linen %s in the regrade' % (rec['collar_stays_linen_above_z_m'], P['linen_hex'])
    tb.write()
    return rec


def h_regrade(R, step, P):
    import numpy as np
    from . import mvinput_mesh as mm, mvinput_paint as paint, mvinput_cut as cut
    need_frozen(R)
    B = R.B
    Zid = mm.ZONE_ID
    tb = _body_tex(R)
    rec = {'body': {}, 'head': {}}
    rec['cuffs'] = paint.paint_cuffs(B, tb)[0]
    for zn, key in (('coat', 'coat_hex'), ('trousers', 'trousers_hex'), ('shirt', 'linen_hex'), ('boots', 'boots_hex')):
        r = tb.regrade(Zid[zn], paint.hex_lab(P[key]))
        rec['body']['linen' if zn == 'shirt' else zn] = r if r is not None else {'applied': False, 'why': 'no such surface on the body'}
    skin_t = paint.lch_lab(*P['skin_LCh'])
    rec['body']['skin'] = tb.regrade(Zid['skin'], skin_t) or {'applied': False, 'why': 'no skin found on the body'}
    tb.write()
    if B.head is not None:
        tex = _head_tex(R)
        rec['head']['skin'] = tex.regrade(Zid['skin'], skin_t) or {'applied': False, 'why': 'no skin found on the head'}
        info, mask = R.iris
        rec['head']['eyes_found'] = info
        rec['head']['irises'] = paint.darken_irises(tex, mask, P['iris_hex'])
        rec['eye_region_found'] = bool(mask is not None and mask.any())
        tex.write()
    paint.set_flat(R.mats['skin'], lab=skin_t)
    paint.set_flat(R.mats['coat'], hexcol=P['coat_hex'])
    rec['band_over_the_seam'] = cut.build_bridge(B, R.mats['band'], colour_from=(tb, R.tex_head))
    sk = rec['body']['skin'].get('after_LCh') if isinstance(rec['body']['skin'], dict) else None
    rec['skin_swatch_check'] = None if sk is None else {'C': sk[1], 'h': sk[2], 'C_at_most_0.07': sk[1] <= 0.07, 'hue_60_to_80': 60 <= sk[2] <= 80}
    need = [rec['body'][z] for z in ('coat', 'trousers', 'skin')]
    rec['applied'] = all(isinstance(r, dict) and 'after_hex' in r for r in need)
    if not rec['applied']:
        rec['why'] = 'a zone of the palette was not found on the figure: %s' % ', '.join(
            z for z in ('coat', 'trousers', 'skin') if 'after_hex' not in rec['body'][z])
    return rec


def h_render(R, step, P):
    from . import mvinput_shots as shots
    need_frozen(R)
    return shots.render_inputs(R, P)


def h_gate(R, step, P):
    return {'applied': False,
            'why': 'not a step of this tool: a later stage boards corrected.glb and shows the 1:1 frames to fresh blind viewers; '
                   'this tool never writes GATE_OK.txt',
            'for_that_stage': step.get('do')}


HANDLERS = {
    'decode': h_decode, 'pose_arms': h_pose_arms, 'arm_length': h_arm_length, 'spread_fingers': h_spread_fingers,
    'graft_head': h_graft_head, 'age_in_the_bone': h_bone_step, 'design_away_the_resemblance': h_bone_step,
    'hair_knot_and_nape': h_hair, 'coat_hem_vent_gap': h_coat, 'coat_waist_hint': h_waist, 'coat_buttons': h_buttons,
    'pullover': h_pullover, 'regrade': h_regrade, 'render': h_render, 'gate_before_credits': h_gate,
}


def run_route(doc, route_id, args):
    """Run every step of the route; never stop at a step that cannot be applied (it is logged as not
    applied and the run goes on), except decode. Returns the log."""
    steps = plan_steps(doc, route_id, without=tuple(args.without))
    R = Run(doc, route_id, args)
    log = {'tool': 'character.mvinput', 'route': route_id, 'document': os.path.basename(args.document),
           'draft': R.draft, 'started': time.strftime('%Y-%m-%d %H:%M:%S'),
           'views': {'left': 'the view of her left side (the camera stands on her left, she faces the picture\'s left edge)',
                     'right': 'the view of her right side'},
           'steps': []}
    for s in steps:
        P, S = step_params(s)
        entry = {'step': s['step'], 'do': s.get('do'), 'params': P, 'params_from': S}
        for k in ('studio', 'source', 'replaces', 'from_route', 'applies_to'):
            if s.get(k):
                entry[k] = s[k]
        t = time.time()
        if s['off']:
            entry['result'] = {'applied': False, 'why': 'turned off on the command line (--without)'}
        else:
            try:
                entry['result'] = HANDLERS[s['step']](R, s, P)
            except Exception as e:                                         # a step that breaks is a step not applied, said so
                import traceback
                if s['step'] == 'decode':
                    raise
                entry['result'] = {'applied': False, 'why': 'the step failed: %s: %s' % (type(e).__name__, e),
                                   'traceback': traceback.format_exc().splitlines()[-6:]}
        entry['applied'] = bool(entry['result'].get('applied'))
        entry['seconds'] = round(time.time() - t, 1)
        print('[mvinput] %-28s %s%s' % (s['step'], 'applied' if entry['applied'] else 'NOT APPLIED',
                                         '' if entry['applied'] else ': %s' % str(entry['result'].get('why'))[:200]), flush=True)
        log['steps'].append(entry)
        R.records.append(entry)
    log['notes'] = R.notes
    log['seconds'] = round(time.time() - R.t0, 1)
    log['applied'] = {e['step']: e['applied'] for e in log['steps']}
    return log, R


def _jsonable(o):
    try:
        import numpy as np
        if isinstance(o, np.ndarray):
            return [round(float(x), 5) for x in o.reshape(-1)] if o.size <= 12 else '<array %s>' % (o.shape,)
        if isinstance(o, (np.floating,)):
            return float(o)
        if isinstance(o, (np.integer,)):
            return int(o)
        if isinstance(o, (np.bool_,)):
            return bool(o)
    except ImportError:
        pass
    return str(o)


def default_out(document, route_id):
    stem = os.path.splitext(os.path.basename(document))[0]
    return os.path.join(common.EXPLORE, stem, route_id, 'input')


def default_sheet(document, route_id):
    stem = os.path.splitext(os.path.basename(document))[0]
    parts = stem.split('_')
    folder = '%s_%s_inputs' % (parts[0], 'r' + parts[1][5:] if len(parts) > 1 and parts[1].startswith('round') else '_'.join(parts[1:]))
    return os.path.join(common.PREVIEWS, folder, '%s_inputs.jpg' % route_id)


def main(argv=None):
    ap = argparse.ArgumentParser(prog='character.mvinput', description=__doc__.split('\n')[0])
    ap.add_argument('document', help='the round document (JSON) that holds the image routes')
    ap.add_argument('--route', help='the image route id')
    ap.add_argument('--out', help='the input folder to write (default pipeline/_explore/<document stem>/<route>/input)')
    ap.add_argument('--sheet', help='the contact sheet (default previews/character/<stem>_inputs/<route>_inputs.jpg)')
    ap.add_argument('--draft', action='store_true', help='half-size pictures and few samples (development)')
    ap.add_argument('--without', default='', help='comma list of steps to leave out (they are logged as not applied)')
    ap.add_argument('--decisions', help='JSON of verdicts taken by eye (default <out>/../decisions.json when present)')
    ap.add_argument('--blind', action='store_true', help='also make the neutral blind-gate folder (1.png, 2.png, 3.png) under the temp folder')
    ap.add_argument('--no-sheet', action='store_true', help='skip the contact sheet and its extra renders')
    ap.add_argument('--list', action='store_true', help='print the resolved steps and their numbers, do nothing else')
    a = ap.parse_args(argv)
    with open(a.document, encoding='utf-8') as f:
        doc = json.load(f)
    routes = image_routes(doc)
    if not a.route:
        ap.error('--route is needed; this document has: %s' % ', '.join(sorted(routes)))
    a.without = [w for w in a.without.split(',') if w]
    steps = plan_steps(doc, a.route, without=tuple(a.without))        # fails loudly before anything is loaded
    if a.list:
        for s in steps:
            P, S = step_params(s)
            print('%-28s %s%s' % (s['step'], '(studio) ' if s.get('studio') else '', '(off) ' if s['off'] else ''))
            for k, v in P.items():
                print('    %-24s %s   <- %s' % (k, v, S[k][:90]))
        return 0
    a.out = os.path.abspath(a.out or default_out(a.document, a.route))
    a.sheet = os.path.abspath(a.sheet or default_sheet(a.document, a.route))
    dpath = a.decisions or os.path.join(os.path.dirname(a.out), 'decisions.json')
    a.decisions_data = {}
    if os.path.exists(dpath):
        with open(dpath, encoding='utf-8') as f:
            a.decisions_data = json.load(f)
    os.makedirs(a.out, exist_ok=True)
    log, R = run_route(doc, a.route, a)
    log['decisions_file'] = os.path.relpath(dpath, common.REPO).replace(os.sep, '/') if os.path.exists(dpath) else None
    from . import mvinput_shots as shots
    log['corrected_glb'] = shots.export_glb(R, os.path.join(a.out, 'corrected.glb'))
    if not a.no_sheet:
        log['contact_sheet'] = shots.contact_sheet(R, log, a.sheet)
    if a.blind:
        log['blind_folder'] = shots.blind_folder(R)
        print('BLIND_FOLDER %s %s' % (a.route, log['blind_folder']['folder']))
    log['seconds'] = round(time.time() - R.t0, 1)
    with open(os.path.join(a.out, 'steps_log.json'), 'w', encoding='utf-8') as f:
        json.dump(log, f, indent=1, ensure_ascii=False, default=_jsonable)
        f.write('\n')
    print('[mvinput] %s: %d of %d steps applied in %.1f min; log %s' % (
        a.route, sum(1 for e in log['steps'] if e['applied']), len(log['steps']), log['seconds'] / 60.0,
        os.path.join(a.out, 'steps_log.json')))
    return 0


if __name__ == '__main__':
    sys.exit(main())
