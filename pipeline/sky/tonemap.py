"""From linear nits to an sRGB picture that reads like the sky to a person standing under it.

Extended light (sky, Milky Way, moon): a global LOG mapping around the adaptation luminance La
(the geometric mean of the sky pixels above 3 deg, moon excluded):
    E = e0(La) + s * log10(Y / La)            for Y >= La   (s = 0.115 per decade at night, rising to 0.20 at La >= 10 nits)
    E = e0(La) * (Y / La)^q                   for Y <  La   (C1 at Y = La)
E is the display value (sRGB-encoded luminance). e0 rises with La, so night stays dark and dusk is
bright: e0 = 0.085 at La = 2e-4 nits (moonless night), 0.12 at 3e-3 (moonlit), 0.30 at 1, 0.50 at
100. Colour: the scene chromaticity, faded to a blue-grey toward scotopic levels (Y < 1e-3 nits:
the dark-adapted eye sees no colour; the convention of a blue night is the Purkinje shift), then a
global 'quiet' saturation of 0.85 (ART_DIRECTION: never saturated).

Point sources: the eye judges a star by its flux, not by a pixel's radiance (which depends on the
picture's resolution), so stars are drawn again in display space: peak = a * 10^(0.4 * 0.7 *
(m_lim - m_obs)), with a = 1.2 x the sky's display value (the star at the limit is barely seen) and a compressive
exponent 0.8 (brightness perception, Stevens), a core that widens slightly for the brightest
(scattering in the eye) and no spikes or crosses. The .npy keeps the physical flux (2.512x per
magnitude); only the .png is perceptual.
"""
import math

import numpy as np
from PIL import Image

from . import model

LUM = model.LUM
SCOTOPIC_TINT = model.chroma([0.76, 0.88, 1.24])


