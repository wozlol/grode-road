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
static void build_hi(void) {
    for (unsigned ki = 0; ki < sizeof HKIND / sizeof HKIND[0]; ki++) {
        int type = HKIND[ki].t, ids[24], n = 0;
        for (int i = 0; i < NHMODEL && n < 24; i++) if (!strcmp(HMODELS[i].kind, HKIND[ki].k)) ids[n++] = i;
        if (!n || !lib_nv[type]) continue;
        int nv = lib_nv[type];
        lib_hi[type] = xalloc(sizeof(Model) * (size_t)nv);
        lib_hi_nv[type] = (uint16_t)nv;
        for (int v = 0; v < nv; v++) {
            uint32_t h = hash3((uint32_t)type, (uint32_t)v, 0x4D0Du);
            const HModel *hm = &HMODELS[ids[(v + (h >> 20)) % (uint32_t)n]];
            HMorph mo;
            float r[6];
            for (int k = 0; k < 6; k++) r[k] = (hash3(h, (uint32_t)k, 7u) & 0xFFFF) / 32767.5f - 1;   // -1 to 1 each
            mo.kl = 1 + r[0] * HKIND[ki].leg * 1.5f; mo.kb = 1 + r[1] * 0.18f; mo.kg = 1 + r[2] * 0.2f;   // legs, body length, stockiness
            mo.kn = 1 + r[3] * HKIND[ki].neck * 1.5f; mo.kh = 1 + r[4] * 0.18f;   // neck height, head size
            mo.graze = HKIND[ki].graze && v % 3 == 0 ? 0.55f + 0.25f * fabsf(r[5]) : 0;
            float hH = 0, hz = 0, hy = 0; int hn = 0;   // its height, and the middle of its head
            for (int i = 0; i < hm->np; i++) for (int k = 0; k < hm->p[i].nv; k++) { float y = hm->p[i].v[k * 3 + 1] / 16384.0f; if (y > hH) hH = y; }
            for (int i = 0; i < hm->np; i++) for (int k = 0; k < hm->p[i].nv; k++) {
                float y = hm->p[i].v[k * 3 + 1] / 16384.0f, z = hm->p[i].v[k * 3 + 2] / 16384.0f;
                if (z > 0.3f && y > 0.55f * hH) { hz += z; hy += y; hn++; }
            }
            mo.H = hH; mo.leg = 0.45f * hH; mo.hz = hn ? hz / hn : 0.4f; mo.hy = hn ? hy / hn : 0.8f * hH;
            float oL, oH, oW; rgb_t coat;
            hm_old_size(type, v, &oL, &oH, &oW, &coat);
            float sc = 0.5f * (oL + oH / (hH > 0.05f ? hH : 0.05f));   // as long and as tall as the built look, on average
            if (hm->obj) {   // a thing: as tall as the built look, and near as wide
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
            int tot = 0; for (int i = 0; i < hm->np; i++) tot += hm->p[i].nt;
            Model *M = &lib_hi[type][v];
            *M = lib[type][v];   // the same reach and height for hits and shadows
            M->p = xalloc(sizeof(MPart) * hm->np); M->n = hm->np; M->nph = 0;
            for (int i = 0; i < hm->np; i++) {
                const HPart *hp = &hm->p[i];
                Mesh *ms = xalloc(sizeof *ms);
                ms->nv = hp->nv; ms->nt = hp->nt; ms->box = false;
                ms->v = xalloc((size_t)hp->nv * 12);
                ms->t = (uint16_t *)hp->t; ms->tf = (uint8_t *)hp->tf;
                for (int k = 0; k < hp->nv; k++) {
                    v3 p0 = V3(hp->v[k * 3] / 16384.0f, hp->v[k * 3 + 1] / 16384.0f, hp->v[k * 3 + 2] / 16384.0f);
                    v3 p = hm->obj ? hm_bend_obj(&mo, p0) : hm_bend(&mo, p0);
                    ms->v[k * 3] = p.x * sc; ms->v[k * 3 + 1] = p.y * sc; ms->v[k * 3 + 2] = p.z * sc;
                }
                MPart *q = &M->p[i];
                memset(q, 0, sizeof *q);
                q->m = ms; q->R[0] = q->R[4] = q->R[8] = 1; q->s[0] = q->s[1] = q->s[2] = 1;
                rgb_t c = C3(hp->r, hp->g, hp->b);
                float j = 0.9f + 0.2f * ((hash3(h, (uint32_t)i, 11u) & 255) / 255.0f);
                if (hp->role == 2 && c1 != coat) q->col = q->col2 = cscale(patch && hp->r < 112 ? c2 : c1, j);   // an animal with no colors of its own: its coat, socks on some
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
        }
    }
}
