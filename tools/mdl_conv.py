# Grode Road model converter. Reads free low-poly models (OBJ with MTL colors, or GLB with material colors or a
# palette texture), turns each to face forward along +Z with feet at y 0 and length 1, cuts it down to a triangle
# budget, groups faces by color into parts, and writes src/gr_models.h. Also writes preview pictures to check the
# facing. Run with a Python that has numpy and Pillow:  python tools/mdl_conv.py tools/models.json
import sys, os, json, struct, math, io
import numpy as np
from PIL import Image, ImageDraw

def mtl_colors(path):
    cols, cur = {}, None
    if not os.path.exists(path): return cols
    for ln in open(path, errors="replace"):
        p = ln.split()
        if not p: continue
        if p[0] == "newmtl": cur = " ".join(p[1:])
        elif p[0] == "Kd" and cur is not None: cols[cur] = tuple(min(255, int(float(x) * 255 + 0.5)) for x in p[1:4])
    if cols and all(c == (163, 163, 163) for c in cols.values()):   # left plain gray: each material gets a marker color, painted later from the built look
        for i, k in enumerate(cols): cols[k] = (255, 0, 255 - 60 * i)
    return cols

def read_obj(path, tex=None, names=None):   # tex: a picture the faces take their colors from. names: colors by material name, for gray materials
    vs, vts, tris, cols, uvs = [], [], [], [], []
    mats, cur, curn = {}, (180, 180, 180), ""
    d = os.path.dirname(path)
    for ln in open(path, errors="replace"):
        p = ln.split()
        if not p: continue
        if p[0] == "mtllib":
            mp = os.path.join(d, " ".join(p[1:])); mats.update(mtl_colors(mp))
            if tex is None and os.path.exists(mp):   # a color picture named in the materials, such as a palette, when none was given
                for ml in open(mp, errors="replace"):
                    q = ml.split()
                    if q and q[0] == "map_Kd" and os.path.exists(os.path.join(d, " ".join(q[1:]))): tex = os.path.join(d, " ".join(q[1:])); break
        elif p[0] == "usemtl": curn = " ".join(p[1:]); cur = tuple(names[curn]) if names and curn in names else mats.get(curn, (180, 180, 180))
        elif p[0] == "v": vs.append([float(x) for x in p[1:4]])
        elif p[0] == "vt": vts.append([float(x) for x in p[1:3]])
        elif p[0] == "f":
            ix = [int(x.split("/")[0]) for x in p[1:]]
            ix = [i - 1 if i > 0 else len(vs) + i for i in ix]
            it = [int(x.split("/")[1]) if len(x.split("/")) > 1 and x.split("/")[1] else 0 for x in p[1:]]
            it = [i - 1 if i > 0 else len(vts) + i for i in it]
            for k in range(1, len(ix) - 1):
                tris.append([vs[ix[0]], vs[ix[k]], vs[ix[k + 1]]]); cols.append(cur)
                uvs.append([vts[it[j]] if vts and it[j] < len(vts) else [0, 0] for j in (0, k, k + 1)])
    C = np.array(cols, dtype=np.float64)
    if tex:   # each face takes the picture's color at its middle
        im = np.asarray(Image.open(tex).convert("RGB"), dtype=np.float64); h, w = im.shape[:2]
        U = np.array(uvs).mean(1)
        x = np.clip((U[:, 0] % 1) * w, 0, w - 1).astype(int); y = np.clip((1 - U[:, 1] % 1) * h, 0, h - 1).astype(int)
        C = im[y, x]
    return np.array(tris, dtype=np.float64), C

