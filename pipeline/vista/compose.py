"""Compose a vista from its baked plates: relight, air, sky, cloud, sea, fog, lights, smoke, paint.

Everything is lit in real units by the SAME sun, moon and sky model as the dome (`pipeline/sky`):
    L = albedo/pi * (E_key * shadowed_cos + E_sky(n) * AO) + emission
then the air law (contrast exp(-3.912 d / V), colour toward the horizon sky of that azimuth),
then one tone curve for land and sky (sky.tonemap), then per-layer painterly simplification and the
art key's grade (OKLab), then the layers are laid over each other far to near.

Returns the painting and every layer as a display RGBA, so the same layers can be cards.
"""
import json
import math
import os

import numpy as np
from scipy import ndimage

from . import exr, land, oklab, paint
from .build import Cam

import sys
_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(_HERE))
from sky import render as skyrender, tonemap, model as skymodel, ephem, catalog   # noqa: E402

LUM = np.array([0.2126, 0.7152, 0.0722])
SUN_SOLID = math.pi * math.radians(0.2666) ** 2
TUNGSTEN = np.array([1.0, 0.70, 0.42])
SODIUM = np.array([1.0, 0.62, 0.25])
COLDWHITE = np.array([0.88, 0.93, 0.97])


# ---------------------------------------------------------------------------------------------
# camera adapter for the sky tool (supports the overscan's lens shift)
# ---------------------------------------------------------------------------------------------

class SkyCam(object):
    kind = 'camera'

    def __init__(self, cam):
        self.c = cam
        self.w, self.h = cam.w, cam.h

    def pixel_dirs(self, rows=None, dx=0.0, dy=0.0):
        c = self.c
        r0, r1 = rows if rows else (0, c.h)
        j = np.arange(c.w) + 0.5 + dx
        i = np.arange(r0, r1) + 0.5 + dy
        x = (2.0 * j / c.w0 - 1.0) * c.tx0
        y = (1.0 - 2.0 * i / c.h) * c.ty
        Y, X = np.meshgrid(y, x, indexing='ij')
        d = c.f + X[..., None] * c.r + Y[..., None] * c.u
        return d / np.linalg.norm(d, axis=-1, keepdims=True)

    def project(self, v):
        c = self.c
        z = v @ c.f
        ok = z > 1e-6
        zz = np.where(ok, z, 1.0)
        px = ((v @ c.r) / zz / c.tx0 + 1.0) * 0.5 * c.w0 - 0.5
        py = (1.0 - (v @ c.u) / zz / c.ty) * 0.5 * c.h - 0.5
        return px, py, ok

    def pixel_scale_deg(self, v):
        c = self.c
        s = math.degrees(2 * c.ty / c.h)
        z = np.clip(v @ c.f, 1e-3, 1)
        return s * z * z * np.ones(v.shape[:-1]), s * z * z * np.ones(v.shape[:-1])


# ---------------------------------------------------------------------------------------------
# the light of the moment
# ---------------------------------------------------------------------------------------------

def sky_state(spec, date=None, time=None):
    st = spec.get('sky', {})
    settings = skymodel.SkySettings(adaptation=st.get('adaptation', 'dark'))
    if st.get('no_milky_way'):
        settings.milky_way = False
    return skyrender.moment_state(date or spec['date'], time or spec['time'], lat=spec.get('lat', 38.5),
                                  lon=spec.get('lon', 26.9), settings=settings)


def key_lights(state):
    """[(name, unit ENU dir to the source, rgb irradiance lux on a surface facing it)]"""
    out = []
    su = state.sun
    if su['alt'] > -1.0:
        ext = skymodel.extinction_rgb(np.array(max(su['alt'], 0.2)), state.set)
        e = 1.6e9 * SUN_SOLID * ext * skymodel.chroma([1.0, 0.97, 0.92])
        vis = np.clip((su['alt'] + 0.3) / 0.6, 0, 1)
        out.append(('sun', np.asarray(su['enu'], float), e * vis))
    mo = state.moon
    if mo['alt'] > -1.0 and su['alt'] < -4:
        lux = float(catalog.magnitude_to_lux(mo['magnitude']))
        ext = skymodel.extinction_rgb(np.array(max(mo['alt'], 0.2)), state.set)
        e = lux * ext * skymodel.chroma([1.0, 0.96, 0.90])        # moonlight is slightly redder than sun
        out.append(('moon', np.asarray(mo['enu'], float), e))
    return out


def env_irradiance(state, n_alt=24, n_az=48):
    """E_sky(normal) lookup: normals on an (el, az) grid; sky radiance integrated with the cosine,
    plus the ground's bounce of sky and key light for normals that look down."""
    alts = (np.arange(n_alt) + 0.5) / n_alt * 90.0
    azs = (np.arange(n_az) + 0.5) / n_az * 360.0
    A, Z = np.meshgrid(np.radians(alts), np.radians(azs), indexing='ij')
    d = np.stack([np.cos(A) * np.sin(Z), np.cos(A) * np.cos(Z), np.sin(A)], -1)
    Ls = state.sky_rgb(d.reshape(-1, 3)).reshape(n_alt, n_az, 3)
    dom = (math.radians(90.0 / n_alt) * math.radians(360.0 / n_az)) * np.cos(A)
    e_up = np.einsum('ij,ijk->k', dom * np.sin(A), Ls)
    keys = key_lights(state)
    e_key_h = sum(k[2] * max(k[1][2], 0) for k in keys) if keys else np.zeros(3)
    ground = 0.12 * (e_up + e_key_h) / math.pi                    # ground radiance (lambert)
    ne, na = 13, 24
    nel = np.linspace(-90, 90, ne)
    naz = np.linspace(0, 360, na, endpoint=False)
    tab = np.zeros((ne, na, 3))
    dflat = d.reshape(-1, 3)
    w = dom.reshape(-1)
    Lf = Ls.reshape(-1, 3)
    for i, el in enumerate(nel):
        for j, az in enumerate(naz):
            n = np.array([math.cos(math.radians(el)) * math.sin(math.radians(az)),
                          math.cos(math.radians(el)) * math.cos(math.radians(az)), math.sin(math.radians(el))])
            c = np.maximum(dflat @ n, 0)
            e = (Lf * (w * c)[:, None]).sum(0)
            # lower hemisphere seen by this normal: (1 - sin el)/2 of pi * ground
            e = e + ground * math.pi * (1 - math.sin(math.radians(el))) / 2.0
            tab[i, j] = e
    return nel, naz, tab, e_up


def lookup_env(table, normals):
    nel, naz, tab, _ = table
    nz = np.clip(normals[..., 2], -1, 1)
    el = np.degrees(np.arcsin(nz))
    az = np.degrees(np.arctan2(normals[..., 0], normals[..., 1])) % 360
    fi = (el + 90) / 180.0 * (len(nel) - 1)
    fj = az / 360.0 * len(naz)
    out = np.zeros(normals.shape[:-1] + (3,))
    for k in range(3):
        t = np.concatenate([tab[..., k], tab[:, :1, k]], 1)
        out[..., k] = ndimage.map_coordinates(t, [fi, fj], order=1, mode='nearest')
    return out


# ---------------------------------------------------------------------------------------------
# plates
# ---------------------------------------------------------------------------------------------

