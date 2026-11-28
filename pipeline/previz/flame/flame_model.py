"""The flame, as numbers: the reference model of FLAME_BOOK.md (pure numpy, no bpy).

Two halves, one contract:

1. **The signal** (what the core's future `FlameView` computes, FX3): per flame and per fixed 1/120 s step,
   `lean`, `height`, `intensity`, `light_offset`, `state`, `state_t` (+ `smoke`), from one seeded idle
   noise, a damped lean spring, gutter events and the state timelines of FX-3. `FlameSim` is a
   deterministic stepper (no wall clock, no global random); `run_script()` turns an event list into frames.

2. **The card** (what the engine material evaluates per pixel, FX4): `shade_card()` maps a card's
   (x, y) in flame units and the SAME parameter names to emitted radiance (nits) and coverage. The Blender
   rig (`flame_rig.py`) uploads its result as the card's texture every frame, so the look-dev and the engine
   share one function; `ST_FlameCard.ush` is the same function written for the engine (untested there).

Units: metres, seconds, nits (cd/m^2). Scene space +X right, +Y up, +Z into the screen.
Every number here is quoted in FLAME_BOOK.md; change them there first.
"""
import math

import numpy as np

STEP = 1.0 / 120.0                      # the core's fixed step (TECH_SPEC)

# ------------------------------------------------------------------------------------------------ states
# uint8 values of FlameView.state (the material reads state and state_t; everything else is in
# height / intensity / lean, which the core computes).
OUT, KINDLE, BURN, BLOOM, REFUSE, CAP, SNUFF, BLOWOUT, PINCH, FLARE, FAIL = range(11)
STATE_NAMES = ['out', 'kindle', 'burn', 'bloom', 'refuse', 'cap', 'snuff', 'blowout', 'pinch', 'flare', 'fail']

# timelines (s); FLAME_BOOK §3 table. Each ends in BURN (kindle, bloom, flare) or OUT (the rest).
T_KINDLE_BEAD = 0.10      # blue bead on the wick
T_KINDLE_CLIMB = 0.32     # the flame climbs (0.2-0.4 s)
T_BLOOM = (0.12, 0.40, 0.80)   # 1 -> 0.3 by 0.12, -> 1.25 by 0.40, -> 1 by 0.80 (MECHANIC 2.2)
T_REFUSE = 0.45           # the wick spits 2-4 sparks, no flame
T_CAP = 0.22              # hood closes: light dies over 0.22 s (7 frames at 30 fps: never a cut, FX-3)
T_SNUFF = 0.55            # turned down / smothered: shrinks to a blue bead and dies
T_BLOWOUT = (0.12, 0.30)  # lean hard, tear (upper part lifts and fades), out
T_PINCH = (0.18, 1.6)     # fingers press the flame flat and it dies over 0.18 s (>= 5 frames at 30 fps);
                          # the wick glows red to 1.6 s and the thread carries the rest
T_FLARE = 0.35            # a match head's sulphur flare
T_FLARE_ATTACK = 0.10     # the head catching (FLARE starts from a struck, unlit match)
T_FAIL = 0.25             # a lighter that sparks and does not catch
SMOKE_LIFE = {CAP: 2.2, SNUFF: 1.6, BLOWOUT: 2.6, PINCH: 3.4, FLARE: 0.9}
SMOKE_START = {CAP: 0.12, SNUFF: 0.50, BLOWOUT: 0.22, PINCH: 0.30, FLARE: 0.0}