def mat4_node(n):
    if "matrix" in n: return np.array(n["matrix"], dtype=np.float64).reshape(4, 4).T
    T = np.eye(4); R = np.eye(4); S = np.eye(4)
    if "translation" in n: T[:3, 3] = n["translation"]
    if "rotation" in n:
        x, y, z, w = n["rotation"]
        R[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    if "scale" in n: S[0, 0], S[1, 1], S[2, 2] = n["scale"]
    return T @ R @ S

def read_glb(path):
    b = open(path, "rb").read()
    jl = struct.unpack("<I", b[12:16])[0]
    j = json.loads(b[20:20 + jl])
    o = 20 + jl
    bl = struct.unpack("<I", b[o:o + 4])[0]
    bin_ = b[o + 8:o + 8 + bl]
    CT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
    NC = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
    def acc(i):
        a = j["accessors"][i]; bv = j["bufferViews"][a["bufferView"]]
        dt = np.dtype(CT[a["componentType"]]); nc = NC[a["type"]]
        st = bv.get("byteStride", dt.itemsize * nc)
        off = bv.get("byteOffset", 0) + a.get("byteOffset", 0)
        raw = np.frombuffer(bin_, dtype=np.uint8, count=st * (a["count"] - 1) + dt.itemsize * nc, offset=off)
        out = np.zeros((a["count"], nc), dtype=np.float64)
        for k in range(a["count"]):
            out[k] = np.frombuffer(raw[k * st:k * st + dt.itemsize * nc].tobytes(), dtype=dt)
        if a.get("normalized"): out /= float(np.iinfo(dt).max)
        return out
    imgs = {}
    def tex_img(ti):
        if ti in imgs: return imgs[ti]
        src = j["textures"][ti]["source"]; im = j["images"][src]
        bv = j["bufferViews"][im["bufferView"]]
        data = bin_[bv.get("byteOffset", 0):bv.get("byteOffset", 0) + bv["byteLength"]]
        imgs[ti] = np.asarray(Image.open(io.BytesIO(data)).convert("RGB"), dtype=np.float64)
        return imgs[ti]
    tris, cols = [], []
    def walk(ni, M):
        n = j["nodes"][ni]; M = M @ mat4_node(n)
        if "mesh" in n:
            for pr in j["meshes"][n["mesh"]]["primitives"]:
                if pr.get("mode", 4) != 4: continue
                P = acc(pr["attributes"]["POSITION"])
                P = (M @ np.c_[P, np.ones(len(P))].T).T[:, :3]
                I = acc(pr["indices"]).astype(int).ravel() if "indices" in pr else np.arange(len(P))
                mat = j["materials"][pr["material"]] if "material" in pr else {}
                pbr = mat.get("pbrMetallicRoughness", {})
                base = np.clip(np.array(pbr.get("baseColorFactor", [1, 1, 1, 1])[:3]), 0, 1)
                base = np.where(base <= 0.0031308, base * 12.92, 1.055 * base ** (1 / 2.4) - 0.055) * 255   # the file holds light amounts, the screen wants sRGB
                C = acc(pr["attributes"]["COLOR_0"])[:, :3] if "COLOR_0" in pr["attributes"] else None
                if C is not None: C = np.where(C <= 0.0031308, C * 12.92, 1.055 * np.maximum(C, 1e-9) ** (1 / 2.4) - 0.055) * 255
                UV, img = None, None
                if "baseColorTexture" in pbr and "TEXCOORD_0" in pr["attributes"]:
                    UV = acc(pr["attributes"]["TEXCOORD_0"]); img = tex_img(pbr["baseColorTexture"]["index"])
                for k in range(0, len(I) - 2, 3):
                    a, bb, c = I[k], I[k + 1], I[k + 2]
                    tris.append([P[a], P[bb], P[c]])
                    col = base.copy()
                    if C is not None: col = col * (C[a] + C[bb] + C[c]) / 3 / 255
                    if img is not None:
                        u, v = (UV[a] + UV[bb] + UV[c]) / 3
                        h, w = img.shape[:2]
                        col = col * img[int((v % 1) * h) % h, int((u % 1) * w) % w] / 255
                    cols.append(col)
        for c in n.get("children", []): walk(c, M)
    sc = j["scenes"][j.get("scene", 0)]
    for ni in sc["nodes"]: walk(ni, np.eye(4))
    return np.array(tris, dtype=np.float64), np.array(cols, dtype=np.float64)

def rot_y(deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])

def squared(T, long):   # turns a model drawn at an angle square to the axes, by its smallest box, and a long thing lengthwise
    P = T.reshape(-1, 3)[:, [0, 2]]; best = None
    for d in np.arange(-45, 45, 1.0):
        r = math.radians(d); Q = P @ np.array([[math.cos(r), -math.sin(r)], [math.sin(r), math.cos(r)]]).T; w = np.ptp(Q, axis=0)
        a = w[0] * w[1] * (1 if d == 0 else 1.02)
        if best is None or a < best[0]: best = (a, d, w)
    # rot_y turns x toward -z, the plane turn above turns x toward z
    d = -best[1]
    if long and best[2][0] > best[2][1] * 1.15: d += 90
    return T @ rot_y(d).T

