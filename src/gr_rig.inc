// How the free model animals move. Each model gets its legs found once at start: where the four feet are, how high the belly is, and a hip
// and a knee for each leg. Running, every hoof follows its own path: planted on the ground it moves back exactly as fast as the animal
// moves forward, so it does not slide, then it lifts, folds and reaches forward. The hip and knee turn to meet the hoof, the body rocks with the stride.
typedef struct { v3 p, k, f; float lu, ll; int8_t bend; float ph; } RLeg;   // hip, knee and foot at rest, the two lengths, which way the knee goes, and when in the stride it lands
typedef struct {
    float neckY, neckZ, tailZ, H, L, Wd, belly, midz, midy, duty, reach, stride, lift, liftY, liftZ;   // stride: meters for each full stride at size 1. lift: how far a head that is down to the grass comes up for a run, turned about liftY and liftZ
    uint8_t ok, nleg, gait;
    RLeg leg[4];
    uint8_t **w;   // six for each corner: how much it goes with a leg, which leg, how much with the lower leg, head, tail, spare
    uint16_t **mid; uint16_t *nv0;   // corners made halfway along an edge for a coat pattern: from nv0 on, the two corners each sits between
} HAnim;
enum { GT_GALLOP, GT_BOUND, GT_WALK, GT_PACE, GT_CRAWL, GT_TWO };
static HAnim *lib_hi_an[P_COUNT];
#define RIG_PTS 24000
static v3 *rig_pt; static int rig_n;
static void rig_points(const Model *M) {   // points spread over the model's surface
    rig_n = 0;
    for (int i = 0; i < M->n; i++) {
        const Mesh *m = M->p[i].m;
        for (int t = 0; t < m->nt; t++) {
            const float *a = &m->v[m->t[t * 3] * 3], *b = &m->v[m->t[t * 3 + 1] * 3], *c = &m->v[m->t[t * 3 + 2] * 3];
            for (int u = 0; u <= 3; u++) for (int v = 0; u + v <= 3; v++) {
                if (rig_n >= RIG_PTS) return;
                float fu = u / 3.0f, fv = v / 3.0f, fw = 1 - fu - fv;
                rig_pt[rig_n++] = V3(a[0] * fw + b[0] * fu + c[0] * fv, a[1] * fw + b[1] * fu + c[1] * fv, a[2] * fw + b[2] * fu + c[2] * fv);
            }
        }
    }
}
static float rig_axis(const RLeg *l, float y) {   // the leg's middle, front to back, at this height
    if (y < l->k.y) return l->f.z + (l->k.z - l->f.z) * (y / fmaxf(l->k.y, 1e-4f));
    return l->k.z + (l->p.z - l->k.z) * fminf(1, (y - l->k.y) / fmaxf(l->p.y - l->k.y, 1e-4f));
}
static void hi_anim_prep(HAnim *A, const Model *M, int type) {
    if (!rig_pt) rig_pt = xalloc(sizeof(v3) * RIG_PTS);
    rig_points(M);
    float zmin = 1e9f, zmax = -1e9f, ymax = 0, wd = 0;
    for (int i = 0; i < rig_n; i++) { v3 p = rig_pt[i]; zmin = fminf(zmin, p.z); zmax = fmaxf(zmax, p.z); ymax = fmaxf(ymax, p.y); wd = fmaxf(wd, fabsf(p.x)); }
    float H = A->H = ymax, L = A->L = zmax - zmin;
    A->Wd = wd; A->neckY = 0.55f * H; A->neckZ = zmax - 0.3f * L; A->nleg = type == P_OSTRICH ? 2 : 4;
    A->gait = type == P_OSTRICH ? GT_TWO : type == P_LIZARD ? GT_CRAWL : type == P_ELEPHANT ? GT_WALK : type == P_CAMEL ? GT_PACE : type == P_RABBIT || type == P_CAT ? GT_BOUND : GT_GALLOP;
    // the feet: points near the ground, split into front and back by two middles
    float fy = 0.1f * H, z0 = 1e9f, z1 = -1e9f;
    for (int i = 0; i < rig_n; i++) if (rig_pt[i].y < fy) { z0 = fminf(z0, rig_pt[i].z); z1 = fmaxf(z1, rig_pt[i].z); }
    float ca = z0, cb = z1;
    if (A->nleg == 2) ca = cb = (z0 + z1) / 2;
    else for (int it = 0; it < 12; it++) {
        float sa = 0, sb = 0; int na = 0, nb = 0;
        for (int i = 0; i < rig_n; i++) { v3 p = rig_pt[i]; if (p.y >= fy) continue; if (fabsf(p.z - ca) < fabsf(p.z - cb)) { sa += p.z; na++; } else { sb += p.z; nb++; } }
        if (na) ca = sa / na;
        if (nb) cb = sb / nb;
    }
    A->ok = z1 > z0 && (A->nleg == 2 || cb - ca > 0.18f * L);
    for (int g = 0; g < A->nleg && A->ok; g++) {   // 0 back left, 1 back right, 2 front left, 3 front right
        float s = g & 1 ? 1 : -1, c = g < 2 ? ca : cb, o = g < 2 ? cb : ca; v3 m = V3(0, 0, 0); int n = 0;
        for (int i = 0; i < rig_n; i++) { v3 p = rig_pt[i]; if (p.y >= fy || p.x * s <= 0 || (A->nleg == 4 && fabsf(p.z - c) > fabsf(p.z - o))) continue; m = vadd(m, p); n++; }
        A->leg[g].f = n ? vmul(m, 1.0f / n) : V3(0, -1, 0);
    }
    for (int g = 0; g < A->nleg && A->ok; g++) if (A->leg[g].f.y < 0) { if (A->leg[g ^ 1].f.y < 0) { A->ok = 0; break; } A->leg[g].f = A->leg[g ^ 1].f; A->leg[g].f.x *= -1; A->leg[g].f.y = -1; }   // a foot drawn in the air: where its other one is
    for (int g = 0; g < A->nleg; g++) A->leg[g].f.y = 0;
    if (type == P_RABBIT || (type == P_GOAT && H > 1.5f * L)) A->ok = 0;   // rabbits sit, so they hop as they are, and the ibex with the big horns bounds stiff legged
    // the belly: the lowest the body comes between the front and back feet
    float by = 1e9f, top = 0, fx = A->ok ? fabsf(A->leg[0].f.x) : 0.1f, za = ca + 0.3f * (cb - ca), zb = ca + 0.7f * (cb - ca);
    if (A->nleg == 2) by = 0.42f * H;
    else for (int i = 0; i < rig_n; i++) { v3 p = rig_pt[i]; if (p.z < za || p.z > zb) continue; if (fabsf(p.x) < fmaxf(fx, 0.03f * L)) by = fminf(by, p.y); top = fmaxf(top, p.y); }
    if (A->nleg == 2) for (int i = 0; i < rig_n; i++) if (fabsf(rig_pt[i].z - ca) < 0.12f * L) top = fmaxf(top, rig_pt[i].y);
    A->belly = by = fminf(fmaxf(by, 0.14f * H), 0.62f * H);
    if (top < by * 1.1f) top = by * 1.5f;
    A->midz = (ca + cb) / 2; A->midy = (by + top) / 2;
    for (int g = 0; g < A->nleg && A->ok; g++) {
        RLeg *l = &A->leg[g];
        float s = g & 1 ? 1 : -1, z = l->f.z, kh = (g < 2 ? 0.5f : 0.52f) * by;
        l->k = l->f; l->k.y = kh;
        v3 up = l->f;
        for (int st = 1; st <= 10; st++) {   // follow the leg up from the foot, a slice at a time
            float y = by * st * 0.095f, sz = 0, sx = 0; int n = 0;
            for (int i = 0; i < rig_n; i++) { v3 p = rig_pt[i]; if (fabsf(p.y - y) > by * 0.07f || p.x * s <= 0 || fabsf(p.z - z) > 0.09f * L) continue; sz += p.z; sx += p.x; n++; }
            if (n) { z = sz / n; up = V3(sx / n, y, z); }
            if (y <= kh) { l->k.z = z; l->k.x = up.x; }
        }
        l->p = V3(up.x, by + (g < 2 ? 0.55f : 0.42f) * (top - by), up.z + (g < 2 ? 0.01f : -0.01f) * L);
        l->lu = hypotf(l->p.y - l->k.y, l->p.z - l->k.z); l->ll = hypotf(l->k.y, l->k.z - l->f.z);
        l->bend = g < 2 && type != P_ELEPHANT ? -1 : 1;
    }
    static const float PH[6][4] = {{0, 0.11f, 0.36f, 0.49f}, {0, 0.04f, 0.46f, 0.55f}, {0, 0.5f, 0.23f, 0.73f}, {0, 0.5f, 0.07f, 0.57f}, {0, 0.5f, 0.5f, 0}, {0, 0.5f, 0, 0}};
    static const float DU[6] = {0.27f, 0.24f, 0.58f, 0.42f, 0.55f, 0.36f}, RE[6] = {1.05f, 1.15f, 0.7f, 0.95f, 1.6f, 1.0f};
    for (int g = 0; g < A->nleg; g++) A->leg[g].ph = PH[A->gait][g];
    A->duty = DU[A->gait]; A->reach = RE[A->gait] * (A->ok ? A->leg[0].p.y : 0.5f * H); A->stride = A->reach / A->duty;
    A->lift = 0;
    if (A->ok && A->nleg == 4 && A->gait != GT_CRAWL && A->gait != GT_WALK) {
        float hy = 0, hz = 0; int n = 0;
        A->liftZ = A->leg[2].p.z + 0.02f * L; A->liftY = by + 0.6f * (top - by);
        for (int i = 0; i < rig_n; i++) if (rig_pt[i].z > A->liftZ + 0.12f * L) { hy += rig_pt[i].y; hz += rig_pt[i].z; n++; }
        if (n) { float a = atan2f(hy / n - A->liftY, hz / n - A->liftZ); if (a < -0.12f) A->lift = fminf(1.3f, 0.12f - a); }
    }
    if (!A->ok) A->stride = 1.5f * L;   // no legs found: it hops
    // the tail: from the back end forward, as long as it stays narrow
    A->tailZ = zmin;
    for (float z = zmin; z < zmin + 0.35f * L; z += 0.02f * L) {
        float x0 = 1e9f, x1 = -1e9f;
        for (int i = 0; i < rig_n; i++) { v3 p = rig_pt[i]; if (p.z < z || p.z >= z + 0.02f * L || p.y < by) continue; x0 = fminf(x0, p.x); x1 = fmaxf(x1, p.x); }
        if (x1 > x0 && x1 - x0 > 0.7f * wd) break;
        A->tailZ = z;
    }
    A->w = xalloc(sizeof(uint8_t *) * (size_t)M->n);
    for (int i = 0; i < M->n; i++) {
        const Mesh *m = M->p[i].m;
        uint8_t *w = A->w[i] = xalloc((size_t)m->nv * 6);
        for (int k = 0; k < m->nv; k++, w += 6) {
            float x = m->v[k * 3], y = m->v[k * 3 + 1], z = m->v[k * 3 + 2], lw = 0, kw = 0;
            int g = (A->nleg == 4 && z > A->midz ? 2 : 0) | (x > 0 ? 1 : 0);
            if (A->ok) {
                const RLeg *l = &A->leg[g];
                float side = fabsf(x) / fmaxf(fabsf(l->f.x), 0.02f * L), dz = fabsf(z - rig_axis(l, y)) / L;
                if (A->gait == GT_CRAWL) lw = hsmooth(0.35f, 0.95f, side) * (1 - hsmooth(0.1f, 0.16f, dz));
                else {
                    lw = y < by ? 1 : 1 - hsmooth(by, l->p.y + 0.15f * (top - by), y);
                    lw *= 1 - hsmooth(y < by ? 0.13f : 0.09f, y < by ? 0.2f : 0.22f, dz);
                    if (y > 0.9f * by) lw *= hsmooth(0.05f, 0.55f, side);
                    kw = 1 - hsmooth(l->k.y - 0.14f * by, l->k.y + 0.14f * by, y);
                }
            }
            float hw = z > A->neckZ && y > by ? fminf(1, (z - A->neckZ) / (0.12f * L)) * (1 - lw) : 0;
            float tw = z < A->tailZ && (y > by || lw < 0.3f) ? fminf(1, (A->tailZ - z) / fmaxf(0.3f * (A->tailZ - zmin), 0.01f * L)) : 0;
            if (tw > 0) lw *= 1 - tw;
            w[0] = (uint8_t)(lw * 255); w[1] = (uint8_t)g; w[2] = (uint8_t)(kw * 255); w[3] = (uint8_t)(hw * 255); w[4] = (uint8_t)(tw * 255);
        }
    }
    if (getenv("GR_RIGLOG")) SDL_Log("rig type %d ok %d H %.2f L %.2f belly %.2f feet z %.2f %.2f hip y %.2f %.2f tail %.2f stride %.2f", type, A->ok, H, L, by, ca, cb, A->leg[0].p.y, A->leg[2].p.y, A->tailZ - zmin, A->stride);
}
// One leg at this moment: where its foot is, and the turns of the upper and lower leg that take it there
typedef struct { v3 hip, knee; float cu, su, cl, sl, k; float dz, dy; } LPose;
static void leg_pose(const HAnim *A, const RLeg *l, bool front, float phase, float pitch, float bob, LPose *q) {
    float t = phase - l->ph, d = A->duty, z, y = 0; t -= floorf(t);
    float a = (front ? 0.54f : 0.48f) * A->reach, b = a - A->reach;   // where it lands and where it leaves
    if (t < d) z = a + (b - a) * (t / d);
    else {
        float s = (t - d) / (1 - d), e = s * s * (3 - 2 * s);
        z = b + (a - b) * e;
        y = sinf(PI_F * powf(s, front ? 0.75f : 0.85f)) * (A->gait == GT_WALK ? 0.13f : A->gait == GT_CRAWL ? 0.1f : front ? 0.36f : 0.27f) * l->p.y;
    }
    q->dz = z; q->dy = y;
    float ps = sinf(pitch), pc2 = cosf(pitch), hy = l->p.y - A->midy, hz = l->p.z - A->midz;
    q->hip = V3(l->p.x, A->midy + hy * pc2 + hz * ps + bob, A->midz - hy * ps + hz * pc2);
    float ty = y - q->hip.y, tz = l->p.z + z - q->hip.z, D = hypotf(ty, tz), full = l->lu + l->ll, k = 1;
    if (D > full * 0.995f) { k = fminf(D / (full * 0.995f), 1.22f); }
    float lu = l->lu * k, ll = l->ll * k;
    D = fminf(fmaxf(D, fabsf(lu - ll) * 1.02f + 1e-4f), (lu + ll) * 0.999f);
    float ang = atan2f(tz, -ty), ca = fminf(1, fmaxf(-1, (lu * lu + D * D - ll * ll) / (2 * lu * D))), au = ang + l->bend * acosf(ca);
    q->knee = V3(l->k.x, q->hip.y - cosf(au) * lu, q->hip.z + sinf(au) * lu);
    float al = atan2f(l->p.z + z - q->knee.z, -(y - q->knee.y));
    float ru = au - atan2f(l->k.z - l->p.z, l->p.y - l->k.y), rl = al - atan2f(l->f.z - l->k.z, l->k.y);
    q->cu = cosf(ru); q->su = sinf(ru); q->cl = cosf(rl); q->sl = sinf(rl); q->k = k;
}
#define AN_V 16384
#define AN_P 16
static float anim_stride(int type, int var) {   // meters for each full stride at size 1, 0 when it has no legs to move
    if (!lib_hi_an[type] || !lib_hi_nv[type]) return 0;
    const HAnim *A = &lib_hi_an[type][var % lib_hi_nv[type]];
    return A->w ? A->stride : 0;
}
// A slow walk for any animal: one foot after another, most of them on the ground.
static struct { float look, alert, tilt, dip, kid; bool walk; } an_x;   // set before rig_pose: the head turned this far to the right, up from the grass, tipped to one side, down, a little one with a bigger head, and legs at a walk
static float walk_reach(const HAnim *A) { return (A->gait == GT_TWO ? 0.8f : 0.62f) * A->leg[0].p.y; }
#define WALK_DUTY 0.64f
static float walk_stride(int type, int var) {
    float s = anim_stride(type, var);
    if (s <= 0) return 0;
    const HAnim *A = &lib_hi_an[type][var % lib_hi_nv[type]];
    return !A->ok || A->gait == GT_CRAWL ? s : walk_reach(A) / WALK_DUTY;
}
// An animal posed for this moment. run: it is running and phase is how far through its stride it is. Otherwise it stands, dips its head now and then
// and swishes its tail. Drawn from a scratch copy, the model itself never changes.
static const Model *rig_pose(const Model *dm, const HAnim *A, float run, float phase, float ph, float t) {   // run: 0 standing to 1 at a full run
    static Model am; static MPart ap[AN_P]; static Mesh ams[AN_P]; static float av[AN_V * 3];
    if (dm->n > AN_P || !A->w) return dm;
    const bool walk = an_x.walk && run > 0 && A->ok && A->gait != GT_CRAWL;
    if (walk) {
        static HAnim wa; static const float WP[4] = {0, 0.5f, 0.25f, 0.75f};
        wa = *A; wa.duty = WALK_DUTY; wa.reach = walk_reach(A);
        if (A->gait != GT_TWO) { wa.gait = GT_WALK; for (int g = 0; g < 4; g++) wa.leg[g].ph = WP[g]; }
        A = &wa;
    }
    float dip = run > 0 || an_x.alert > 0 || A->lift > 0.3f ? 0 : 0.45f * fmaxf(0, sinf(t * 0.31f + ph)) * fmaxf(0, sinf(t * 0.13f + ph * 1.7f) + 0.3f);   // head down now and then
    float tail = sinf(t * (run && !walk ? 6.0f : 2.4f) + ph) * (run && !walk ? 0.22f : 0.35f), pitch = 0, bob = 0, flex = 0, tp = 2 * PI_F * phase, sway = 0;
    LPose lp[4];
    bool legs = run > 0 && A->ok;
    if (legs) {
        switch (A->gait) {
        case GT_GALLOP: pitch = 0.07f * cosf(tp - 0.55f); bob = 0.03f * A->H * cosf(tp - 5.3f); break;
        case GT_BOUND: pitch = 0.13f * cosf(tp - 0.6f); bob = 0.06f * A->H * cosf(tp - 5.3f); flex = 0.5f * cosf(tp - 5.2f); break;
        case GT_WALK: bob = 0.008f * A->H * cosf(tp * 2); sway = 0.012f * A->H * sinf(tp); break;
        case GT_PACE: bob = 0.015f * A->H * cosf(tp * 2); sway = 0.02f * A->H * sinf(tp); break;
        case GT_TWO: bob = 0.025f * A->H * cosf(tp * 2 - 5.0f); break;
        }
        if (A->gait != GT_CRAWL) bob -= 0.03f * A->leg[0].p.y;
        for (int g = 0; g < A->nleg; g++) leg_pose(A, &A->leg[g], g >= 2, phase, pitch, bob, &lp[g]);
        for (int g = 0; g < A->nleg; g++) lp[g].dz *= run, lp[g].dy *= run;
        dip = A->gait == GT_TWO || A->gait == GT_CRAWL ? 0 : 0.07f - pitch * 0.9f;   // the head stays steadier than the body
    }
    else if (run > 0) { float hp = fmaxf(0, sinf(tp)); pitch = 0.2f * cosf(tp) * run; bob = 0.3f * A->H * hp * run; }
    dip += an_x.dip;
    const float tls = sinf(an_x.tilt), tlc = 1 - cosf(an_x.tilt);
    float lft = A->lift * fmaxf(walk ? run * 0.7f : run, an_x.alert), lks = sinf(an_x.look), lkc = 1 - cosf(an_x.look), lcs = cosf(lft), lsn = sinf(lft), cs = cosf(dip), sn = sinf(dip), pcs = cosf(pitch), psn = sinf(pitch), hl = 0.5f * A->L;
    int off = 0;
    am = *dm; am.p = ap; am.fp = NULL;
    for (int i = 0; i < dm->n; i++) {
        const Mesh *ms = dm->p[i].m;
        if (off + ms->nv > AN_V) return dm;
        ap[i] = dm->p[i]; ams[i] = *ms; ams[i].v = &av[off * 3]; ap[i].m = &ams[i];
        const uint8_t *w = A->w[i];
        int nv0 = A->nv0 && A->mid[i] ? A->nv0[i] : ms->nv;
        float *o = &av[off * 3];
        for (int k = 0; k < nv0; k++, w += 6, o += 3) {
            float x = ms->v[k * 3], y = ms->v[k * 3 + 1], z = ms->v[k * 3 + 2], bx = x, by = y, bz = z;
            if (lft > 0 && z > A->liftZ && w[0] < 200) {   // a grazing head comes up
                float lw = hsmooth(0, 0.14f * A->L, z - A->liftZ) * (1 - w[0] / 255.0f), dy = y - A->liftY, dz = z - A->liftZ;
                by += (A->liftY + dy * lcs + dz * lsn - y) * lw; bz += (A->liftZ - dy * lsn + dz * lcs - z) * lw;
            } else if (w[3] && dip != 0) { float hw = w[3] / 255.0f, dy = y - A->neckY, dz = z - A->neckZ; by += (A->neckY + dy * cs - dz * sn - y) * hw; bz += (A->neckZ + dy * sn + dz * cs - z) * hw; }
            if (w[3] && an_x.kid) { float hw = 0.26f * w[3] / 255.0f; bx += x * hw; by += (y - A->neckY) * hw * 0.8f; bz += (z - A->neckZ) * hw * 0.6f; }
            if (w[3] && an_x.tilt != 0) { float hw = w[3] / 255.0f, dy = y - A->neckY; bx += (dy * tls - x * tlc) * hw; by -= (x * tls + dy * tlc) * hw; }
            if (w[3] && an_x.look != 0) { float hw = w[3] / 255.0f, dz = z - A->neckZ; bx += dz * lks * hw - x * lkc * hw; bz -= (dz * lkc + x * lks) * hw; }   // the head and neck turn
            if (w[4]) { float r = (A->tailZ - z) * (w[4] / 255.0f); bx += tail * r; if (run && !walk && A->gait != GT_CRAWL) by += 0.35f * r; }   // only the tail itself swishes, and streams out behind on the run
            if (legs) {
                if (A->gait == GT_CRAWL) {   // legs out to the sides: each foot goes forward and back, and the body snakes
                    float wv = 0.05f * A->L * sinf(tp + (z - A->midz) / A->L * 5.5f), lw = w[0] / 255.0f;
                    const LPose *q = &lp[w[1]];
                    o[0] = bx + wv * (1 - lw * 0.7f); o[1] = by + q->dy * lw; o[2] = bz + q->dz * 0.6f * lw;
                    continue;
                }
                if (flex != 0) { float u = (bz - A->midz) / hl; by += flex * 0.12f * A->H * (0.35f - u * u) * (y > A->belly * 0.6f ? 1 : 0); }
                float dy = by - A->midy, dz = bz - A->midz;
                by = A->midy + dy * pcs + dz * psn + bob; bz = A->midz - dy * psn + dz * pcs; bx += sway * (y / A->H);
                if (w[0]) {
                    const LPose *q = &lp[w[1]]; const RLeg *l = &A->leg[w[1]];
                    float lw = w[0] / 255.0f, kw = w[2] / 255.0f, uy = (y - l->p.y) * q->k, uz = (z - l->p.z) * q->k, ly = (y - l->k.y) * q->k, lz = (z - l->k.z) * q->k;
                    float y1 = q->hip.y + uy * q->cu + uz * q->su, z1 = q->hip.z - uy * q->su + uz * q->cu;
                    float y2 = q->knee.y + ly * q->cl + lz * q->sl, z2 = q->knee.z - ly * q->sl + lz * q->cl;
                    y1 += (y2 - y1) * kw; z1 += (z2 - z1) * kw;
                    if (y1 < 0) y1 = 0;
                    by += (y1 - by) * lw; bz += (z1 - bz) * lw;
                }
            }
            else if (run > 0) { float dy = by, dz = bz - A->midz; by = dy * pcs + dz * psn + bob; bz = A->midz - dy * psn + dz * pcs; if (by < 0) by = 0; }
            if (legs && run < 1 && !w[3]) { bx = x + (bx - x) * run; by = y + (by - y) * run; bz = z + (bz - z) * run; }   // easing from standing to running
            o[0] = bx; o[1] = by; o[2] = bz;
        }
        for (int k = nv0; k < ms->nv; k++, o += 3) {   // halfway corners stay on the line between their two, so a pattern never opens a crack
            const float *a = &av[(off + A->mid[i][(k - nv0) * 2]) * 3], *b = &av[(off + A->mid[i][(k - nv0) * 2 + 1]) * 3];
            for (int e = 0; e < 3; e++) o[e] = 0.5f * (a[e] + b[e]);
        }
        off += ms->nv;
    }
    return &am;
}
