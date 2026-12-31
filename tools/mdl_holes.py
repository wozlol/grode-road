# Finds holes: looks at every model from many sides the way the game does, hiding faces turned away, and counts the pixels
# where the nearest surface is a face turned away. The game shows a hole there.
# Run: python tools/mdl_holes.py [src]   src checks the source models before they are cut down
import sys, re, math
import numpy as np

def views():
    for yaw in range(0, 360, 45): yield math.radians(yaw), math.radians(12)
    yield 0.6, 1.1
def render(T, yaw, pitch, n=140, flat=False, box=None):
    c, s = math.cos(yaw), math.sin(yaw); cp, sp = math.cos(pitch), math.sin(pitch)
    x = T[..., 0] * c - T[..., 2] * s; z = T[..., 0] * s + T[..., 2] * c; y = T[..., 1]
    y2 = y * cp - z * sp; d = y * sp + z * cp   # d: bigger is nearer
    lo = np.array([x.min(), y2.min()]); sc = (n - 4) / max(x.max() - x.min(), y2.max() - y2.min())
    if box: lo = np.array([-box, -box]); sc = (n - 4) / (2 * box)
    X = (x - lo[0]) * sc + 2; Y = (y2 - lo[1]) * sc + 2
    zb = np.full((n, n), -1e9); id_ = np.full((n, n), -1); 
    area = (X[:, 1] - X[:, 0]) * (Y[:, 2] - Y[:, 0]) - (X[:, 2] - X[:, 0]) * (Y[:, 1] - Y[:, 0])
    for i in np.nonzero(np.abs(area) > 1e-9)[0]:
        X0, Y0, D0 = X[i], Y[i], d[i]
        a, b = max(0, int(X0.min())), min(n, int(X0.max()) + 2); e, f = max(0, int(Y0.min())), min(n, int(Y0.max()) + 2)
        gx, gy = np.meshgrid(np.arange(a, b) + .5, np.arange(e, f) + .5)
        w1 = ((gx - X0[0]) * (Y0[2] - Y0[0]) - (X0[2] - X0[0]) * (gy - Y0[0])) / area[i]
        w2 = ((X0[1] - X0[0]) * (gy - Y0[0]) - (gx - X0[0]) * (Y0[1] - Y0[0])) / area[i]
        m = (w1 >= 0) & (w2 >= 0) & (w1 + w2 <= 1)
        if not m.any(): continue
        D = D0[0] + w1 * (D0[1] - D0[0]) + w2 * (D0[2] - D0[0])
        eps = 0 if area[i] > 0 else -0.0015 if flat else -0.004   # a face turned away must be clearly in front to count
        zz = zb[e:f, a:b]; mm = m & (D + eps > zz); zz[mm] = (D + eps)[mm]; id_[e:f, a:b][mm] = i
    return id_, area
def holes(T):   # percent of the seen pixels that are holes, worst view and average
    r = []
    for yaw, p in views():
        id_, area = render(T, yaw, p); m = id_ >= 0
        r.append(100.0 * (area[id_[m]] < 0).sum() / max(1, m.sum()))
    return max(r), sum(r) / len(r)
def read_h(path):   # the models as written for the game
    s = open(path).read(); arr = {m.group(1): np.array(m.group(2).split(","), dtype=int) for m in re.finditer(r"static const u?int\d+_t (hm\d+_\d+[vtf])\[\] = \{([^}]*)\}", s)}
    names = re.findall(r'\{"([^"]+)","([^"]+)",(\d+),(\d+),hm(\d+)p\}', s.split("HMODELS[]")[1].split("\n")[0]); out = {}
    for nm, kind, np_, ob, i in names:
        out[nm] = (kind, np.concatenate([(arr[f"hm{i}_{p}v"].reshape(-1, 3) / 16384.0)[arr[f"hm{i}_{p}t"].reshape(-1, 3)] for p in range(int(np_))]), int(ob))
    return out
if __name__ == "__main__":
    import os; root = os.path.dirname(os.path.abspath(__file__)) + "/.."
    H = read_h(root + "/src/gr_models.h"); rows = []
    src = {}
    if "src" in sys.argv:
        import json; sys.path.insert(0, root + "/tools"); import mdl_conv as mc
        for m in json.load(open(root + "/tools/models.json"))["models"]:
            p = root + "/assets_src/" + m["file"]
            T, C = mc.read_glb(p) if p.endswith(".glb") else mc.read_obj(p)
            T = mc.normalize(T, m.get("yaw", 0), m.get("up", "y"), "h" if m.get("obj") else "l")
            if np.einsum("ij,ij->i", T[:, 0], np.cross(T[:, 1], T[:, 2])).sum() < 0: T = T[:, [0, 2, 1]]
            src[m["name"]] = T
    for nm, (k, T, ob) in H.items():
        w, a = holes(T); sw, sa = holes(src[nm]) if nm in src and len(src[nm]) < 20000 else (-1, -1)
        rows.append((a, w, sa, sw, len(T), len(src.get(nm, [])), k, nm))
    print(" game avg  worst | source avg worst | tris  source")
    for r in sorted(rows, reverse=True): print("%8.1f %6.1f | %8.1f %6.1f | %5d %6d  %-10s %s" % r)