def normalize(T, yaw, up, norm="l"):
    if up == "z": T = T[..., [0, 2, 1]] * np.array([1, 1, -1])
    T = T @ rot_y(yaw).T
    P = T.reshape(-1, 3)
    lo, hi = P.min(0), P.max(0)
    L = hi[2] - lo[2] if norm == "l" else hi[1] - lo[1]
    T = (T - np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2])) / L
    return T

def cluster(T, C, budget):   # vertex clustering on a grid, finer until it fits the budget
    if len(T) <= budget: return T, C
    P = T.reshape(-1, 3)
    for cells in [160, 120, 90, 70, 56, 44, 36, 30, 25, 21, 18, 15, 12]:
        q = np.round(P * cells).astype(np.int64)
        key = q[:, 0] * 1000003 + q[:, 1] * 1009 + q[:, 2]
        uk, inv = np.unique(key, return_inverse=True)
        mean = np.zeros((len(uk), 3)); cnt = np.zeros(len(uk))
        np.add.at(mean, inv, P); np.add.at(cnt, inv, 1)
        mean /= cnt[:, None]
        tri_i = inv.reshape(-1, 3)
        ok = (tri_i[:, 0] != tri_i[:, 1]) & (tri_i[:, 1] != tri_i[:, 2]) & (tri_i[:, 0] != tri_i[:, 2])
        # drop exact repeats of one triangle
        srt = np.sort(tri_i, axis=1)
        _, first = np.unique(srt[ok], axis=0, return_index=True)
        idx = np.nonzero(ok)[0][np.sort(first)]
        if len(idx) <= budget:
            return mean[tri_i[idx]], C[idx]
    return mean[tri_i[idx]], C[idx]


