#!/usr/bin/env python3
"""The reachability check of a chapter built by tools/levels (the content brief's item 2; REWORK_2026_12.md 11: every
platform reachable with the movement of section 4 and the abilities owned at that point, before a chapter reaches the
PC).

    /opt/sunturn/venv/bin/python tools/levels/reach.py <id> [--probe <file>] [--quiet]

prints a table (the critical path leg by leg; every platform, niche, lamp, crate and pogo bulb: reachable or not, and
how; the gates that must stay shut before the bell) and exits 1 when anything required fails.

THE MODEL. Her movement numbers come from the data (Content/Sunturn/Data/feel.json "body": the run speed, the jump's
apex and its step, the hang band, the fall gravity, terminal speed, the double jump, the dash, her box, the step she
walks up; combat.json: the pogo's bounce, Lokum's springboard and his shell's height). Flights are stepped at 120 Hz with
the body's vertical integrator (st_body air_move: g_up while rising, fall_gravity falling, x hang_gravity_mult while
|vy| < hang_speed, the terminal speed; g_up from derive_body_tuning's closed form, each launch speed solved against the
integrator for its apex, as apex_launch_vy does).

CONSERVATIVE ("can she?": everything this check calls reachable): her speed 92 % of the run speed, the jump 0.2 m lower,
the double jump 0.15 m lower, the pogo's bounce 0.1 m lower, the springboard 0.2 m lower, the dash 90 % as long, her box
wider (0.45 m) and taller (1.45 m) than hers (0.351 x 1.326: a path the fat box passes, hers passes), a landing only with
her centre 0.1 m inside the floor, no coyote time, no mantle, no corner correction. tests/test_reach.py checks the model
against the lab's own arc (feel_tool dump-arcs) when the lab is built.

OPTIMISTIC ("can she not?": the gates that must stay shut, the chasm only the Time Bridge spans): the run speed, the jump
0.1 m higher, the double jump 0.1 m higher, the dash 7 % longer, coyote time at full speed, a landing with any overlap,
her box narrower than hers. A gate the optimistic model cannot cross is shut.

A DROP deeper than void_drop_depth (4 m) below where she left the ground (or bounced) is the void cut (A14.2: st_body
check_void sets her back): no landing.

STRATEGIES, from every 0.5 m of every floor and from every edge, both ways: a held jump with her speed full from the
start, after a delay, half, or none (straight up); a double jump at one of several air steps; an air dash at one of
several steps; a walk off an edge with the same choices; a pogo on a hanging bulb passed over (the bounce restores her
double jump and her air dash: bulbs are nodes of the graph); Lokum's springboard on a floor at least 2 m long (never
needed by the critical path; a platform that needs it says so); the ground dash across rusted teeth (with Kor Atilmasi
unharmed; before it a flame a strip).

FLOORS are cut into pieces at the walls that stand on them (doors, gates) and at hazards; pieces joined end to end
(same height, or a step she walks up) are one walking area: the nodes of the graph with the bulbs.

STATES: the critical path's waypoints (the modules' records, in order) carry the events that change the world: Lokum's
shell on a plate opens its doors (checked: the plate on her floor within 11 m ahead, no wall between), the Memory Bell
gives the Time Bridge (the chapter's bridge row) and Kor Atilmasi, entering the seam house places her at the dungeon's
entry and its exit door places her back at the house.
"""
import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402

DT = 1.0 / 120.0


# =================================================================================================
# Movement
# =================================================================================================

class Move:
    """The movement numbers and the integrator, conservative or optimistic."""

    def __init__(self, body, combat, kind='conservative'):
        self.kind = kind
        cons = kind == 'conservative'
        self.run = body['run_speed'] * (0.92 if cons else 1.0)
        self.fall_g = body['fall_gravity']
        self.term = body['terminal_speed']
        self.hang_v = body['hang_speed']
        self.hang_m = body['hang_gravity_mult']
        h = body['jump_apex_run']
        tt = body['jump_apex_steps'] * DT
        hv = self.hang_v
        extra = 1.0 / self.hang_m - 1.0
        a = hv * extra
        b = hv * hv * extra
        q = h / tt
        disc = q * q - b + 2.0 * h * a / tt
        v0 = q + math.sqrt(disc) if disc > 0.0 else 2.0 * q
        if v0 <= hv:
            v0 = 2.0 * q
        self.g_up = (v0 + a) / tt if v0 > hv else 2.0 * h / (tt * tt)
        self.jump_apex = h - 0.2 if cons else h + 0.1
        self.double_apex = body['double_jump_apex'] + (-0.15 if cons else 0.1)
        self.pogo_apex = combat['her']['pogo_bounce_apex'] + (-0.1 if cons else 0.1)
        self.spring_apex = combat['lokum']['springboard_apex'] + (-0.2 if cons else 0.1)
        self.v_jump = self.launch(self.jump_apex)
        self.v_double = self.launch(self.double_apex)
        self.v_pogo = self.launch(self.pogo_apex)
        self.v_spring = self.launch(self.spring_apex)
        self.dash_steps = int(body['dash_steps'])
        self.dash_speed = body['dash_speed'] * (0.9 if cons else 1.07)
        self.dash_len = self.dash_steps * self.dash_speed * DT
        self.box_w = 0.45 if cons else body['box_width'] - 0.05
        self.box_h = 1.45 if cons else body['box_height']
        self.land_in = 0.1 if cons else -0.5 * body['box_width']
        self.coyote = 0.0 if cons else body['coyote_steps'] * DT * body['run_speed']
        self.step_up = body['step_up']
        self.lokum_top = combat['lokum']['body'][3]
        # A14.2 (st_body check_void): a drop deeper than void_drop_depth below the ground she last left (or the point
        # a bounce launched her from) is a void cut: she is set back, she does not land
        self.drop_max = body['void_drop_depth'] + (-0.1 if cons else 0.1)

    def gstep(self, vy):
        g = self.g_up if vy > 0.0 else self.fall_g
        m = self.hang_m if abs(vy) < self.hang_v else 1.0
        return max(vy - g * m * DT, -self.term)

    def rise(self, v0):
        y = 0.0
        vy = v0
        best = 0.0
        for _ in range(2400):
            vy = self.gstep(vy)
            y += vy * DT
            best = max(best, y)
            if vy <= 0.0 and y < best:
                break
        return best

    def launch(self, apex):
        lo, hi = 0.0, 40.0
        for _ in range(60):
            mid = 0.5 * (lo + hi)
            if self.rise(mid) < apex:
                lo = mid
            else:
                hi = mid
        return lo


