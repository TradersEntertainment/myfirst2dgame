"""clay.post -- the 'what Unreal adds' layer, written in numpy.

render -> uncompressed multilayer EXR (Combined + Mist) -> numpy:
   * exponential height fog with sun-coloured in-scatter (mirrors UE ExponentialHeightFog)
   * bloom on practical lights only (high threshold, multi-scale gaussian)
   * vignette, gentle colour grade
   * optional painterly filter (smooth generalised Kuwahara, 8 sectors) for *_painterly.png
-> float image -> Blender display transform (AgX) -> PNG.

The EXR reader only understands what Blender writes with codec NONE (scanline, 1 line/block).
"""
import struct

import bpy
import numpy as np
from scipy import ndimage

# --------------------------------------------------------------------------------------------
# EXR (uncompressed scanline) reader
# --------------------------------------------------------------------------------------------


def _read_header(data, pos):
    header, chans = {}, []
    while True:
        end = data.index(b"\0", pos)
        name = data[pos:end].decode()
        pos = end + 1
        if not name:
            return header, chans, pos
        end = data.index(b"\0", pos)
        typ = data[pos:end].decode()
        pos = end + 1
        size = struct.unpack_from("<i", data, pos)[0]
        pos += 4
        val = data[pos:pos + size]
        pos += size
        if typ == "chlist":
            p = 0
            while val[p] != 0:
                e = val.index(b"\0", p)
                chans.append((val[p:e].decode(), struct.unpack_from("<i", val, e + 1)[0]))
                p = e + 1 + 16
        elif typ == "box2i":
            header[name] = struct.unpack("<4i", val)
        elif typ in ("compression",):
            header[name] = val[0]
        elif typ == "int":
            header[name] = struct.unpack("<i", val)[0]
        else:
            header[name] = val


def read_exr(path):
    """Read an uncompressed (codec NONE) scanline EXR, single- or multi-part.
    Returns {channel_name: HxW float32}, rows top->bottom."""
    with open(path, "rb") as f:
        data = f.read()
    assert struct.unpack_from("<I", data, 0)[0] == 20000630, "not an EXR"
    multipart = bool(struct.unpack_from("<I", data, 4)[0] & 0x1000)
    pos = 8
    parts = []
    while True:
        header, chans, pos = _read_header(data, pos)
        parts.append((header, chans))
        if not multipart:
            break
        if data[pos] == 0:
            pos += 1
            break
    out = {}
    tables = []
    for header, chans in parts:
        assert header.get("compression", 0) == 0, "EXR must be written with codec NONE"
        x0, y0, x1, y1 = header["dataWindow"]
        h = y1 - y0 + 1
        n = header.get("chunkCount", h)
        tables.append(struct.unpack_from("<%dQ" % n, data, pos))
        pos += 8 * n
    for (header, chans), offsets in zip(parts, tables):
        x0, y0, x1, y1 = header["dataWindow"]
        w, h = x1 - x0 + 1, y1 - y0 + 1
        for c, _ in chans:
            out[c] = np.empty((h, w), np.float32)
        for off in offsets:
            p = off + (4 if multipart else 0)
            y = struct.unpack_from("<i", data, p)[0] - y0
            p += 8
            for c, t in chans:
                if t == 2:
                    out[c][y] = np.frombuffer(data, np.float32, w, p); p += 4 * w
                elif t == 1:
                    out[c][y] = np.frombuffer(data, np.float16, w, p).astype(np.float32); p += 2 * w
                else:
                    out[c][y] = np.frombuffer(data, np.uint32, w, p).astype(np.float32); p += 4 * w
    return out


def layer_rgb(ch, layer="ViewLayer", passname="Combined"):
    pre = "%s.%s." % (layer, passname)
    return np.stack([ch[pre + "R"], ch[pre + "G"], ch[pre + "B"]], -1)


# --------------------------------------------------------------------------------------------
# effects (all on linear scene-referred RGB, HxWx3, top row first)
# --------------------------------------------------------------------------------------------