def qem_keep(V, F, lab, target):   # quadric edge collapse: merges the edge that changes the shape least. Never flips a face, never tears an open edge, and holds the lines between colors
    import heapq
    V = [np.array(v, dtype=np.float64) for v in V]
    F = [list(f) for f in F]
    alive = [True] * len(F)
    vf = [set() for _ in V]
    for i, f in enumerate(F):
        for v in f: vf[v].add(i)
    Q = [np.zeros((4, 4)) for _ in V]
    ef = {}
    for i, f in enumerate(F):
        a, b, c = V[f[0]], V[f[1]], V[f[2]]
        n = np.cross(b - a, c - a); l = np.linalg.norm(n)
        if l > 1e-14:
            n = n / l; p = np.append(n, -np.dot(n, a)); q = np.outer(p, p) * l
            for v in f: Q[v] += q
        for k in range(3): ef.setdefault((min(f[k], f[(k + 1) % 3]), max(f[k], f[(k + 1) % 3])), []).append(i)
    open_v = set()
    for (a, b), fs in ef.items():   # an open edge or a line between two colors is held by a plane standing on it
        rim = len(fs) != 2
        if not rim:   # two faces folded flat onto each other, the edge of a thin sheet with a back, count as an open edge
            n0, n1 = (np.cross(V[F[i][1]] - V[F[i][0]], V[F[i][2]] - V[F[i][0]]) for i in fs)
            rim = n0 @ n1 < -0.9 * np.linalg.norm(n0) * np.linalg.norm(n1)
        if not rim and lab[fs[0]] == lab[fs[1]]: continue
        if rim: open_v.add(a); open_v.add(b)
        for i in fs:
            f = F[i]; n = np.cross(V[f[1]] - V[f[0]], V[f[2]] - V[f[0]]); e = V[b] - V[a]
            m = np.cross(e, n); l = np.linalg.norm(m)
            if l < 1e-14: continue
            m = m / l; p = np.append(m, -np.dot(m, V[a])); q = np.outer(p, p) * (e @ e) * (60 if rim else 3)
            Q[a] += q; Q[b] += q
    ver = [0] * len(V)
    heap = []
    def nbr(a): return {v for fi in vf[a] for v in F[fi]} - {a}
    def push(a, b):
        q = Q[a] + Q[b]; best = None
        cands = [V[a], V[b], (V[a] + V[b]) / 2]
        if np.linalg.cond(q[:3, :3]) < 1e5:
            x = np.linalg.solve(q[:3, :3], -q[:3, 3])
            if np.linalg.norm(x - cands[2]) < 1.5 * np.linalg.norm(V[a] - V[b]): cands.append(x)
        for c in cands:
            h = np.append(c, 1); e = h @ q @ h
            if best is None or e < best[0]: best = (e, c)
        d = V[a] - V[b]
        heapq.heappush(heap, (best[0] + 1e-7 * (d @ d), a, b, ver[a], ver[b], tuple(best[1])))
    for a, b in ef: push(a, b)
    n = len(F)
    while n > target and heap:
        e, a, b, va, vb, pos = heapq.heappop(heap)
        if ver[a] != va or ver[b] != vb: continue
        pos = np.array(pos)
        shared = vf[a] & vf[b]
        if len(nbr(a) & nbr(b)) > len(shared): continue   # joining these would pinch the surface
        if len(shared) == 2 and a in open_v and b in open_v: continue   # would close or tear an opening
        ok = True
        for fi in (vf[a] | vf[b]) - shared:   # the faces that stay must not turn over
            f = F[fi]
            old = np.cross(V[f[1]] - V[f[0]], V[f[2]] - V[f[0]])
            P = [pos if v in (a, b) else V[v] for v in f]
            new = np.cross(P[1] - P[0], P[2] - P[0]); lo, ln = np.linalg.norm(old), np.linalg.norm(new)
            if ln < 1e-10 or (lo > 1e-10 and np.dot(old, new) < 0.25 * lo * ln): ok = False; break
        if not ok: continue
        for fi in shared: alive[fi] = False; n -= 1
        for fi in shared:
            for v in F[fi]: vf[v].discard(fi)
        for fi in vf[b]:
            F[fi] = [a if v == b else v for v in F[fi]]; vf[a].add(fi)
        vf[b] = set()
        V[a] = pos; Q[a] = Q[a] + Q[b]
        if b in open_v: open_v.add(a)
        ver[a] += 1; ver[b] += 1
        for v in nbr(a): push(min(a, v), max(a, v))
    return V, F, alive

def weld(T, k=20000):
    P = T.reshape(-1, 3)
    _, first, inv = np.unique(np.round(P * k).astype(np.int64), axis=0, return_index=True, return_inverse=True)
    I = inv.reshape(-1, 3); ok = (I[:, 0] != I[:, 1]) & (I[:, 1] != I[:, 2]) & (I[:, 0] != I[:, 2])
    return P[first], I, ok

def undouble(T, C):   # some kits hold the same face twice in the same place. One of each stays
    _, I, ok = weld(T)
    r = np.array([np.roll(f, -int(np.argmin(f))) for f in I]); r[~ok] = -np.arange(1, (~ok).sum() + 1)[:, None]
    _, first = np.unique(r, axis=0, return_index=True); first.sort()
    return T[first], C[first]

def decimate(T, lab, budget):   # the whole model at once, each face keeps its color part
    if len(T) <= budget: return T, lab
    V, I, ok = weld(T)
    lab = [l for l, o in zip(lab, ok) if o]
    V2, F2, alive = qem_keep(V, I[ok].tolist(), lab, budget)
    outT = [[V2[f[0]], V2[f[1]], V2[f[2]]] for f, a in zip(F2, alive) if a]
    outL = [l for l, a in zip(lab, alive) if a]
    return np.array(outT), np.array(outL)