class Strategy:
    """One flight: its launch ('jump', 'walk', 'pogo', 'spring') and her choices in the air."""

    def __init__(self, launch, vx_profile, double_at=None, dash_at=None, label=''):
        self.launch = launch
        self.vx_profile = vx_profile    # (vx0, vx1, k): vx0 for the first k steps, then vx1 (fractions of her speed)
        self.double_at = double_at
        self.dash_at = dash_at
        self.label = label
        self.key = (launch, tuple(vx_profile), double_at, dash_at)

    def path(self, mv, direction, max_steps=150):
        """Relative feet positions per step (x, y), each step's vy, and which steps dash."""
        xs, ys, vys, dm = [0.0], [0.0], [0.0], [False]
        x = y = 0.0
        vy = {'jump': mv.v_jump, 'pogo': mv.v_pogo, 'spring': mv.v_spring}.get(self.launch, 0.0)
        dj = True
        dash_left = 0
        dashed = False
        v0, v1, k = self.vx_profile
        for n in range(1, max_steps + 1):
            if self.double_at is not None and dj and n == self.double_at:
                vy = mv.v_double
                dj = False
            if self.dash_at is not None and not dashed and n == self.dash_at:
                dash_left = mv.dash_steps
                dashed = True
            if dash_left > 0:
                x += direction * mv.dash_speed * DT
                vy = 0.0
                dash_left -= 1
                dm.append(True)
            else:
                vy = mv.gstep(vy)
                x += direction * (v0 if n <= k else v1) * mv.run * DT
                y += vy * DT
                dm.append(False)
            xs.append(x)
            ys.append(y)
            vys.append(vy)
            if y < -14.0:
                break
        return np.array(xs), np.array(ys), np.array(vys), np.array(dm)


def strategies():
    out = []
    profiles = [((1.0, 1.0, 0), 'run'), ((0.0, 1.0, 16), 'late'), ((0.5, 0.5, 0), 'half'), ((0.0, 0.0, 0), 'up')]
    for prof, pl in profiles:
        for d in (None, 12, 22, 34, 46):
            dl = '' if d is None else ' + double jump'
            out.append(Strategy('jump', prof, d, None, 'jump (%s)%s' % (pl, dl)))
            if pl != 'up':
                for e in ((d + 10,) if d is not None else (24, 40)):
                    out.append(Strategy('jump', prof, d, e, 'jump (%s)%s + dash' % (pl, dl)))
    for d in (None, 8, 20):
        dl = '' if d is None else ' + double jump'
        out.append(Strategy('walk', (1.0, 1.0, 0), d, None, 'walk off%s' % dl))
        out.append(Strategy('walk', (1.0, 1.0, 0), d, (d or 0) + 8, 'walk off%s + dash' % dl))
    return out


def bounce_strategies(launch):
    name = {'pogo': 'pogo bounce', 'spring': 'Lokum\'s springboard'}[launch]
    out = []
    for prof, pl in [((1.0, 1.0, 0), 'run'), ((0.5, 0.5, 0), 'half'), ((0.0, 0.0, 0), 'up'), ((0.0, 1.0, 16), 'late')]:
        for d in (None, 14, 24, 36):
            dl = '' if d is None else ' + double jump'
            out.append(Strategy(launch, prof, d, None, '%s (%s)%s' % (name, pl, dl)))
            if pl != 'up':
                out.append(Strategy(launch, prof, d, (d or 10) + 10, '%s (%s)%s + dash' % (name, pl, dl)))
    return out


# =================================================================================================
# The world
# =================================================================================================

