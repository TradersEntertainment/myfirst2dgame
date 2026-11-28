"""The painter's half of a vista (critique round 2026-11-28).

Everything here is a GRADE that the physical sky and land do not compute, done on purpose and named in the
scene file, so that the engine material (VISTAS.md section 6) can carry the same numbers per key:

* sun_aureole   the forward-scatter glow round a low sun (core 1-2 deg, warm falloff 6-10 deg elongated along
                the horizon, a lift of the lower 8 deg band toward the sun's azimuth) and a pale #FFF1D0 disc
                with a soft limb, flattened by refraction near the line.  The sky tool's west horizon is only
                faintly warmer than its zenith; this term reaches the W table's hSun / glow swatches.
* sea_paint     the far sea as the sky at the mirrored angle x 0.80-0.90 in luminance, darker (0.06-0.10 L)
                and cooler toward the near shore, one thin Fresnel line under a hard horizon, darker wind
                lanes; the glitter road as broken horizontal strokes, narrow at the horizon and widening toward
                the viewer, near-white at the core and warm only at the rim.
* layer extras  per-layer: vegetation hue clamp (olive is evergreen grey-green: OKLab h 120-135, C <= 0.04,
                silver rim where the light grazes), lit/shadow split (lit faces warm toward h 70, shadows cool
                toward h 250), a two-value massing (the quarter: moonlit faces one light step, the rest one
                dark step), region lifts (the tower's dial: pale enamel that catches the moon), a rim of light
                on the edge that faces the source.
* sky_lateral   a horizontal gradient across the frame (lighter and warmer toward the source side).

All functions take and return display-linear RGB (after the tone curve) unless stated.
"""
import math

import numpy as np
from scipy import ndimage

from . import land, oklab

LUM = np.array([0.2126, 0.7152, 0.0722])


def _hex(h):
    h = h.lstrip('#')
    return oklab.srgb_decode(np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255.0)


def _smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------------------------------------
# the sun's aureole and disc
# ---------------------------------------------------------------------------------------------

def sun_aureole(sky, dirs, state, p):
    """sky: display RGB of the sky; dirs: ENU unit vectors per pixel.  p: spec['paint']['sun']."""
    su = state.sun
    alt = su['alt']
    if alt < p.get('below_deg', -7.0):
        return sky
    s_enu = np.asarray(su['enu'], float)
    el = np.degrees(np.arcsin(np.clip(dirs[..., 2], -1, 1)))
    az = np.degrees(np.arctan2(dirs[..., 0], dirs[..., 1]))
    saz = math.degrees(math.atan2(s_enu[0], s_enu[1]))
    daz = (az - saz + 180) % 360 - 180
    dalt = el - alt
    # elongated along the horizon when the sun is low (the long grazing path)
    elong = 1.0 + p.get('elong', 1.2) * float(np.exp(-max(alt, 0.0) / 4.0))
    ang_e = np.sqrt((daz * math.cos(math.radians(max(el.mean(), 0))) / elong) ** 2 + dalt ** 2)
    ang = np.degrees(np.arccos(np.clip(dirs @ s_enu, -1, 1)))
    up = float(_smooth(-6.0, 0.5, alt))                      # strength falls as the sun goes down
    lab = oklab.from_linear(np.maximum(sky, 0))
    glow = _hex(p.get('glow', '#FFD692'))
    hsun = _hex(p.get('hsun', '#FFBF88'))
    lg = oklab.from_linear(glow)
    lh = oklab.from_linear(hsun)
    core = np.exp(-(ang / p.get('core_deg', 1.5)) ** 2)
    fall = np.exp(-ang_e / p.get('fall_deg', 7.0))
    band = np.exp(-np.maximum(el, 0) / p.get('band_deg', 3.0)) * np.exp(-(daz / p.get('band_az', 28.0)) ** 2) \
        * (el > -2.0)
    # blend toward the swatches (not additive mud): the glow swatch near the sun, hSun along the line
    w_g = np.clip(p.get('core', 0.85) * core + p.get('fall', 0.55) * fall, 0, 1) * up
    w_h = np.clip(p.get('band', 0.6) * band, 0, 1) * float(_smooth(-8.0, 0.0, alt))
    for k in range(3):
        lab[..., k] = lab[..., k] * (1 - w_h) + lh[k] * w_h
        lab[..., k] = lab[..., k] * (1 - w_g) + lg[k] * w_g
    # the disc: pale yellow-white, soft limb, flattened near the line (refraction)
    if alt > -0.7:
        disc_c = oklab.from_linear(_hex(p.get('disc', '#FFF1D0')))
        flat = p.get('flatten', 0.82) if alt < 2.0 else 1.0
        r = su.get('semidiameter', 0.267) * p.get('disc_scale', 1.0)
        rr = np.sqrt((daz * math.cos(math.radians(max(alt, 0))) / r) ** 2 + (dalt / (r * flat)) ** 2)
        limb = 1 - _smooth(0.82, 1.08, rr)
        for k in range(3):
            lab[..., k] = lab[..., k] * (1 - limb) + disc_c[k] * limb
    return np.maximum(oklab.to_linear(lab), 0)