def face_out(T, C, double=False):   # turns every face the way it is seen from outside. A face seen from both sides, such as an ear or a wing, gets a back of its own
    import mdl_holes as mh
    fr, bk = np.zeros(len(T)), np.zeros(len(T))
    for pitch in (-0.35, 0.2, 0.75, 1.45):
        for yaw in np.arange(0, 2 * math.pi, math.pi / 4 if pitch < 1 else math.pi):
            id_, area = mh.render(T, yaw + pitch, pitch, 220, flat=True)
            ids, n = np.unique(id_[id_ >= 0], return_counts=True)
            up = area[ids] > 0; fr[ids[up]] += n[up]; bk[ids[~up]] += n[~up]
    flip = (bk > 8) & (fr <= bk * 0.12); both = (bk > 14) & (fr > 14) & (bk > fr * 0.12) & ~flip
    T = T.copy(); T[flip] = T[flip][:, [0, 2, 1]]
    if double and both.any(): T = np.concatenate([T, T[both][:, [0, 2, 1]]]); C = np.concatenate([C, C[both]])
    return T, C, int(flip.sum()), int(both.sum())

def drop_bits(T, lab, budget):   # tiny loose pieces, such as the spikes on a cactus, go first when a model is far over its budget
    if len(T) < budget * 2.5: return T, lab
    V, I, _ = weld(T); up = list(range(len(V)))
    def f(a):
        while up[a] != a: up[a] = up[up[a]]; a = up[a]
        return a
    for t in I: a, b, c = f(t[0]), f(t[1]), f(t[2]); up[b] = a; up[f(c)] = f(a)
    g = np.array([f(t[0]) for t in I]); keep = np.ones(len(T), bool)
    size = {k: np.linalg.norm(np.ptp(T[g == k].reshape(-1, 3), axis=0)) for k in np.unique(g)}
    small = [k for k in size if size[k] < 0.05]
    if small and len(small) < len(size): keep = ~np.isin(g, small)
    return (T[keep], lab[keep]) if keep.sum() > budget * 0.5 else (T, lab)

def masks(T, box):   # its outline from a few sides, all on one scale
    import mdl_holes as mh
    return [mh.render(T, y, p, 160, flat=True, box=box)[0] >= 0 for y, p in ((0, 0.1), (math.pi / 2, 0.1), (0.8, 0.5), (3.8, 0.3), (0, 1.45))]

def cut(T, lab, budget, most):   # cuts down to the budget, checks the result against the source, and allows more faces until there are no holes and the outline agrees
    import mdl_holes as mh
    r = np.abs(T.reshape(-1, 3)).max() * 1.5; M0 = masks(T, r); T, lab = drop_bits(T, lab, budget); far = most * 2.5
    while True:
        D, l = decimate(T, lab, int(budget)); D, l, _, _ = face_out(D, l, True)
        w, a = mh.holes(D); M1 = masks(D, r)
        iou = min((x & y).sum() / max(1, (x | y).sum()) for x, y in zip(M0, M1))
        if (w < 1.0 and a < 0.35 and iou > 0.955) or budget >= (far if iou < 0.78 else most) or len(D) >= len(T): return D, l, w, a, iou
        budget = min(far if iou < 0.78 else max(most, budget), budget * 1.3)

def color_groups(C, A, maxg):   # merge near colors, biggest area first
    groups = []
    order = np.argsort(-A)
    lab = np.zeros(len(C), dtype=int)
    for i in order:
        best, bd = -1, 1e9
        for g, (gc, ga) in enumerate(groups):
            d = np.linalg.norm(gc - C[i])
            if d < bd: best, bd = g, d
        if best >= 0 and (bd < 34 or len(groups) >= maxg):
            gc, ga = groups[best]; groups[best] = ((gc * ga + C[i] * A[i]) / (ga + A[i]), ga + A[i]); lab[i] = best
        else:
            groups.append((C[i].copy(), A[i])); lab[i] = len(groups) - 1
    return lab, groups

def tri_area(T): return 0.5 * np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1)

def part_mesh(T):
    P = T.reshape(-1, 3)
    q = np.round(P * 20000).astype(np.int64)
    _, first, inv = np.unique(q, axis=0, return_index=True, return_inverse=True)
    V = P[first]; I = inv.reshape(-1, 3)
    N = np.cross(V[I[:, 1]] - V[I[:, 0]], V[I[:, 2]] - V[I[:, 0]])
    N /= np.maximum(np.linalg.norm(N, axis=1), 1e-12)[:, None]
    edges = {}
    for t in range(len(I)):
        for e in range(3):
            a, b = I[t, e], I[t, (e + 1) % 3]
            edges.setdefault((min(a, b), max(a, b)), []).append(t)
    tf = np.zeros(len(I), dtype=np.uint8)
    for t in range(len(I)):
        for e in range(3):
            a, b = I[t, e], I[t, (e + 1) % 3]
            other = [u for u in edges[(min(a, b), max(a, b))] if u != t]
            if not other or np.dot(N[t], N[other[0]]) < 0.82: tf[t] |= 1 << e
    return V, I, tf