def load_layer(plates_dir, lid, key_tag):
    p = os.path.join(plates_dir, '%s__%s.exr' % (lid, key_tag))
    if not os.path.exists(p):
        p = os.path.join(plates_dir, '%s__none.exr' % lid)
        if not os.path.exists(p):
            fb = _FALLBACK.get('dir')
            if fb and fb != plates_dir:
                return load_layer(fb, lid, key_tag)
            return None
    d = exr.read(p)
    g = lambda nm, ch: d['ViewLayer.%s.%s' % (nm, ch)]
    out = dict(
        alpha=g('Combined', 'A'),
        albedo=np.stack([g('Diffuse Color', c) for c in 'RGB'], -1),
        dd=g('Diffuse Direct', 'R') if 'ViewLayer.Diffuse Direct.R' in d else None,
        ao=g('Ambient Occlusion', 'R'),
        n=np.stack([g('Normal', c) for c in 'XYZ'], -1),
        pos=np.stack([g('Position', c) for c in 'XYZ'], -1),
        emit=np.stack([g('Emission', c) for c in 'RGB'], -1),
    )
    return out


_FALLBACK = {}


def unpremult(x, a):
    return x / np.maximum(a, 1e-4)[..., None]


# ---------------------------------------------------------------------------------------------
# painterly filters
# ---------------------------------------------------------------------------------------------

def kuwahara(rgb, alpha, r):
    """Alpha-aware Kuwahara: each pixel takes the mean of its least-varied quadrant.  Flattens the
    inside of masses into brush-sized patches and keeps their edges (the night painters' rule)."""
    if r < 1:
        return rgb
    a = np.maximum(alpha, 1e-4)
    size = r + 1
    ys = np.dot(rgb, LUM)
    best_var = np.full(alpha.shape, np.inf)
    out = rgb.copy()
    m_a = ndimage.uniform_filter(a, size)
    for oy, ox in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
        sh = (oy * r / 2.0, ox * r / 2.0)
        ma = ndimage.shift(m_a, sh, order=0, mode='nearest')
        my = ndimage.shift(ndimage.uniform_filter(a * ys, size), sh, order=0, mode='nearest') / np.maximum(ma, 1e-4)
        my2 = ndimage.shift(ndimage.uniform_filter(a * ys * ys, size), sh, order=0, mode='nearest') / np.maximum(ma, 1e-4)
        var = my2 - my * my + (1 - np.clip(ma, 0, 1)) * 10.0
        mc = np.stack([ndimage.shift(ndimage.uniform_filter(a * rgb[..., k], size), sh, order=0, mode='nearest')
                       for k in range(3)], -1) / np.maximum(ma, 1e-4)[..., None]
        sel = var < best_var
        out[sel] = mc[sel]
        best_var = np.where(sel, var, best_var)
    return out