def sky_lateral(sky, p, w0=None):
    """A horizontal value/temperature gradient across the frame: +dL at the source side."""
    if not p:
        return sky
    h, w = sky.shape[:2]
    w0 = w0 or w
    x = (np.arange(w) + 0.5) / w0
    side = 1.0 if p.get('side', 'right') == 'right' else -1.0
    f = np.clip(side * (x - 0.5) * 2, -1, 1)[None, :]
    lab = oklab.from_linear(np.maximum(sky, 0))
    lab[..., 0] += p.get('dL', 0.03) * f
    t = p.get('tint', [0.006, 0.012])
    lab[..., 1] += t[0] * f
    lab[..., 2] += t[1] * f
    return np.maximum(oklab.to_linear(lab), 0)


# ---------------------------------------------------------------------------------------------
# the sea, painted from the sky it mirrors
# ---------------------------------------------------------------------------------------------

def sea_paint(sea_disp, sea_a, sky_disp, dirs, cam, skycam, SX, SY, dist, glint_lin, keys, spec, p, h_dip_px=None):
    """Repaint the sea: the sky at the mirrored angle (x ratio, gradient toward the shore), a Fresnel line,
    wind lanes, and the glitter road as strokes.  Returns display RGB (premultiplied by nothing)."""
    h, w = sea_a.shape
    hit = sea_a > 0.5
    if not hit.any():
        return sea_disp
    # mirrored direction about the local horizontal (the dip is ~0.4 deg: ignored for the colour)
    md = dirs.copy()
    md[..., 2] = np.abs(md[..., 2])
    px, py, ok = skycam.project(md.reshape(-1, 3))
    px = np.clip(px.reshape(h, w), 0, sky_disp.shape[1] - 1)
    py = np.clip(py.reshape(h, w), 0, sky_disp.shape[0] - 1)
    # a soft sample (the reflection is blurred by the facets, more so near the viewer)
    soft = ndimage.gaussian_filter(sky_disp, (2.0, 6.0, 0))
    mir = np.stack([ndimage.map_coordinates(soft[..., k], [py, px], order=1, mode='nearest') for k in range(3)], -1)
    lab = oklab.from_linear(np.maximum(mir, 0))
    # depth from the horizon: 0 at the horizon row, 1 at the nearest visible sea
    rows = np.where(hit.any(1))[0]
    r0, r1 = rows.min(), rows.max()
    t = np.clip((np.arange(h)[:, None] - r0) / max(r1 - r0, 1), 0, 1) * np.ones((1, w))
    t = t ** p.get('t_gamma', 0.8)
    ratio = p.get('ratio', 0.86)
    lab[..., 0] = lab[..., 0] * ratio - p.get('near_dL', 0.08) * t
    cool = p.get('near_cool', [-0.004, -0.014])
    lab[..., 1] += cool[0] * t
    lab[..., 2] += cool[1] * t
    lab[..., 1:] *= p.get('chroma', 0.85)
    # wind lanes and cat's-paws (world space: they do not swim)
    wind = math.radians(spec.get('wind', {}).get('to_deg', 60.0))
    wx, wy = math.sin(wind), math.cos(wind)
    u = SX * wx + SY * wy
    v = -SX * wy + SY * wx
    lanes = land.vnoise(u / 2200.0, v / 380.0, 91) + 0.5 * land.vnoise(u / 700.0, v / 140.0, 92)
    lab[..., 0] -= p.get('lanes_dL', 0.035) * np.clip(lanes - 0.75, 0, 1) / 0.75 * (0.3 + 0.7 * t)
    # the Fresnel line: 1-2 px a step brighter just under the horizon; the edge to the sky stays hard
    fr = np.zeros((h, w))
    first = np.argmax(hit, axis=0)
    has = hit.any(0)
    for dy, wgt in ((0, 1.0), (1, 0.6), (2, 0.25)):
        yy = np.clip(first + dy, 0, h - 1)
        fr[yy[has], np.where(has)[0]] = np.maximum(fr[yy[has], np.where(has)[0]], wgt)
    lab[..., 0] += p.get('line_dL', 0.03) * fr * (cam.w0 / 1920.0) ** 0
    out = np.maximum(oklab.to_linear(lab), 0)
    # the glitter road: the smooth Cox-Munk envelope broken into horizontal strokes
    if glint_lin is not None and p.get('glitter', True):
        env = glint_lin @ LUM
        # absolute, against the sky's own brightness at the horizon: a sun road saturates, a 5 % crescent's
        # road stays a faint trace (normalising by the frame's own maximum made every road equally loud)
        sky_ref = p.get('_sky_lum')
        ref = p.get('glint_ref') or (p.get('glint_k', 6.0) * sky_ref if sky_ref else
                                     max(float(np.percentile(env[hit], 99.7)), 1e-9))
        e = np.clip(env / ref, 0, 1.5)
        yy = np.arange(h)[:, None] * np.ones((1, w))
        xx = np.ones((h, 1)) * np.arange(w)[None, :]
        sw = (p.get('stroke_far_px', 2.5) + (p.get('stroke_near_px', 26.0) - p.get('stroke_far_px', 2.5)) * t) \
            * cam.w0 / 1920.0
        sh = (0.8 + 2.2 * t) * cam.w0 / 1920.0
        n1 = land.vnoise(xx / sw + 13.1, yy / sh, 151)
        n2 = land.vnoise(xx / (sw * 0.45) - 4.0, yy / (sh * 0.7), 152)
        strokes = _smooth(0.52, 0.70, 0.65 * n1 + 0.35 * n2)
        core = np.clip(e, 0, 1) ** 0.7
        mask = (strokes * core * 1.6 + 0.25 * core * core) * hit
        white = oklab.from_linear(_hex(p.get('glint_core', '#FFF4E2')))
        warm = oklab.from_linear(_hex(p.get('glint_rim', '#F2C48E')))
        mixw = np.clip(core, 0, 1)[..., None]
        col_lab = warm * (1 - mixw) + white * mixw
        col = np.maximum(oklab.to_linear(col_lab), 0)
        a = np.clip(mask * p.get('glint_gain', 1.0), 0, 1)[..., None]
        out = out * (1 - a) + col * a
    return out


