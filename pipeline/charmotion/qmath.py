"""Quaternion and vector helpers in the core's conventions (x, y, z, w; scene space S: +X right,
+Y up, +Z into the screen). The functions mirror st_math.h so that what the baker computes is what
the core computes (rotate, compose, slerp/nlerp). Plain numpy, no bpy.
"""
import math

import numpy as np

DEG = math.pi / 180.0


def q(x=0.0, y=0.0, z=0.0, w=1.0):
    return np.array([x, y, z, w], dtype=float)


def qid():
    return q()


def qnorm(a):
    n = np.linalg.norm(a)
    return a / n if n > 1e-12 else qid()


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return np.array([
        aw * bx + ax * bw + ay * bz - az * by,
        aw * by - ax * bz + ay * bw + az * bx,
        aw * bz + ax * by - ay * bx + az * bw,
        aw * bw - ax * bx - ay * by - az * bz])


def qconj(a):
    return np.array([-a[0], -a[1], -a[2], a[3]])


def qrot(a, v):
    """Rotate vector v by unit quaternion a (st::rotate)."""
    u = a[:3]
    w = a[3]
    t = 2.0 * np.cross(u, v)
    return v + w * t + np.cross(u, t)


def qaxis(axis, deg):
    axis = np.asarray(axis, dtype=float)
    n = np.linalg.norm(axis)
    if n < 1e-12 or abs(deg) < 1e-12:
        return qid()
    axis = axis / n
    h = 0.5 * deg * DEG
    s = math.sin(h)
    return np.array([axis[0] * s, axis[1] * s, axis[2] * s, math.cos(h)])


def qeuler(rx, ry, rz):
    """Degrees about the (parent-aligned) X, then Y, then Z axes: q = qz * qy * qx."""
    return qmul(qaxis((0, 0, 1), rz), qmul(qaxis((0, 1, 0), ry), qaxis((1, 0, 0), rx)))


def qfromto(a, b):
    a = np.asarray(a, float)
    b = np.asarray(b, float)
    a = a / max(np.linalg.norm(a), 1e-12)
    b = b / max(np.linalg.norm(b), 1e-12)
    d = float(np.dot(a, b))
    if d < -0.999999:
        ax = np.cross(a, [1.0, 0.0, 0.0])
        if np.linalg.norm(ax) < 1e-6:
            ax = np.cross(a, [0.0, 1.0, 0.0])
        return qaxis(ax, 180.0)
    c = np.cross(a, b)
    r = np.array([c[0], c[1], c[2], 1.0 + d])
    return qnorm(r)


def qslerp(a, b, t):
    d = float(np.dot(a, b))
    if d < 0.0:
        b = -b
        d = -d
    if d > 0.9995:
        return qnorm(a + (b - a) * t)
    th = math.acos(min(1.0, d))
    s = math.sin(th)
    return (math.sin((1 - t) * th) / s) * a + (math.sin(t * th) / s) * b


def qangle(a, b):
    d = abs(float(np.dot(qnorm(a), qnorm(b))))
    return 2.0 * math.acos(min(1.0, d)) / DEG


def qmat(a):
    x, y, z, w = a
    return np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def qfrommat(m):
    t = m[0, 0] + m[1, 1] + m[2, 2]
    if t > 0:
        s = math.sqrt(t + 1.0) * 2
        return qnorm(np.array([(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, 0.25 * s]))
    if m[0, 0] > m[1, 1] and m[0, 0] > m[2, 2]:
        s = math.sqrt(1.0 + m[0, 0] - m[1, 1] - m[2, 2]) * 2
        return qnorm(np.array([0.25 * s, (m[0, 1] + m[1, 0]) / s, (m[0, 2] + m[2, 0]) / s, (m[2, 1] - m[1, 2]) / s]))
    if m[1, 1] > m[2, 2]:
        s = math.sqrt(1.0 + m[1, 1] - m[0, 0] - m[2, 2]) * 2
        return qnorm(np.array([(m[0, 1] + m[1, 0]) / s, 0.25 * s, (m[1, 2] + m[2, 1]) / s, (m[0, 2] - m[2, 0]) / s]))
    s = math.sqrt(1.0 + m[2, 2] - m[0, 0] - m[1, 1]) * 2
    return qnorm(np.array([(m[0, 2] + m[2, 0]) / s, (m[1, 2] + m[2, 1]) / s, 0.25 * s, (m[1, 0] - m[0, 1]) / s]))


def qbasis(x_axis, y_axis):
    """Rotation whose columns are the orthonormalised (x, y, x*y) axes."""
    x = np.asarray(x_axis, float)
    x = x / np.linalg.norm(x)
    y = np.asarray(y_axis, float)
    y = y - x * np.dot(x, y)
    y = y / np.linalg.norm(y)
    z = np.cross(x, y)
    return qfrommat(np.stack([x, y, z], axis=1))


def qyaw(deg):
    """Core yaw: positive turns the front (-Z) toward screen right (+X)."""
    return qaxis((0, 1, 0), -deg)


def smooth(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3 - 2 * t)


# -------------------------------------------------------------------- scene S <-> Blender / engine
def s_to_b_pos(p):
    return np.array([p[0], p[2], p[1]])


def s_to_b_quat(a):
    """(x,y,z,w) in S -> (x,y,z,w) in Blender (st_coords to_blender_quat)."""
    return np.array([-a[0], -a[2], -a[1], a[3]])


def b_to_s_pos(p):
    return np.array([p[0], p[2], p[1]])


def s_to_ue_pos(p):
    """st_coords to_ue_pos: centimetres, (x, -z, y) * 100."""
    return np.array([100.0 * p[0], -100.0 * p[2], 100.0 * p[1]])


def s_to_ue_quat(a):
    """st_coords to_ue_quat: (x, -z, y, w)."""
    return np.array([a[0], -a[2], a[1], a[3]])