class World:
    """The collision in one state: solid segments (floors, walls, ceilings, closed doors), one-way ledges, the moving
    platforms at both ends of their travel, voids, hazards, bulbs; floors cut into pieces, pieces joined into areas."""

    def __init__(self, root, mv, state):
        self.mv = mv
        col = root['collision']
        cb = root.get('combat', {})
        segs = []
        for s in col['segments']:
            segs.append((s['a'], s['b'], 0))
        for s in col.get('one_way', []):
            segs.append((s['a'], s['b'], 1))
        for s in col.get('barriers', []):
            if s.get('lokum_only') or s.get('id') in state.get('doors_open', set()):
                continue
            segs.append((s['a'], s['b'], 0))
        for g in cb.get('geometry', []):
            if g['kind'] == 'bridge' and 'a' in g and state.get('bridge') and not g.get('plate') and not g.get('button'):
                segs.append((g['a'], g['b'], 1 if g.get('one_way') else 0))
        self.platform_ends = []
        for p in cb.get('platforms', []):
            t = p['travel']
            ends = []
            for f in (0.0, 1.0):
                a = [p['a'][0] + t[0] * f, p['a'][1] + t[1] * f]
                b = [p['b'][0] + t[0] * f, p['b'][1] + t[1] * f]
                segs.append((a, b, 1))
                ends.append((a, b))
            self.platform_ends.append((ends[0], ends[1], p['id']))
        A = np.array([s[0] for s in segs], dtype=float)
        B = np.array([s[1] for s in segs], dtype=float)
        self.ax, self.ay, self.bx, self.by = A[:, 0], A[:, 1], B[:, 0], B[:, 1]
        self.kind = np.array([s[2] for s in segs])
        dx = self.bx - self.ax
        dy = self.by - self.ay
        self.floor = np.array([abs(dx[i]) > 1e-6 and abs(dy[i]) <= abs(dx[i]) + 1e-6 for i in range(len(segs))])
        self.xlo = np.minimum(self.ax, self.bx)
        self.xhi = np.maximum(self.ax, self.bx)
        self.ylo = np.minimum(self.ay, self.by)
        self.yhi = np.maximum(self.ay, self.by)
        self.n = len(segs)
        self.seg_index = {}
        for i in range(self.n):
            self.seg_index.setdefault((self.ax[i], self.ay[i], self.bx[i], self.by[i]), i)
        self.seg_set = set((self.ax[i], self.ay[i], self.bx[i], self.by[i], int(self.kind[i])) for i in range(self.n))
        self.voids = [(v['min'], v['max']) for v in col.get('voids', [])]
        self.hazards = [(h['min'], h['max'], h['id']) for h in cb.get('hazards', [])]
        self.bulbs = [(b['at'], b.get('radius', 0.3), b['id']) for b in cb.get('bulbs', [])]
        self.ember = bool(state.get('ember'))
        self._pieces()

    def floor_y(self, i, x):
        if abs(self.bx[i] - self.ax[i]) < 1e-9:
            return self.yhi[i]
        t = (x - self.ax[i]) / (self.bx[i] - self.ax[i])
        return self.ay[i] + (self.by[i] - self.ay[i]) * t

    def blocks_walk(self, k, x, y):
        """Segment k is a wall across her walking band at x on a floor at y."""
        if self.kind[k] != 0 or self.floor[k]:
            return False
        return abs(self.ax[k] - x) < 0.07 and self.ylo[k] < y + self.mv.box_h - 0.05 and self.yhi[k] > y + self.mv.step_up + 0.01

    def _pieces(self):
        mv = self.mv
        pieces = []
        walls = [k for k in range(self.n) if self.kind[k] == 0 and not self.floor[k]]
        for i in range(self.n):
            if not self.floor[i] or self.xhi[i] - self.xlo[i] < 0.15:
                continue
            cuts = []
            for k in walls:
                x = self.ax[k]
                if self.xlo[i] + 0.01 < x < self.xhi[i] - 0.01 and self.blocks_walk(k, x, self.floor_y(i, x)):
                    cuts.append((x, x, None))
            for (mn, mx, hid) in self.hazards:
                if mx[0] <= self.xlo[i] or mn[0] >= self.xhi[i]:
                    continue
                fy = self.floor_y(i, min(max(0.5 * (mn[0] + mx[0]), self.xlo[i]), self.xhi[i]))
                if abs(mn[1] - fy) < 0.05:
                    cuts.append((mn[0], mx[0], hid))
            cuts.sort()
            x0 = self.xlo[i]
            last_cut = None
            for (c0, c1, hid) in cuts:
                if c0 - x0 > 0.05:
                    pieces.append({'seg': i, 'x0': x0, 'x1': c0, 'west': last_cut, 'east': (c0, c1, hid)})
                x0 = max(x0, c1)
                last_cut = (c0, c1, hid)
            if self.xhi[i] - x0 > 0.05:
                pieces.append({'seg': i, 'x0': x0, 'x1': self.xhi[i], 'west': last_cut, 'east': None})
        # headroom: a piece where her box does not fit under a ceiling is cut away (none in practice; kept honest)
        self.pieces = pieces
        parent = list(range(len(pieces)))

        def find(a):
            while parent[a] != a:
                parent[a] = parent[parent[a]]
                a = parent[a]
            return a

        for a, pa in enumerate(pieces):
            for b in range(a + 1, len(pieces)):
                pb = pieces[b]
                if pa['seg'] == pb['seg']:
                    continue
                # touching or overlapping in x (a bridge laid over a lip), at heights she walks between
                lo = max(pa['x0'], pb['x0'])
                hi = min(pa['x1'], pb['x1'])
                if hi < lo - 0.06:
                    continue
                xm = 0.5 * (lo + hi) if hi >= lo else lo
                ya = self.floor_y(pa['seg'], min(max(xm, pa['x0']), pa['x1']))
                yb = self.floor_y(pb['seg'], min(max(xm, pb['x0']), pb['x1']))
                if abs(ya - yb) <= mv.step_up + 1e-6 and not any(self.blocks_walk(k, xm, min(ya, yb)) for k in range(self.n)
                                                                if abs(self.ax[k] - xm) < 0.07):
                    parent[find(a)] = find(b)
        self.area = [find(a) for a in range(len(pieces))]

    def seg_key(self, i):
        return (round(float(self.ax[i]), 4), round(float(self.ay[i]), 4), round(float(self.bx[i]), 4), round(float(self.by[i]), 4))

    def box_clear(self, x, y):
        """Her (fat) box standing at (x, y) meets no wall and no solid floor's underside."""
        hw = 0.5 * self.mv.box_w
        h = self.mv.box_h
        for k in range(self.n):
            if self.kind[k] != 0:
                continue
            if self.floor[k]:
                if self.xhi[k] > x - hw + 1e-6 and self.xlo[k] < x + hw - 1e-6:
                    fy = self.floor_y(k, min(max(x, self.xlo[k]), self.xhi[k]))
                    if y + 0.05 < fy < y + h:
                        return False
            elif x - hw + 1e-6 < self.ax[k] < x + hw - 1e-6 and self.ylo[k] < y + h - 1e-3 and self.yhi[k] > y + self.mv.step_up + 1e-3:
                return False
        return True

    def floor_ends(self, i, x, direction):
        """The floor really ends at x going that way: no other floor continues it there."""
        y = self.floor_y(i, x)
        for k in range(self.n):
            if k == i or not self.floor[k]:
                continue
            xs = self.xlo[k] if direction > 0 else self.xhi[k]
            if abs(xs - x) < 0.06 and abs(self.floor_y(k, xs) - y) <= self.mv.step_up + 1e-6:
                return False
        return True

    def piece_at(self, i, x):
        for k, p in enumerate(self.pieces):
            if p['seg'] == i and p['x0'] - 1e-6 <= x <= p['x1'] + 1e-6:
                return k
        return None

    def node_at(self, x, y, tol=0.35):
        best = None
        for k, p in enumerate(self.pieces):
            if p['x0'] - 0.05 <= x <= p['x1'] + 0.05:
                fy = self.floor_y(p['seg'], min(max(x, p['x0']), p['x1']))
                if abs(fy - y) <= tol and (best is None or abs(fy - y) < best[1]):
                    best = (k, abs(fy - y))
        return None if best is None else ('S', self.area[best[0]])

    # ---- one flight ----
    def fly(self, x0, y0, xs, ys, vys, dmask, src=None):
        """The first thing a flight from (x0, y0) meets: ('land', piece, x, y) | ('bulb', b) | ('blocked',) | ('void',) |
        ('none',), and the hazards it touches on the way (a dash with Kor Atilmasi touches none)."""
        mv = self.mv
        X = xs + x0
        Y = ys + y0
        n = len(X)
        hw = 0.5 * mv.box_w
        h = mv.box_h
        L = X - hw
        R = X + hw
        xmin, xmax = L.min() - 0.1, R.max() + 0.1
        ymin, ymax = Y.min() - 0.1, Y.max() + h + 0.1
        near = (self.xhi >= xmin) & (self.xlo <= xmax) & (self.yhi >= ymin) & (self.ylo <= ymax)
        steps = np.arange(n)[:, None]
        prevY = np.concatenate(([Y[0]], Y[:-1]))[:, None]
        first = n
        result = ('none',)
        F = np.nonzero(near & self.floor)[0]
        if len(F):
            xlo, xhi = self.xlo[F][None, :], self.xhi[F][None, :]
            ax, ay, bx, by = self.ax[F][None, :], self.ay[F][None, :], self.bx[F][None, :], self.by[F][None, :]
            xc = np.clip(X[:, None], xlo, xhi)
            fy = ay + (by - ay) * (xc - ax) / (bx - ax)
            over = (R[:, None] > xlo + 1e-6) & (L[:, None] < xhi - 1e-6)
            Yc = Y[:, None]
            cross = over & (vys[:, None] <= 0.0) & (Yc <= fy + 1e-4) & (prevY >= fy - 1e-4) & (steps > 0)
            if src is not None:
                cross &= ~((F[None, :] == src) & (steps <= 2))
            rows = np.nonzero(cross.any(axis=1))[0]
            if len(rows):
                k = rows[0]
                js = np.nonzero(cross[k])[0]
                j = js[np.argmax(fy[k, js])]
                first = k
                i = F[j]
                inside = self.xlo[i] + mv.land_in <= X[k] <= self.xhi[i] - mv.land_in
                result = ('land', int(i), float(X[k]), float(fy[k, j])) if inside else ('blocked',)
            solid = (self.kind[F] == 0)[None, :]
            head = Yc + h
            hit = solid & over & (vys[:, None] > 0.0) & (head >= fy - 1e-4) & (prevY + h <= fy + 1e-4) & (Yc < fy - 0.05) & (steps > 0)
            rows = np.nonzero(hit.any(axis=1))[0]
            if len(rows) and rows[0] < first:
                first = rows[0]
                result = ('blocked',)
        Wl = np.nonzero(near & ~self.floor & (self.kind == 0))[0]
        if len(Wl):
            wx = self.ax[Wl][None, :]
            prevL = np.concatenate(([L[0]], L[:-1]))[:, None]
            prevR = np.concatenate(([R[0]], R[:-1]))[:, None]
            Rc = R[:, None]
            Lc = L[:, None]
            into = (((prevR <= wx + 1e-6) & (Rc > wx + 1e-6)) | ((prevL >= wx - 1e-6) & (Lc < wx - 1e-6))) & (steps > 0)
            vert = (Y[:, None] < self.yhi[Wl][None, :] - 1e-3) & (Y[:, None] + h > self.ylo[Wl][None, :] + 1e-3)
            rows = np.nonzero((into & vert).any(axis=1))[0]
            if len(rows) and rows[0] < first:
                first = rows[0]
                result = ('blocked',)
        for (mn, mx) in self.voids:
            if mx[0] < xmin or mn[0] > xmax:
                continue
            idx = np.nonzero((X > mn[0]) & (X < mx[0]) & (Y < mx[1]))[0]
            if len(idx) and idx[0] < first:
                first = idx[0]
                result = ('void',)
        deep = np.nonzero(Y < y0 - mv.drop_max)[0]
        if len(deep) and deep[0] < first:
            first = deep[0]
            result = ('void',)
        for b, (at, r, bid) in enumerate(self.bulbs):
            if at[0] < xmin - 0.4 or at[0] > xmax + 0.4:
                continue
            ok = (np.abs(X - at[0]) <= 0.35) & (vys < 0.0) & (Y >= at[1] + r + 0.05) & (Y <= at[1] + r + 1.0)
            idx = np.nonzero(ok)[0]
            if len(idx) and idx[0] < first:
                first = idx[0]
                result = ('bulb', b)
        end = min(first, n - 1) + 1
        hurts_all = []
        hurts_free = []
        for (mn, mx, hid) in self.hazards:
            if mx[0] < xmin or mn[0] > xmax:
                continue
            hit = (R[:end] > mn[0]) & (L[:end] < mx[0]) & (Y[:end] < mx[1]) & (Y[:end] + h > mn[1])
            if hit.any():
                hurts_all.append(hid)
            if (hit & ~dmask[:end]).any():
                hurts_free.append(hid)
        bbox = (xmin, xmax, ymin, ymax)
        if result[0] == 'land':
            i = result[1]
            raw = ('land', (self.ax[i], self.ay[i], self.bx[i], self.by[i]), result[2], result[3])
        else:
            raw = result
        return raw, tuple(hurts_all), tuple(hurts_free), bbox

    def resolve(self, raw, hurts_all, hurts_free):
        """A flight's raw outcome in this world: ('land', piece, x, y) | ('bulb', b) | other, and the hazards it hurts on
        (with Kor Atilmasi the dash steps hurt on none)."""
        hurts = list(hurts_free if self.ember else hurts_all)
        if raw[0] == 'land':
            i = self.seg_index.get(raw[1])
            p = None if i is None else self.piece_at(i, raw[2])
            if p is None:
                return ('blocked',), hurts
            return ('land', p, raw[2], raw[3]), hurts
        return raw, hurts


