"""amc.py - a small reader for the CMU motion capture database's ASF (skeleton) and AMC (motion) files, with
forward kinematics. Pure numpy; no state. Positions come out in the file's own units (CMU: 1/0.45 inch)."""
import numpy as np


def rot_x(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])


def rot_y(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])


def rot_z(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def euler_xyz(ax, ay, az):
    """ASF/AMC 'XYZ' order: rotate about x first, then y, then z (fixed axes)."""
    return rot_z(az) @ rot_y(ay) @ rot_x(ax)


def read_asf(path):
    lines = [ln.strip() for ln in open(path, encoding="latin-1").read().replace("\r", "").split("\n")]
    bones = {"root": {"name": "root", "direction": np.zeros(3), "length": 0.0, "axis": np.zeros(3), "dof": ["rx", "ry", "rz"]}}
    i = 0
    while i < len(lines):
        if lines[i] == ":bonedata":
            i += 1
            while i < len(lines) and not lines[i].startswith(":"):
                if lines[i] == "begin":
                    b = {"dof": []}
                    i += 1
                    while lines[i] != "end":
                        tok = lines[i].split()
                        if tok[0] == "name":
                            b["name"] = tok[1]
                        elif tok[0] == "direction":
                            b["direction"] = np.array([float(v) for v in tok[1:4]])
                        elif tok[0] == "length":
                            b["length"] = float(tok[1])
                        elif tok[0] == "axis":
                            b["axis"] = np.radians([float(v) for v in tok[1:4]])
                        elif tok[0] == "dof":
                            b["dof"] = tok[1:]
                        i += 1
                    bones[b["name"]] = b
                i += 1
            continue
        if lines[i] == ":hierarchy":
            i += 1
            parent = {}
            while i < len(lines) and lines[i] != "end":
                tok = lines[i].split()
                if tok and tok[0] != "begin":
                    for c in tok[1:]:
                        parent[c] = tok[0]
                i += 1
            for k, b in bones.items():
                b["parent"] = parent.get(k)
            continue
        i += 1
    order = []

    def visit(n):
        order.append(n)
        for k, b in bones.items():
            if b.get("parent") == n:
                visit(k)
    visit("root")
    for b in bones.values():
        b["C"] = euler_xyz(*b["axis"])
    return bones, order


def read_amc(path):
    frames, cur = [], None
    for ln in open(path, encoding="latin-1").read().replace("\r", "").split("\n"):
        ln = ln.strip()
        if not ln or ln[0] in "#:":
            continue
        if ln.isdigit():
            cur = {}
            frames.append(cur)
            continue
        tok = ln.split()
        cur[tok[0]] = [float(v) for v in tok[1:]]
    return frames


def pose(bones, order, frame):
    """Joint positions: {bone: (start, end)} and each bone's global rotation, in file units."""
    pos, rot, start = {}, {}, {}
    for n in order:
        b = bones[n]
        if n == "root":
            v = frame["root"]
            R = euler_xyz(*np.radians(v[3:6]))
            rot[n] = R
            p = np.array(v[0:3])
            pos[n] = (p, p)
            continue
        vals = frame.get(n, [])
        ang = {"rx": 0.0, "ry": 0.0, "rz": 0.0}
        for d, v in zip(b["dof"], vals):
            ang[d] = np.radians(v)
        M = euler_xyz(ang["rx"], ang["ry"], ang["rz"])
        R = rot[b["parent"]] @ b["C"] @ M @ b["C"].T
        rot[n] = R
        s = pos[b["parent"]][1]
        e = s + b["length"] * (R @ b["direction"])
        pos[n] = (s, e)
    return pos, rot
