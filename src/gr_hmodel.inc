// Grode Road: models made from free low-poly models (gr_models.h, made by tools/mdl_conv.py, credits in MODEL_CREDITS.md).
// Detail Low keeps the built shapes. Medium and up draw these up close. Every look of a kind picks one of the free models
// and bends it its own way: legs longer or shorter, body longer, stockier or slimmer, neck and head higher or lower, head
// bigger or smaller, and some graze with the head down, each by its own amount, so no two match. The coat takes the color
// of the built look it stands in for, so the herds keep their mix of coats. Included by gr_world.inc after gr_life.inc.
#include "gr_models.h"

static Model *lib_hi[P_COUNT];
static uint16_t lib_hi_nv[P_COUNT];
static const struct { const char *k; uint8_t t, graze; float leg, neck; } HKIND[] = {
    {"cow", P_COW, 1, 0.12f, 0.12f}, {"sheep", P_SHEEP, 1, 0.14f, 0.1f}, {"horse", P_HORSE, 1, 0.1f, 0.14f}, {"goat", P_GOAT, 1, 0.12f, 0.12f},
    {"pig", P_PIG, 0, 0.12f, 0.08f}, {"deer", P_DEER, 1, 0.1f, 0.14f}, {"rabbit", P_RABBIT, 0, 0.1f, 0.12f}, {"dog", P_DOG, 0, 0.16f, 0.12f},
    {"cat", P_CAT, 0, 0.12f, 0.1f}, {"lizard", P_LIZARD, 0, 0.0f, 0.06f}, {"ostrich", P_OSTRICH, 1, 0.1f, 0.14f}, {"camel", P_CAMEL, 0, 0.1f, 0.12f},
    {"llama", P_LLAMA, 1, 0.1f, 0.14f}, {"bear", P_BEAR, 0, 0.1f, 0.08f}, {"zebra", P_ZEBRA, 1, 0.1f, 0.12f}, {"giraffe", P_GIRAFFE, 0, 0.1f, 0.14f},
    {"elephant", P_ELEPHANT, 0, 0.1f, 0.08f},
    // things: leg is how much the lower part (a trunk, a post) stretches, neck how much the top widens or narrows
    {"tree", P_TREE, 0, 0.18f, 0.16f}, {"pine", P_PINE, 0, 0.18f, 0.14f}, {"palm", P_PALM, 0, 0.2f, 0.14f}, {"cactus", P_CACTUS, 0, 0.18f, 0.14f},
    {"birch", P_BIRCH, 0, 0.18f, 0.14f}, {"autumn", P_AUTUMN, 0, 0.18f, 0.16f}, {"acacia", P_ACACIA, 0, 0.16f, 0.16f}, {"joshua", P_JOSHUA, 0, 0.18f, 0.16f},
    {"yucca", P_YUCCA, 0, 0.14f, 0.14f}, {"rock", P_ROCK, 0, 0.2f, 0.2f}, {"boulder", P_BOULDER, 0, 0.2f, 0.2f}, {"hay", P_HAY, 0, 0.1f, 0.1f},
    {"lamp", P_LAMP, 0, 0.08f, 0.04f}, {"hydrant", P_HYDRANT, 0, 0.08f, 0.06f}, {"mailbox", P_MAILBOX, 0, 0.12f, 0.06f}, {"cone", P_CONE, 0, 0.08f, 0.06f},
    {"barrel", P_BARREL, 0, 0.06f, 0.06f}, {"dumpster", P_DUMPSTER, 0, 0.06f, 0.06f}, {"umbr", P_UMBR, 0, 0.12f, 0.12f}, {"tumble", P_TUMBLE, 0, 0.15f, 0.15f},
    {"fuel", P_FUEL, 0, 0.06f, 0.04f}, {"logs", P_LOGS, 0, 0.1f, 0.1f},
    {"barn", P_BARN, 0, 0.02f, 0.02f}, {"silo", P_SILO, 0, 0.08f, 0.04f}, {"wtower", P_WTOWER, 0, 0.08f, 0.04f},  {"windmill", P_WINDMILL, 0, 0.08f, 0.02f},
};
static inline float hsmooth(float a, float b, float x) { float t = (x - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
typedef struct { float kl, kb, kg, kn, kh, graze, H, leg, hz, hy; } HMorph;
static v3 hm_bend(const HMorph *m, v3 p) {   // p in model units: length 1 from z -0.5 to 0.5, feet at y 0, height H
    float x = p.x, y = p.y, z = p.z, H = m->H, legl = m->leg;
    float wh = hsmooth(0.12f, 0.32f, z) * hsmooth(0.4f * H, 0.65f * H, y);   // the head and neck: in front and high up
    if (m->graze > 0) {   // head down to the grass, turned about the top of the chest
        float a = -m->graze * hsmooth(0.12f, 0.3f, z), py = 0.62f * H, pz = 0.18f;
        float dy = y - py, dz = z - pz, ca = cosf(a), sa = sinf(a);
        float ny = py + dy * ca + dz * sa, nz = pz - dy * sa + dz * ca;
        if (z > pz) { y = ny; z = nz; }
    }
    if (wh > 0) {   // a bigger or smaller head, then higher or lower
        float k = 1 + (m->kh - 1) * wh;
        x *= k; y = m->hy + (y - m->hy) * k; z = m->hz + (z - m->hz) * k;
        y += (m->kn - 1) * (y - 0.5f * H) * wh;
    }
    float sb = hsmooth(legl * 0.7f, legl, y) * (1 - wh);   // the body: stockier or slimmer
    x *= 1 + (m->kg - 1) * sb;
    float yc = (legl + 0.85f * H) * 0.5f;
    y += (y - yc) * (m->kg - 1) * 0.5f * sb;
    z = z < -0.2f ? z - 0.2f * (m->kb - 1) : z > 0.2f ? z + 0.2f * (m->kb - 1) : z * m->kb;   // longer or shorter in the middle
    y = y < legl ? y * m->kl : y + legl * (m->kl - 1);   // legs
    if (y < 0) y = 0;
    return V3(x, y, z);
}
static v3 hm_bend_obj(const HMorph *m, v3 p) {   // a thing: height 1, the lower part stretches, the top widens, a little wider one way than the other
    float lo = 0.35f, x = p.x, y = p.y, z = p.z;
    float wt = hsmooth(lo * 0.8f, lo * 1.3f, y);
    float kw = 1 + (m->kn - 1) * wt;
    x *= kw * m->kg; z *= kw * (2 - m->kg) * m->kb;
    y = y < lo ? y * m->kl : y + lo * (m->kl - 1);
    y *= m->kh;
    return V3(x, y, z);
}
static void hm_old_size(int type, int v, float *L, float *H, float *Wd, rgb_t *coat) {   // the built look's length, height, width across and body color
    const Model *md = &lib[type][v % (lib_nv[type] ? lib_nv[type] : 1)];
    float z0 = 1e9f, z1 = -1e9f, x0 = 1e9f, x1 = -1e9f, y1 = 0, big = 0;
    *coat = md->n ? md->p[0].col : C3(160, 140, 120);
    for (int i = 0; i < md->n; i++) {
        const MPart *q = &md->p[i];
        float vol = q->s[0] * q->s[1] * q->s[2];
        if (vol > big) { big = vol; *coat = q->col; }
        for (int k = 0; k < q->m->nv; k++) {
            const float *a = &q->m->v[k * 3];
            float lx = a[0] * q->s[0], ly = a[1] * q->s[1], lz = a[2] * q->s[2];
            float wx = q->R[0] * lx + q->R[1] * ly + q->R[2] * lz + q->o[0], wy = q->R[3] * lx + q->R[4] * ly + q->R[5] * lz + q->o[1], wz = q->R[6] * lx + q->R[7] * ly + q->R[8] * lz + q->o[2];
            if (wx < x0) x0 = wx;
            if (wx > x1) x1 = wx;
            if (wz < z0) z0 = wz;
            if (wz > z1) z1 = wz;
            if (wy > y1) y1 = wy;
        }
    }
    *L = z1 > z0 ? z1 - z0 : 1; *H = y1 > 0 ? y1 : 1; *Wd = fmaxf(*L, x1 > x0 ? x1 - x0 : 1);
}
// Natural coats for each animal: each look picks a main coat and a second color, and some looks wear the second as patches.
// Zebras and giraffes keep their own markings.
static const uint8_t COATS[][8][3] = {
    [0] = {{30, 30, 32}, {110, 65, 35}, {235, 230, 225}, {180, 130, 80}, {140, 60, 40}, {60, 45, 35}},                                   // cow
    [1] = {{235, 230, 215}, {225, 210, 180}, {40, 38, 36}, {110, 80, 55}, {150, 148, 140}, {245, 240, 230}},                              // sheep
    [2] = {{110, 60, 30}, {150, 80, 40}, {35, 30, 30}, {150, 150, 150}, {215, 180, 110}, {225, 222, 215}, {170, 140, 95}, {80, 50, 30}},   // horse
    [3] = {{235, 232, 225}, {120, 80, 50}, {40, 36, 34}, {190, 150, 100}, {140, 140, 135}, {170, 110, 60}},                               // goat
    [4] = {{235, 170, 160}, {240, 195, 185}, {45, 40, 40}, {120, 80, 60}, {225, 150, 140}},                                               // pig
    [5] = {{150, 100, 60}, {130, 90, 55}, {170, 120, 75}, {110, 80, 50}, {160, 115, 80}},                                                 // deer
    [6] = {{235, 232, 225}, {140, 135, 130}, {120, 85, 55}, {40, 36, 34}, {190, 150, 105}, {225, 205, 170}, {95, 90, 88}},                // rabbit
    [7] = {{205, 160, 90}, {35, 32, 30}, {110, 70, 40}, {230, 225, 215}, {190, 150, 100}, {140, 135, 130}, {160, 80, 40}, {225, 205, 170}}, // dog
    [8] = {{30, 30, 32}, {235, 232, 225}, {130, 130, 135}, {215, 130, 50}, {225, 200, 160}, {120, 90, 60}, {70, 70, 75}, {180, 180, 185}},  // cat
    [9] = {{90, 140, 60}, {130, 100, 60}, {110, 130, 100}, {180, 110, 50}, {70, 110, 90}},                                                // lizard
    [10] = {{40, 38, 36}, {120, 100, 85}, {90, 80, 72}},                                                                                  // ostrich
    [11] = {{200, 160, 110}, {180, 140, 95}, {215, 180, 130}, {160, 120, 80}},                                                            // camel
    [12] = {{235, 232, 225}, {120, 80, 50}, {40, 36, 34}, {190, 150, 105}, {225, 205, 170}, {140, 135, 130}},                             // llama
    [13] = {{100, 65, 40}, {30, 28, 28}, {150, 90, 50}, {70, 45, 30}},                                                                    // bear
    [16] = {{130, 125, 120}, {110, 105, 100}, {150, 145, 140}, {120, 112, 105}},                                                          // elephant
};
// Cat coats from math. Smooth random blotches (value noise: random heights on a 3D grid, blended between the corners) and
// stripe waves paint each face, so every cat gets its own markings, in the real patterns at about their real shares.
static float cn_c(int x, int y, int z, uint32_t s) { return (hash3((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u, (uint32_t)z, s) & 0xFFFF) / 65535.0f; }
static float cnoise(float x, float y, float z, uint32_t s) {
    int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
    float fx = x - ix, fy = y - iy, fz = z - iz;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    float a = cn_c(ix, iy, iz, s) + (cn_c(ix + 1, iy, iz, s) - cn_c(ix, iy, iz, s)) * fx, b = cn_c(ix, iy + 1, iz, s) + (cn_c(ix + 1, iy + 1, iz, s) - cn_c(ix, iy + 1, iz, s)) * fx;
    float c = cn_c(ix, iy, iz + 1, s) + (cn_c(ix + 1, iy, iz + 1, s) - cn_c(ix, iy, iz + 1, s)) * fx, d = cn_c(ix, iy + 1, iz + 1, s) + (cn_c(ix + 1, iy + 1, iz + 1, s) - cn_c(ix, iy + 1, iz + 1, s)) * fx;
    float e = a + (b - a) * fy, f = c + (d - c) * fy;
    return e + (f - e) * fz;
}
enum { CP_SOLID, CP_TABBY, CP_CALICO, CP_TORTIE, CP_TUX, CP_BI, CP_POINT, CP_SPOT, CP_VAN,
       CP_SADDLE, CP_TRI, CP_MERLE, CP_BRINDLE, CP_DALM, CP_COWPATCH, CP_BELT, CP_PINTO, CP_APPY, CP_SOCKS, CP_PATCH, CP_FACE, CP_N };
// Each kind's patterns, each 5 in 100, about as common as on real animals. A kind not listed keeps its coat plain.
static const uint8_t CP_SHARE[17][20] = {
    [0] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_COWPATCH, CP_COWPATCH, CP_COWPATCH, CP_COWPATCH, CP_COWPATCH, CP_COWPATCH, CP_COWPATCH, CP_COWPATCH, CP_BELT, CP_BELT, CP_FACE, CP_FACE, CP_FACE, CP_SOCKS, CP_PATCH},   // cow
    [2] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOCKS, CP_SOCKS, CP_SOCKS, CP_SOCKS, CP_SOCKS, CP_PINTO, CP_PINTO, CP_PINTO, CP_PINTO, CP_APPY, CP_APPY, CP_FACE},   // horse
    [3] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_BI, CP_BI, CP_BI, CP_FACE},   // goat
    [4] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_BELT, CP_BELT, CP_BELT, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH},   // pig
    [6] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_BI, CP_BI, CP_BI, CP_BI, CP_BI, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH},   // rabbit
    [7] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SADDLE, CP_SADDLE, CP_TRI, CP_TRI, CP_TRI, CP_MERLE, CP_BRINDLE, CP_BRINDLE, CP_DALM, CP_BI, CP_BI, CP_BI, CP_SOCKS, CP_SOCKS, CP_PATCH},   // dog
    [8] = {CP_TABBY, CP_TABBY, CP_TABBY, CP_TABBY, CP_TABBY, CP_TABBY, CP_SOLID, CP_SOLID, CP_SOLID, CP_BI, CP_BI, CP_BI, CP_TUX, CP_TUX, CP_CALICO, CP_CALICO, CP_TORTIE, CP_POINT, CP_SPOT, CP_VAN},   // cat
    [12] = {CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_SOLID, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_PATCH, CP_BI, CP_FACE},   // llama
};
// The face's slot: 0 the coat, 7 the coat dark, 8 the second color dark, 9 black, 10 white. p is the face middle in model units
// (length 1, feet at 0, head toward +z), H the height, ny how much the face points up.
static int coat_slot(int pat, v3 p, float H, float ny, uint32_t s) {
    float y = p.y / H, z = p.z, x = p.x;
    float n1 = cnoise(x * 5 + 3.1f, p.y * 5, z * 5, s), n2 = cnoise(x * 4, p.y * 4 + 7.7f, z * 4, s ^ 0x9E37u), nf = cnoise(x * 11, p.y * 11, z * 11, s ^ 0x51u);
    bool under = ny < -0.35f || (y < 0.5f && z > 0.22f && ny < 0.3f), paw = y < 0.12f, tail = z < -0.36f, head = z > 0.3f && y > 0.5f;
    switch (pat) {
    case CP_TABBY: {   // stripes round the body, rings on legs and tail, a paler belly
        if (under) return 0;
        float w = tail ? sinf(z * 52 + n1 * 3) : y < 0.38f ? sinf(p.y * 48 + n1 * 2) : head ? sinf(x * 70 + n1 * 2) : sinf(z * 34 + n1 * 5 + fabsf(x) * 6);
        return w > 0.3f ? 7 : 0;
    }
    case CP_CALICO:   // white with big orange and black blotches, more on the back and head
        if (under || paw) return 10;
        if (n1 + 0.45f * y - (y < 0.35f ? 0.25f : 0) > 0.72f) return n2 > 0.5f ? 0 : 9;
        return 10;
    case CP_TORTIE: return nf * 0.6f + n1 * 0.4f > 0.52f ? 0 : 9;   // black and orange mottled all over
    case CP_TUX:   // black with a white chest, belly, paws and chin
        return under || paw || (z > 0.42f && y < 0.72f) ? 10 : 9;
    case CP_BI:   // white below, the coat on the back, head and tail, with a soft blotchy edge
        return tail || y + 0.3f * (n1 - 0.5f) > 0.62f ? (under ? 10 : 0) : 10;
    case CP_POINT: {   // pale body, dark face, ears, legs and tail
        float d = fmaxf(fmaxf((z - 0.36f) * 6, (0.3f - y) * 4), fmaxf((-0.34f - z) * 6, (y - 0.9f) * 8));
        return d + 0.4f * (n1 - 0.5f) > 0.2f ? 8 : 0;
    }
    case CP_SPOT: return !under && cnoise(x * 14, p.y * 14, z * 14, s ^ 0x77u) > 0.66f ? 7 : 0;   // dark spots
    case CP_VAN: return (head && y > 0.7f) || tail ? 0 : 10;   // white with color only on the head top and tail
    case CP_SADDLE: return !under && y > 0.62f && z > -0.32f && z < 0.24f && !head ? 9 : 0;   // a black saddle on the back
    case CP_TRI: return under || paw || (z > 0.46f && y < 0.75f) || (tail && z < -0.48f) ? 10 : !under && y > 0.6f && z > -0.32f && z < 0.24f && !head ? 9 : 0;   // white, black saddle, tan
    case CP_MERLE: return under && n2 > 0.55f ? 10 : n1 * 0.5f + nf * 0.5f > 0.58f ? 9 : 0;   // a mottled coat with black blotches
    case CP_BRINDLE: return !under && sinf(z * 38 + n1 * 9 + p.y * 6) > 0.45f ? 7 : 0;   // dark wavy streaks
    case CP_DALM: return cnoise(x * 16, p.y * 16, z * 16, s ^ 0x33u) > 0.68f ? 9 : 10;   // white with black spots
    case CP_COWPATCH: return cnoise(x * 3.6f, p.y * 3.6f, z * 3.6f, s ^ 0x44u) + (under ? -0.2f : 0) > 0.5f ? 0 : 10;   // white with big blotches of the coat
    case CP_BELT: return z > -0.16f && z < 0.12f && y > 0.3f ? 10 : 0;   // a white band round the middle
    case CP_PINTO: return n2 + (y < 0.3f ? 0.15f : 0) > 0.6f ? 10 : 0;   // big white blotches
    case CP_APPY: return z < -0.05f && y > 0.5f + 0.1f * n1 ? (cnoise(x * 15, p.y * 15, z * 15, s ^ 0x66u) > 0.62f ? 9 : 10) : 0;   // a white spotted rump
    case CP_SOCKS: return paw || y < 0.1f + 0.12f * n1 || (z > 0.44f && fabsf(x) < 0.035f && y > 0.55f) ? 10 : 0;   // white socks and a blaze
    case CP_PATCH: return n1 > 0.62f ? 5 : 0;   // blotches of the second color
    case CP_FACE: return head || (z > 0.4f && y > 0.45f) ? 10 : under && n2 > 0.5f ? 10 : 0;   // a white face
    }
    return 0;
}
#include "gr_rig.inc"
static MPart *hm_parts(const HPart *h, int n, float sx, float sy, float sz) {   // a free model's parts at a size
    MPart *out = xalloc(sizeof(MPart) * (size_t)n);
    for (int j = 0; j < n; j++) {
        const HPart *hp = &h[j];
        Mesh *ms = xalloc(sizeof *ms);
        ms->nv = hp->nv; ms->nt = hp->nt; ms->box = false; ms->t = (uint16_t *)hp->t; ms->tf = (uint8_t *)hp->tf;
        ms->v = xalloc((size_t)hp->nv * 12);
        for (int k = 0; k < hp->nv; k++) { ms->v[k * 3] = hp->v[k * 3] / 16384.0f * sx; ms->v[k * 3 + 1] = hp->v[k * 3 + 1] / 16384.0f * sy; ms->v[k * 3 + 2] = hp->v[k * 3 + 2] / 16384.0f * sz; }
        MPart *q = &out[j];
        q->m = ms; q->R[0] = q->R[4] = q->R[8] = 1; q->s[0] = q->s[1] = q->s[2] = 1;
        q->col = q->col2 = C3(hp->r, hp->g, hp->b); q->role = hp->role == 1 ? 1 : 0;
    }
    return out;
}
// Kinds whose built looks are kept too: this many in ten of their looks stay as built.
static int hk_keep(int t) { return t == P_BARN || t == P_SILO || t == P_WTOWER || t == P_WINDMILL ? 3 : 0; }
static void build_hi(void) {
    for (unsigned ki = 0; ki < sizeof HKIND / sizeof HKIND[0]; ki++) {
        load_step(24 + (int)(ki < 17 ? ki : 17) * 66 / 17);   // the 17 animals come first and take the most time
        int type = HKIND[ki].t, ids[64], n = 0;
        for (int i = 0; i < NHMODEL && n < 64; i++) if (!strcmp(HMODELS[i].kind, HKIND[ki].k)) ids[n++] = i;
        if (!n || !lib_nv[type]) continue;
        int nv = lib_nv[type];
        lib_hi[type] = xalloc(sizeof(Model) * (size_t)nv);
        lib_hi_nv[type] = (uint16_t)nv;
        if (is_animal(type)) lib_hi_an[type] = xalloc(sizeof(HAnim) * (size_t)nv);
        for (int v = 0; v < nv; v++) {
            uint32_t h = hash3((uint32_t)type, (uint32_t)v, 0x4D0Du);
            if (h % 10 < (uint32_t)hk_keep(type)) { lib_hi[type][v] = lib[type][v]; continue; }
            const HModel *hm = &HMODELS[ids[(v + (h >> 20)) % (uint32_t)n]];
            HMorph mo;
            float r[6];
            for (int k = 0; k < 6; k++) r[k] = (hash3(h, (uint32_t)k, 7u) & 0xFFFF) / 32767.5f - 1;   // -1 to 1 each
            mo.kl = 1 + r[0] * HKIND[ki].leg * 1.5f; mo.kb = 1 + r[1] * 0.18f; mo.kg = 1 + r[2] * 0.2f;   // legs, body length, stockiness
            mo.kn = 1 + r[3] * HKIND[ki].neck * 1.5f; mo.kh = 1 + r[4] * 0.18f;   // neck height, head size
            mo.graze = HKIND[ki].graze && v % 3 == 0 ? 0.55f + 0.25f * fabsf(r[5]) : 0;
            float hH = 0, hz = 0, hy = 0; int hn = 0;   // its height, and the middle of its head
            for (int i = 0; i < hm->np; i++) for (int k = 0; k < hm->p[i].nv; k++) { float y = hm->p[i].v[k * 3 + 1] / 16384.0f; if (y > hH) hH = y; }
            if (type == P_GOAT && hH > 1.25f) { hH *= 0.6f; mo.graze = 0; mo.kn = mo.kh = 1; }   // most of its height is horns, it is sized and shaped by its body
            for (int i = 0; i < hm->np; i++) for (int k = 0; k < hm->p[i].nv; k++) {
                float y = hm->p[i].v[k * 3 + 1] / 16384.0f, z = hm->p[i].v[k * 3 + 2] / 16384.0f;
                if (z > 0.3f && y > 0.55f * hH) { hz += z; hy += y; hn++; }
            }
            mo.H = hH; mo.leg = 0.45f * hH; mo.hz = hn ? hz / hn : 0.4f; mo.hy = hn ? hy / hn : 0.8f * hH;
            float oL, oH, oW; rgb_t coat;
            hm_old_size(type, v, &oL, &oH, &oW, &coat);
            float sc = 0.5f * (oL + oH / (hH > 0.05f ? hH : 0.05f));   // as long and as tall as the built look, on average
            { float rh = sc * hH / (oH > 0.01f ? oH : 0.01f); if (rh < 0.88f) sc *= 0.88f / rh; else if (rh > 1.12f) sc *= 1.12f / rh; }   // never more than 12% shorter or taller than the built look
            if (hm->obj == 2) {   // lying down: as long as the built look, a little longer or rounder, legs and head left as they are
                sc = oL; mo.kl = mo.kn = mo.kh = 1; mo.graze = 0; mo.kg = 1 + r[2] * 0.08f; mo.kb = 1 + r[1] * 0.08f;
            }
            if (hm->obj == 1) {   // a thing: as tall as the built look, and near as wide
                float hw = 0;
                for (int i = 0; i < hm->np; i++) for (int k = 0; k < hm->p[i].nv; k++) { float x = fabsf(hm->p[i].v[k * 3] / 16384.0f), z = fabsf(hm->p[i].v[k * 3 + 2] / 16384.0f); hw = fmaxf(hw, fmaxf(x, z)); }
                sc = 0.75f * oH + 0.25f * (hw > 0.02f ? oW / (2 * hw) : oH);
                mo.kg = 1 + r[2] * 0.08f; mo.kb = 1 + r[1] * 0.08f; mo.kh = 1 + r[4] * 0.06f; mo.graze = 0;
            }
            rgb_t c1 = coat, c2 = coat; bool patch = false;   // the animal's coat, and a second color for patches
            if (is_animal(type)) {
                const uint8_t (*pl)[3] = COATS[type - P_COW];
                int np = 0; while (np < 8 && (pl[np][0] | pl[np][1] | pl[np][2])) np++;
                if (np) {
                    int a = (int)((h >> 3) % (uint32_t)np), b2 = (int)((h >> 11) % (uint32_t)np);
                    if (b2 == a) b2 = (a + 1) % np;
                    float sh = 0.88f + 0.24f * ((h >> 24) & 255) / 255.0f;
                    c1 = cscale(C3(pl[a][0], pl[a][1], pl[a][2]), sh); c2 = C3(pl[b2][0], pl[b2][1], pl[b2][2]);
                    patch = np > 1 && (h >> 19) % 3 == 0;
                }
            }
            int pat = -1;   // the coat pattern, and the coat colors that go with it
            if (is_animal(type) && CP_SHARE[type - P_COW][19]) pat = CP_SHARE[type - P_COW][(h >> 5) % 20];
            if (pat == CP_SOLID) pat = -1;
            if (pat >= 0 && CR(c1) + CG(c1) + CB(c1) > 560 && (pat == CP_COWPATCH || pat == CP_PINTO || pat == CP_BELT || pat == CP_FACE || pat == CP_SOCKS || pat == CP_BI)) c1 = cscale(C3(60, 45, 35), 1);   // white marks need a darker coat
            if (pat >= 0) patch = false;
            if (type == P_CAT && pat >= 0) {
                static const rgb_t TAB[4] = {C3(120, 90, 60), C3(205, 125, 55), C3(135, 135, 140), C3(180, 178, 175)}, BIC[5] = {C3(34, 30, 28), C3(130, 130, 135), C3(205, 125, 55), C3(120, 90, 60), C3(225, 200, 160)};
                float sh = 0.9f + 0.2f * ((h >> 24) & 255) / 255.0f;
                if (pat == CP_TABBY || pat == CP_SPOT) c1 = cscale(TAB[(h >> 9) % 4], sh);
                else if (pat == CP_CALICO || pat == CP_TORTIE) c1 = cscale(C3(210, 120, 50), sh);
                else if (pat == CP_BI || pat == CP_VAN) c1 = cscale(BIC[(h >> 9) % 5], sh);
                else if (pat == CP_POINT) { c1 = cscale(C3(232, 218, 195), sh); c2 = C3(95, 65, 48); }
                patch = false;
            }
            rgb_t coat0 = 0; for (int i = 0; i < hm->np; i++) if (hm->p[i].role == 1) coat0 = C3(hm->p[i].r, hm->p[i].g, hm->p[i].b);
            int tot = 0; for (int i = 0; i < hm->np; i++) tot += hm->p[i].nt;
            Model *M = &lib_hi[type][v];
            *M = lib[type][v];   // the same reach and height for hits and shadows
            M->p = xalloc(sizeof(MPart) * hm->np); M->n = hm->np; M->nph = 0;
            uint8_t painted[64] = {0};   // the parts that wear the coat pattern
            for (int i = 0; i < hm->np; i++) {
                const HPart *hp = &hm->p[i];
                Mesh *ms = xalloc(sizeof *ms);
                ms->nv = hp->nv; ms->nt = hp->nt; ms->box = false;
                ms->v = xalloc((size_t)hp->nv * 12);
                ms->t = (uint16_t *)hp->t; ms->tf = (uint8_t *)hp->tf;
                for (int k = 0; k < hp->nv; k++) {
                    v3 p0 = V3(hp->v[k * 3] / 16384.0f, hp->v[k * 3 + 1] / 16384.0f, hp->v[k * 3 + 2] / 16384.0f);
                    v3 p = hm->obj == 1 ? hm_bend_obj(&mo, p0) : hm_bend(&mo, p0);
                    ms->v[k * 3] = p.x * sc; ms->v[k * 3 + 1] = p.y * sc; ms->v[k * 3 + 2] = p.z * sc;
                }
                MPart *q = &M->p[i];
                memset(q, 0, sizeof *q);
                q->m = ms; q->R[0] = q->R[4] = q->R[8] = 1; q->s[0] = q->s[1] = q->s[2] = 1;
                rgb_t c = C3(hp->r, hp->g, hp->b);
                float j = 0.9f + 0.2f * ((hash3(h, (uint32_t)i, 11u) & 255) / 255.0f);
                int role = hp->role;
                if (role == 0 && coat0 && c1 != coat && hp->nt * 10 > tot && abs(CR(c) - CR(coat0)) + abs(CG(c) - CG(coat0)) + abs(CB(c) - CB(coat0)) < 60) role = 1;   // a big part near the coat's own color is coat too
                if (pat >= 0 && role) {   if (i < 64) painted[i] = 1;   // each face painted by the pattern. Where a pattern edge crosses a face, it is split in four for a finer edge
                    int cap_v = hp->nv + hp->nt * 3, cap_t = hp->nt * 4, nv2 = hp->nv, nt2 = 0;
                    float *vv = xalloc((size_t)cap_v * 12); uint16_t *t2 = xalloc((size_t)cap_t * 6); uint8_t *tf = xalloc((size_t)cap_t);
                    uint16_t *md = xalloc((size_t)hp->nt * 12);   // the two corners each halfway corner sits between
                    v3 *P0 = xalloc(sizeof(v3) * (size_t)cap_v);   // the corners before bending
                    for (int k = 0; k < hp->nv; k++) P0[k] = V3(hp->v[k * 3] / 16384.0f, hp->v[k * 3 + 1] / 16384.0f, hp->v[k * 3 + 2] / 16384.0f);
                    for (int k = 0; k < hp->nt; k++) {
                        const uint16_t *tt = &hp->t[k * 3];
                        v3 a = P0[tt[0]], b = P0[tt[1]], cc = P0[tt[2]];
                        v3 nn = vcross(vsub(b, a), vsub(cc, a)); float nl = vlen(nn), ny = nl > 1e-9f ? nn.y / nl : 0;
                        int sm = coat_slot(pat, vmul(vadd(vadd(a, b), cc), 1.0f / 3), hH, ny, h);
                        bool same = coat_slot(pat, vadd(vmul(a, 0.8f), vmul(vadd(b, cc), 0.1f)), hH, ny, h) == sm && coat_slot(pat, vadd(vmul(b, 0.8f), vmul(vadd(a, cc), 0.1f)), hH, ny, h) == sm
                                    && coat_slot(pat, vadd(vmul(cc, 0.8f), vmul(vadd(a, b), 0.1f)), hH, ny, h) == sm;
                        uint8_t e = hp->tf[k] & 7;
                        if (same || nv2 + 3 > 4096) { t2[nt2 * 3] = tt[0]; t2[nt2 * 3 + 1] = tt[1]; t2[nt2 * 3 + 2] = tt[2]; tf[nt2++] = (uint8_t)(e | sm << 4); continue; }
                        uint16_t ab = (uint16_t)nv2, bc = (uint16_t)(nv2 + 1), ca = (uint16_t)(nv2 + 2);
                        md[(nv2 - hp->nv) * 2] = tt[0]; md[(nv2 - hp->nv) * 2 + 1] = tt[1]; md[(nv2 - hp->nv) * 2 + 2] = tt[1]; md[(nv2 - hp->nv) * 2 + 3] = tt[2]; md[(nv2 - hp->nv) * 2 + 4] = tt[2]; md[(nv2 - hp->nv) * 2 + 5] = tt[0];
                        P0[ab] = vmul(vadd(a, b), 0.5f); P0[bc] = vmul(vadd(b, cc), 0.5f); P0[ca] = vmul(vadd(cc, a), 0.5f); nv2 += 3;
                        const uint16_t T4[4][3] = {{tt[0], ab, ca}, {ab, tt[1], bc}, {ca, bc, tt[2]}, {ab, bc, ca}};
                        const uint8_t E4[4] = {(uint8_t)((e & 1) | (e & 4)), (uint8_t)(e & 3), (uint8_t)(e & 6), 0};
                        for (int q4 = 0; q4 < 4; q4++) {
                            v3 m4 = vmul(vadd(vadd(P0[T4[q4][0]], P0[T4[q4][1]]), P0[T4[q4][2]]), 1.0f / 3);
                            memcpy(&t2[nt2 * 3], T4[q4], 6); tf[nt2++] = (uint8_t)(E4[q4] | coat_slot(pat, m4, hH, ny, h) << 4);
                        }
                    }
                    for (int k = 0; k < hp->nv; k++) { v3 pb = hm_bend(&mo, P0[k]); vv[k * 3] = pb.x * sc; vv[k * 3 + 1] = pb.y * sc; vv[k * 3 + 2] = pb.z * sc; }
                    for (int k = hp->nv; k < nv2; k++) for (int e = 0; e < 3; e++) vv[k * 3 + e] = 0.5f * (vv[md[(k - hp->nv) * 2] * 3 + e] + vv[md[(k - hp->nv) * 2 + 1] * 3 + e]);   // on the line between its two, so no crack opens
                    if (lib_hi_an[type]) {
                        HAnim *An = &lib_hi_an[type][v];
                        if (!An->mid) { An->mid = xalloc(sizeof(uint16_t *) * hm->np); An->nv0 = xalloc(sizeof(uint16_t) * hm->np); }
                        An->mid[i] = md; An->nv0[i] = hp->nv;
                    }
                    ms->nv = (uint16_t)nv2; ms->nt = (uint16_t)nt2; ms->v = vv; ms->t = t2; ms->tf = tf;
                    q->col = cscale(c1, j); q->col2 = c2;
                    continue;
                }
                if (role == 1 && hp->role == 0) q->col = q->col2 = cmix(c, c1, 0.85f);
                else if (hp->role == 2 && c1 != coat) q->col = q->col2 = cscale(patch && hp->r < 112 ? c2 : c1, j);   // an animal with no colors of its own: its coat, socks on some
                else if (hp->role == 2) {   // no color of its own: the built look's part nearest its height
                    const Model *od = &lib[type][v];
                    float want = hp->r / 250.0f * oH, bd = 1e9f;
                    c = coat;
                    for (int k = 0; k < od->n; k++) { float d = fabsf(od->p[k].o[1] - want); if (d < bd && !(od->p[k].f & PF_GLOW)) { bd = d; c = od->p[k].col; } }
                    q->col = q->col2 = cscale(c, j);
                } else if (hp->role) q->col = q->col2 = c1 == coat ? cmix(c, coat, 0.55f) : cmix(c, c1, 0.85f);
                else if (patch && hp->nt * 8 > tot && (CR(c) + CG(c) + CB(c)) > 120) q->col = q->col2 = cmix(c, c2, 0.8f);   // a big part in the second color: patches, socks or a pale belly
                else q->col = q->col2 = cscale(c, j);
            }
            if (hm->fnp) {   // its light version: bent and painted the same way
                M->fp = hm_parts(hm->fp, hm->fnp, 1, 1, 1); M->fn = hm->fnp;
                for (int i = 0; i < M->fn; i++) {
                    Mesh *fm = (Mesh *)M->fp[i].m; float *fv = fm->v;
                    for (int k = 0; k < M->fp[i].m->nv; k++) { v3 q3 = (hm->obj == 1 ? hm_bend_obj : hm_bend)(&mo, V3(fv[k * 3], fv[k * 3 + 1], fv[k * 3 + 2])); fv[k * 3] = q3.x * sc; fv[k * 3 + 1] = q3.y * sc; fv[k * 3 + 2] = q3.z * sc; }
                    const HPart *a = &hm->fp[i];
                    for (int j = 0; j < hm->np; j++) if (hm->p[j].r == a->r && hm->p[j].g == a->g && hm->p[j].b == a->b) {
                        M->fp[i].col = M->p[j].col; M->fp[i].col2 = M->p[j].col2;
                        if (j < 64 && painted[j]) {   // its pattern, a face at a time
                            uint8_t *tf = xalloc(a->nt);
                            for (int k = 0; k < a->nt; k++) {
                                v3 c3[3]; for (int e = 0; e < 3; e++) { const int16_t *r3 = &a->v[a->t[k * 3 + e] * 3]; c3[e] = V3(r3[0] / 16384.0f, r3[1] / 16384.0f, r3[2] / 16384.0f); }
                                v3 nn = vcross(vsub(c3[1], c3[0]), vsub(c3[2], c3[0])); float nl = vlen(nn);
                                tf[k] = (uint8_t)((a->tf[k] & 7) | coat_slot(pat, vmul(vadd(vadd(c3[0], c3[1]), c3[2]), 1.0f / 3), hH, nl > 1e-9f ? nn.y / nl : 0, h) << 4);
                            }
                            fm->tf = tf;
                        }
                        break;
                    }
                }
            } else { M->fp = NULL; M->fn = 0; }
            if (lib_hi_an[type] && hm->obj == 0) hi_anim_prep(&lib_hi_an[type][v], M, type);
            if (getenv("GR_FITLOG") && v < 4) {   // test: the free model's size against the built look
                float z0 = 1e9f, z1 = -1e9f, y1 = 0; for (int i = 0; i < M->n; i++) { const Mesh *m = M->p[i].m; for (int k = 0; k < m->nv; k++) { z0 = fminf(z0, m->v[k * 3 + 2]); z1 = fmaxf(z1, m->v[k * 3 + 2]); y1 = fmaxf(y1, m->v[k * 3 + 1]); } }
                SDL_Log("fit %-22s %-9s built L %.2f H %.2f  free L %.2f H %.2f  ratio L %.2f H %.2f", hm->name, HKIND[ki].k, oL, oH, z1 - z0, y1, (z1 - z0) / oL, y1 / oH);
            }   // standing animals move up close, lying ones stay still
        }
    }
}