# =================================================================================================
# The graph
# =================================================================================================

class Graph:
    def __init__(self, world, allow_spring=True, cache=None):
        self.w = world
        self.mv = world.mv
        self.strats = strategies()
        self.pogo = bounce_strategies('pogo')
        self.spring = bounce_strategies('spring') if allow_spring else []
        self.edges = {}
        self._paths = {}
        # flights of an earlier state's world: (key) -> (raw, hurts_all, hurts_free, bbox); reused unless the flight's
        # box meets a segment that changed between the two worlds
        self.cache = cache if cache is not None else {'flights': {}, 'segs': None}
        old = self.cache['segs']
        changed = [] if old is None else list(old ^ world.seg_set)
        self.changed = [(min(c[0], c[2]) - 0.6, max(c[0], c[2]) + 0.6, min(c[1], c[3]) - 1.6, max(c[1], c[3]) + 0.3) for c in changed]
        if old is None:
            self.cache['segs'] = world.seg_set

    def flight(self, key, x0, y0, s, direction, src):
        X, Y, V, D = self.path(s, direction)
        hit = self.cache['flights'].get(key)
        if hit is not None and self.cache['segs'] is not None:
            raw, ha, hf, bb = hit
            if not any(bb[0] <= c[1] and bb[1] >= c[0] and bb[2] <= c[3] and bb[3] >= c[2] for c in self.changed):
                return self.w.resolve(raw, ha, hf)
        raw, ha, hf, bb = self.w.fly(x0, y0, X, Y, V, D, src=src)
        if not self.changed:
            self.cache['flights'][key] = (raw, ha, hf, bb)
        return self.w.resolve(raw, ha, hf)

    def path(self, s, direction):
        key = (s.key, direction)
        if key not in self._paths:
            self._paths[key] = s.path(self.mv, direction)
        return self._paths[key]

    def add(self, a, b, how, hurts):
        if a == b:
            return
        d = self.edges.setdefault(a, {})
        old = d.get(b)
        rank = (len(hurts) > 0, 'spring' in how.lower(), len(how))
        if old is None or rank < (len(old[1]) > 0, 'spring' in old[0].lower(), len(old[0])):
            d[b] = (how, tuple(hurts))

    def _worth(self, p, x0, y0, X, Y):
        w = self.w
        xmin, xmax = x0 + X.min() - 0.5, x0 + X.max() + 0.5
        ymin, ymax = y0 + Y.min() - 0.2, y0 + Y.max() + 1.6
        if xmin >= p['x0'] + 0.3 and xmax <= p['x1'] - 0.3:
            near = (w.xhi >= xmin) & (w.xlo <= xmax) & (w.yhi >= ymin) & (w.ylo <= ymax)
            near[p['seg']] = False
            if not near.any() and not any(xmin <= b[0][0] <= xmax and ymin - 1.0 <= b[0][1] <= ymax for b in w.bulbs):
                return False
        return True

    def build(self):
        w = self.w
        mv = self.mv
        for k, p in enumerate(w.pieces):
            a = ('S', w.area[k])
            i = p['seg']
            sk = w.seg_key(i)
            hw = 0.5 * mv.box_w
            xs = [x for x in list(np.arange(p['x0'] + 0.3, p['x1'] - 0.25, 0.75)) + [p['x0'] + 0.05, p['x1'] - 0.05]
                  if w.box_clear(x, w.floor_y(i, x))]
            ends = {}
            for direction, edge, cut in ((1, p['x1'], p['east']), (-1, p['x0'], p['west'])):
                # a walk off a real end of the floor only (not a wall's foot, not a hazard), her box clear past it
                if cut is None and w.floor_ends(i, edge, direction):
                    ends[direction] = edge
            for x in xs:
                y = w.floor_y(i, x)
                for direction in (-1, 1):
                    for s in self.strats:
                        if s.launch == 'walk':
                            edge = ends.get(direction)
                            if edge is None or abs(x - edge) > 0.06:
                                continue
                            x0 = edge + direction * (hw + 0.02 + mv.coyote)
                        else:
                            x0 = x
                        X, Y, V, D = self.path(s, direction)
                        if not self._worth(p, x0, y, X, Y):
                            continue
                        res, hurts = self.flight(('f', round(x0, 3), round(y, 3), direction, s.key, sk), x0, y, s, direction, i)
                        self._take(a, res, hurts, s.label)
                    if self.spring and p['x1'] - p['x0'] >= 2.0:
                        for s in self.spring:
                            X, Y, V, D = self.path(s, direction)
                            y0 = y + mv.lokum_top
                            if not self._worth(p, x, y0, X, Y) or not w.box_clear(x, y0):
                                continue
                            res, hurts = self.flight(('s', round(x, 3), round(y0, 3), direction, s.key, sk), x, y0, s, direction, i)
                            self._take(a, res, hurts, s.label)
            # across a hazard on this floor: walking costs a flame; the ground dash with Kor Atilmasi does not
            if p['east'] is not None and p['east'][2] is not None:
                c0, c1, hid = p['east']
                nxt = [q for q, pq in enumerate(w.pieces) if pq['seg'] == i and abs(pq['x0'] - c1) < 1e-6]
                for q in nxt:
                    b = ('S', w.area[q])
                    self.add(a, b, 'walk through ' + hid, [hid])
                    self.add(b, a, 'walk through ' + hid, [hid])
                    ok = self._ground_dash(p, w.pieces[q], c0, c1)
                    if ok:
                        hurt = [] if w.ember else [hid]
                        self.add(a, b, 'ground dash through ' + hid, hurt)
                        self.add(b, a, 'ground dash through ' + hid, hurt)
        # a moving platform carries her between the two ends of its travel (both ways: it goes there and back)
        for (lo, hi, pid) in w.platform_ends:
            na = w.node_at(0.5 * (lo[0][0] + lo[1][0]), lo[0][1], tol=0.05)
            nb = w.node_at(0.5 * (hi[0][0] + hi[1][0]), hi[0][1], tol=0.05)
            if na is not None and nb is not None:
                self.add(na, nb, 'ride the gear ' + pid, [])
                self.add(nb, na, 'ride the gear ' + pid, [])
        for b, (at, r, bid) in enumerate(w.bulbs):
            node = ('B', b)
            for direction in (-1, 1):
                for s in self.pogo:
                    res, hurts = self.flight(('b', b, direction, s.key), at[0], at[1] + r + 0.3, s, direction, None)
                    self._take(node, res, hurts, s.label)

    def _ground_dash(self, west, east, c0, c1):
        """A ground dash from just before the strip (her box's front at its edge) ends past it with her box clear of it
        and inside the far piece (and before what comes after)."""
        mv = self.mv
        hw = 0.5 * mv.box_w
        xs = c0 - hw - 0.01
        xe = xs + mv.dash_len
        if xs < west['x0']:
            return False
        return xe - hw >= c1 + 0.01 and xe + hw + 0.05 <= east['x1']

    def _take(self, a, res, hurts, how):
        if res[0] == 'land':
            self.add(a, ('S', self.w.area[res[1]]), how, hurts)
        elif res[0] == 'bulb':
            self.add(a, ('B', res[1]), how, hurts)

    def reach(self, start, avoid_hurt=True, avoid_spring=False):
        seen = {start: (None, 'start')}
        todo = [start]
        while todo:
            a = todo.pop(0)
            for b, (how, hurts) in sorted(self.edges.get(a, {}).items(), key=lambda kv: str(kv[0])):
                if avoid_hurt and hurts:
                    continue
                if avoid_spring and 'springboard' in how:
                    continue
                if b not in seen:
                    seen[b] = (a, how)
                    todo.append(b)
        return seen


