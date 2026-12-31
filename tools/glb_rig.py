# Reads the skeleton and the animation clips of a GLB: joint places at rest and at any time of a clip.
import json, struct
import numpy as np

def qmat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])

class Rig:
    def __init__(s, path):
        b = open(path, "rb").read(); jl = struct.unpack("<I", b[12:16])[0]
        s.j = json.loads(b[20:20 + jl]); s.bin = b[28 + jl:]
        s.nodes = s.j["nodes"]; s.par = {c: i for i, n in enumerate(s.nodes) for c in n.get("children", [])}
        s.name = {n.get("name", str(i)): i for i, n in enumerate(s.nodes)}
        s.clips = {}
        for a in s.j.get("animations", []): s.clips.setdefault(a["name"].split("|")[-1], a)
    def acc(s, i):
        a = s.j["accessors"][i]; bv = s.j["bufferViews"][a["bufferView"]]
        nc = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
        dt = {5126: "<f4", 5123: "<u2", 5121: "u1", 5122: "<i2", 5120: "i1"}[a["componentType"]]
        o = bv.get("byteOffset", 0) + a.get("byteOffset", 0); sz = np.dtype(dt).itemsize * nc; st = bv.get("byteStride", sz)
        return np.array([np.frombuffer(s.bin, dt, nc, o + k * st) for k in range(a["count"])], dtype=np.float64)
    def load(s, clip):
        a = s.clips[clip]; s.ch = []; s.T = 0
        for c in a["channels"]:
            sm = a["samplers"][c["sampler"]]; t = s.acc(sm["input"]).ravel(); v = s.acc(sm["output"])
            if sm.get("interpolation") == "CUBICSPLINE": v = v[1::3]
            s.ch.append((c["target"]["node"], c["target"]["path"], t, v)); s.T = max(s.T, t[-1])
    def world(s, t=None):   # each node's place in the world, at rest or at time t of the loaded clip
        P = [{k: np.array(n.get(k, d), dtype=np.float64) for k, d in (("translation", [0, 0, 0]), ("rotation", [0, 0, 0, 1]), ("scale", [1, 1, 1]))} for n in s.nodes]
        if t is not None:
            for n, p, ts, v in s.ch:
                if p == "weights": continue
                k = int(np.clip(np.searchsorted(ts, t) - 1, 0, max(0, len(ts) - 2)))
                k2 = min(k + 1, len(ts) - 1); f = 0 if k2 == k else float(np.clip((t - ts[k]) / (ts[k2] - ts[k]), 0, 1))
                a, b = v[k], v[k2]
                if p == "rotation":
                    if a @ b < 0: b = -b
                    q = a * (1 - f) + b * f; P[n][p] = q / np.linalg.norm(q)
                else: P[n][p] = a * (1 - f) + b * f
        W = {}
        def w(i):
            if i in W: return W[i]
            n = s.nodes[i]; M = np.eye(4)
            if "matrix" in n and not any(c[0] == i for c in getattr(s, "ch", [])): M = np.array(n["matrix"]).reshape(4, 4).T
            else: M[:3, :3] = qmat(P[i]["rotation"]) * P[i]["scale"]; M[:3, 3] = P[i]["translation"]
            W[i] = (w(s.par[i]) if i in s.par else np.eye(4)) @ M
            return W[i]
        return {n: w(i) for n, i in s.name.items()}
    def rest(s):   # the bind pose of the skin, in mesh space
        sk = s.j["skins"][0]; ib = s.acc(sk["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
        return {s.nodes[n].get("name", str(n)): np.linalg.inv(m) for n, m in zip(sk["joints"], ib)}