def sky_grade(rgb, dirs, g):
    """The sky's art key: a lift toward the horizon (the airlight band the eye sees), a warm skyglow
    at named azimuths (coastal towns, the city dome) kept under C 0.035, a target zenith value."""
    if not g:
        return rgb
    lab = oklab.from_linear(np.maximum(rgb, 0))
    el = np.degrees(np.arcsin(np.clip(dirs[..., 2], -1, 1)))
    az = np.degrees(np.arctan2(dirs[..., 0], dirs[..., 1]))
    L = lab[..., 0]
    if g.get('top_L') is not None:
        top = float(np.median(L[:max(2, L.shape[0] // 12)]))
        L = L + (g['top_L'] - top)
    hz = g.get('horizon')
    if hz:
        f = np.exp(-np.maximum(el, 0) / hz.get('height_deg', 8.0))
        L = L + hz.get('dL', 0.08) * f
        lab[..., 1] += hz.get('tint', [0, 0])[0] * f
        lab[..., 2] += hz.get('tint', [0, 0])[1] * f
    for gl in g.get('glows', []):
        daz = np.abs((az - gl['az'] + 180) % 360 - 180)
        f = np.exp(-(daz / gl.get('width', 25.0)) ** 2) * np.exp(-np.maximum(el, 0) / gl.get('height_deg', 5.0))
        L = L + gl.get('dL', 0.03) * f
        lab[..., 1] += gl.get('tint', [0.01, 0.02])[0] * f
        lab[..., 2] += gl.get('tint', [0.01, 0.02])[1] * f
    lab[..., 0] = L
    return np.maximum(oklab.to_linear(lab), 0)


def grade(rgb, alpha, g):
    """Art-key grade of one layer in OKLab: lift / gain on L, chroma factor and ceiling, a tint, and
    a compression of the layer's internal value range toward its mean (the few-value plan)."""
    if not g:
        return rgb
    lab = oklab.from_linear(np.maximum(rgb, 0))
    L = lab[..., 0]
    m = alpha > 0.5
    if g.get('compress') is not None and m.any():
        mean = float(np.average(L[m]))
        L = mean + (L - mean) * g['compress']
    if g.get('target_L') is not None and m.any():
        L = L + (g['target_L'] - float(np.average(L[m])))
    L = L * g.get('gain', 1.0) + g.get('lift', 0.0)
    if g.get('Lmin') is not None:
        L = np.maximum(L, g['Lmin'] + 0.25 * (L - g['Lmin']).clip(None, 0))
    a, b = lab[..., 1] * g.get('chroma', 1.0), lab[..., 2] * g.get('chroma', 1.0)
    if g.get('tint'):
        a = a + g['tint'][0]
        b = b + g['tint'][1]
    C = np.hypot(a, b)
    cmax = g.get('cmax')
    if cmax:
        k = np.where(C > cmax, (cmax + 0.3 * (C - cmax)) / np.maximum(C, 1e-6), 1.0)
        a, b = a * k, b * k
    return np.maximum(oklab.to_linear(np.stack([L, a, b], -1)), 0)


# ---------------------------------------------------------------------------------------------
# sea
# ---------------------------------------------------------------------------------------------

def sea_layer(cam, dirs, state, keys, spec, env_up):
    sp = spec.get('sea', {})
    eye = cam.pos[2]
    tel = dirs[..., 2] / np.maximum(np.hypot(dirs[..., 0], dirs[..., 1]), 1e-6)
    dip = math.tan(math.radians(land.sea_dip_deg(eye)))
    R = land.R_EFF
    hit = tel < -dip
    disc = np.maximum(tel * tel - 2 * eye / R, 0)
    dist = np.where(hit, R * (-tel - np.sqrt(disc)), 1e9)
    hx = dirs[..., 0] / np.maximum(np.hypot(dirs[..., 0], dirs[..., 1]), 1e-6)
    hy = dirs[..., 1] / np.maximum(np.hypot(dirs[..., 0], dirs[..., 1]), 1e-6)
    X = cam.pos[0] + dist * hx
    Y = cam.pos[1] + dist * hy
    # wave slopes: explicit (near) + statistical (sub-pixel) - Cox & Munk, wind speed U
    U = sp.get('wind', 3.0)
    s2 = 0.003 + 0.00512 * U
    wind = math.radians(spec.get('wind', {}).get('to_deg', 60.0))
    wx, wy = math.sin(wind), math.cos(wind)
    u = X * wx + Y * wy
    v = -X * wy + Y * wx
    lanes = land.vnoise(u / 2600.0, v / 500.0, 91)
    s2map = s2 * (0.45 + 1.1 * lanes) * sp.get('roughness', 1.0)
    pix = math.radians(cam.vfov) / cam.h
    graze = np.maximum(-tel / np.sqrt(1 + tel * tel), 1e-3)
    foot = dist * pix / graze
    lam = 6.0
    vis_explicit = np.clip(1.5 - foot / lam, 0, 1)
    sx = 0.0
    sy = 0.0
    for k, (lx, ly, amp, sd) in enumerate(((7.0, 2.5, 0.10, 3), (3.1, 1.3, 0.07, 4), (13.0, 5.0, 0.06, 5))):
        n1 = land.vnoise(u / lx, v / ly, 100 + sd) - 0.5
        n2 = land.vnoise(u / lx + 7.3, v / ly - 2.1, 120 + sd) - 0.5
        sx = sx + amp * n1
        sy = sy + amp * n2
    sx = sx * vis_explicit
    sy = sy * vis_explicit
    rem = np.maximum(s2map - (0.02 * vis_explicit), s2map * 0.35)
    n = np.stack([-(sx * wx - sy * wy), -(sx * wy + sy * wx), np.ones_like(sx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    cosv = np.clip(-(dirs * n).sum(-1), 1e-3, 1)
    rdir = dirs + 2 * cosv[..., None] * n
    rdir[..., 2] = np.maximum(rdir[..., 2], 0.004)
    rdir /= np.linalg.norm(rdir, axis=-1, keepdims=True)
    F = 0.02 + 0.98 * (1 - cosv) ** 5
    sky_ref = np.zeros(dirs.shape)
    rows = np.where(hit.any(1))[0]
    if len(rows):
        sky_ref[rows] = state.sky_rgb(rdir[rows].reshape(-1, 3)).reshape(len(rows), dirs.shape[1], 3)
    body = sp.get('body', [0.010, 0.018, 0.022])
    L = F[..., None] * sky_ref + (1 - F)[..., None] * np.array(body) * env_up / math.pi
    Lg = np.zeros_like(L)
    # sun/moon glint road (statistical facets), shadowed where the island hides the sun
    for name, kd, ke in keys:
        if kd[2] <= -0.01:
            continue
        hv = -dirs + kd
        hv /= np.linalg.norm(hv, axis=-1, keepdims=True)
        zx = -hv[..., 0] / np.maximum(hv[..., 2], 1e-3)
        zy = -hv[..., 1] / np.maximum(hv[..., 2], 1e-3)
        # remove the explicit facet slope (rotated back to world)
        ex = -(sx * wx - sy * wy)
        ey = -(sx * wy + sy * wx)
        dz2 = (zx + ex) ** 2 + (zy + ey) ** 2
        p = np.exp(-dz2 / rem) / (math.pi * rem)
        cosh = np.clip(hv[..., 2], 1e-3, 1)
        cosi = np.clip((kd * hv).sum(-1), 0, 1)
        Fs = 0.02 + 0.98 * (1 - cosi) ** 5
        glint = Fs * p / (4 * cosv * cosh ** 4)
        # sparkle: discrete glints near, smooth far
        sp_n = land.vnoise(u / 0.9, v / 0.6, 140) * land.vnoise(u / 2.3 + 3, v / 1.7, 141)
        sparkle = 1 + vis_explicit * (np.clip(sp_n * 4.0 - 0.9, 0, 4) - 0.35)
        sh = np.ones_like(glint)
        if spec.get('sea', {}).get('island_shadow') and name == 'sun':
            sh = sea_sun_shadow(X, Y, kd, hit)
        L = L + (ke[None, None, :] * (glint * sparkle * sh)[..., None])
        Lg = Lg + (ke[None, None, :] * (glint * sh)[..., None])
    return L, hit, dist, X, Y, Lg


def sea_sun_shadow(X, Y, kd, hit, step=250.0, n=140):
    """1 where the sea sees the sun, 0 where land (the island, the cape) stands between."""
    sub = 4
    Xs, Ys, Hs = X[::sub, ::sub], Y[::sub, ::sub], hit[::sub, ::sub]
    hd = math.hypot(kd[0], kd[1])
    ux, uy = kd[0] / hd, kd[1] / hd
    tan_a = kd[2] / hd
    lit = np.ones(Xs.shape)
    for i in range(1, n):
        t = i * step
        h_ray = t * tan_a + t * t / (2 * land.R_EFF)
        hh = land.relief(Xs + ux * t, Ys + uy * t, detail=False)
        # penumbra of the 0.53 deg disc at range t: the road fades over minutes, never as a cut
        soft = max(30.0, 0.0093 * t)
        lit = np.minimum(lit, np.clip((h_ray - hh) / soft + 0.5, 0, 1))
    lit = np.where(Hs, lit, 1.0)
    full = ndimage.zoom(lit, sub, order=1)[:X.shape[0], :X.shape[1]]
    pad = np.ones(X.shape)
    pad[:full.shape[0], :full.shape[1]] = full
    return pad


# ---------------------------------------------------------------------------------------------
# clouds: a ceiling in perspective, strands along the one wind, lit by the true sun/moon
# ---------------------------------------------------------------------------------------------

def cloud_layer(cam, dirs, state, spec, keys, env_up, sky=None):
    out_L = np.zeros(dirs.shape)
    out_T = np.ones(dirs.shape[:2])
    for cl in spec.get('clouds', []):
        H = cl['height']
        eye = cam.pos[2]
        sel = np.sin(np.radians(-1.5)) < dirs[..., 2]
        s = dirs[..., 2]
        R = land.R_EFF
        dist = R * (-s + np.sqrt(s * s + 2 * (H - eye) / R))
        hx = dirs[..., 0] / np.maximum(np.hypot(dirs[..., 0], dirs[..., 1]), 1e-6)
        hy = dirs[..., 1] / np.maximum(np.hypot(dirs[..., 0], dirs[..., 1]), 1e-6)
        horiz = dist * np.sqrt(np.maximum(1 - s * s, 0))
        X = cam.pos[0] + horiz * hx + cl.get('offset', [0, 0])[0]
        Y = cam.pos[1] + horiz * hy + cl.get('offset', [0, 0])[1]
        wd = math.radians(cl.get('wind_to_deg', spec.get('wind', {}).get('to_deg', 60.0)))
        wx, wy = math.sin(wd), math.cos(wd)
        u = (X * wx + Y * wy) / cl.get('scale_along', 9000.0)
        v = (-X * wy + Y * wx) / cl.get('scale_across', 900.0)
        # strands: a stretched fbm with a slow warp; thickness falls off near the horizon
        sd = cl.get('seed', 1)
        warp = land.fbm(u * 0.5, v * 0.25, 3, seed=sd) * 2.2
        dens = land.fbm(u * 1.0 + 0.3 * warp, v + warp, cl.get('octaves', 4), seed=sd + 5, gain=0.5)
        big = land.fbm(u * 0.22, v * 0.09, 2, seed=sd + 9) + 0.5
        cov = cl.get('cover', 0.35)
        if cl.get('cover_mode', 'frame') == 'frame':
            # cover means the fraction of the frame's sky the deck covers (critique 2026-11-28: the noise
            # threshold left the decks of (b) and (c) at 0 % - an empty sky where the cloud is the subject)
            upm = (dirs[..., 2] > 0.01) & sel
            thr = float(np.quantile(big[upm], 1.0 - cov)) if upm.any() else 1.0 - cov
            patch = np.clip((big - thr) / cl.get('edge', 0.08), 0, 1)
            dens = dens - float(np.quantile(dens[upm], 0.35)) if upm.any() else dens
        else:
            patch = np.clip((big - (1.0 - cov)) / 0.25, 0, 1)
        tau = np.clip(dens + 0.25, 0, None) * patch * cl.get('density', 3.0)
        # far (near the horizon) the strands merge into a thin even veil instead of aliasing
        far = np.clip((dist - 40000.0) / 80000.0, 0, 1)
        tau = tau * (1 - far) + far * float(np.mean(tau)) * 0.7
        tau *= np.clip((dirs[..., 2] - np.sin(np.radians(-0.5))) / 0.03, 0, 1) * sel
        tau = ndimage.gaussian_filter(tau, cl.get('soft_px', 0.8))
        if cl.get('band'):
            az = np.degrees(np.arctan2(dirs[..., 0], dirs[..., 1]))
            b0, b1 = cl['band']
            tau *= np.clip(1 - np.abs(((az - (b0 + b1) / 2 + 180) % 360 - 180)) / ((b1 - b0) / 2), 0, 1) ** 0.5
        a = 1 - np.exp(-tau)
        # light at the cloud: each key light seen from that height and place (earth's shadow,
        # reddening by the long grazing path): high cloud keeps colour longest
        Lc = np.zeros(dirs.shape)
        for name, kd, ke in keys + _below_horizon_sun(state):
            alt = math.degrees(math.asin(np.clip(kd[2], -1, 1)))
            kaz = math.atan2(kd[0], kd[1])
            toward = (X - cam.pos[0]) * math.sin(kaz) + (Y - cam.pos[1]) * math.cos(kaz)
            alt_loc = alt + np.degrees(toward / land.R_EARTH)
            dipH = math.degrees(math.sqrt(2 * H / land.R_EARTH))
            lit = np.clip((alt_loc + dipH) / 0.4, 0, 1)
            ht = np.maximum(H - land.R_EARTH * np.radians(np.minimum(alt_loc, 0)) ** 2 / 2, 0)
            am = np.where(alt_loc >= 0, ephem.airmass(np.maximum(alt_loc, 0)) * math.exp(-H / 8400.0),
                          2 * 38.0 * np.exp(-ht / 8400.0))
            k = state.set.k_rgb * cl.get('redden', 1.0)
            tr = np.power(10.0, -0.4 * am[..., None] * k)
            e_top = ke / np.maximum(skymodel.extinction_rgb(np.array(max(alt, 0.2)), state.set), 1e-6) \
                if name in ('sun', 'moon') and kd[2] > 0 else ke
            cosT = (dirs * kd).sum(-1)
            g = 0.55
            hg = (1 - g * g) / (4 * math.pi * (1 + g * g - 2 * g * cosT) ** 1.5)
            Lc += (e_top[None, None, :] * tr) * (lit * hg * 0.9)[..., None]
        amb = env_up / math.pi * 0.55
        Lc = (Lc * cl.get('gain', 1.0) + amb) * a[..., None]
        if cl.get('shade') and sky is not None:
            # a painter's cumulus: the top edge lit, the flat base a step darker than the sky behind it
            sa = ndimage.gaussian_filter(a, cl.get('shade_px', 2.0) * cam.w0 / 960.0)
            gy = np.gradient(sa, axis=0) * cam.h / 54.0
            top = np.clip(gy / 0.25, 0, 1)
            base = np.clip(-gy / 0.25, 0, 1)
            Lc = np.maximum(Lc, sky * cl.get('min_rel', 1.0) * a[..., None])
            Lc = Lc * (1 + cl['shade'][0] * top - cl['shade'][1] * base)[..., None]
        if cl.get('min_rel') and sky is not None and not cl.get('shade'):
            # moonlit or backlit thin cloud is a step LIGHTER than the sky behind it; never a dark band that
            # reads as a far ridge (critique 2026-11-28, study a)
            Lc = np.maximum(Lc, sky * cl['min_rel'] * a[..., None])
        # aerial perspective toward the horizon sky (the lower clouds are far and hazy)
        t = np.exp(-3.912 * dist / (spec['atmosphere']['visibility_m'] * cl.get('air_k', 6.0)))
        hor = horizon_sky(state, dirs)
        Lc = Lc * t[..., None] + hor * a[..., None] * (1 - t)[..., None]
        out_L = out_L * (1 - a)[..., None] + Lc
        out_T = out_T * (1 - a)
    return out_L, out_T


def _below_horizon_sun(state):
    """At the seams the sun lights high cloud from below the horizon: an extra key 'sun_low'."""
    su = state.sun
    if -12 < su['alt'] <= -1.0:
        e = 1.6e9 * SUN_SOLID * skymodel.chroma([1.0, 0.97, 0.92])
        return [('sun_low', np.asarray(su['enu'], float), e)]
    return []


def horizon_sky(state, dirs, el=1.2):
    az = np.degrees(np.arctan2(dirs[..., 0], dirs[..., 1]))
    flat = az.reshape(-1)
    # sample on a coarse azimuth table then interpolate (cheap)
    tab_az = np.linspace(-180, 180, 361)
    d = ephem.horizontal_to_enu(np.full(tab_az.shape, el), tab_az % 360)
    tab = state.sky_rgb(d)
    out = np.stack([np.interp(flat, tab_az, tab[:, k]) for k in range(3)], -1)
    return out.reshape(dirs.shape)


# ---------------------------------------------------------------------------------------------
# splats (lights, smoke) in a layer's own pixels
# ---------------------------------------------------------------------------------------------

def splat_points(img, alpha, px, py, rgb, sigma=0.7, depth=None, zbuf=None, alpha_val=None):
    h, w = img.shape[:2]
    for k in range(len(px)):
        cx, cy = px[k], py[k]
        if not (-4 < cx < w + 4 and -4 < cy < h + 4):
            continue
        if zbuf is not None and depth is not None:
            ix, iy = int(min(max(round(cx), 0), w - 1)), int(min(max(round(cy), 0), h - 1))
            zb = zbuf[iy, ix]
            if zb > 0 and zb < depth[k] - max(2.0, 0.01 * depth[k]):
                continue
        s = sigma if np.isscalar(sigma) else sigma[k]
        r = int(math.ceil(3 * s)) + 1
        x0, x1 = max(int(cx) - r, 0), min(int(cx) + r + 2, w)
        y0, y1 = max(int(cy) - r, 0), min(int(cy) + r + 2, h)
        if x1 <= x0 or y1 <= y0:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1]
        g = np.exp(-0.5 * ((xx - cx) ** 2 + (yy - cy) ** 2) / (s * s))
        img[y0:y1, x0:x1] += g[..., None] * rgb[k]
        if alpha is not None:
            av = 1.0 if alpha_val is None else alpha_val[k]
            alpha[y0:y1, x0:x1] = np.maximum(alpha[y0:y1, x0:x1], np.clip(g * av, 0, 1))


def smoke_particles(chim, wind_to_deg, rng, inversion=None, n=26, rise=28.0, still=False):
    """World-space puffs along a plume: up, then bent by the one wind; at an inversion it spreads
    flat.  Returns positions (n,3), radii, opacities."""
    x, y, z = chim
    wd = math.radians(wind_to_deg)
    wx, wy = math.sin(wd), math.cos(wd)
    pts, rad, op = [], [], []
    for i in range(n):
        t = (i + rng.random_sample() * 0.6) / n
        up = rise * (t ** 0.6)
        drift = (0.15 if still else 1.0) * 70.0 * t ** 1.6
        zz = z + up
        if inversion is not None and zz > inversion:
            zz = inversion + (zz - inversion) * 0.08
            drift = drift + 90.0 * (t - 0.4) * 2 if t > 0.4 else drift
        sway = 3.0 * math.sin(t * 7.0 + x)
        pts.append((x + wx * drift - wy * sway, y + wy * drift + wx * sway, zz))
        rad.append(0.6 + 7.0 * t)
        op.append(0.20 * (1 - t) ** 1.3)
    return np.array(pts), np.array(rad), np.array(op)


# ---------------------------------------------------------------------------------------------
# the composition
# ---------------------------------------------------------------------------------------------

def tone(lin, la, quiet=0.85, gain=1.0, slope=None):
    return tonemap.map_extended(np.maximum(lin, 1e-12), la, slope=slope, quiet=quiet) * gain


def compose(spec, plates_dir, date=None, time=None, include=None, exclude=('L2_play',), with_stars=True,
            overrides=None):
    """Returns dict(final=HxWx3 display-linear, layers=[(id, rgba display)], sky=..., meta=...)."""
    _FALLBACK['dir'] = spec.get('_plates_fallback')
    meta = json.load(open(os.path.join(plates_dir, 'plates.json')))
    cam = Cam(meta['camera'], meta['width'], meta.get('overscan', 0.0))
    spec = dict(spec)
    if overrides:
        for k, v in overrides.items():
            spec[k] = v
    state = sky_state(spec, date, time)
    keys = key_lights(state)
    table = env_irradiance(state)
    env_up = table[3]
    dirs = SkyCam(cam).pixel_dirs()
    h, w = cam.h, cam.w
    # --- sky
    res = skyrender.render(state, SkyCam(cam))
    sky_lin = res['extended'].astype(np.float64)
    # between the geometric horizon and the sea's dipped horizon the eye still sees sky (the tool
    # paints a dark ground there): lift those directions to the horizon
    dip = land.sea_dip_deg(cam.pos[2]) + 0.15
    band = (alt_map0 := res['alt']) < 0.15
    if band.any():
        dd = dirs[band].copy()
        dd[:, 2] = math.sin(math.radians(0.15))
        dd /= np.linalg.norm(dd, axis=-1, keepdims=True)
        sky_lin[band] = np.maximum(sky_lin[band], state.sky_rgb(dd))     # keep the sun's disc
    # the sun's disc between the sea's dipped horizon and alt 0 (the tool stops drawing at alt 0)
    su = state.sun
    if -1.0 < su['alt'] < 0.6:
        ang = np.degrees(np.arccos(np.clip(dirs @ np.asarray(su['enu']), -1, 1)))
        r_s = su['semidiameter']
        disc = (ang < r_s) & (res['alt'] > -dip) & (res['alt'] < 0.05)
        if disc.any():
            mu = np.sqrt(np.clip(1 - (ang[disc] / r_s) ** 2, 0, 1))
            ext = skymodel.extinction_rgb(np.array(0.05), state.set)
            sky_lin[disc] = np.maximum(sky_lin[disc], (1.6e9 * (1 - 0.6 * (1 - mu)))[:, None] * ext[None, :] *
                                       skymodel.chroma([1.0, 0.97, 0.92])[None, :])
    sky_lin = sky_lin + tonemap.veiling_glare(res, state) * spec.get('sky', {}).get('glare', 1.0)
    alt_map = res['alt']
    la = tonemap.adaptation_luminance(res['extended'], alt_map, res.get('moon_mask'))
    la *= spec.get('sky', {}).get('la_scale', 1.0)
    quiet = spec.get('quiet', 0.85)
    gain = spec.get('display_gain', 1.0)
    # --- clouds over the sky
    cl_L, cl_T = cloud_layer(cam, dirs, state, spec, keys, env_up, sky=sky_lin)
    sky_cl = sky_lin * cl_T[..., None] + cl_L
    layers_out = []
    sky_disp = tone(sky_cl, la, quiet, gain)
    sky_disp = sky_grade(sky_disp, dirs, spec.get('grades', {}).get('sky'))
    pnt = spec.get('paint', {})
    if pnt.get('sky_lateral'):
        sky_disp = paint.sky_lateral(sky_disp, pnt['sky_lateral'], cam.w0)
    if pnt.get('sun'):
        sky_disp = paint.sun_aureole(sky_disp, dirs, state, pnt['sun'])
    if pnt.get('moon_legible') and res.get('moon_mask') is not None:
        mm = res['moon_mask'] > 0.2
        if mm.any():
            lab_ = oklab.from_linear(np.maximum(sky_disp, 0))
            lab_[..., 0] = np.where(mm, np.maximum(lab_[..., 0], lab_[..., 0] + pnt['moon_legible']), lab_[..., 0])
            sky_disp = np.maximum(oklab.to_linear(lab_), 0)
    layers_out.append(('sky', np.concatenate([sky_disp, np.ones((h, w, 1))], -1)))
    V = spec['atmosphere']['visibility_m']
    kair = np.array(spec['atmosphere'].get('k_rgb', [0.85, 1.0, 1.2]))
    hor = horizon_sky(state, dirs, el=spec['atmosphere'].get('horizon_el', 1.2))
    # --- sea
    fog = spec.get('fog')
    sea_pos = None
    if spec.get('sea', {}).get('enabled', True):
        sea_L, sea_hit, sea_d, SX, SY, sea_G = sea_layer(cam, dirs, state, keys, spec, env_up)
        t = np.exp(-3.912 * sea_d[..., None] * kair / V)
        sea_L = sea_L * t + hor * (1 - t)
        a = sea_hit.astype(float)
        sea_L = add_boats(sea_L, cam, spec, state)
        if fog:
            sea_L, a = apply_fog(sea_L, a, sea_d, np.zeros_like(sea_d), dirs, cam, fog, keys, env_up, hor, V, kair)
        gs = spec.get('grades', {}).get('sea', {})
        disp = tone(sea_L, la, quiet, gain, slope=gs.get('slope', spec.get('land_slope')))
        disp = grade(disp, a, gs)
        if pnt.get('sea'):
            t_ = np.exp(-3.912 * sea_d[..., None] * kair / V)
            hl = float(np.median(hor @ LUM))
            disp = paint.sea_paint(disp, a, sky_disp, dirs, cam, SkyCam(cam), SX, SY, sea_d, sea_G * t_, keys,
                                   spec, dict(pnt['sea'], _sky_lum=hl))
            bl = add_boats(np.zeros_like(sea_L), cam, spec, state)
            if bl.max() > 0:
                disp = disp + tone(bl, la, quiet, gain)
        layers_out.append(('L8_sea', np.concatenate([disp * a[..., None], a[..., None]], -1)))
        sea_pos = np.stack([SX, SY, -land.apparent_drop(sea_d)], -1)
    # --- land layers, far to near
    order = list(reversed(meta['layers']))
    zbufs = {}
    if sea_pos is not None:
        zbufs['L8_sea'] = sea_pos
    for lid in order:
        if include and lid not in include:
            continue
        if exclude and lid in exclude:
            continue
        lay = None
        for ki, kd in enumerate(meta['lights'] or []):
            pass
        key_tag = 'k0' if meta['lights'] and meta['lights'][0] and meta['lights'][0][2] > -0.02 else 'none'
        lay = load_layer(plates_dir, lid, key_tag)
        if lay is None:
            continue
        A = lay['alpha']
        alb = unpremult(lay['albedo'], np.ones_like(A))
        pos = lay['pos']
        dvec = pos - cam.pos
        dist = np.linalg.norm(dvec, axis=-1)
        n = lay['n']
        E = np.zeros(alb.shape)
        Ek = np.zeros(alb.shape)
        plate_dir = np.array(meta['lights'][0]) if meta.get('lights') else None
        if keys and lay['dd'] is not None and plate_dir is not None and float(np.dot(keys[0][1], plate_dir)) > 0.99:
            kd = keys[0][1]
            ndl = np.clip((n * kd).sum(-1), 0, 1)
            m = (A > 0.99) & (ndl > 0.35)
            c = np.percentile(lay['dd'][m] / ndl[m], 97) if m.sum() > 100 else 1.0
            shad = np.clip(lay['dd'] / max(c, 1e-6), 0, 1.2)
            E += keys[0][2][None, None, :] * shad[..., None]
            Ek = E.copy()
        ao = ndimage.gaussian_filter(lay['ao'] * A, 1.0) / np.maximum(ndimage.gaussian_filter(A, 1.0), 1e-3)
        ao = np.clip(ao, 0, 1) ** spec.get('ao_power', 1.0)
        Esky = lookup_env(table, n)
        E += Esky * ao[..., None]
        extra = spec.get('lamps', [])
        for lp in extra:
            E += point_lamp(pos, n, lp)
        rb = spec.get('rubble')
        if rb and lid in rb.get('layers', []):
            # rubble masonry on vertical faces: stones of 0.2-0.5 m with darker joints, a few lighter
            # (lime-splashed) stones; world-space so it does not swim when the camera moves
            vert = np.clip((0.5 - np.abs(n[..., 2])) / 0.3, 0, 1) * (A > 0.5)
            u = pos[..., 0] * abs(math.cos(math.radians(cam.yaw))) + pos[..., 1] * abs(math.sin(math.radians(cam.yaw)))
            zz = pos[..., 2]
            zq = zz / 0.26 + 0.9 * land.vnoise(u / 1.3, zz / 1.1, 401)
            row = np.floor(zq)
            uq = u / (0.30 + 0.25 * land._hash2(row, row * 0 + 5, 406)) + 0.5 * land._hash2(row, row * 0 + 3, 402) \
                + 0.6 * land.vnoise(u / 0.7, zz / 0.5, 403)
            cell = np.floor(uq)
            hsh = land._hash2(cell, row, 404)
            fu, fz = uq % 1.0, zq % 1.0
            joint = np.clip(np.minimum(np.minimum(fu, 1 - fu) / 0.10, np.minimum(fz, 1 - fz) / 0.14), 0, 1)
            tone_ = (0.80 + 0.35 * hsh) * (0.75 + 0.25 * joint)
            tone_ = tone_ * (1 + 0.25 * (land.vnoise(u / 3.0, zz / 2.0, 405) - 0.5))
            alb = alb * (1 - vert[..., None] * rb.get('amount', 1.0)) + (alb * tone_[..., None]) * vert[..., None] * rb.get('amount', 1.0)
        fr = spec.get('frost')
        if fr and lid in fr.get('layers', []):
            lit_ever = np.zeros(A.shape)
            for kk in range(1, 1 + len(fr.get('times', []))):
                o = load_layer(plates_dir, lid, 'k%d' % kk)
                if o is not None and o['dd'] is not None:
                    lit_ever = np.maximum(lit_ever, o['dd'])
            if keys and lay['dd'] is not None:
                lit_ever = np.maximum(lit_ever, lay['dd'])
            lit_n = np.clip(lit_ever / max(np.percentile(lit_ever[A > 0.5], 95), 1e-6) / 0.15, 0, 1)
            up = np.clip((n[..., 2] - 0.55) / 0.3, 0, 1)
            grain = land.vnoise(pos[..., 0] / 0.35, pos[..., 1] / 0.35, 301)
            frost = up * (1 - lit_n) * np.clip(0.55 + 0.8 * (grain - 0.5), 0, 1) * fr.get('amount', 0.9)
            frost = ndimage.gaussian_filter(frost, 0.7)
            alb = alb * (1 - frost[..., None]) + np.array(fr.get('albedo', [0.62, 0.66, 0.72])) * frost[..., None]
        L = alb / math.pi * E
        # windows: emission id decides on/off (sahur fraction etc.); kept apart so the painterly
        # pass does not smear them, then laid back on top
        em = lay['emit']
        wl = spec.get('windows_light')
        Lwin = np.zeros_like(L)
        if wl and em[..., 0].max() > 0:
            cov = em[..., 0]
            wid = em[..., 1] / np.maximum(cov, 1e-4)
            kind = em[..., 2] / np.maximum(cov, 1e-4)
            on = (wid < wl.get('fraction', 1.0)).astype(float)
            lumv = wl.get('nits', 6.0) * (0.45 + 0.9 * ((wid * 7.31) % 1.0))
            col = np.where((kind > 0.5)[..., None], np.array([0.75, 0.85, 1.0]) * 0.6, TUNGSTEN)
            Lwin = (cov * on * lumv)[..., None] * col
        # cut what lies below the sea surface (the sea is its own layer)
        A = A * np.clip((pos[..., 2] + land.apparent_drop(np.hypot(dvec[..., 0], dvec[..., 1])) - 0.2) / 0.5, 0, 1) \
            if spec.get('cut_below_sea', True) else A
        # the air (plus a local mist or smoke sheet lying low in the ravines: the part of the path
        # below its top is seen through a much shorter visibility)
        tau = 3.912 * dist[..., None] * kair / V
        ms = spec.get('mist')
        hs = pos[..., 2] + land.apparent_drop(np.hypot(dvec[..., 0], dvec[..., 1]))
        if ms:
            eye = cam.pos[2]
            frac = np.clip((ms['top'] - hs) / np.maximum(eye - hs, 1.0), 0, 1)
            frac = frac * np.clip(dist / ms.get('ramp_m', 60.0), 0, 1)
            tau = tau + 3.912 * (frac * np.minimum(dist, ms.get('max_m', 600.0)))[..., None] / ms['visibility_m']
        t = np.exp(-tau)
        mist_col = hor * spec.get('mist', {}).get('gain', 1.0) if ms else hor
        L = L * t + mist_col * (1 - t)
        Lwin = Lwin * t
        # fog lake
        if fog:
            L, A = apply_fog(L, A, dist, pos[..., 2] + land.apparent_drop(np.hypot(dvec[..., 0], dvec[..., 1])),
                             dirs, cam, fog, keys, env_up, hor, V, kair)
        # far lights and smoke belonging to this layer
        L, A = add_layer_extras(L, A, lid, cam, spec, meta, state, keys, env_up, hor, V, kair, dist)
        g = spec.get('grades', {}).get(lid, {})
        sl = g.get('slope', spec.get('land_slope'))
        disp = tone(L, la, quiet, gain, slope=sl)
        r = int(round(g.get('kuwahara', 0) * cam.w0 / 960.0))
        if r:
            disp = kuwahara(disp, A, r)
        disp = grade(disp, A, g)
        keyfrac = (Ek @ LUM) / np.maximum(E @ LUM, 1e-9)
        disp = paint.layer_extras(disp, A, g, dict(alb=alb, n=n, pos=pos, keyfrac=keyfrac, keys=keys, cam=cam,
                                                   dirs=dirs, w0=cam.w0))
        if g.get('flags'):
            disp = paint.flags(disp, A, em, pos, cam, g['flags'])
        if g.get('marks'):
            disp, A = paint.marks(disp, A, cam, g['marks'], cam.w0)
        if Lwin.max() > 0:
            win = np.maximum(tone(L + Lwin, la, quiet, gain, slope=sl) - tone(L, la, quiet, gain, slope=sl), 0)
            disp = disp + win
        rgba = np.concatenate([disp * A[..., None], A[..., None]], -1)
        if g.get('blur'):
            # depth of field for the framers (premultiplied, so the edge goes soft both ways)
            rgba = np.stack([ndimage.gaussian_filter(rgba[..., k], g['blur'] * cam.w0 / 960.0) for k in range(4)], -1)
        layers_out.append((lid, rgba))
        zbufs[lid] = pos
    # composite far to near
    final = np.zeros((h, w, 3))
    cover = np.zeros((h, w))
    for lid, rgba in layers_out:
        a = rgba[..., 3:4]
        final = final * (1 - a) + rgba[..., :3]
        if lid != 'sky':
            cover = cover * (1 - a[..., 0]) + a[..., 0]
    if spec.get('wires'):
        final = wires(final, cam, spec['wires'], rgb=spec.get('wire_rgb', (0.02, 0.02, 0.025)), sag=spec.get('wire_sag', 0.03),
                      opacity=spec.get('wire_opacity', 0.8))
    if with_stars:
        sky_y = sky_disp @ LUM
        st_disp = tonemap.draw_points(np.zeros_like(sky_disp), res['star_px'], res['stars'], sky_y)
        tvis = cl_T[..., None] * (1 - cover)[..., None]
        final = final + st_disp * tvis
    return dict(final=final, layers=layers_out, cam=cam, state=state, la=la, cover=cover, dirs=dirs, pos=zbufs,
                sky_disp=sky_disp,
                stars=(res['star_px'], res['stars'], sky_y if with_stars else None), cl_T=cl_T)


def point_lamp(pos, n, lp):
    """A small practical (e.g. the honey lantern): irradiance I cos / r^2 with a soft reach."""
    p = np.array(lp['pos'])
    v = p - pos
    r2 = np.maximum((v * v).sum(-1), 0.04)
    r = np.sqrt(r2)
    cosi = np.clip((n * v).sum(-1) / r, 0, 1)
    reach = lp.get('reach', 4.0)
    fall = np.clip(1 - (r / reach) ** 4, 0, 1)
    return (lp['cd'] * cosi / r2 * fall)[..., None] * np.array(lp.get('rgb', [1.0, 0.72, 0.36]))


def apply_fog(L, A, dist, hsurf, dirs, cam, fog, keys, env_up, hor, V, kair):
    """The fog lake: a level top at fog['top'] m.  Where a ray reaches the fog top before its surface
    (surface below the top), the pixel is covered by the fog's lit top; objects piercing it stay clear,
    with a soft collar.  The top is lit by the sun from the side (warm) with slow undulations."""
    top = fog['top']
    eye = cam.pos[2]
    s = dirs[..., 2]
    hd = np.hypot(dirs[..., 0], dirs[..., 1])
    dtop = np.where(s < -1e-4, (eye - top) / np.maximum(-s, 1e-4), 1e9)
    below = hsurf < top
    depth_under = np.clip((top - hsurf) / fog.get('soft', 6.0), 0, 1)
    cov = np.where((dtop < dist + 1) & below, depth_under, 0.0) * fog.get('opacity', 1.0)
    X = cam.pos[0] + dirs[..., 0] / np.maximum(hd, 1e-6) * dtop * hd
    Y = cam.pos[1] + dirs[..., 1] / np.maximum(hd, 1e-6) * dtop * hd
    und = land.fbm(X / 400.0, Y / 260.0, 3, seed=201)
    shade = 1.0 + fog.get('relief', 0.35) * und
    Ef = np.zeros(3)
    for name, kd, ke in keys:
        Ef = Ef + ke * max(kd[2], 0.0) * 0.9 + ke * fog.get('side_lit', 0.25)
    Lf = (Ef + env_up) * fog.get('albedo', 0.85) / math.pi
    Lf = Lf[None, None, :] * shade[..., None]
    t = np.exp(-3.912 * np.minimum(dtop, 6e4)[..., None] * kair / V)
    Lf = Lf * t + hor * (1 - t)
    # thin veil just above the top (the lake's breath)
    cov = cov * (dtop < 6e4)
    A2 = cov + A * (1 - cov)
    L = (L * (A * (1 - cov))[..., None] + Lf * cov[..., None]) / np.maximum(A2, 1e-4)[..., None]
    return L, A2


def add_boats(L, cam, spec, state):
    for b in spec.get('boats', []):
        pts = np.array(b['pos'], float)
        px, py, z, d = cam.project(pts)
        for k in range(len(px)):
            x, y = px[k], py[k]
            ix, iy = int(round(x)), int(round(y))
            if 0 <= ix < L.shape[1] and 0 <= iy < L.shape[0]:
                tt = math.exp(-3.912 * d[k] / spec['atmosphere']['visibility_m'])
                lum = b.get('nits', 40.0) * tt
                sz = max(1, int(round(cam.w0 / 960.0)))          # >= 2 px at 1920 (P11)
                for dx in range(sz):
                    for dy in range(0, 4 * sz):               # the lamp and its short vertical reflection
                        if iy + dy < L.shape[0] and ix + dx < L.shape[1]:
                            L[iy + dy, ix + dx] += COLDWHITE * lum * (1.0 if dy < sz else 0.12 * sz / dy)
    return L


def add_layer_extras(L, A, lid, cam, spec, meta, state, keys, env_up, hor, V, kair, dist):
    h, w = A.shape
    # smoke from chimneys
    sm = spec.get('smoke')
    if sm:
        rng = np.random.RandomState(7)
        chims = [c for c in meta.get('chimneys', []) if c['layer'] == lid]
        frac = sm.get('fraction', 0.35)
        for ci, c in enumerate(chims):
            hsh = (math.sin(c['pos'][0] * 12.9898 + c['pos'][1] * 78.233) * 43758.5453) % 1.0
            if c['kind'] != 'press' and hsh > frac:
                continue
            pts, rad, op = smoke_particles(c['pos'], spec.get('wind', {}).get('to_deg', 60.0), rng,
                                           inversion=sm.get('inversion'), rise=sm.get('rise', 25.0) * (3 if c['kind'] == 'press' else 1),
                                           still=sm.get('still', False))
            px, py, z, d = cam.project(pts)
            pixr = rad / np.maximum(z, 1) / (2 * cam.ty) * h
            Ek = np.zeros(3)
            vdir = (pts.mean(0) - cam.pos)
            vdir = vdir / max(np.linalg.norm(vdir), 1e-6)
            for name, kd, ke in keys:
                cosT = float(np.dot(vdir, kd))
                gg = 0.6
                hg = (1 - gg * gg) / (4 * math.pi * (1 + gg * gg - 2 * gg * cosT) ** 1.5)
                Ek = Ek + ke * (0.12 + math.pi * hg * 0.9)
            Ls = (Ek + env_up) * sm.get('albedo', 0.55) / math.pi
            tt = np.exp(-3.912 * d[:, None] * kair / V)
            Lsm = Ls[None, :] * tt + hor[np.clip(py.astype(int), 0, h - 1), np.clip(px.astype(int), 0, w - 1)] * (1 - tt)
            for k in range(len(px)):
                if pixr[k] < 0.6 or not (0 <= px[k] < w and 0 <= py[k] < h):
                    continue
                s = max(pixr[k] * 0.6, 0.7)
                r = int(3 * s) + 1
                x0, x1 = max(int(px[k]) - r, 0), min(int(px[k]) + r + 2, w)
                y0, y1 = max(int(py[k]) - r, 0), min(int(py[k]) + r + 2, h)
                yy, xx = np.mgrid[y0:y1, x0:x1]
                g = np.exp(-0.5 * ((xx - px[k]) ** 2 + (yy - py[k]) ** 2) / (s * s)) * op[k] * sm.get('opacity', 1.0)
                # behind nearer geometry of the same layer: skip where the layer is closer than the puff
                occ = (A[y0:y1, x0:x1] > 0.5) & (dist[y0:y1, x0:x1] < d[k] - 3)
                g = np.where(occ, 0, g)
                a0 = A[y0:y1, x0:x1]
                an = g + a0 * (1 - g)
                L[y0:y1, x0:x1] = (L[y0:y1, x0:x1] * (a0 * (1 - g))[..., None] + Lsm[k] * g[..., None]) / np.maximum(an, 1e-4)[..., None]
                A[y0:y1, x0:x1] = an
    # door lamps: one per house of this layer (anchored under its chimney), a fraction lit
    dl = spec.get('door_lamps')
    if dl and lid in dl.get('layers', []):
        for c in meta.get('chimneys', []):
            if c['layer'] != lid or c['kind'] == 'press':
                continue
            hsh = (math.sin(c['pos'][0] * 39.3467 + c['pos'][1] * 11.135) * 24634.6345) % 1.0
            if hsh > dl.get('fraction', 1.0):
                continue
            P = np.array([[c['pos'][0], c['pos'][1], c['pos'][2] - dl.get('below', 5.5)]])
            px, py, z, d = cam.project(P)
            ix, iy = int(round(px[0])), int(round(py[0]))
            if not (0 <= ix < w and 0 <= iy < h):
                continue
            if A[iy, ix] > 0.5 and dist[iy, ix] < d[0] - max(4.0, 0.02 * d[0]):
                continue
            tt = math.exp(-3.912 * d[0] / V)
            L[iy, ix] = L[iy, ix] * 0.2 + TUNGSTEN * dl.get('nits', 12.0) * tt
            A[iy, ix] = 1.0
    # the minaret's balcony ring (Ramadan)
    rg = meta.get('ring')
    if rg and spec.get('ring_lit') and rg['layer'] == lid:
        pts = np.array(rg['pos'])
        px, py, z, d = cam.project(pts)
        ctr = pts.mean(0)
        for k in range(len(px)):
            # only the bulbs on the camera's side of the minaret are seen
            if np.dot(pts[k, :2] - ctr[:2], cam.pos[:2] - ctr[:2]) < 0:
                continue
            tt = math.exp(-3.912 * d[k] / V)
            fx, fy = px[k], py[k]
            ix, iy = int(math.floor(fx)), int(math.floor(fy))
            for (xx, wx) in ((ix, 1 - (fx - ix)), (ix + 1, fx - ix)):
                if 0 <= xx < w and 0 <= iy < h:
                    L[iy, xx] = L[iy, xx] * (1 - 0.5 * wx) + TUNGSTEN * spec['ring_lit'] * tt * wx * 0.5
                    A[iy, xx] = 1.0
    # named far lights (farm lights, the press, the sodium string)
    for fl in spec.get('far_lights', []):
        if fl.get('layer') != lid:
            continue
        pts = np.array(fl['pos'], float)
        pts[:, 2] -= land.apparent_drop(np.hypot(pts[:, 0] - cam.pos[0], pts[:, 1] - cam.pos[1]))
        px, py, z, d = cam.project(pts)
        col = dict(tungsten=TUNGSTEN, sodium=SODIUM, cold=COLDWHITE)[fl.get('kind', 'tungsten')]
        for k in range(len(px)):
            ix, iy = int(round(px[k])), int(round(py[k]))
            if not (0 <= ix < w and 0 <= iy < h):
                continue
            if A[iy, ix] > 0.5 and dist[iy, ix] < d[k] - max(3.0, 0.004 * d[k]):
                continue
            tt = math.exp(-3.912 * d[k] / V)
            L[iy, ix] = L[iy, ix] * 0.2 + col * fl.get('nits', 30.0) * tt
            A[iy, ix] = 1.0
    return L, A


# ---------------------------------------------------------------------------------------------
# output helpers
# ---------------------------------------------------------------------------------------------

def to_srgb8(disp, seed=1729):
    rng = np.random.RandomState(seed)
    dn = (rng.random_sample(disp.shape[:2]) - rng.random_sample(disp.shape[:2]))[..., None]
    return np.clip(oklab.srgb_encode(disp) * 255.0 + 0.5 + dn, 0, 255).astype(np.uint8)


def wires(final, cam, spans, rgb=(0.02, 0.02, 0.025), sag=0.03, width=1.0, opacity=0.8):
    """Draw wires (catenaries) between W points, in display space, anti-aliased."""
    h, w = final.shape[:2]
    for a, b in spans:
        a, b = np.array(a, float), np.array(b, float)
        L = np.linalg.norm(b - a)
        t = np.linspace(0, 1, 400)
        P = a[None] * (1 - t[:, None]) + b[None] * t[:, None]
        P[:, 2] -= 4 * sag * L * t * (1 - t)
        px, py, z, d = cam.project(P)
        for k in range(len(t) - 1):
            x0, y0, x1, y1 = px[k], py[k], px[k + 1], py[k + 1]
            n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
            for s in np.linspace(0, 1, n, endpoint=False):
                x, y = x0 + (x1 - x0) * s, y0 + (y1 - y0) * s
                ix, iy = int(math.floor(x)), int(math.floor(y))
                fy = y - iy
                for yy, wgt in ((iy, (1 - fy) * width), (iy + 1, fy * width)):
                    if 0 <= ix < w and 0 <= yy < h:
                        final[yy, ix] = final[yy, ix] * (1 - opacity * wgt) + np.array(rgb) * opacity * wgt
    return final