def srgb_encode(x):
    x = np.clip(x, 0.0, 1.0)
    return np.where(x <= 0.0031308, 12.92 * x, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def srgb_decode(e):
    e = np.clip(e, 0.0, 1.0)
    return np.where(e <= 0.04045, e / 12.92, np.power((e + 0.055) / 1.055, 2.4))


def adaptation_luminance(lin, alt_map=None, moon_mask=None):
    y = lin @ LUM
    sel = np.ones(y.shape, dtype=bool)
    if alt_map is not None:
        sel &= alt_map > 3.0
    if moon_mask is not None:
        sel &= moon_mask < 0.01
    sel &= y > 0
    if not np.any(sel):
        sel = y > 0
    v = np.log(np.clip(y[sel], 1e-7, None))
    # robust: trim the brightest 2 % (sun glow, the moon's halo of light) before the mean
    v = np.sort(v)[: max(1, int(len(v) * 0.98))]
    return float(np.exp(v.mean()))


def e0_for(la):
    return float(np.interp(math.log10(max(la, 1e-7)), [-3.7, -2.5, 0.0, 2.0, 4.0], [0.10, 0.13, 0.30, 0.50, 0.62]))


def slope_for(la):
    """Contrast per decade: 0.115 at night (room for the moon's 7 decades), 0.20 in bright twilight."""
    return float(np.interp(math.log10(max(la, 1e-7)), [-2.0, 1.0], [0.115, 0.20]))


def map_extended(lin, la, slope=None, quiet=0.85):
    y = np.maximum(lin @ LUM, 1e-12)
    e0 = e0_for(la)
    if slope is None:
        slope = slope_for(la)
    x = y / la
    q = slope / (e0 * math.log(10))
    e = np.where(x >= 1, e0 + slope * np.log10(np.maximum(x, 1e-12)), e0 * np.power(x, q))
    disp_y = srgb_decode(np.clip(e, 0, 1))
    c = lin / y[..., None]
    # mesopic -> scotopic: colour fades below ~0.03 nits, gone below ~3e-4
    m = np.clip((np.log10(y) + 3.5) / 2.0, 0.0, 1.0)[..., None]
    c = c * m + SCOTOPIC_TINT * (1 - m)
    # quiet saturation
    c = 1.0 + quiet * (c - 1.0)
    out = disp_y[..., None] * c
    return out


def draw_points(disp, star_px, stars, sky_disp_y, a_floor=0.018, contrast=1.2, beta=0.8, sigma=0.6):
    """Add stars in display-linear space. disp: HxWx3 display-linear; star_px: (x, y, idx)."""
    h, w, _ = disp.shape
    x, y, idx = star_px
    mlim = stars['mlim'][idx]
    mobs = stars['mag_obs'][idx]
    vis = stars['vis'][idx]
    col = stars['color'][idx]
    for k in range(len(idx)):
        cx, cy = float(x[k]), float(y[k])
        ix, iy = int(round(cx)), int(round(cy))
        bg = sky_disp_y[min(max(iy, 0), h - 1), min(max(ix, 0), w - 1)]
        a = max(a_floor, contrast * bg)
        peak = a * 10.0 ** (0.4 * beta * max(mlim[k] - mobs[k], 0.0)) * vis[k]
        sg = sigma * (1.0 + 0.12 * max(0.0, 1.5 - mobs[k]))
        core = min(peak, 1.0)
        halo = max(0.0, peak - 1.0)
        r = int(math.ceil(3.5 * sg + (1.5 if halo > 0 else 0)))
        xs = np.arange(ix - r, ix + r + 1)
        ys = np.arange(iy - r, iy + r + 1)
        yy, xx = np.meshgrid(ys, xs, indexing='ij')
        d2 = (xx - cx) ** 2 + (yy - cy) ** 2
        g = core * np.exp(-0.5 * d2 / (sg * sg))
        if halo > 0:   # the brightest: a soft round glow instead of a clipped square
            g = g + min(halo, 3.0) * 0.08 * np.exp(-0.5 * d2 / ((2.2 * sg) ** 2))
        okm = (xx >= 0) & (xx < w) & (yy >= 0) & (yy < h)
        tint = 1.0 + 0.8 * (col[k] - 1.0)
        disp[yy[okm], xx[okm]] += g[okm][:, None] * tint[None, :]
    return disp


GLARE_K = 1.5


def veiling_glare(result, state):
    """Stiles-Holladay veiling luminance of the eye, L = K * E / theta^2 (nits; E lux at the eye,
    theta deg), K = 1.5 (a seventh of the daylight foveal value: the night eye does not fixate the moon).
    This is how a person sees the moon's glow and why earthshine is hard to see beside a thick
    crescent. Applied to the PNG only."""
    proj = result['proj']
    h, w = proj.h, proj.w
    out = np.zeros((h, w, 3))
    srcs = []
    if result.get('moon_lux', 0.0) > 0:
        srcs.append((state.moon['enu'], result['moon_lux'], model.chroma([1.0, 0.96, 0.9])))
    for r0 in range(0, h, 256):
        r1 = min(h, r0 + 256)
        d = proj.pixel_dirs(rows=(r0, r1))
        for v, e, c in srcs:
            th = np.degrees(np.arccos(np.clip(d @ v, -1, 1)))
            out[r0:r1] += (GLARE_K * e / (th * th + 0.35 ** 2))[..., None] * c
    return out


def to_png(result, path=None, alt_map=None, la=None, quiet=0.85, gain=1.0, state=None):
    lin = result['extended'].astype(np.float64)
    if state is not None:
        lin = lin + veiling_glare(result, state)
    if alt_map is None:
        alt_map = result.get('alt')
    if la is None:
        la = adaptation_luminance(lin, alt_map, result.get('moon_mask'))
    # remove the physical point sources from the extended layer: re-render them perceptually
    disp = map_extended(lin, la, quiet=quiet) * gain
    # the moon's face: the eye keeps the maria's contrast (~2:1) that a global log curve flattens;
    # re-expand the luminance ratios inside the disk around their median (display only)
    mm = result.get('moon_mask')
    if mm is not None and np.any(mm > 0.5):
        y = lin @ LUM
        med = float(np.median(y[mm > 0.5]))
        r = np.clip(y / max(med, 1e-12), 1e-3, 1.0)       # only darken: maria, terminator, earthshine
        k = np.where(mm > 0, mm, 0.0)[..., None]
        disp = disp * (1 - k) + disp * np.power(r, 0.55)[..., None] * k
    sky_y = disp @ LUM
    disp = draw_points(disp, result['star_px'], result['stars'], sky_y)
    # deterministic triangular dither against banding in the dark gradients
    rng = np.random.RandomState(1729)
    dn = (rng.random_sample(disp.shape[:2]) - rng.random_sample(disp.shape[:2]))[..., None]
    img = np.clip(srgb_encode(disp) * 255.0 + 0.5 + dn, 0, 255).astype(np.uint8)
    im = Image.fromarray(img, 'RGB')
    if path:
        if path.lower().endswith(('.jpg', '.jpeg')):
            im.save(path, quality=92, subsampling=0)
        else:
            im.save(path)
    return im, la