def view_rays(cam, w, h):
    """World-space unit ray per pixel for a perspective camera (vertical sensor fit)."""
    m = np.array(cam.matrix_world)
    fy = np.tan(cam.data.angle_y / 2)
    fx = fy * w / h
    xs = (np.arange(w) + 0.5) / w * 2 - 1
    ys = 1 - (np.arange(h) + 0.5) / h * 2
    X, Y = np.meshgrid(xs * fx, ys * fy)
    d = np.stack([X, Y, -np.ones_like(X)], -1) @ m[:3, :3].T
    return d / np.linalg.norm(d, axis=-1, keepdims=True), m[:3, 3]


def height_fog(rgb, dist, cam, fog):
    """fog: dict(density, falloff, base_h, colour (linear rgb), sun_dir, sun_colour, sun_power,
    max_dist, start, mist_density, mist_h)."""
    h, w, _ = rgb.shape
    rays, org = view_rays(cam, w, h)
    L = np.minimum(dist, fog.get("max_dist", 900.0))
    L = np.maximum(L - fog.get("start", 4.0), 0)
    f = fog["falloff"]
    dz = rays[..., 2] * L
    hc = org[2] - fog["base_h"]
    fdz = f * dz
    # integral of exp(-f*(hc + t*dz/L)) dt over [0,L]
    ratio = np.where(np.abs(fdz) > 1e-4, (1 - np.exp(-np.clip(fdz, -30, 30))) / np.where(np.abs(fdz) > 1e-4, fdz, 1), 1.0)
    optical = fog["density"] * L * np.exp(-f * hc) * ratio
    # low valley mist layer (a second, very low and dense height fog)
    if fog.get("mist_density"):
        f2 = fog["mist_falloff"]
        fdz2 = f2 * dz
        hc2 = org[2] - fog["mist_h"]
        r2 = np.where(np.abs(fdz2) > 1e-4, (1 - np.exp(-np.clip(fdz2, -30, 30))) / np.where(np.abs(fdz2) > 1e-4, fdz2, 1), 1.0)
        optical = optical + fog["mist_density"] * np.maximum(L - fog.get("mist_start", 12.0), 0) * np.exp(-f2 * hc2) * r2
    a = 1 - np.exp(-optical)
    a = np.minimum(a, fog.get("max_opacity", 0.97))
    sky = dist >= 990.0
    a = np.where(sky, np.minimum(a, fog.get("sky_opacity", 0.35)), a)
    col = np.asarray(fog["colour"], np.float32)[None, None] * np.ones_like(rgb)
    if fog.get("sun_power"):
        sd = np.asarray(fog["sun_dir"], np.float64)
        sd = sd / np.linalg.norm(sd)
        cosang = np.clip((rays * sd).sum(-1), 0, 1)
        g = cosang ** fog.get("sun_exp", 8) * fog["sun_power"]
        col = col + np.asarray(fog["sun_colour"], np.float32)[None, None] * g[..., None]
    return rgb * (1 - a[..., None]) + col * a[..., None], a


def bloom(rgb, threshold=1.5, strength=0.35, radii=(4, 12, 32), knee=0.5):
    lum = rgb @ np.array([0.2126, 0.7152, 0.0722])
    k = np.clip((lum - threshold + knee) / (2 * knee), 0, 1) ** 2
    bright = rgb * np.where(lum > threshold, 1.0, k)[..., None]
    acc = np.zeros_like(rgb)
    for i, r in enumerate(radii):
        acc += ndimage.gaussian_filter(bright, (r, r, 0)) * (0.6 ** i)
    return rgb + acc * strength


def vignette(rgb, amount=0.22, power=2.2):
    h, w, _ = rgb.shape
    y, x = np.mgrid[0:h, 0:w]
    r = np.sqrt(((x - w / 2) / (w / 2)) ** 2 * 0.8 + ((y - h / 2) / (h / 2)) ** 2 * 0.8)
    v = 1 - amount * np.clip(r, 0, 1.4) ** power
    return rgb * v[..., None]