# ------------------------------------------------------------------------------------------------ types
# rest height H (m, wick top to tip), half-width ratio R (half width / H), core nits, light cd, glass,
# idle amplitude, shape kind. FLAME_BOOK §2.
TYPES = {
    'lokum':    dict(H=0.040, R=0.17, nits=42.0, cd=6.0,  glass='panes',   amp=0.045, kind='candle', wick=0.0010),
    'taper':    dict(H=0.034, R=0.15, nits=40.0, cd=4.0,  glass='collar',  amp=0.05,  kind='candle', wick=0.0008),
    'pole':     dict(H=0.055, R=0.19, nits=46.0, cd=9.0,  glass='collar',  amp=0.045, kind='oilwick', wick=0.0016),
    'lantern':  dict(H=0.050, R=0.17, nits=45.0, cd=14.0, glass='panes',   amp=0.045, kind='candle', wick=0.0012),
    'oil_lamp': dict(H=0.040, R=0.30, nits=40.0, cd=6.0,  glass='chimney', amp=0.03,  kind='flatwick', wick=0.0030),
    'oven':     dict(H=0.22,  R=0.15, nits=14.0, cd=25.0, glass=None,      amp=0.13,  kind='fire',   wick=0.0),
    'match':    dict(H=0.024, R=0.20, nits=38.0, cd=2.5,  glass=None,      amp=0.07,  kind='match',  wick=0.0010),
    'lighter':  dict(H=0.022, R=0.16, nits=20.0, cd=1.5,  glass=None,      amp=0.10,  kind='lighter', wick=0.0),
}

CORE = (1.0, 0.7605, 0.4342)          # #FFE2B0 linear
BODY = (1.0, 0.4564, 0.1470)          # #FFB46B linear
DEEP = (1.0, 0.262, 0.045)            # tip / edge orange
BLUE = (0.04, 0.14, 1.0)              # the blue base
EMBER = (1.0, 0.10, 0.012)            # a glowing wick


def srgb_lin(h):
    h = h.lstrip('#')
    c = np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


BANDS = {  # MECHANIC R7.1
    'night': '#8AFFC8', 'predawn': '#B4A8F0', 'dawn': '#FFA8B8', 'day': '#FFF2B0',
    'sunset': '#FFB347', 'blue': '#7EA2FF', 'evening': '#FF5E3A',
}
BAND_ORDER = ['night', 'predawn', 'dawn', 'day', 'sunset', 'blue', 'evening']


# ------------------------------------------------------------------------------------------------ noise
# Integer hash + value noise. Written with uint32 wrap-around so C++ (uint32_t) and HLSL (uint) give the
# same bits. lowbias32 (C. Wellons), public domain.
_M = np.uint32(0xFFFFFFFF)


def hash_u32(x):
    x = np.asarray(x, dtype=np.uint32).copy()
    with np.errstate(over='ignore'):
        x ^= x >> np.uint32(16)
        x *= np.uint32(0x7FEB352D)
        x ^= x >> np.uint32(15)
        x *= np.uint32(0x846CA68B)
        x ^= x >> np.uint32(16)
    return x


def hash01(ix, iy, seed):
    with np.errstate(over='ignore'):
        k = (np.asarray(ix).astype(np.int64).astype(np.uint32) * np.uint32(0x8DA6B343)) \
            ^ (np.asarray(iy).astype(np.int64).astype(np.uint32) * np.uint32(0xD8163841)) \
            ^ (np.uint32(seed) * np.uint32(0xCB1AB31F))
    return hash_u32(k).astype(np.float64) / 4294967296.0


def _quintic(f):
    return f * f * f * (f * (f * 6 - 15) + 10)


def vnoise1(t, seed):
    """Smooth 1-D gradient noise in about [-1, 1], unit lattice (zero at lattice points, so little
    energy below the lattice rate: the idle drift stays out of the sub-0.5 Hz 'breathing' range)."""
    t = np.asarray(t, float)
    i = np.floor(t)
    f = t - i
    ga = hash01(i, 0, seed) * 2 - 1
    gb = hash01(i + 1, 0, seed) * 2 - 1
    a = ga * f
    b = gb * (f - 1)
    return (a + (b - a) * _quintic(f)) * 2.0


