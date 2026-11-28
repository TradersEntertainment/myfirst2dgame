"""Hour keys for the colour script: the vista round's north table + the true sky of each beat.

Source of every sky and far-land colour: docs/design/vistas/VISTAS_DRAFT.md section 4.2 (north table, vistas
A, B, C, E), copied here as data (that file is the vista team's; this module only reads its numbers). The
date only maps clock -> sun altitude, through pipeline/sky (true sun and moon for 38.5 N 27.3 E, Turkish civil
time of 2004). Between keys we interpolate linearly in OKLab over sun altitude, per half of the day (the vista
draft specifies monotone cubic splines; linear is the block-out simplification, said in COLOUR_SCRIPT.md).
The moon blends N0 toward N1 by (moon altitude / 40 deg) x illuminated fraction, as the vista draft says.

Run from pipeline/:  /opt/sunturn/venv/bin/python -m previz.colour_script.hourkeys
"""
import math
import sys

import numpy as np

COLS = ("zen", "hN", "hW", "hE", "sea", "isl", "ridge", "plain", "flank", "terr", "qtr")

# key: (sun altitude, half) -> 11 hex colours in COLS order (VISTAS_DRAFT 4.2, verbatim hex)
NORTH = {
    "N0": (-50.0, "night", "#0C1422 #1D2734 #37281C #3C2D1F #0C151D #141B24 #0C121A #080E15 #060C13 #050910 #080E14"),
    "N1": (-28.0, "moon", "#17273C #2F3F50 #344454 #2A394A #21303C #2D3640 #1E2732 #16202A #141E28 #0D171F #172128"),
    "N2": (-12.0, "am", "#27354F #495366 #3E4859 #907461 #2E3946 #39404C #1A1F2B #161B24 #131822 #0F141C #11161E"),
    "N3": (-3.0, "am", "#5D7698 #958EA2 #A07A82 #E8BA92 #7C6B7A #876F7C #373D4D #3A3C4B #2F3543 #272E3A #2E3641"),
    "N4": (6.0, "am", "#688AAC #CEC3B0 #A1B4C3 #EDD3B0 #98AEBF #BFAE9C #545E6F #9D896E #434E5C #384450 #3E4954"),
    "N5": (18.0, "am", "#5E8AB4 #C6D3DD #BDCDD7 #E0D6C6 #A4BFD2 #B9C2CB #96A3B1 #9F9884 #878872 #7B755D #8C7D6D"),
    "N6": (39.0, "noon", "#5F91BD #C9D6DF #C5D4DC #C6D3DD #A3C3D7 #BEC5CD #9CAAB6 #A49A87 #8A8B74 #80775F #938374"),
    "N7": (15.0, "pm", "#608AB5 #D7CCBF #E7D4BB #BBC5D1 #D2BDA6 #D4C4B3 #AFA390 #A1937D #8D826B #7F6F59 #8F7C6B"),
    "N8": (4.0, "pm", "#607CA4 #CFBAA3 #F2C89C #B09EAE #D2B599 #B69B8A #AC8F78 #A2866F #8F745F #7E6250 #8A6E5B"),
    "N9": (-0.5, "pm", "#5E759B #BFA49B #F3BF91 #A08390 #B99683 #6B5E6E #B28774 #4F4A5B #474557 #3A3C4C #3E4151"),
    "N10": (-4.0, "pm", "#506386 #887B8C #DFAB7F #8F696F #91726C #494556 #574757 #313141 #2D2F3E #272A38 #2B303D"),
    "N11": (-9.0, "pm", "#2C3D5D #4C586F #8E6C55 #3C4760 #39495A #282D3C #1E2433 #171D29 #151A26 #101621 #141B25"),
    "N12": (-16.0, "pm", "#121D30 #263142 #4A352B #402F21 #121B26 #18202B #101620 #0C121A #0A1017 #080E15 #0A1017"),
}

# altitude ladders per half, ascending altitude (night end first); N0 closes both ends at -18 deg (astronomical)
AM = [(-18.0, "N0"), (-12.0, "N2"), (-3.0, "N3"), (6.0, "N4"), (18.0, "N5"), (39.0, "N6")]
PM = [(-18.0, "N0"), (-16.0, "N12"), (-9.0, "N11"), (-4.0, "N10"), (-0.5, "N9"), (4.0, "N8"), (15.0, "N7"),
      (39.0, "N6")]


def hex_to_srgb(h):
    h = h.lstrip("#")
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])


