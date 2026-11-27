"""Painterly post preview (what Unreal's optional post-process layer would add):
smooth-weighted 4-quadrant Kuwahara -> gentle split-tone grade -> bloom on bright practicals ->
soft vignette. numpy/scipy only.

usage: python painterly.py in.png out.png [radius]
"""
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import uniform_filter, gaussian_filter


def kuwahara(img, r=4, sharp=8.0):
    """Generalised Kuwahara: the four (r+1)^2 quadrant windows around each pixel, blended by
    inverse variance (smooth weights instead of a hard argmin => no blocky artifacts)."""
    p = r + 2
    img = np.pad(img, ((p, p), (p, p), (0, 0)), mode='reflect')
    k = r + 1
    lum = img @ np.array([0.299, 0.587, 0.114], np.float32)
    mean_c = np.stack([uniform_filter(img[..., c], k, mode='reflect') for c in range(3)], -1)
    mean_l = uniform_filter(lum, k, mode='reflect')
    var_l = uniform_filter(lum * lum, k, mode='reflect') - mean_l ** 2
    h = r // 2 + (r % 2)
    acc = np.zeros_like(img); wsum = np.zeros(img.shape[:2], np.float32)
    for dy in (-h, h):
        for dx in (-h, h):
            mc = np.roll(mean_c, (dy, dx), (0, 1))
            v = np.roll(var_l, (dy, dx), (0, 1))
            w = 1.0 / (1.0 + (np.maximum(v, 0) * 255.0) ** 1.0 * sharp / 10.0) ** 4
            acc += mc * w[..., None]; wsum += w
    return (acc / wsum[..., None])[p:-p, p:-p]


def grade(img, warm=(1.03, 1.0, 0.95), cool=(0.95, 0.98, 1.05), contrast=1.06, sat=1.06):
    lum = (img @ np.array([0.299, 0.587, 0.114], np.float32))[..., None]
    t = np.clip(lum, 0, 1)
    img = img * (np.array(cool) * (1 - t) + np.array(warm) * t)
    img = (img - 0.5) * contrast + 0.5
    lum = (img @ np.array([0.299, 0.587, 0.114], np.float32))[..., None]
    return lum + (img - lum) * sat


def bloom(img, thresh=0.78, strength=0.55, radius=0.012):
    H, W = img.shape[:2]
    lum = img @ np.array([0.299, 0.587, 0.114], np.float32)
    m = np.clip((lum - thresh) / (1 - thresh), 0, 1)[..., None] * img
    b = np.zeros_like(img)
    for s, a in ((radius * W, 0.6), (radius * W * 3, 0.4)):
        b += a * np.stack([gaussian_filter(m[..., c], s) for c in range(3)], -1)
    return img + b * strength


def vignette(img, amt=0.22):
    H, W = img.shape[:2]
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    d = ((x / W - 0.5) ** 2 * 1.2 + (y / H - 0.5) ** 2 * 1.6)
    return img * (1 - amt * np.clip(d * 2.2, 0, 1) ** 1.5)[..., None]


def painterly(src, dst, r=4, night=False):
    img = np.asarray(Image.open(src).convert('RGB'), np.float32) / 255.0
    out = kuwahara(img, r)
    out = grade(out, sat=1.04 if night else 1.07)
    out = bloom(out, thresh=0.62 if night else 0.8, strength=0.9 if night else 0.45)
    out = vignette(out, 0.28 if night else 0.2)
    Image.fromarray((np.clip(out, 0, 1) * 255 + 0.5).astype(np.uint8)).save(dst)


if __name__ == '__main__':
    src, dst = sys.argv[1], sys.argv[2]
    r = int(sys.argv[3]) if len(sys.argv) > 3 else 3
    painterly(src, dst, r, night='night' in src)