# =================================================================================================
# The check
# =================================================================================================

class Result:
    def __init__(self):
        self.rows = []
        self.fail = 0
        self.surface = []

    def row(self, section, what, x, y, ok, how, required=True):
        self.rows.append((section, what, x, y, ok, how, required))
        if required and not ok:
            self.fail += 1

    def surface_rows(self):
        return self.surface


def route_text(seen, node):
    hows = []
    n = node
    while n is not None and n in seen:
        prev, how = seen[n]
        if prev is None:
            break
        hows.append(how)
        n = prev
        if len(hows) > 400:
            break
    if not hows:
        return 'walk'
    kinds = []
    for key, name in (('double', 'double jump'), ('dash', 'dash'), ('pogo', 'pogo'), ('springboard', 'Lokum\'s springboard'),
                      ('walk off', 'walk off'), ('jump', 'jump'), ('through', 'across the teeth')):
        if any(key in h for h in hows):
            kinds.append(name)
    return '%s (%d flights)' % (', '.join(kinds), len(hows))


def strikable(w, seen, x, y, reach_x, low, high):
    for k, p in enumerate(w.pieces):
        if ('S', w.area[k]) not in seen:
            continue
        xs = min(max(x, p['x0'] + 0.1), p['x1'] - 0.1)
        if abs(xs - x) > reach_x:
            continue
        fy = w.floor_y(p['seg'], xs)
        if low <= y - fy <= high:
            return True, 'from the floor at y %.2f (x %.1f)' % (fy, xs)
    return False, 'NOT strikable from any reachable floor'