# ---------------------------------------------------------------------------------------------
# per-layer extras (after the layer's grade)
# ---------------------------------------------------------------------------------------------

def layer_extras(disp, A, g, ctx):
    """ctx: dict(alb, n, pos, keyfrac, keys, cam, dirs, w0)."""
    m = A > 0.5
    if not m.any():
        return disp
    lab = None

    def L():
        nonlocal lab
        if lab is None:
            lab = oklab.from_linear(np.maximum(disp, 0))
        return lab
    # two-value massing: the lit faces one light step, everything else one dark step (P1)
    tv = g.get('two_value')
    if tv:
        lb = L()
        if tv.get('relative'):                            # steps around the key's own target value
            mL = float(lb[..., 0][m].mean())
            tv = dict(tv, dark=mL + tv.get('dark', -0.02), light=mL + tv.get('light', 0.05))
        kf = ctx['keyfrac']
        lit = _smooth(tv.get('lit_lo', 0.25), tv.get('lit_hi', 0.55), kf)
        lit = ndimage.gaussian_filter(lit, tv.get('soften_px', 1.0) * ctx['w0'] / 1920.0)
        target = tv['dark'] + (tv['light'] - tv['dark']) * lit
        keep = tv.get('keep', 0.25)                       # a little of the inside detail survives
        lb[..., 0] = np.where(m, target + keep * (lb[..., 0] - target), lb[..., 0])
        acc = tv.get('accent')
        if acc:
            P = ctx['pos']
            d = np.hypot(P[..., 0] - acc['W'][0], P[..., 1] - acc['W'][1])
            wall = np.clip((0.5 - np.abs(ctx['n'][..., 2])) / 0.3, 0, 1)
            f = _smooth(acc['r'], acc['r'] * 0.6, d) * wall * m * (ctx['alb'] @ LUM > 0.3)
            lb[..., 0] = lb[..., 0] * (1 - f) + acc['L'] * f
    # everything of this layer below a level (e.g. the roofs just under the parapet) joins the mass
    # behind it at one value (critique 2026-11-28: pale chimney stacks read as a city skyline)
    fb = g.get('flatten_below')
    if fb and fb.get('L') is not None:
        lb = L()
        low = (ctx['pos'][..., 2] < fb['z']) & m
        lb[..., 0] = np.where(low, fb['L'] + fb.get('keep', 0.08) * (lb[..., 0] - fb['L']), lb[..., 0])
        lb[..., 1] = np.where(low, lb[..., 1] * 0.6, lb[..., 1])
        lb[..., 2] = np.where(low, lb[..., 2] * 0.6, lb[..., 2])
    # vegetation hue clamp: olive (evergreen) grey-green, never ochre
    vg = g.get('veg')
    if vg:
        lb = L()
        alb = ctx['alb']
        veg = (alb[..., 1] > alb[..., 0] * 1.02) & (alb[..., 1] >= alb[..., 2]) & (alb @ LUM < 0.16) & m
        if veg.any():
            Lx, C, hh = oklab.lch(lb)
            hue = math.radians(vg.get('h', 128.0))
            Cn = np.minimum(C, vg.get('cmax', 0.04))
            # a silver rim where the light grazes the crown (normal near perpendicular to the key)
            kd = ctx['keys'][0][1] if ctx['keys'] else np.array([0, 0, 1.0])
            ndl = (ctx['n'] * kd).sum(-1)
            graze = _smooth(0.35, 0.05, np.abs(ndl)) * _smooth(0.0, 0.5, ctx['n'][..., 2]) * vg.get('silver', 0.0)
            lb[..., 1] = np.where(veg, Cn * math.cos(hue) * (1 - 0.6 * graze), lb[..., 1])
            lb[..., 2] = np.where(veg, Cn * math.sin(hue) * (1 - 0.6 * graze), lb[..., 2])
            lb[..., 0] = np.where(veg, lb[..., 0] + 0.06 * graze, lb[..., 0])
    # lit / shadow temperature split
    sp = g.get('split')
    if sp:
        lb = L()
        kf = np.clip(ctx['keyfrac'], 0, 1)
        warm = sp.get('warm', 0.02)
        cool = sp.get('cool', 0.02)
        hw, hc = math.radians(sp.get('h_warm', 70.0)), math.radians(sp.get('h_cool', 250.0))
        lb[..., 1] += (kf * warm * math.cos(hw) + (1 - kf) * cool * math.cos(hc)) * m
        lb[..., 2] += (kf * warm * math.sin(hw) + (1 - kf) * cool * math.sin(hc)) * m
        lb[..., 0] += (kf - 0.5) * sp.get('dL', 0.0) * m
    # region lifts (e.g. the dial's enamel catching the moon)
    for rg in g.get('regions', []):
        lb = L()
        P = ctx['pos']
        c = np.array(rg['W'])
        d = np.linalg.norm(P - c, axis=-1)
        f = _smooth(rg['r'], rg['r'] * 0.85, d) * m
        rel = np.clip((ctx['alb'] @ LUM) / rg.get('alb_ref', 0.5), 0.08, 1.0)   # the hands stay dark
        lb[..., 0] = lb[..., 0] * (1 - f) + rg['L'] * rel * f
        if rg.get('tint'):
            lb[..., 1] = lb[..., 1] * (1 - f) + rg['tint'][0] * f
            lb[..., 2] = lb[..., 2] * (1 - f) + rg['tint'][1] * f
    if lab is not None:
        disp = np.maximum(oklab.to_linear(lab), 0)
    # a rim of light on the edge facing the source (screen-space; the arris / coping catches it)
    rm = g.get('rim')
    if rm:
        dx, dy = rm.get('dir', [-1.0, 0.0])
        px = rm.get('px', 1.5) * ctx['w0'] / 1920.0
        Ash = ndimage.shift(A, (dy * px, dx * px), order=1, mode='constant', cval=0.0)
        edge = np.clip(A - Ash, 0, 1)
        if rm.get('only_above_W') is not None:
            edge = edge * (ctx['pos'][..., 2] > rm['only_above_W'])
        col = _hex(rm.get('rgb', '#9FB2C8'))
        lab2 = oklab.from_linear(np.maximum(disp, 0))
        lc = oklab.from_linear(col)
        tgt = lab2.copy()
        tgt[..., 0] = np.maximum(lab2[..., 0] + rm.get('dL', 0.08), lc[0] * rm.get('L_scale', 0.0) + lab2[..., 0] * 0)
        tgt[..., 1] = lab2[..., 1] * 0.5 + lc[1] * 0.5
        tgt[..., 2] = lab2[..., 2] * 0.5 + lc[2] * 0.5
        e = edge[..., None]
        disp = np.maximum(oklab.to_linear(lab2 * (1 - e) + tgt * e), 0)
    return disp