def vnoise2(x, y, seed):
    """Smooth value noise in [0, 1]."""
    x = np.asarray(x, float)
    y = np.asarray(y, float)
    ix, iy = np.floor(x), np.floor(y)
    fx, fy = _quintic(x - ix), _quintic(y - iy)
    a = hash01(ix, iy, seed)
    b = hash01(ix + 1, iy, seed)
    c = hash01(ix, iy + 1, seed)
    d = hash01(ix + 1, iy + 1, seed)
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy


# idle drift: three octaves of value noise at lattice rates chosen so the energy sits in 0.5-3 Hz
IDLE_OCTAVES = ((2.6, 0.50), (4.4, 0.32), (7.0, 0.18))


def idle_noise(t, seed):
    s = 0.0
    for k, (rate, a) in enumerate(IDLE_OCTAVES):
        s = s + a * vnoise1(np.asarray(t, float) * rate + 17.3 * k, seed * 7 + k)
    return s          # roughly in [-0.8, 0.8], std ~ 0.25


# ------------------------------------------------------------------------------------------------ easing
def smoothstep(e0, e1, x):
    t = np.clip((np.asarray(x, float) - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def bloom_curve(tau):
    """MECHANIC 2.2: 1 -> 0.3 -> 1.25 -> 1."""
    a, b, c = T_BLOOM
    if tau < a:
        return 1.0 - 0.7 * float(smoothstep(0, a, tau))
    if tau < b:
        return 0.3 + 0.95 * float(1 - (1 - (tau - a) / (b - a)) ** 2)
    if tau < c:
        return 1.25 - 0.25 * float(smoothstep(b, c, tau))
    return 1.0


# ------------------------------------------------------------------------------------------------ the stepper
LEAN_WN = 11.0      # rad/s: 50 % of a step in ~0.09 s
LEAN_ZETA = 0.42    # one visible overshoot (~23 %), settles (5 %) in ~0.5 s
LEAN_PER_MS = 0.55  # tan(lean) per m/s of relative air
LEAN_MAX = math.tan(math.radians(60))
GUTTER_FLOOR = 0.60
GUTTER_TAU = 0.22   # envelope e^(-t/tau): 2.7 % left at 0.8 s
GUTTER_HZ = 10.0
GUTTER_ATTACK = 0.06   # s: the gust's push (a one-frame dip of 40 % reads as a pop)


class FlameSim:
    """One flame. Deterministic: same seed + same inputs per step -> the same FlameView bytes."""

    def __init__(self, ftype, seed=1, state=BURN, hour=18.78):
        self.c = TYPES[ftype]
        self.ftype = ftype
        self.seed = seed
        self.t = 0.0
        self.state = state
        self.state_t = 0.0
        self.lean = 0.0           # tan of the lean angle, +x
        self.lean_v = 0.0
        self.gutter_t = 99.0
        self.gutter_amp = 0.0
        self.hour = hour
        self.carrier_v = 0.0      # m/s along x
        self.wind = 0.0           # m/s along x at the flame
        self.speed_stretch = 0.0
        self.smoke_kind = None
        self.smoke_t = 99.0

    # events -----------------------------------------------------------------------------------
    def set_state(self, s):
        if s in SMOKE_LIFE:
            self.smoke_kind, self.smoke_t = s, -SMOKE_START[s]
        self.state, self.state_t = s, 0.0

    def gutter(self, amp=1.0):
        """A gust, a door, a body passing within 0.6 m faster than 3 m/s."""
        self.gutter_t, self.gutter_amp = 0.0, max(0.0, min(1.0, amp))

    # step -------------------------------------------------------------------------------------
    def step(self, dt=STEP):
        self.t += dt
        self.state_t += dt
        self.gutter_t += dt
        self.smoke_t += dt
        # automatic transitions
        s, tau = self.state, self.state_t
        if s == KINDLE and tau >= T_KINDLE_BEAD + T_KINDLE_CLIMB:
            self.state, self.state_t = BLOOM, 0.0
        elif s == BLOOM and tau >= T_BLOOM[2]:
            self.state, self.state_t = BURN, 0.0
        elif s == FLARE and tau >= T_FLARE:
            self.state, self.state_t = BURN, 0.0
        # lean spring: target from relative air (wind minus carrier motion) + a forced lean
        target = LEAN_PER_MS * (self.wind - self.carrier_v)
        if self.state == BLOWOUT:
            target += 1.6 * float(smoothstep(0.0, 0.06, self.state_t))
        if self.gutter_t < 1.0:
            target += 0.35 * self.gutter_amp * math.exp(-self.gutter_t / GUTTER_TAU)
        target = max(-LEAN_MAX, min(LEAN_MAX, target))
        acc = LEAN_WN * LEAN_WN * (target - self.lean) - 2 * LEAN_ZETA * LEAN_WN * self.lean_v
        self.lean_v += acc * dt
        self.lean += self.lean_v * dt
        self.speed_stretch = min(1.0, abs(self.carrier_v) / 3.0)
        return self.view()

    def view(self):
        c = self.c
        s, tau = self.state, self.state_t
        n = float(idle_noise(self.t, self.seed))
        amp = c['amp']
        inten = 1.0 + amp * n / 0.30          # idle drift (FLAME_BOOK 2: in-band amplitude 2-5 %)
        height = 1.0 + 1.25 * (inten - 1.0)   # one signal: a brighter flame is a taller flame
        # gutter: dims to >= 60 %, flattens, 10 Hz flutter decaying <= 0.8 s, always recovers
        if self.gutter_t < 1.2:
            e = min(1.0, 1.32 * math.exp(-self.gutter_t / GUTTER_TAU)
                    * float(smoothstep(0.0, GUTTER_ATTACK, self.gutter_t))) * self.gutter_amp      # a gust presses, it does not cut
            flut = math.sin(2 * math.pi * GUTTER_HZ * self.gutter_t + self.seed)
            g = 1.0 - (1.0 - GUTTER_FLOOR) * e * (0.75 + 0.25 * flut)
            inten *= g
            height *= 1.0 - 0.45 * e * (0.8 + 0.2 * flut)
        # speed: the pole's flame stretches 1.0-1.6x (LALE 5.7)
        if self.ftype == 'pole':
            height *= 1.0 + 0.6 * self.speed_stretch
        if s == OUT:
            inten, height = 0.0, 0.0
        elif s == KINDLE:
            if tau < T_KINDLE_BEAD:
                k = 0.0
            else:
                k = float(smoothstep(0, T_KINDLE_CLIMB, tau - T_KINDLE_BEAD))
            height *= 0.12 + 0.88 * k
            inten *= (0.25 + 0.75 * k) * float(smoothstep(0, T_KINDLE_BEAD, tau))   # from nothing: no pop
        elif s == BLOOM:
            b = bloom_curve(tau)
            height *= b
            inten *= b
        elif s == REFUSE:
            inten, height = 0.0, 0.0
        elif s == CAP:
            k = 1.0 - float(smoothstep(0, T_CAP, tau))
            inten *= k
            height *= 0.4 + 0.6 * k
        elif s == SNUFF:
            k = 1.0 - float(smoothstep(0, T_SNUFF, tau))
            height *= 0.10 + 0.90 * k * k
            inten *= k * k            # the light follows the visible flame (a shrinking bead lights nothing)
        elif s == BLOWOUT:
            a, b = T_BLOWOUT
            if tau < a:
                height *= 1.0 + 0.35 * tau / a
            else:
                k = 1.0 - float(smoothstep(a, b, tau))
                height *= 1.35 * (0.5 + 0.5 * k)
                inten *= k
        elif s == PINCH:
            k = 1.0 - float(smoothstep(0, T_PINCH[0], tau))
            height *= 0.3 + 0.7 * k
            inten *= k
        elif s == FLARE:
            k = float(smoothstep(0, T_FLARE, tau))
            # the head catches over 0.10 s (3 frames at 30 fps), not in one frame: entered at full flare it was
            # a cut (0.84 of the wall's whole change in one frame, close-out 2026-11-28)
            a = float(smoothstep(0, T_FLARE_ATTACK, tau))
            height *= (1.9 - 0.9 * k) * (0.25 + 0.75 * a)
            inten *= (1.6 - 0.6 * k) * a
        elif s == FAIL:
            inten, height = 0.0, 0.0
        # the light sits at the flame's centroid and follows the lean (+-2-3 cm at 60 deg for a 5 cm flame)
        hh = c['H'] * max(height, 0.0)
        lx = 0.5 * hh * self.lean / math.sqrt(1 + self.lean * self.lean) * 1.6
        ly = 0.42 * hh / math.sqrt(1 + 0.4 * self.lean * self.lean)
        inten = max(0.0, inten)
        return {
            't': round(self.t, 6), 'state': s, 'state_t': tau, 'lean': self.lean, 'height': max(0.0, height),
            'intensity': inten, 'light': inten,          # one signal: the light IS the intensity
            'light_offset': (lx, ly), 'smoke_kind': self.smoke_kind, 'smoke_t': self.smoke_t,
            'glass': max(0.0, inten),
        }


def run_script(ftype, events, duration, fps=30.0, seed=1, state=BURN, carrier=None, wind=None):
    """events: [(t, 'state', STATE) | (t, 'gutter', amp)]; carrier(t)/wind(t): m/s along x.
    Steps at 1/120 s; returns one view per frame (sampled at frame times)."""
    sim = FlameSim(ftype, seed=seed, state=state)
    ev = sorted(events, key=lambda e: e[0])
    out = []
    n_frames = int(round(duration * fps))
    steps_per_frame = 120.0 / fps
    k = 0
    step_i = 0
    for f in range(n_frames):
        target_step = int(round((f + 1) * steps_per_frame))
        while step_i < target_step:
            t_now = (step_i + 1) * STEP
            while k < len(ev) and ev[k][0] <= t_now + 1e-9:
                e = ev[k]
                if e[1] == 'state':
                    sim.set_state(e[2])
                elif e[1] == 'gutter':
                    sim.gutter(e[2])
                k += 1
            sim.carrier_v = carrier(t_now) if carrier else 0.0
            sim.wind = wind(t_now) if wind else 0.0
            v = sim.step()
            step_i += 1
        out.append(v)
    return out


# ------------------------------------------------------------------------------------------------ the card
CARD_X = (-1.0, 1.0)      # card extent in flame units (multiples of H), centred on the wick
CARD_Y = (-0.25, 2.0)


def _profile(y, R):
    """Half width at normalised height y in [0, 1]: round base, widest ~35 %, pointed soft tip."""
    y = np.clip(y, 0.0, 1.0)
    return R * (y ** 0.45) * ((1.0 - y) ** 0.85) / 0.432


def shade_card(p, ftype, res=(96, 108), layer='body', seed=1, time_s=0.0):
    """Evaluate one card. p: dict with lean, height, intensity, state, state_t.
    Returns (rgb nits HxWx3 linear, alpha HxW). Row 0 = top of the card."""
    c = TYPES[ftype]
    W, H_ = res
    xs = np.linspace(CARD_X[0], CARD_X[1], W)
    ys = np.linspace(CARD_Y[1], CARD_Y[0], H_)
    X, Y = np.meshgrid(xs, ys)
    h = max(float(p['height']), 0.0)
    lean = float(p['lean'])
    inten = float(p['intensity'])
    s, tau = int(p['state']), float(p['state_t'])
    R = c['R']
    kind = c['kind']
    rgb = np.zeros((H_, W, 3))
    alpha = np.zeros((H_, W))
    base_y = -0.05
    if h > 1e-4:
        hl = h + 0.05
        yn = (Y - base_y) / hl                                  # 0 at the base, 1 at the tip
        # bend: the tip trails the lean (quadratic), plus a slow travelling waver stronger near the tip
        wav = (vnoise2(Y * 2.2 - time_s * 1.7, 0.5, seed + 11) - 0.5)
        if kind == 'fire':
            wav = wav * 2.6
        Xb = X - lean * hl * np.clip(yn, 0, 1.2) ** 2 - 0.10 * hl * wav * np.clip(yn, 0, 1) ** 1.5
        Rk = R * (1.18 if layer == 'mantle' else 1.0)
        if kind == 'flatwick':
            # a flat wick under a chimney: a broad, flat-topped fan, little height
            prof = Rk * (np.clip(yn, 0, 1) ** 0.30) * ((1 - np.clip(yn, 0, 1)) ** 0.55) / 0.576 * hl
        else:
            prof = _profile(yn, Rk) * hl
        prof = np.maximum(prof, 1e-5)
        # edge noise: the outline breathes, never a clean sprite edge
        en = vnoise2(X * 7.0, Y * 5.0 - time_s * 3.0, seed + 23) - 0.5
        d = np.abs(Xb) / prof * (1.0 + (0.45 if kind == 'fire' else 0.10) * en)
        yc = np.clip(yn, 0, 1)
        inside_y = smoothstep(-0.03, 0.05, yn) * (1 - smoothstep(0.62, 1.05, yn) ** 1.5)
        if layer == 'mantle':
            cov = (1 - smoothstep(0.55, 1.0, d)) * inside_y
            col = np.array(DEEP)[None, None] * 0.6 + np.array(BODY)[None, None] * 0.4
            lum = c['nits'] * 0.10 * cov * (0.4 + 0.6 * smoothstep(0.1, 0.5, yc))
            rgb = col * lum[..., None]
            alpha = cov * 0.35
        else:
            cov = (1 - smoothstep(0.78, 1.0, d)) * inside_y
            # zones
            blue = smoothstep(0.30, 0.02, yn) * smoothstep(0.25, 0.75, d) * (yn > -0.06)
            dark = smoothstep(0.36, 0.12, yn) * smoothstep(0.62, 0.18, d)
            small = 1 - smoothstep(0.18, 0.6, h)                 # a small flame (a bead) is mostly blue
            body_w = cov * (1 - 0.9 * dark) * (1 - 0.95 * blue) * (1 - small)
            # colour: core near the axis in the middle, body toward the edge, deep orange at tip and rim
            core_w = (1 - smoothstep(0.0, 0.55, d)) * smoothstep(0.22, 0.42, yc) * (1 - smoothstep(0.55, 0.85, yc))
            tip_w = smoothstep(0.62, 0.98, yc) * 0.8 + smoothstep(0.75, 1.0, d) * 0.5
            tip_w = np.clip(tip_w, 0, 1)
            col = (np.array(BODY)[None, None] * (1 - core_w[..., None]) + np.array(CORE)[None, None] * core_w[..., None])
            col = col * (1 - tip_w[..., None]) + np.array(DEEP)[None, None] * tip_w[..., None]
            lum = c['nits'] * (0.10 + 0.90 * core_w ** 1.4) * (1 - 0.6 * tip_w) * (1 - 0.55 * smoothstep(0.45, 1.0, d))
            if kind == 'fire':
                # a wood fire behind an oven door: one broad sheet rooted in the embers that breaks upward
                # into overlapping tongues of different heights (a threshold on rising two-octave noise that
                # climbs with the height: the base is shared, only the noise's peaks reach high), deeper
                # orange, no blue, no dark zone
                Rf = 0.55 * hl
                sheet = smoothstep(-0.03, 0.06, yn) * (1 - smoothstep(0.35, 1.0, np.abs(Xb) / (Rf * (1 - 0.35 * yc)))) \
                    * (1 - smoothstep(0.80, 0.98, np.abs(X)))      # off the card's sides: no clipped hard edge
                n1 = vnoise2(X * 6.0, Y * 0.9 - time_s * 3.2, seed + 5)
                n2 = vnoise2(X * 9.0, Y * 2.4 - time_s * 6.0, seed + 9)
                field = 0.65 * n1 + 0.35 * n2
                thr = 0.02 + 0.85 * yc ** 1.5
                body_w = sheet * smoothstep(thr - 0.18, thr + 0.18, field + 0.25 * (1 - yc) ** 3) \
                    * (1 - smoothstep(0.90, 1.1, yn))
                cov = body_w
                col = (np.array(DEEP)[None, None] * (0.45 + 0.45 * yc[..., None])
                       + np.array(BODY)[None, None] * (0.55 - 0.45 * yc[..., None]))
                lum = c['nits'] * (0.40 + 0.60 * (1 - yc)) * (0.75 + 0.25 * field)
                blue = blue * 0
                dark = dark * 0
            rgb = col * (lum * body_w)[..., None]
            # the blue base and the dark zone: a little blue light, partly transparent
            bl = blue * np.maximum(cov, smoothstep(1.05, 0.7, d) * 0.8) * (0.7 + 0.3 * small)
            rgb = rgb + np.array(BLUE)[None, None] * (c['nits'] * 0.13 * bl)[..., None]
            dk = dark * cov * (1 - small)
            rgb = rgb + np.array((0.10, 0.12, 0.35))[None, None] * (c['nits'] * 0.025 * dk)[..., None]
            alpha = np.clip(body_w * 0.95 + bl * 0.45 + dk * 0.15, 0, 1)
            if kind == 'lighter':
                rgb = rgb * 0.6 + np.array(BLUE)[None, None] * (c['nits'] * 0.08 * cov * smoothstep(0.5, 0.0, yc))[..., None]
        rgb = rgb * inten
        # the tear of a blow-out: the upper part lifts off and fades
        if s == BLOWOUT and tau > T_BLOWOUT[0] and layer == 'body':
            k = float(smoothstep(T_BLOWOUT[0], T_BLOWOUT[1], tau))
            cut = 0.35 + 0.0 * k
            gap = smoothstep(cut - 0.05, cut + 0.10 + 0.6 * k, yn)
            keep = 1 - gap * smoothstep(0.0, 0.15, k)
            lift = gap * (1 - k)
            rgb = rgb * (keep + lift)[..., None]
            alpha = alpha * np.clip(keep + lift, 0, 1)
    # the blue bead of a kindle: a small blue-violet point on the wick before the flame climbs
    if s == KINDLE and tau < T_KINDLE_BEAD + 0.12 and layer == 'body':
        r2 = (X / 0.10) ** 2 + ((Y - 0.04) / 0.12) ** 2
        bead = np.exp(-r2 * 2.0) * (1 - smoothstep(T_KINDLE_BEAD, T_KINDLE_BEAD + 0.12, tau)) \
            * smoothstep(0.0, 0.03, tau)
        rgb = rgb + np.array((0.35, 0.45, 1.0))[None, None] * (c['nits'] * 0.25 * bead)[..., None]
        alpha = np.clip(alpha + bead * 0.6, 0, 1)
    # sparks: a refused catch spits 2-4; a failing lighter's flint 3-6; a match's flare 2
    sparks = []
    if s == REFUSE and tau < T_REFUSE:
        sparks = _sparks(seed + 101, 2 + int(hash01(seed, 3, 9) * 3), tau, T_REFUSE)
    elif s == FAIL and tau < T_FAIL:
        sparks = _sparks(seed + 202, 3 + int(hash01(seed, 4, 9) * 4), tau, T_FAIL, up=0.6)
    elif s == FLARE and tau < 0.15:
        sparks = _sparks(seed + 303, 2, tau, 0.15, up=1.4)
    if layer == 'body':
        for (sx, sy, sb) in sparks:
            r2 = ((X - sx) ** 2 + (Y - sy) ** 2) / 0.035 ** 2
            g = np.exp(-r2) * sb
            rgb = rgb + np.array((1.0, 0.55, 0.18))[None, None] * (c['nits'] * 1.2 * g)[..., None]
            alpha = np.clip(alpha + g, 0, 1)
    return rgb, alpha


def _sparks(seed, n, tau, life, up=1.0):
    out = []
    for i in range(n):
        a = math.radians(-70 + 140 * float(hash01(seed, i, 1)))
        v = (0.8 + 0.9 * float(hash01(seed, i, 2))) * up * 3.0       # flame units per second
        t0 = 0.4 * life * float(hash01(seed, i, 3))
        tt = tau - t0
        if tt <= 0:
            continue
        x = math.sin(a) * v * tt
        y = 0.02 + math.cos(a) * v * tt - 9.0 * tt * tt
        b = max(0.0, 1.0 - tt / (life * 0.7))
        out.append((x, y, b))
    return out


def wick_glow(p):
    """Wick emission in nits (0 when cold): a pinch leaves it red for 1-2 s; a blow-out briefly."""
    s, tau = int(p['state']), float(p['state_t'])
    if s == PINCH and tau > T_PINCH[0] * 0.5:
        return 6.0 * (1 - float(smoothstep(0.3, T_PINCH[1], tau)))
    if s == BLOWOUT and tau > T_BLOWOUT[0]:
        return 4.0 * (1 - float(smoothstep(0.3, 1.1, tau)))
    if s == SNUFF:
        return 2.0 * (1 - float(smoothstep(0.4, 1.2, tau)))
    if s == CAP:
        return 3.0 * (1 - float(smoothstep(0.2, 1.0, tau)))
    if s in (BURN, BLOOM, KINDLE, FLARE):
        return 0.8                       # the wick's tip glows faintly inside the dark zone
    return 0.0


# ------------------------------------------------------------------------------------------------ smoke
def smoke_path(kind, smoke_t, seed=1, wind=0.0, n=40):
    """The smoke thread after an out: a polyline from the wick (flame units of 1 m: metres), widths (m) and
    opacity per point. Rises 0.3-0.5 m, curls, thins and fades within its life; bends with the wind."""
    if kind is None or smoke_t < 0:
        return None
    life = SMOKE_LIFE[kind]
    if smoke_t > life:
        return None
    rise_v = 0.16 if kind != FLARE else 0.25           # m/s
    length = min(0.45 if kind == PINCH else 0.30, rise_v * smoke_t + 0.02)
    pts, wid, op = [], [], []
    for i in range(n):
        u = i / (n - 1)
        y = u * length
        # age of the smoke at this height: older higher
        age = y / rise_v
        curl = 0.035 * (1 - math.exp(-y / 0.08)) * float(vnoise1(age * 1.6 + smoke_t * 0.9, seed + 7)) \
            + 0.012 * math.sin(age * 5.0 + seed)
        x = curl + wind * 0.25 * y * y / 0.1
        pts.append((x, y))
        wid.append(0.004 + 0.030 * u ** 1.3)
        fade_life = 1 - float(smoothstep(life * 0.45, life, smoke_t))
        op.append(0.80 * (1 - u) ** 0.6 * fade_life * float(smoothstep(0.0, 0.08, smoke_t)))
    return pts, wid, op


# ------------------------------------------------------------------------------------------------ display
def aces(x):
    a, b, c_, d, e = 2.51, 0.03, 2.43, 0.59, 0.14
    return np.clip((x * (a * x + b)) / (x * (c_ * x + d) + e), 0, 1)


def to_display(rgb_nits, exposure=0.3):
    """The KF1 tone path without bloom: exposure -> ACES -> sRGB (for numpy previews only)."""
    y = aces(rgb_nits * exposure)
    return np.where(y <= 0.0031308, y * 12.92, 1.055 * np.power(np.clip(y, 0, 1), 1 / 2.4) - 0.055)