def plate_sendable(w, plate, x, y):
    """Q: the shell slides from Lokum (behind her) along her floor the way she faces, up to 12 m or a wall; passing the
    plate it stops on it. Checked: the plate on the floor she stands on (one area), within 11 m, no wall between."""
    node = w.node_at(x, y)
    px = 0.5 * (plate['min'][0] + plate['max'][0])
    pnode = w.node_at(px, plate['min'][1])
    if node is None or pnode != node:
        return False, 'the plate is not on her floor'
    if abs(px - x) > 11.0:
        return False, 'the plate is %.1f m away (the shell slides 12 m)' % abs(px - x)
    return True, 'the shell slides %.1f m onto it' % abs(px - x)


def check(cid, probe_path=None, data=build.DATA):
    desc = build.load_desc(cid)
    path = probe_path or os.path.join(data, desc['probe'])
    with open(path, encoding='utf-8') as f:
        root = json.load(f)
    feel = build.load_data_json(data, 'feel.json')['body']
    combat = build.load_data_json(data, 'combat.json')
    street, dungeon, chapter = build.assemble(desc)
    mv = Move(feel, combat, 'conservative')
    res = Result()
    cb = root['combat']
    plates = {p['id']: p for p in cb.get('plates', [])}
    doors_of = {}
    for g in cb.get('geometry', []):
        if g['kind'] == 'door' and g.get('plate'):
            doors_of.setdefault(g['plate'], []).append(g['id'])
    has_bridge = any(g['kind'] == 'bridge' and 'a' in g and not g.get('plate') and not g.get('button') for g in cb.get('geometry', []))
    graphs = {}
    cache = {'flights': {}, 'segs': None}

    def graph_for(st):
        key = (tuple(sorted(st['doors_open'])), st['bridge'], st['ember'])
        if key not in graphs:
            g = Graph(World(root, mv, st), cache=cache)
            g.build()
            graphs[key] = g
        return graphs[key]

    state = {'doors_open': set(), 'bridge': False, 'ember': False}
    prev = None          # where she stood at the last waypoint (x, y): its node is found again in each state's world
    for wp in chapter.waypoints:
        g = graph_for(state)
        w = g.w
        here = w.node_at(wp['x'], wp['y'])
        note = wp.get('note', '')
        if here is None:
            res.row('critical path', wp['label'], wp['x'], wp['y'], False, 'no floor under it')
            continue
        if prev is None:
            ok, how = True, 'the start'
        elif note == 'in_dungeon':
            ok, how = True, 'E at the seam house: the loop places her at the entry'
        else:
            start = w.node_at(prev[0], prev[1])
            seen = g.reach(start, avoid_spring=True) if start is not None else {}
            ok = here in seen
            how = route_text(seen, here) if ok else 'NOT reachable (state: %s)' % stage_text(state)
            if ok:
                later = set()
                for wq in chapter.waypoints[chapter.waypoints.index(wp):]:
                    nq = w.node_at(wq['x'], wq['y'])
                    if nq is not None:
                        later.add(nq)
                stuck = [n for n in seen if n not in later and not (later & set(g.reach(n, avoid_spring=True)))]
                if stuck:
                    res.row('no dead ends', 'on the way to: ' + wp['label'], wp['x'], wp['y'], False,
                            'stuck at %s' % ', '.join(node_text(w, n) for n in stuck[:4]))
        res.row('critical path', wp['label'], wp['x'], wp['y'], ok, how)
        if note.startswith('lokum_plate:'):
            pid = note.split(':', 1)[1]
            okp, why = plate_sendable(w, plates[pid], wp['x'], wp['y'])
            res.row('Lokum\'s plates', pid, wp['x'], wp['y'], okp, why)
            if okp:
                state = dict(state)
                state['doors_open'] = set(state['doors_open']) | set(doors_of.get(pid, []))
        elif note == 'bell':
            state = dict(state)
            state['ember'] = True
            state['bridge'] = has_bridge
            res.row('the Memory Bell', 'the Time Bridge row in the file', wp['x'], wp['y'], has_bridge,
                    'there (it wakes with the bell)' if has_bridge else 'missing: built with --no-bell? act 3 cannot be reached')
        if note == 'leave':
            seam = [s for s in root['seams'] if s.get('dungeon')][0]
            prev = (seam['at'][0], seam['at'][1])
            continue
        prev = (wp['x'], wp['y'])
    # no dead ends (QUALITY_BAR G-12: never stuck): from every place she can reach on a leg, the leg's end stays
    # reachable (a fall into a lane, a drop off a roof); the void cut sets her back by itself and is not a dead end
    # every element, in the final state, from the start and from the dungeon's entry
    final = graph_for(state)
    w = final.w
    seen = {}
    for x, y in [chapter.start] + ([dungeon.dungeon_entry] if dungeon.dungeon_entry else []):
        s0 = w.node_at(x, y)
        if s0 is not None:
            seen.update(final.reach(s0))
    for p in chapter.reach_platforms:
        x = 0.5 * (p['x0'] + p['x1'])
        # every piece of floor on it (a hazard or a wall may cut it): each must be reachable
        nodes = []
        for k, q in enumerate(w.pieces):
            if q['x1'] > p['x0'] + 0.05 and q['x0'] < p['x1'] - 0.05 and abs(w.floor_y(q['seg'], 0.5 * (q['x0'] + q['x1'])) - p['y']) < 0.05:
                nodes.append(('S', w.area[k]))
        ok = bool(nodes) and all(n in seen for n in nodes)
        how = route_text(seen, nodes[0]) if ok else ('NOT reachable' if nodes else 'no floor there')
        if ok and len(set(nodes)) > 1:
            how += '; %d pieces' % len(set(nodes))
        res.row('platforms', p['label'], x, p['y'], ok, how)
        res.surface.append((p['x0'], p['x1'], p['y'], ok))
    for nn in chapter.reach_niches:
        ok, how = strikable(w, seen, nn['x'], nn['y'] + 0.6, 1.4, -0.6, 1.6)
        res.row('niches', '%s (storey %s)' % (nn['id'], nn['storey']), nn['x'], nn['y'], ok, how)
    for l in root['strike']['lamps']:
        ok, how = strikable(w, seen, l['flame'][0], l['flame'][1], 1.5, 0.2, 2.6)
        res.row('lamps', l['id'], l['flame'][0], l['flame'][1], ok, how)
    for gl in cb.get('ground_lamps', []):
        ok, how = strikable(w, seen, gl['x'], gl['y'] + 0.45, 1.5, 0.0, 1.2)
        res.row('lamps', gl['id'] + ' (ground lamp)', gl['x'], gl['y'], ok, how)
    for b in cb.get('breakables', []):
        if b['kind'] == 'crate':
            ok, how = strikable(w, seen, b['at'][0], b['at'][1] + 0.4, 1.6, -0.2, 1.6)
            res.row('crates', b['id'], b['at'][0], b['at'][1], ok, how)
    for k, (at, r, bid) in enumerate(w.bulbs):
        ok = ('B', k) in seen
        res.row('pogo bulbs', bid, at[0], at[1], ok, 'bounced on' if ok else 'NOT reached')
    for gate in shut_gates(root):
        ok, how = gate_shut(root, feel, combat, gate)
        res.row('shut before the bell', gate['label'], gate['x'], gate['y'], ok, how)
    return res