def flags(disp, A, emit, pos, cam, p, seed=29):
    """Republic Day flags (29 Oct): small red cloths hung beside lit windows / balconies, warm-lit from the
    room; C kept under the ceiling.  Display space, pixel sized at >= 2 px (2004: every balcony has one)."""
    rng = np.random.RandomState(seed)
    cov = emit[..., 0]
    ys, xs = np.where((cov > 0.3) & (A > 0.5))
    if len(xs) == 0:
        return disp
    # one per window cluster: subsample
    idx = rng.permutation(len(xs))
    taken = []
    out = disp.copy()
    col_lit = np.maximum(oklab.to_linear(np.array([p.get('L', 0.36), p.get('a', 0.085), p.get('b', 0.045)])), 0)
    col_dark = np.maximum(oklab.to_linear(np.array([p.get('L', 0.36) * 0.62, p.get('a', 0.085) * 0.7,
                                                    p.get('b', 0.045) * 0.7])), 0)
    s = max(1, int(round(cam.w0 / 960.0)))
    for i in idx:
        x, y = xs[i], ys[i]
        if any(abs(x - a) < 10 * s and abs(y - b) < 6 * s for a, b in taken):
            continue
        taken.append((x, y))
        fx = x + rng.choice([-1, 1]) * rng.randint(3, 6) * s
        fy = y - rng.randint(1, 4) * s
        w_, h_ = 2 * s + rng.randint(0, s + 1), max(2, int(1.4 * s))
        x0, y0 = int(fx), int(fy)
        if 0 <= x0 < out.shape[1] - w_ and 0 <= y0 < out.shape[0] - h_ and A[y0, x0] > 0.5:
            out[y0:y0 + h_, x0:x0 + w_] = col_lit
            out[y0 + h_ - 1:y0 + h_, x0:x0 + w_] = col_dark
        if len(taken) >= p.get('n', 30):
            break
    return out


def marks(disp, A, cam, items, w0):
    """Matte-painter's marks at a world position, sized in pixels at 1920 (scaled to the frame): the far
    secret made findable where the geometry falls under the 2-px rule (P18).  Each item: W, w, h (px at
    1920), L, a/b (OKLab), and 'base' (the mark stands on the projected point)."""
    s = w0 / 1920.0
    for it in items:
        px, py, z, d = cam.project(np.array([it['W']], float))
        x, y = float(px[0]), float(py[0])
        w_ = max(1, int(round(it.get('w', 2) * s)))
        h_ = max(1, int(round(it.get('h', 4) * s)))
        x0 = int(round(x - w_ / 2.0)) + int(round(it.get('dx', 0) * s))
        y1 = int(round(y)) + int(round(it.get('dy', 0) * s))
        y0 = y1 - h_
        if not (0 <= x0 < disp.shape[1] - w_ and 0 <= y0 < disp.shape[0] - h_):
            continue
        col = np.maximum(oklab.to_linear(np.array([it.get('L', 0.4), it.get('a', 0.0), it.get('b', 0.0)])), 0)
        disp[y0:y1, x0:x0 + w_] = col
        A[y0:y1, x0:x0 + w_] = 1.0
    return disp, A
