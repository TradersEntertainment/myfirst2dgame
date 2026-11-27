#!/usr/bin/env python3
"""Reference implementation (Python, independent of the C++) of the frozen sun-path, shadow and
beam formulas of DATA_FORMATS §3.4 / §R.4. Prints the hour windows in which the sandbox puzzles
are solved. M1/M2 tests should agree with these numbers.

    python3 native/tools/puzzle_reference.py [path/to/sandbox.json]
"""
import json, math, os, sys

def wrap(v, p):
    r = math.fmod(v, p)
    return r + p if r < 0 else r

def body_dir(path, h):
    day = wrap(path["set"] - path["rise"], 24)
    k = wrap(h - path["rise"], 24)
    if k < day:
        p = k / day
        e = path["peak_elev"] * math.sin(math.pi * p)
        az = path["az_rise"] + (path["az_set"] - path["az_rise"]) * p
    else:
        q = wrap(h - path["set"], 24) / (24 - day)
        e = -path["night_depth"] * math.sin(math.pi * q)
        az = path["az_set"] + (path["az_rise"] - path["az_set"]) * q
    e, az = math.radians(e), math.radians(az)
    return (math.cos(e) * math.sin(az), math.sin(e), math.cos(e) * math.cos(az)), math.degrees(e)

def shadow(tip, L, P, n):
    ln = sum(a * b for a, b in zip(L, n))
    if ln <= 1e-6: return None
    d = sum((tip[i] - P[i]) * n[i] for i in range(3)) / ln
    return tuple(tip[i] - L[i] * d for i in range(3))

def reflect(d, n):
    k = 2 * (d[0] * n[0] + d[1] * n[1])
    return (d[0] - k * n[0], d[1] - k * n[1])

def seg_hit(o, d, a, b):
    ex, ey = b[0] - a[0], b[1] - a[1]
    den = d[0] * ey - d[1] * ex
    if abs(den) < 1e-9: return None
    ax, ay = a[0] - o[0], a[1] - o[1]
    t = (ax * ey - ay * ex) / den
    u = (ax * d[1] - ay * d[0]) / den
    return t if t > 1e-6 and 0 <= u <= 1 else None

def circle_hit(o, d, c, r):
    fx, fy = o[0] - c[0], o[1] - c[1]
    b = fx * d[0] + fy * d[1]
    cc = fx * fx + fy * fy - r * r
    disc = b * b - cc
    if disc < 0: return None
    t = -b - math.sqrt(disc)
    return t if t > 1e-6 else None

def trace(beam, vars_, sun, sun_elev, blocked):
    src = beam["source"]
    if sun_elev <= 0: return None
    dx, dy = -sun[0], -sun[1]
    l = math.hypot(dx, dy); d = (dx / l, dy / l)
    ang = math.degrees(math.atan2(d[1], d[0]))
    lo, hi = src.get("accept", [-180, 180])
    if not (lo <= ang <= hi): return None
    o = tuple(src["pos"])
    segs = []
    for m in beam["mirrors"]:
        a = math.radians(m["angle0"] + m["step"] * (vars_.get(m["var"], 0) % m["steps"]))
        hx, hy = math.cos(a) * m["length"] / 2, math.sin(a) * m["length"] / 2
        segs.append(("m", m["id"], (m["pos"][0] - hx, m["pos"][1] - hy), (m["pos"][0] + hx, m["pos"][1] + hy), (-math.sin(a), math.cos(a))))
    if blocked:
        for b in beam["blockers"]:
            segs.append(("b", "", tuple(b["a"]), tuple(b["b"]), None))
    for bounce in range(beam.get("max_bounces", 8) + 1):
        best = None
        for s in segs:
            t = seg_hit(o, d, s[2], s[3])
            if t is not None and (best is None or t < best[0]): best = (t, s)
        for tg in beam["targets"]:
            t = circle_hit(o, d, tg["pos"], tg["radius"])
            if t is not None and (best is None or t < best[0]): best = (t, ("t", tg["id"]))
        if best is None: return None
        t, s = best
        o = (o[0] + d[0] * t, o[1] + d[1] * t)
        if s[0] == "t": return s[1]
        if s[0] == "b": return None
        d = reflect(d, s[4])
    return None

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "Sunturn", "Content", "Sunturn", "Data", "chapters", "sandbox.json")
    ch = json.load(open(path))
    sunp = ch["sky"]["sun"]
    lo, hi = ch["time"]["arc"]
    puzzles = {p["id"]: p for p in ch["puzzles"]}
    sd = puzzles["sundial"]
    tip = [16, 0.6, 0.8]  # gnomon prop at (16,0,0.8) + offset (0,0.6,0)
    ok_hours, beam_hours = [], []
    h = lo
    while h <= hi + 1e-9:
        L, e = body_dir(sunp, h)
        s = shadow(tip, L, sd["plane"]["point"], sd["plane"]["normal"]) if e > 0 else None
        if s and math.dist(s, sd["target"]) <= sd["tolerance"]: ok_hours.append(h)
        hit = trace(puzzles["relay"], {"m1_step": 3, "m2_step": 2}, L, e, blocked=False)
        if hit == "disc": beam_hours.append(h)
        h += 0.01
    L, e = body_dir(sunp, 6.5)
    print("sun at 06:30: dir=(%.3f, %.3f, %.3f) elev=%.2f" % (L[0], L[1], L[2], e))
    print("shadow at 06:30:", tuple(round(c, 3) for c in shadow(tip, L, sd["plane"]["point"], sd["plane"]["normal"])))
    fmt = lambda hs: "%.2f..%.2f" % (hs[0], hs[-1]) if hs else "NEVER"
    print("sundial on-target hours:", fmt(ok_hours))
    print("beam reaches disc (m1=3, m2=2, shutter open):", fmt(beam_hours))
    print("beam with shutter closed at 06:30:", trace(puzzles["relay"], {"m1_step": 3, "m2_step": 2}, L, e, blocked=True))
    print("beam with wrong mirrors at 06:30:", trace(puzzles["relay"], {"m1_step": 0, "m2_step": 0}, L, e, blocked=False))
    return 0 if ok_hours and beam_hours else 1

if __name__ == "__main__":
    sys.exit(main())