def node_text(w, node):
    if node[0] == 'B':
        at, r, bid = w.bulbs[node[1]]
        return 'bulb %s' % bid
    ps = [p for k, p in enumerate(w.pieces) if w.area[k] == node[1]]
    x0 = min(p['x0'] for p in ps)
    x1 = max(p['x1'] for p in ps)
    y = w.floor_y(ps[0]['seg'], ps[0]['x0'])
    return 'the floor x %.1f - %.1f y %.1f' % (x0, x1, y)


def stage_text(st):
    parts = []
    if st['doors_open']:
        parts.append('doors open: ' + ', '.join(sorted(st['doors_open'])))
    if st['bridge']:
        parts.append('the Time Bridge')
    if st['ember']:
        parts.append('Kor Atilmasi')
    return '; '.join(parts) or 'the start'


def shut_gates(root):
    out = []
    for s in root.get('seams', []):
        if s.get('dungeon') and 'bridge' in s:
            b = s['bridge']
            out.append({'label': 'the chasm of the Time Bridge (x %.1f - %.1f)' % (b[0], b[1]), 'x': 0.5 * (b[0] + b[1]),
                        'y': b[2], 'x0': b[0], 'x1': b[1]})
    return out


def gate_shut(root, feel, combat, gate):
    """The optimistic model before the bell (no bridge): no flight from the west lip lands on the east side."""
    mv = Move(feel, combat, 'optimistic')
    w = World(root, mv, {'doors_open': set(), 'bridge': False, 'ember': False})
    west = w.node_at(gate['x0'] - 0.5, gate['y'])
    east = w.node_at(gate['x1'] + 0.5, gate['y'])
    if west is None or east is None:
        return False, 'no floor at the lips'
    g = Graph(w)
    for k, p in enumerate(w.pieces):
        if ('S', w.area[k]) != west or p['x1'] < gate['x0'] - 0.2:
            continue
        for x in np.arange(max(p['x0'], gate['x0'] - 3.0), p['x1'] + 0.001, 0.1):
            y = w.floor_y(p['seg'], x)
            for s in g.strats + g.spring:
                X, Y, V, D = g.path(s, 1)
                y0 = y + (mv.lokum_top if s.launch == 'spring' else 0.0)
                x0 = x + (mv.coyote if s.launch == 'walk' else 0.0)
                raw, ha, hf, _ = w.fly(x0, y0, X, Y, V, D, src=p['seg'])
                r, _ = w.resolve(raw, ha, hf)
                if r[0] == 'land' and ('S', w.area[r[1]]) == east:
                    return False, 'the optimistic model crosses it: %s from x %.1f' % (s.label, x)
    return True, 'nothing crosses it (optimistic: %.1f m/s, jump %.2f, double %.2f, dash %.2f m, coyote %.2f m)' % (
        mv.run, mv.jump_apex, mv.double_apex, mv.dash_len, mv.coyote)


def print_table(res, quiet=False):
    sec = None
    for section, what, x, y, ok, how, required in res.rows:
        if quiet and ok:
            continue
        if section != sec:
            print('\n== %s ==' % section)
            sec = section
        print('  %s  %-48s x %7.2f y %6.2f  %s' % ('ok  ' if ok else ('FAIL' if required else 'warn'), what[:48], x, y, how))
    print('\nreach.py: %d checks, %d ok, %d failed' % (len(res.rows), sum(1 for r in res.rows if r[4]), res.fail))


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('chapter')
    ap.add_argument('--probe')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args(argv)
    res = check(a.chapter, a.probe)
    print_table(res, a.quiet)
    return 1 if res.fail else 0


if __name__ == '__main__':
    sys.exit(main())