def preview(T, C, path):   # side and top views, to check that it faces +Z
    im = Image.new("RGB", (320, 160), (40, 44, 52)); d = ImageDraw.Draw(im)
    for view, ox in ((0, 0), (1, 160)):
        order = np.argsort(T[:, :, 0].mean(1)) if view == 0 else np.argsort(T[:, :, 1].mean(1))
        for i in order:
            t = T[i]
            pts = [(ox + 80 + p[2] * 120, 140 - p[1] * 120) if view == 0 else (ox + 80 + p[2] * 120, 80 + p[0] * 120) for p in t]
            d.polygon(pts, fill=tuple(int(x) for x in C[i]))
        d.text((ox + 4, 4), "side, nose right" if view == 0 else "top", fill=(255, 255, 255))
    im.save(path)

PLANTS = ("tree", "pine", "palm", "cactus", "birch", "autumn", "acacia", "joshua", "yucca", "rock", "boulder")
FAR_BIG = ("bldg", "car_", "barn", "silo", "cabin", "shack", "wtower", "parkboat", "lifeg", "derrick", "windmill")
FAR_KINDS = FAR_BIG + PLANTS
def slice_y(T, lab, y):   # cuts every face that crosses this height along it, so a leg has corners to bend at
    out, ol = [], []
    for t, g in zip(T, lab):
        s = t[:, 1] - y
        if s.min() > -0.004 or s.max() < 0.004: out.append(t); ol.append(g); continue
        s = np.where(np.abs(s) < 1e-9, 1e-9, s)
        k = [i for i in range(3) if (s[i] > 0) != (s[(i + 1) % 3] > 0) and (s[i] > 0) != (s[(i + 2) % 3] > 0)][0]   # the corner alone on its side
        a, b, c = t[k], t[(k + 1) % 3], t[(k + 2) % 3]; sa, sb, sc = s[k], s[(k + 1) % 3], s[(k + 2) % 3]
        p = a + (b - a) * sa / (sa - sb); q = a + (c - a) * sa / (sa - sc)
        out += [np.array([a, p, q]), np.array([p, b, c]), np.array([p, c, q])]; ol += [g] * 3
    return np.array(out), np.array(ol)

def leg_cuts(T, lab):   # an animal's legs get rings of corners around the knee and at the top
    P = T.reshape(-1, 3); H = P[:, 1].max(); S = np.concatenate([(T[:, 0] * (1 - u - v) + T[:, 1] * u + T[:, 2] * v) for u in np.linspace(0, 1, 6) for v in np.linspace(0, 1, 6) if u + v <= 1.001])
    fz = S[S[:, 1] < 0.1 * H][:, 2]; a, b = fz.min(), fz.max()
    for _ in range(12):
        m = np.abs(fz - a) < np.abs(fz - b)
        if m.any() and (~m).any(): a, b = fz[m].mean(), fz[~m].mean()
    fx = np.abs(S[S[:, 1] < 0.1 * H][:, 0]).mean(); mid = S[(S[:, 2] > a + 0.3 * (b - a)) & (S[:, 2] < a + 0.7 * (b - a)) & (np.abs(S[:, 0]) < max(fx, 0.03))]
    by = min(max(mid[:, 1].min() if len(mid) else 0.45 * H, 0.14 * H), 0.62 * H)
    for k in (0.36, 0.51, 0.66, 0.95): T, lab = slice_y(T, lab, by * k)
    return T, lab

def far_cut(T, lab, kind):   # the light version drawn far off: always the whole thing, in far fewer faces
    r = np.abs(T.reshape(-1, 3)).max() * 1.5; M0 = masks(T, r); b = 240 if kind.startswith("bldg") else 170 if kind.startswith("car_") else 60 if kind in PLANTS else 130
    for _ in range(5):
        if b > len(T) * 0.75: return None
        D, dl = decimate(T, lab, b); M = masks(D, r)
        iou = min((x & y).sum() / max(1, (x | y).sum()) for x, y in zip(M0, M))
        if iou > (0.7 if kind in PLANTS else 0.9 if kind.startswith(FAR_BIG) else 0.72): break
        b *= 1.35
    return D, dl