// Free model looks for vehicles: each sized to its kind's built size, at most 15% off in width or height from an even scale, so it
// fits the roads, the hits and the handling of that kind. Built once at start. The built looks are never changed.
static void build_car_free(void) {
    static const struct { const char *k; int kind; } CK[] = {{"car_sedan", V_SEDAN}, {"car_hatch", V_HATCH}, {"car_suv", V_SUV}, {"car_sport", V_SPORT},
                                                            {"car_police", V_POLICE}, {"car_ambul", V_AMBUL}, {"car_bus", V_BUS}, {"car_wagon", V_WAGON}, {"car_pickup", V_PICKUP},
                                                            {"car_van", V_VAN}, {"car_box", V_BOXTRUCK}, {"car_rv", V_RV}, {"car_coupe", V_COUPE}, {"car_jeep", V_JEEP}, {"car_mini", V_MINI}, {"car_fire", V_FIRE}};
    static MPart tmp[48];
    MPart *c0 = cm; int n0 = cmn, cap0 = cmcap; uint32_t keep = rng; uint8_t lk = veh_look; veh_look = 0;
    for (unsigned ki = 0; ki < sizeof CK / sizeof CK[0]; ki++) {
        int kind = CK[ki].kind;
        float bl = 0, bw = 0, bh = 0;   // the built look's size, on average over a few
        for (int v = 0; v < 8; v++) { Dims d; rng = hash3((uint32_t)kind, (uint32_t)v, 7771u) | 1u; mset(tmp, 48); build_vehicle_parts(kind, &d); bl += d.hl * 0.25f; bw += d.hw * 0.25f; bh += d.hh / 8; }
        for (int i = 0; i < NHMODEL && car_free_n[kind] < CAR_FREE_MAX; i++) {
            const HModel *hm = &HMODELS[i];
            if (strcmp(hm->kind, CK[ki].k)) continue;
            float w0 = 1e9f, w1 = -1e9f, h1 = 0;
            for (int j = 0; j < hm->np; j++) for (int k = 0; k < hm->p[j].nv; k++) { float x = hm->p[j].v[k * 3] / 16384.0f, y = hm->p[j].v[k * 3 + 1] / 16384.0f; w0 = fminf(w0, x); w1 = fmaxf(w1, x); h1 = fmaxf(h1, y); }
            float u = bl, sx = fminf(fmaxf(bw / fmaxf(w1 - w0, 0.01f), u * 0.85f), u * 1.15f), sy = fminf(fmaxf(bh / fmaxf(h1, 0.01f), u * 0.85f), u * 1.15f);
            CarFree *cf = &car_free[kind][car_free_n[kind]++];
            memset(cf, 0, sizeof *cf);
            cf->livery = strstr(hm->name, "taxi") || strstr(hm->name, "cop") || strstr(hm->name, "ambul") || strstr(hm->name, "school");
            if (hm->np > 16) { SDL_Log("car model %s has %d parts, over 16", hm->name, hm->np); car_free_n[kind]--; continue; }   // a whole car or none
            { MPart *t = hm_parts(hm->p, hm->np, sx, sy, u); memcpy(cf->p, t, sizeof(MPart) * hm->np); cf->n = hm->np; free(t); }
            if (hm->fnp) { cf->fp = hm_parts(hm->fp, hm->fnp, sx, sy, u); cf->fn = hm->fnp; }
            cf->hl = u * 0.5f; cf->hw = (w1 - w0) * sx * 0.5f; cf->hh = h1 * sy;
        }
    }
    cm = c0; cmn = n0; cmcap = cap0; rng = keep; veh_look = lk;
}