def _lin(c):
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def _gam(c):
    c = np.clip(c, 0.0, 1.0)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055)


_M1 = np.array([[0.4122214708, 0.5363325363, 0.0514459929], [0.2119034982, 0.6806995451, 0.1073969566],
                [0.0883024619, 0.2817188376, 0.6299787005]])
_M2 = np.array([[0.2104542553, 0.7936177850, -0.0040720468], [1.9779984951, -2.4285922050, 0.4505937099],
                [0.0259040371, 0.7827717662, -0.8086757660]])


def srgb_to_oklab(c):
    return _M2 @ np.cbrt(_M1 @ _lin(np.asarray(c, float)))


def oklab_to_srgb(lab):
    lms = np.linalg.solve(_M2, np.asarray(lab, float)) ** 3
    return _gam(np.linalg.solve(_M1, lms))


def oklch_of(srgb):
    L, a, b = srgb_to_oklab(srgb)
    return float(L), float(math.hypot(a, b)), float(math.degrees(math.atan2(b, a)) % 360)


def key_lab(name):
    return np.array([srgb_to_oklab(hex_to_srgb(h)) for h in NORTH[name][2].split()])


def mix(a, b, t):
    return a * (1 - t) + b * t


def sky_key(sun_alt, morning, moon_alt=-90.0, moon_illum=0.0, override=None, overcast=False):
    """Returns (dict col -> sRGB 0..1, description). morning: True before true noon.
    override: a key name to force (a 'turned' sky: the seam is made by the astrolabe, not by the clock)."""
    if override:
        lab = key_lab(override)
        desc = override + " (sky turned)"
    else:
        ladder = AM if morning else PM
        alt = max(min(sun_alt, ladder[-1][0]), ladder[0][0])
        for (a0, k0), (a1, k1) in zip(ladder, ladder[1:]):
            if a0 <= alt <= a1:
                t = (alt - a0) / (a1 - a0)
                lab = mix(key_lab(k0), key_lab(k1), t)
                desc = "%s..%s t=%.2f" % (k0, k1, t)
                break
        # moonlight on the night part only (sun below -12)
        if sun_alt < -12 and moon_alt > 0:
            w = min(1.0, moon_alt / 40.0) * moon_illum
            night_w = min(1.0, (-12 - sun_alt) / 6.0)
            w *= night_w
            lab = mix(lab, key_lab("N1"), w)
            desc += " + moon w=%.2f" % w
    if overcast:
        # a lodos day under rain: every far L-step to the sky halved (VISTAS_DRAFT 4.2 note), chroma pulled 75 % to a lead grey (C 0.030, h 255),
        # the whole sky a stop darker (cloud base); a block-out rule of ours, not the vista team's
        hN = lab[COLS.index("hN")].copy()
        lab = lab.copy()
        grey = np.array([math.cos(math.radians(255)), math.sin(math.radians(255))]) * 0.030  # lead-blue cloud base
        for i in range(len(COLS)):
            lab[i, 0] = 0.5 * (lab[i, 0] + hN[0])
            lab[i, 1:] = 0.25 * lab[i, 1:] + 0.75 * grey
        lab[:, 0] *= 0.78
        desc += " overcast"
    return {c: oklab_to_srgb(lab[i]) for i, c in enumerate(COLS)}, desc


def true_sky(date, time):
    """Sun and moon from pipeline/sky for Turkish civil time."""
    sys.path.insert(0, __file__.rsplit("/previz/", 1)[0])
    from sky import render  # noqa: E402
    st = render.moment_state(date, time)
    su, mo = st.sun, st.moon
    return dict(sun_alt=float(su["alt"]), sun_az=float(su["az"]), moon_alt=float(mo["alt"]),
                moon_az=float(mo["az"]), moon_illum=float(mo["illuminated"]), moon_phase=mo["phase_en"])


if __name__ == "__main__":
    from previz.colour_script.beats import BEATS
    for b in BEATS:
        s = true_sky(b["date"], b["time"])
        hh = int(b["time"][:2]) + int(b["time"][3:]) / 60
        keys, d = sky_key(s["sun_alt"], hh < 12.5, s["moon_alt"], s["moon_illum"], b.get("sky_override"))
        print("%s %s %s sun %+.1f az %.0f moon %+.1f %.0f%% | %s | zen %s" % (
            b["id"], b["date"], b["time"], s["sun_alt"], s["sun_az"], s["moon_alt"], 100 * s["moon_illum"], d,
            "#%02X%02X%02X" % tuple(int(round(255 * v)) for v in keys["zen"])))