def make_parts(T, lab, groups, m, name):   # one part for each color, a very big one in a few pieces
    parts = []
    coat = int(np.argmax([g[1] for g in groups]))
    if m.get("body"): coat = int(np.argmin([sum((a - b) ** 2 for a, b in zip(g[0], m["body"])) for g in groups]))   # the body named by its color, when the biggest area is not it
    Hm = T.reshape(-1, 3)[:, 1].max()
    marks = [g for g in range(len(groups)) if groups[g][0][0] > 240 and groups[g][0][1] < 15]
    sels = []
    for g in range(len(groups)):
        sel = lab == g
        if not sel.any(): continue
        if g in marks and len(marks) == 1:   # one plain material: cut it in height bands, each painted from the built look at its height
            cy = T[:, :, 1].mean(1) / max(Hm, 1e-6)
            for a, b in ((-1, 0.45), (0.45, 0.72), (0.72, 2)):
                s2 = sel & (cy >= a) & (cy < b)
                if s2.sum() >= 2: sels.append((g, s2))
        else: sels.append((g, sel))
    for g, sel in sels:
        ix = np.nonzero(sel)[0]
        if len(ix) > 900: ix = ix[np.argsort(T[ix][:, :, 1].mean(1), kind="stable")]   # a very big part goes in as a few, bottom to top
        for piece in np.array_split(ix, len(ix) // 900 + 1):
            V, I, tf = part_mesh(T[piece])
            if len(V) > 2000: raise SystemExit(f"too many corners {name} {len(V)}")
            col = tuple(int(round(x)) for x in groups[g][0])
            role = 1 if g == coat else 0
            if col[0] > 240 and col[1] < 15:   # a marker color: role 2 plus where it sits, from 0 at the feet to 250 at the top
                role = 2; col = (int(min(250, max(0, V[:, 1].mean() / max(1e-6, T.reshape(-1, 3)[:, 1].max()) * 250))), 0, 0)
            parts.append((V, I, tf, col, role))
    return parts

def one(a):   # one model, start to end
    m, cfg, root, out_prev = a
    src = os.path.join(root, "assets_src", m["file"])
    T, C = read_glb(src) if src.endswith(".glb") else read_obj(src, os.path.join(root, "assets_src", m["tex"]) if m.get("tex") else None, m.get("names"))
    if m.get("drop_ground"):   # a lawn or sidewalk tile under a building: flat faces at the very bottom go
        y = T[:, :, 1]; y0, y1 = y.min(), y.max()
        keep = y.max(1) - y0 > m["drop_ground"] * (y1 - y0)
        T, C = T[keep], C[keep]
    if m["name"].startswith("n_") and (m["kind"].startswith(("car_", "bldg", "barn", "cabin")) or m["kind"] == "parkboat"): T = squared(T, m["kind"].startswith("car_") or m["kind"] == "parkboat")
    T = normalize(T, m.get("yaw", 0), m.get("up", "y"), "h" if m.get("obj") else "l")
    if np.einsum("ij,ij->i", T[:, 0], np.cross(T[:, 1], T[:, 2])).sum() < 0: T = T[:, [0, 2, 1]]   # inside out in its source: turn every face around
    T, C = undouble(T, C)
    T, C, nflip, _ = face_out(T, C)   # then each face that still looks inward
    A = tri_area(T)
    keep = A > 1e-9
    T, C, A = T[keep], C[keep], A[keep]
    lab, groups = color_groups(C, A, m.get("colors", 6))
    bud = m.get("budget", cfg.get("budget", 320)); T, lab, hw, ha, iou = cut(T, lab, bud, m.get("most", max(500, bud * 2.2)))
    C = np.array([groups[g][0] for g in lab])
    A = tri_area(T)
    name = m["name"]
    preview(T, C, os.path.join(out_prev, name + ".png")); np.savez_compressed(os.path.join(out_prev, name + ".npz"), T=T.astype(np.float32), C=C.astype(np.float32))
    if iou < 0.7 or ha > 2: print("left out, it does not match its source:", name, f"{iou:.2f} {ha:.1f}", flush=True); return None
    far = far_cut(T, lab, m["kind"]) if m["kind"].startswith(FAR_KINDS) or not m.get("obj") else None
    if not m.get("obj") and not m.get("lie") and not m["kind"].startswith(FAR_BIG): T, lab = leg_cuts(T, lab)
    parts = make_parts(T, lab, groups, m, name)
    fparts = make_parts(far[0], far[1], groups, m, name) if far else []
    P = T.reshape(-1, 3)
    H = P[:, 1].max(); W = P[:, 0].max() - P[:, 0].min()
    front = P[P[:, 2] > 0.3]; head = front[:, 1].max() / H if len(front) else 0
    print(f"{name:24s} {m['kind']:9s} tris {len(T):4d} parts {len(parts)} height {H:.2f} width {W:.2f} head {head:.2f}  turned {nflip:4d} holes {hw:4.1f} {ha:4.1f} outline {iou:.3f} far {sum(len(q[1]) for q in fparts)}", flush=True)
    return name, m["kind"], parts, fparts, H, 1 if m.get("obj") else 2 if m.get("lie") else 0

def main():
    cfg = json.load(open(sys.argv[1]))
    root = os.path.dirname(os.path.abspath(sys.argv[1])) + "/.."
    out_prev = os.path.join(root, "assets_src", "preview"); os.makedirs(out_prev, exist_ok=True)
    from multiprocessing import Pool
    with Pool() as pool: models = pool.map(one, [(m, cfg, root, out_prev) for m in cfg["models"]], chunksize=1)
    models = [m for m in models if m]
    with open(os.path.join(root, "src", "gr_models.h"), "w") as f:
        f.write("// Made by tools/mdl_conv.py from free models, see MODEL_CREDITS.md. Each model faces +Z, feet at 0, length 1.\n")
        f.write("// Corners are in 1/16384 of the length. role 1: the main coat, which takes each look's own color. role 2: no color of its own, r is its height in 250ths, painted from the built look's part at that height.\n")
        f.write("typedef struct { uint16_t nv, nt; const int16_t *v; const uint16_t *t; const uint8_t *tf; uint8_t r, g, b, role; } HPart;\n")
        f.write("typedef struct { const char *name, *kind; uint8_t np, obj; const HPart *p; uint8_t fnp; const HPart *fp; } HModel;   // obj 1: a thing, height 1 instead of length 1. obj 2: an animal lying down, sized by its length and never bent at the legs or head\n")
        def put(tag, parts):
            for pi, (V, I, tf, col, role) in enumerate(parts):
                q = np.clip(np.round(V * 16384), -32767, 32767).astype(int).ravel()
                f.write(f"static const int16_t {tag}_{pi}v[] = {{{','.join(map(str, q))}}};\n")
                f.write(f"static const uint16_t {tag}_{pi}t[] = {{{','.join(map(str, I.ravel()))}}};\n")
                f.write(f"static const uint8_t {tag}_{pi}f[] = {{{','.join(map(str, tf))}}};\n")
            if parts: f.write(f"static const HPart {tag}p[] = {{" + ",".join(f"{{{len(V)},{len(I)},{tag}_{pi}v,{tag}_{pi}t,{tag}_{pi}f,{c[0]},{c[1]},{c[2]},{r}}}" for pi, (V, I, tf, c, r) in enumerate(parts)) + "};\n")
        for mi, (name, kind, parts, fparts, H, ob) in enumerate(models): put(f"hm{mi}", parts); put(f"hf{mi}", fparts)
        f.write("// fp, fnp: the light version for far off, the same whole thing in far fewer faces.\n")
        f.write("static const HModel HMODELS[] = {" + ",".join(f'{{"{n}","{k}",{len(p)},{ob},hm{i}p,{len(fp)},{f"hf{i}p" if fp else 0}}}' for i, (n, k, p, fp, H, ob) in enumerate(models)) + "};\n")
        f.write(f"#define NHMODEL {len(models)}\n")

if __name__ == "__main__": main()