// Free model buildings: added after every built look of city buildings and houses, never in place of one. Each is sized so its
// footprint matches the built ones on average, no taller than the tallest built one. Hits use its own reach and height, and a
// flat top wide enough to park on is its roof.
static void free_fit(Model *M, const HModel *hm, float u) {   // one free model as a thing in the world, u meters for each of its units
    memset(M, 0, sizeof *M);
    M->p = hm_parts(hm->p, hm->np, u, u, u); M->n = hm->np;
    if (hm->fnp) { M->fp = hm_parts(hm->fp, hm->fnp, u, u, u); M->fn = hm->fnp; }
    for (int j = 0; j < M->n; j++) for (int k = 0; k < M->p[j].m->nv; k++) { const float *v = &M->p[j].m->v[k * 3]; M->rad = fmaxf(M->rad, sqrtf(v[0] * v[0] + v[2] * v[2]) * 0.85f); M->hgt = fmaxf(M->hgt, v[1]); }
    M->roof = -1;
}
static void free_roof(Model *M) {   // the highest flat level wide enough to park on, from its upward faces
    for (float lv = M->hgt; lv > M->hgt * 0.5f && M->roof < 0; lv -= 0.25f) {
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        for (int j = 0; j < M->n; j++) {
            const Mesh *ms = M->p[j].m;
            for (int k = 0; k < ms->nt; k++) {
                const float *a = &ms->v[ms->t[k * 3] * 3], *b = &ms->v[ms->t[k * 3 + 1] * 3], *c = &ms->v[ms->t[k * 3 + 2] * 3];
                if (fabsf(a[1] - lv) > 0.13f || fabsf(b[1] - lv) > 0.13f || fabsf(c[1] - lv) > 0.13f) continue;
                x0 = fminf(x0, fminf(a[0], fminf(b[0], c[0]))); x1 = fmaxf(x1, fmaxf(a[0], fmaxf(b[0], c[0])));
                z0 = fminf(z0, fminf(a[2], fminf(b[2], c[2]))); z1 = fmaxf(z1, fmaxf(a[2], fmaxf(b[2], c[2])));
            }
        }
        if (x1 - x0 >= 5 && z1 - z0 >= 5) { M->roof = lv; M->rx = (x1 - x0) * 0.5f - 0.3f; M->rz = (z1 - z0) * 0.5f - 0.3f; M->rox = (x0 + x1) * 0.5f; M->roz = (z0 + z1) * 0.5f; }
    }
}
static MPart *paint_copy(const MPart *p, int n, rgb_t wc, bool wall) {   // the same parts, the white ones or the main wall in another color
    MPart *q = xalloc(sizeof(MPart) * (size_t)n);
    memcpy(q, p, sizeof(MPart) * (size_t)n);
    for (int j = 0; j < n; j++) { rgb_t c = q[j].col; if (wall ? q[j].role == 1 : CR(c) > 200 && CG(c) > 200 && CB(c) > 200) q[j].col = q[j].col2 = wall ? wc : cscale(wc, (CR(c) + CG(c) + CB(c)) / 765.0f); }
    return q;
}
static void build_bldg_free(void) {
    static const struct { const char *k; int t; } BK[] = {{"bldg_city", P_BLDG}, {"bldg_house", P_HOUSE}, {"bldg_city2", P_BLDG}, {"bldg_house2", P_HOUSE}};
    // Many free buildings are mostly white, as their makers drew them. Each also comes in two painted copies after all of its set,
    // the same shape with its white walls in a warm color, so most stand out. In the second set the main wall is painted.
    // Earlier looks keep their numbers.
    static const rgb_t WALL[12] = {C3(196, 104, 84), C3(232, 176, 128), C3(244, 210, 172), C3(160, 186, 150), C3(238, 216, 150), C3(176, 150, 196),
                                   C3(150, 178, 204), C3(206, 196, 180), C3(178, 92, 74), C3(222, 170, 150), C3(132, 168, 160), C3(228, 224, 214)};
    for (unsigned bi = 0; bi < sizeof BK / sizeof BK[0]; bi++) {
        int t = BK[bi].t, nb = lib_free0[t] ? lib_free0[t] : lib_nv[t];
        if (t == P_BLDG && nb > NVAR) nb = NVAR;
        if (!nb) continue;
        float ar = 0, mh = 0;
        for (int v = 0; v < nb; v++) { ar += lib[t][v].rad / nb; mh = fmaxf(mh, lib[t][v].hgt); }
        int f0 = lib_nv[t], base = lib_free0[t] ? lib_free0[t] : f0, top = bi < 2 ? base + LIB_FREE_MAX : base + LIB_FREE_ALL;
        for (int i = 0; i < NHMODEL && lib_nv[t] < top; i++) {
            const HModel *hm = &HMODELS[i];
            if (strcmp(hm->kind, BK[bi].k)) continue;
            float r0 = 0;
            for (int j = 0; j < hm->np; j++) for (int k = 0; k < hm->p[j].nv; k++) { float x = hm->p[j].v[k * 3] / 16384.0f, z = hm->p[j].v[k * 3 + 2] / 16384.0f; r0 = fmaxf(r0, sqrtf(x * x + z * z)); }
            float u = ar / fmaxf(r0 * 0.85f, 0.01f);
            if (u > mh * 1.2f) u = mh * 1.2f;
            Model *M = &lib[t][lib_nv[t]++];
            free_fit(M, hm, u);
            if (t == P_BLDG) free_roof(M);
        }
        int nf = lib_nv[t] - f0;
        for (int vi = 0; vi < 2; vi++) for (int i = 0; i < nf && lib_nv[t] < top; i++) {
            const Model *M0 = &lib[t][f0 + i];
            Model *M2 = &lib[t][lib_nv[t]++];
            rgb_t wc = bi < 2 ? WALL[(i * 2 + vi * 3) % 6] : WALL[(i * 5 + vi * 7 + 6) % 12];
            *M2 = *M0;
            M2->p = paint_copy(M0->p, M0->n, wc, bi >= 2);
            if (M0->fp) M2->fp = paint_copy(M0->fp, M0->fn, wc, bi >= 2);
        }
        if (lib_nv[t] > base) lib_free0[t] = (uint16_t)base;
    }
    // Small buildings and planters: as tall as the built ones, in their own colors and two more
    static const struct { const char *k; int t; } SK[] = {{"cabin", P_CABIN}, {"shack", P_SHACK}, {"lifeg", P_LIFEG}, {"planter", P_PLANTER}};
    for (unsigned si = 0; si < sizeof SK / sizeof SK[0]; si++) {
        int t = SK[si].t, b0 = lib_nv[t];
        if (!b0) continue;
        float ah = 0, ar = 0;
        for (int v = 0; v < b0; v++) { ah += lib[t][v].hgt / b0; ar += lib[t][v].rad / b0; }
        for (int vi = 0; vi < 3; vi++) for (int i = 0; i < NHMODEL && lib_nv[t] < b0 + LIB_FREE_MAX; i++) if (!strcmp(HMODELS[i].kind, SK[si].k)) {
            Model *M = &lib[t][lib_nv[t]++];
            free_fit(M, &HMODELS[i], 1);
            float u = 0.5f * (ah / M->hgt + ar / M->rad);
            free_fit(M, &HMODELS[i], u * (0.92f + 0.08f * vi));
            if (vi) { rgb_t wc = WALL[(i * 5 + vi * 7) % 12]; M->p = paint_copy(M->p, M->n, wc, true); if (M->fp) M->fp = paint_copy(M->fp, M->fn, wc, true); }
        }
        if (lib_nv[t] > b0) lib_free0[t] = (uint16_t)b0;
    }
    // Parked cars from the free vehicle looks, in the paint they came with and in two more, and boats pulled up on the sand
    static const uint8_t PK[] = {V_SEDAN, V_HATCH, V_WAGON, V_PICKUP, V_VAN, V_SPORT, V_SUV, V_COUPE, V_JEEP, V_RV};
    int f0 = lib_nv[P_PARKED];
    for (int vi = 0; vi < 3; vi++) for (unsigned k = 0; k < sizeof PK && f0; k++) for (int i = 0; i < car_free_n[PK[k]] && lib_nv[P_PARKED] < f0 + LIB_FREE_MAX; i++) {
        const CarFree *cf = &car_free[PK[k]][i];
        if (vi && cf->livery) continue;
        Model *M = &lib[P_PARKED][lib_nv[P_PARKED]++];
        memset(M, 0, sizeof *M);
        rgb_t wc = WALL[(i * 5 + vi * 7 + k) % 12];
        M->p = paint_copy(cf->p, cf->n, wc, vi > 0); M->n = cf->n;
        if (cf->fp) { M->fp = paint_copy(cf->fp, cf->fn, wc, vi > 0); M->fn = cf->fn; }
        M->rad = sqrtf(cf->hl * cf->hl + cf->hw * cf->hw) * 0.85f; M->hgt = cf->hh; M->roof = -1;
    }
    if (lib_nv[P_PARKED] > f0) lib_free0[P_PARKED] = (uint16_t)f0;
    f0 = lib_nv[P_PARKBOAT];
    for (int vi = 0; vi < 2 && f0; vi++) for (int i = 0; i < NHMODEL && lib_nv[P_PARKBOAT] < f0 + LIB_FREE_MAX; i++) if (!strcmp(HMODELS[i].kind, "parkboat")) {
        Model *M = &lib[P_PARKBOAT][lib_nv[P_PARKBOAT]++];
        free_fit(M, &HMODELS[i], vi ? 6.8f : 5.6f);
        if (vi) { rgb_t wc = WALL[(i * 5) % 12]; M->p = paint_copy(M->p, M->n, wc, true); if (M->fp) M->fp = paint_copy(M->fp, M->fn, wc, true); }
    }
    if (lib_nv[P_PARKBOAT] > f0) lib_free0[P_PARKBOAT] = (uint16_t)f0;
}
