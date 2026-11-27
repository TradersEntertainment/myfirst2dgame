"""The rig as the core sees it (rigs/<id>.json): joints, rest positions, identity rest rotations; FK
exactly as st_anim's forward_kinematics (model.pos = parent.pos + rotate(parent.rot, local.pos),
model.rot = parent.rot * local.rot) and the two-bone IK the baker uses. Plain numpy.

Axes (S, she faces -Z at yaw 0, her left = +X): +rx swings a down-pointing bone forward and tips an
up-pointing bone back; +ry turns her front toward her right; +rz tips an up-pointing bone toward her
right and raises her left arm (lowers her right).
"""
import json

import numpy as np

from . import qmath as Q


class Skeleton:
    def __init__(self, rig_path):
        with open(rig_path, encoding="utf-8") as f:
            self.rig = json.load(f)
        js = self.rig["joints"]
        self.names = [j["name"] for j in js]
        self.index = {n: i for i, n in enumerate(self.names)}
        self.parent = [self.index[j["parent"]] if j["parent"] else -1 for j in js]
        self.rest_pos = np.array([j["pos"] for j in js], float)
        self.n = len(js)
        self.children = [[] for _ in range(self.n)]
        for i, p in enumerate(self.parent):
            if p >= 0:
                self.children[p].append(i)
        rot = [Q.qid() for _ in range(self.n)]
        self.rest_model_pos, _ = self.fk(rot, self.rest_pos)
        chain_joints = set()
        for s in self.rig.get("springs", []):
            chain_joints.update(s["joints"])
        self.spring_joints = chain_joints

    def i(self, name):
        return self.index[name]

    def fk(self, local_rot, local_pos):
        mp = np.zeros((self.n, 3))
        mr = [None] * self.n
        for j in range(self.n):
            p = self.parent[j]
            if p < 0:
                mp[j] = local_pos[j]
                mr[j] = Q.qnorm(local_rot[j])
            else:
                mp[j] = mp[p] + Q.qrot(mr[p], local_pos[j])
                mr[j] = Q.qnorm(Q.qmul(mr[p], local_rot[j]))
        return mp, mr

    def descendants(self, j):
        out = [j]
        k = 0
        while k < len(out):
            out += self.children[out[k]]
            k += 1
        return out


def two_bone_ik(root, mid_rest, end_rest, target, pole_dir, l1=None, l2=None):
    """Return knee/elbow position for a chain root->mid->end reaching target, bending toward pole_dir."""
    l1 = l1 if l1 is not None else np.linalg.norm(mid_rest)
    l2 = l2 if l2 is not None else np.linalg.norm(end_rest)
    d = target - root
    dist = np.linalg.norm(d)
    dist = np.clip(dist, abs(l1 - l2) + 1e-4, (l1 + l2) * 0.9995)
    dn = d / max(np.linalg.norm(d), 1e-9)
    # angle at root between d and the upper bone
    cos_a = (l1 * l1 + dist * dist - l2 * l2) / (2 * l1 * dist)
    a = np.arccos(np.clip(cos_a, -1, 1))
    pv = pole_dir - dn * np.dot(pole_dir, dn)
    if np.linalg.norm(pv) < 1e-6:
        pv = np.cross(dn, [1.0, 0, 0])
    pv /= np.linalg.norm(pv)
    mid = root + l1 * (np.cos(a) * dn + np.sin(a) * pv)
    end = root + dn * dist
    return mid, end


def aim_rotation(rest_dir, rest_side, new_dir, new_side):
    """World rotation taking a bone's rest (direction, side) frame onto the new one."""
    r0 = Q.qbasis(rest_dir, rest_side)
    r1 = Q.qbasis(new_dir, new_side)
    return Q.qnorm(Q.qmul(r1, Q.qconj(r0)))