def grade(rgb, sat=1.05, shadow_tint=(1, 1, 1), highlight_tint=(1, 1, 1), gain=1.0, contrast=1.0):
    lum = (rgb @ np.array([0.2126, 0.7152, 0.0722]))[..., None]
    rgb = lum + (rgb - lum) * sat
    t = np.clip(lum / (lum + 0.18), 0, 1)
    tint = np.asarray(shadow_tint)[None, None] * (1 - t) + np.asarray(highlight_tint)[None, None] * t
    rgb = rgb * tint * gain
    if contrast != 1.0:
        rgb = 0.18 * (np.maximum(rgb, 0) / 0.18) ** contrast
    return np.maximum(rgb, 0)


def kuwahara(rgb, radius=5, sectors=8, q=8.0, sharp=1.0):
    """Smooth generalised Kuwahara (Papari-style weights) on a perceptual (log) image.

    For each of N angular sectors around the pixel we compute a Gaussian-weighted mean and
    variance; the output is the variance-weighted blend of sector means, so flat regions melt
    into brush-sized patches while edges stay crisp."""
    img = np.log1p(np.maximum(rgb, 0) * 4.0)
    h, w, _ = img.shape
    R = radius
    yy, xx = np.mgrid[-R:R + 1, -R:R + 1]
    rr = np.sqrt(xx ** 2 + yy ** 2)
    ang = np.arctan2(yy, xx)
    gauss = np.exp(-(rr ** 2) / (2 * (R * 0.6) ** 2)) * (rr <= R)
    means, vars_ = [], []
    for s in range(sectors):
        a0 = -np.pi + s * 2 * np.pi / sectors
        da = (ang - a0 - np.pi / sectors + np.pi) % (2 * np.pi) - np.pi
        wsec = np.exp(-(da / (np.pi / sectors * 0.9)) ** 2) * gauss
        wsec[R, R] = gauss[R, R] / sectors
        wsec /= wsec.sum()
        m = np.stack([ndimage.correlate(img[..., c], wsec, mode="reflect") for c in range(3)], -1)
        m2 = np.stack([ndimage.correlate(img[..., c] ** 2, wsec, mode="reflect") for c in range(3)], -1)
        var = np.maximum(m2 - m * m, 0).sum(-1)
        means.append(m)
        vars_.append(var)
    means = np.stack(means)
    vars_ = np.stack(vars_)
    wts = 1.0 / (1.0 + (vars_ * 255.0 * sharp) ** (q / 2))
    out = (means * wts[..., None]).sum(0) / wts.sum(0)[..., None]
    return np.expm1(out) / 4.0


def paper(rgb, amount=0.025, seed=3):
    h, w, _ = rgb.shape
    r = np.random.default_rng(seed)
    n = ndimage.gaussian_filter(r.standard_normal((h, w)), 1.2)
    n = n / (n.std() + 1e-9)
    return rgb * (1 + amount * n)[..., None]


# --------------------------------------------------------------------------------------------
# output through Blender's display transform
# --------------------------------------------------------------------------------------------

def save_display(rgb, path, scene, view="AgX", look="AgX - Medium High Contrast", exposure=0.0):
    h, w, _ = rgb.shape
    img = bpy.data.images.get("__post") or bpy.data.images.new("__post", w, h, float_buffer=True, alpha=True)
    if tuple(img.size) != (w, h):
        img.scale(w, h)
    rgba = np.concatenate([rgb[::-1], np.ones((h, w, 1), np.float32)], -1).astype(np.float32)
    img.pixels.foreach_set(rgba.ravel())
    vs = scene.view_settings
    vs.view_transform = view
    vs.look = look
    vs.exposure = exposure
    st = scene.render.image_settings
    st.media_type = "IMAGE"
    st.file_format = "PNG"
    st.color_mode = "RGB"
    st.color_depth = "8"
    img.save_render(path, scene=scene)
    return path
