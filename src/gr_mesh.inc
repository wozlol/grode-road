// Shapes. A few unit shapes are made once at start (box, cylinder, cone, ball, ramp, roof), plus side profiles pushed out
// sideways for car bodies, cabins and boat hulls. Every model is a list of parts, each part one shape with its own place,
// turn, size and color, so any part can fly off on its own when the model blows up. Included by groderoad.c.

typedef struct { uint16_t nv, nt; float *v; uint16_t *t; uint8_t *tf; bool box; } Mesh;   // tf: bits 0 to 2 outline edges, bits 4 to 7 color slot

#define MBV 64
#define MBT 96
static float mbv[MBV * 3];
static uint16_t mbt[MBT * 3];
static uint8_t mbs[MBT];
static int mbnv, mbnt;
static void mb_begin(void) { mbnv = mbnt = 0; }
static int mv(float x, float y, float z) { int i = mbnv++; mbv[i * 3] = x; mbv[i * 3 + 1] = y; mbv[i * 3 + 2] = z; return i; }
static void mt(int a, int b, int c, int s) { int i = mbnt++; mbt[i * 3] = (uint16_t)a; mbt[i * 3 + 1] = (uint16_t)b; mbt[i * 3 + 2] = (uint16_t)c; mbs[i] = (uint8_t)s; }
static void mq(int a, int b, int c, int d, int s) { mt(a, b, c, s); mt(a, c, d, s); }
static inline v3 mbp(int i) { return V3(mbv[i * 3], mbv[i * 3 + 1], mbv[i * 3 + 2]); }

// Faces are turned to point away from the middle, which is right for the convex shapes used here.
// An edge gets an outline when the faces on its two sides do not lie flat together.
static Mesh *mb_end(void) {
    Mesh *m = xalloc(sizeof *m);
    m->nv = (uint16_t)mbnv; m->nt = (uint16_t)mbnt;
    m->v = xalloc((size_t)mbnv * 12); m->t = xalloc((size_t)mbnt * 6); m->tf = xalloc((size_t)mbnt);
    memcpy(m->v, mbv, (size_t)mbnv * 12);
    v3 c = V3(0, 0, 0);
    for (int i = 0; i < mbnv; i++) c = vadd(c, mbp(i));
    c = vmul(c, 1.0f / mbnv);
    static v3 nrm[MBT];
    for (int i = 0; i < mbnt; i++) {
        uint16_t *t = &mbt[i * 3];
        v3 a = mbp(t[0]), b = mbp(t[1]), d = mbp(t[2]);
        v3 n = vcross(vsub(b, a), vsub(d, a));
        v3 tc = vmul(vadd(vadd(a, b), d), 1.0f / 3);
        if (vdot(n, vsub(tc, c)) < 0) { uint16_t x = t[1]; t[1] = t[2]; t[2] = x; n = vmul(n, -1); }
        nrm[i] = vnorm(n);
    }
    for (int i = 0; i < mbnt; i++) {
        uint8_t fl = 0;
        for (int e = 0; e < 3; e++) {
            uint16_t a = mbt[i * 3 + e], b = mbt[i * 3 + (e + 1) % 3];
            int j = -1;
            for (int k = 0; k < mbnt && j < 0; k++) {
                if (k == i) continue;
                const uint16_t *u = &mbt[k * 3];
                bool ha = u[0] == a || u[1] == a || u[2] == a, hb = u[0] == b || u[1] == b || u[2] == b;
                if (ha && hb) j = k;
            }
            if (j < 0 || vdot(nrm[i], nrm[j]) < 0.995f) fl |= (uint8_t)(1 << e);
        }
        m->tf[i] = (uint8_t)(fl | (mbs[i] << 4));
    }
    memcpy(m->t, mbt, (size_t)mbnt * 6);
    return m;
}

// Color slots inside one shape: 0 the part color, 1 glass, 2 dark trim, 3 head lamp, 4 tail lamp, 5 the second part color, 6 chrome, 7 the part color darker
static Mesh *M_BOX, *M_CYL6, *M_CYL8, *M_CYL12, *M_WHEEL, *M_CONE6, *M_ICO, *M_WEDGE, *M_ROOF, *M_PYR, *M_DISC;

static Mesh *mk_box(void) {
    mb_begin();
    int v[8];
    for (int i = 0; i < 8; i++) v[i] = mv((i & 1) ? 0.5f : -0.5f, (i & 2) ? 0.5f : -0.5f, (i & 4) ? 0.5f : -0.5f);
    mq(v[0], v[1], v[3], v[2], 0); mq(v[4], v[5], v[7], v[6], 0); mq(v[0], v[2], v[6], v[4], 0);
    mq(v[1], v[3], v[7], v[5], 0); mq(v[0], v[1], v[5], v[4], 0); mq(v[2], v[3], v[7], v[6], 0);
    Mesh *m = mb_end();
    m->box = true;
    return m;
}
static Mesh *mk_cyl(int n, int side, int cap) {   // along y, radius 0.5, from -0.5 to 0.5
    mb_begin();
    int b[12], t[12];
    for (int i = 0; i < n; i++) {
        float a = 2 * PI_F * (i + 0.5f) / n;
        b[i] = mv(0.5f * cosf(a), -0.5f, 0.5f * sinf(a));
        t[i] = mv(0.5f * cosf(a), 0.5f, 0.5f * sinf(a));
    }
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; mq(b[i], b[j], t[j], t[i], side); }
    for (int i = 1; i + 1 < n; i++) { mt(t[0], t[i], t[i + 1], cap); mt(b[0], b[i], b[i + 1], cap); }
    return mb_end();
}
static Mesh *mk_cone(int n) {
    mb_begin();
    int b[12], ap = mv(0, 0.5f, 0);
    for (int i = 0; i < n; i++) { float a = 2 * PI_F * (i + 0.5f) / n; b[i] = mv(0.5f * cosf(a), -0.5f, 0.5f * sinf(a)); }
    for (int i = 0; i < n; i++) mt(ap, b[i], b[(i + 1) % n], 0);
    for (int i = 1; i + 1 < n; i++) mt(b[0], b[i], b[i + 1], 0);
    return mb_end();
}
static Mesh *mk_ico(void) {
    static const int F[20][3] = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
                                 {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
    const float t = 1.618034f, k = 0.5f / 1.902113f;
    float bv[12][3] = {{-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t}, {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
    mb_begin();
    for (int i = 0; i < 12; i++) mv(bv[i][0] * k, bv[i][1] * k, bv[i][2] * k);
    for (int i = 0; i < 20; i++) mt(F[i][0], F[i][1], F[i][2], 0);
    return mb_end();
}
static Mesh *mk_wedge(void) {   // a ramp, high at the back (z -0.5), low at the front
    mb_begin();
    int a = mv(-0.5f, -0.5f, -0.5f), b = mv(0.5f, -0.5f, -0.5f), c = mv(0.5f, -0.5f, 0.5f), d = mv(-0.5f, -0.5f, 0.5f), e = mv(-0.5f, 0.5f, -0.5f), f = mv(0.5f, 0.5f, -0.5f);
    mq(a, b, c, d, 0); mq(a, b, f, e, 0); mq(d, c, f, e, 0); mt(a, d, e, 0); mt(b, c, f, 0);
    return mb_end();
}
static Mesh *mk_roof(void) {   // a gable roof, ridge along z
    mb_begin();
    int a = mv(-0.5f, -0.5f, -0.5f), b = mv(0.5f, -0.5f, -0.5f), c = mv(0, 0.5f, -0.5f), d = mv(-0.5f, -0.5f, 0.5f), e = mv(0.5f, -0.5f, 0.5f), f = mv(0, 0.5f, 0.5f);
    mq(a, b, e, d, 0); mq(a, c, f, d, 0); mq(b, c, f, e, 0); mt(a, b, c, 0); mt(d, e, f, 0);
    return mb_end();
}
static Mesh *mk_pyr(void) {
    mb_begin();
    int a = mv(-0.5f, -0.5f, -0.5f), b = mv(0.5f, -0.5f, -0.5f), c = mv(0.5f, -0.5f, 0.5f), d = mv(-0.5f, -0.5f, 0.5f), e = mv(0, 0.5f, 0);
    mq(a, b, c, d, 0); mt(a, b, e, 0); mt(b, c, e, 0); mt(c, d, e, 0); mt(d, a, e, 0);
    return mb_end();
}
// A side profile (z forward, y up, both from the unit box) pushed out to its own half width at each point.
// es gives the slot of the face that starts at each point, side is the slot of the two flat sides.
static Mesh *mk_extrude(int k, const float *zy, const float *hw, const uint8_t *es, int side) {
    mb_begin();
    int L[12], R[12];
    for (int i = 0; i < k; i++) { L[i] = mv(-hw[i], zy[i * 2 + 1], zy[i * 2]); R[i] = mv(hw[i], zy[i * 2 + 1], zy[i * 2]); }
    for (int i = 1; i + 1 < k; i++) { mt(L[0], L[i], L[i + 1], side); mt(R[0], R[i], R[i + 1], side); }
    for (int i = 0; i < k; i++) { int j = (i + 1) % k; mq(L[i], L[j], R[j], R[i], es ? es[i] : 0); }
    return mb_end();
}

// ---------- body profiles, z from 0.5 (front) to -0.5, y from 0 to 1
enum { BD_SEDAN, BD_CAB_SEDAN, BD_CAB_HATCH, BD_CAB_WAGON, BD_VAN, BD_TRUCKCAB, BD_PICKCAB, BD_HULL, BD_CAMPER, BD_RV,
       BD_S1_LOW, BD_S1_CAB, BD_S2_LOW, BD_S2_CAB, BD_S3_LOW, BD_S3_CAB, BD_FIN_LOW, BD_FIN_CAB, BD_COUNT };
static Mesh *BODY[BD_COUNT];
static void bodies_init(void) {
    static const float HW5[5] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, HW6[6] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
    static const float sedan[] = {0.5f, 0.12f, 0.5f, 0.7f, 0.3f, 1.0f, -0.44f, 1.0f, -0.5f, 0.72f, -0.5f, 0.1f};
    BODY[BD_SEDAN] = mk_extrude(6, sedan, HW6, NULL, 0);
    static const uint8_t ES_CAB[4] = {1, 0, 1, 0};
    static const float HWC[4] = {0.5f, 0.41f, 0.41f, 0.5f};
    static const float cab_s[] = {0.5f, 0, 0.16f, 1, -0.24f, 1, -0.5f, 0};
    BODY[BD_CAB_SEDAN] = mk_extrude(4, cab_s, HWC, ES_CAB, 1);
    static const float cab_h[] = {0.5f, 0, 0.2f, 1, -0.44f, 1, -0.5f, 0};
    BODY[BD_CAB_HATCH] = mk_extrude(4, cab_h, HWC, ES_CAB, 1);
    static const float cab_w[] = {0.5f, 0, 0.3f, 1, -0.48f, 1, -0.5f, 0};
    BODY[BD_CAB_WAGON] = mk_extrude(4, cab_w, HWC, ES_CAB, 1);
    static const uint8_t ES_VAN[5] = {0, 1, 0, 0, 0};
    static const float van[] = {0.5f, 0, 0.5f, 0.42f, 0.3f, 1, -0.5f, 1, -0.5f, 0};
    BODY[BD_VAN] = mk_extrude(5, van, HW5, ES_VAN, 0);
    static const float tcab[] = {0.5f, 0, 0.5f, 0.5f, 0.4f, 1, -0.5f, 1, -0.5f, 0};
    BODY[BD_TRUCKCAB] = mk_extrude(5, tcab, HW5, ES_VAN, 0);
    static const float pcab[] = {0.5f, 0, 0.3f, 1, -0.5f, 1, -0.5f, 0};
    static const uint8_t ES_PC[4] = {1, 0, 1, 0};
    BODY[BD_PICKCAB] = mk_extrude(4, pcab, HWC, ES_PC, 1);
    static const float hull[] = {0.5f, 1.0f, 0.3f, 0.15f, -0.5f, 0, -0.5f, 1.0f};
    static const float HWH[4] = {0.06f, 0.42f, 0.5f, 0.5f};
    BODY[BD_HULL] = mk_extrude(4, hull, HWH, NULL, 0);
    static const float camper[] = {0.5f, 0.12f, 0.5f, 0.78f, 0.38f, 1, -0.42f, 1, -0.5f, 0.85f, -0.5f, 0.1f};
    BODY[BD_CAMPER] = mk_extrude(6, camper, HW6, NULL, 0);
    static const float rv[] = {0.5f, 0, 0.5f, 0.4f, 0.42f, 0.62f, 0.42f, 1, -0.5f, 1, -0.5f, 0};
    static const uint8_t ES_RV[6] = {0, 1, 0, 0, 0, 0};
    BODY[BD_RV] = mk_extrude(6, rv, HW6, ES_RV, 0);
    // Steel Wedge: flat sides, a crisp low nose, fastback with dark louvers
    static const float s1l[] = {0.5f, 0.1f, 0.5f, 0.45f, 0.12f, 0.62f, -0.5f, 0.7f, -0.5f, 0.1f};
    BODY[BD_S1_LOW] = mk_extrude(5, s1l, HW5, NULL, 0);
    static const float s1c[] = {0.5f, 0, 0.26f, 1, 0.1f, 1, -0.5f, 0.06f};
    static const uint8_t ES_S1[4] = {1, 0, 2, 0};
    static const float HWS1[4] = {0.5f, 0.4f, 0.4f, 0.46f};
    BODY[BD_S1_CAB] = mk_extrude(4, s1c, HWS1, ES_S1, 1);
    // Low Wedge: one long slope from the nose to the roof, wide and very low
    static const float s2l[] = {0.5f, 0.06f, 0.5f, 0.3f, 0.04f, 0.7f, -0.5f, 0.78f, -0.5f, 0.06f};
    BODY[BD_S2_LOW] = mk_extrude(5, s2l, HW5, NULL, 0);
    static const float s2c[] = {0.5f, 0, 0.06f, 1, -0.26f, 1, -0.5f, 0.15f};
    static const uint8_t ES_S2[4] = {1, 0, 2, 0};
    static const float HWS2[4] = {0.5f, 0.36f, 0.36f, 0.48f};
    BODY[BD_S2_CAB] = mk_extrude(4, s2c, HWS2, ES_S2, 1);
    // Wide Strakes: wide and flat, long flat rear deck
    static const float s3l[] = {0.5f, 0.08f, 0.5f, 0.4f, 0.18f, 0.6f, -0.5f, 0.66f, -0.5f, 0.08f};
    BODY[BD_S3_LOW] = mk_extrude(5, s3l, HW5, NULL, 0);
    static const float s3c[] = {0.5f, 0, 0.1f, 1, -0.3f, 1, -0.5f, 0};
    static const uint8_t ES_S3[4] = {1, 0, 1, 0};
    static const float HWS3[4] = {0.5f, 0.38f, 0.38f, 0.5f};
    BODY[BD_S3_CAB] = mk_extrude(4, s3c, HWS3, ES_S3, 1);
    // The Fin: a long low late fifties body, flat hood and deck, a low cabin with a wraparound windshield
    static const float fl[] = {0.5f, 0.14f, 0.5f, 0.8f, 0.4f, 0.96f, -0.47f, 1.0f, -0.5f, 0.82f, -0.5f, 0.14f};
    BODY[BD_FIN_LOW] = mk_extrude(6, fl, HW6, NULL, 0);
    static const float fc[] = {0.5f, 0, 0.22f, 1, -0.3f, 1, -0.5f, 0};
    static const uint8_t ES_FC[4] = {1, 0, 1, 0};
    static const float HWFC[4] = {0.5f, 0.43f, 0.43f, 0.5f};
    BODY[BD_FIN_CAB] = mk_extrude(4, fc, HWFC, ES_FC, 1);
}

static void meshes_init(void) {
    M_BOX = mk_box();
    M_CYL6 = mk_cyl(6, 0, 0);
    M_CYL8 = mk_cyl(8, 0, 0);
    M_CYL12 = mk_cyl(12, 0, 0);
    M_WHEEL = mk_cyl(8, 2, 5);
    M_DISC = mk_cyl(10, 0, 0);
    M_CONE6 = mk_cone(6);
    M_ICO = mk_ico();
    M_WEDGE = mk_wedge();
    M_ROOF = mk_roof();
    M_PYR = mk_pyr();
    bodies_init();
}

// ---------- parts and models
#define PF_DETAIL 1   // left out far away
#define PF_FP 2       // drawn from the driver's seat
#define PF_GLOW 4     // not shaded, lamps
#define PF_DECAL 8    // stripes, drawn after what they sit on
#define PF_SPIN 16    // saucer rings that turn
#define PF_WIN 32     // windows, lit at night
#define PF_LIT 64     // sign faces, lit at night in their own color
// role: which section of a thing a part belongs to, 1 to 7, its color then comes from the thing's color scheme (0 keeps col).
// RL_SOFT pales it toward stone, for walls. RL_DARK darkens it, for roofs and doors.
#define RL_SOFT 8
#define RL_DARK 16
typedef struct { const Mesh *m; float R[9]; float s[3]; float o[3]; rgb_t col, col2; uint8_t f, role; } MPart;
static MPart *cm;
static int cmn, cmcap;
static MPart cm_dummy;
static void mset(MPart *p, int cap) { cm = p; cmn = 0; cmcap = cap; }
static MPart *PR(const Mesh *m, float sx, float sy, float sz, float ox, float oy, float oz, float yaw, float pitch, float roll, rgb_t col) {
    if (cmn >= cmcap) return &cm_dummy;
    MPart *p = &cm[cmn++];
    memset(p, 0, sizeof *p);
    p->m = m;
    rot_ypr(yaw, pitch, roll, p->R);
    p->s[0] = sx; p->s[1] = sy; p->s[2] = sz;
    p->o[0] = ox; p->o[1] = oy; p->o[2] = oz;
    p->col = col; p->col2 = col;
    return p;
}
static MPart *P(const Mesh *m, float sx, float sy, float sz, float ox, float oy, float oz, rgb_t col) { return PR(m, sx, sy, sz, ox, oy, oz, 0, 0, 0, col); }
static MPart *PD(const Mesh *m, float sx, float sy, float sz, float ox, float oy, float oz, rgb_t col) { MPart *p = P(m, sx, sy, sz, ox, oy, oz, col); p->f |= PF_DETAIL; return p; }
static void wheel(float x, float z, float d, float w, rgb_t rim) {
    MPart *p = PR(M_WHEEL, d, w, d, x, d * 0.5f, z, 0, 0, PI_F / 2, C3(30, 30, 32));
    p->col2 = rim;
}
// No wheel face may sit flush with a body side: the two would flicker through each other. A wheel within 3 cm of a side moves 6 cm in.
static int wheel_moves;   // test count
static void wheel_clear(int a0) {
    for (int i = a0; i < cmn; i++) {
        MPart *w = &cm[i];
        if (w->m != M_WHEEL) continue;
        float r = w->s[0] * 0.5f, hw = w->s[1] * 0.5f, sg = w->o[0] < 0 ? -1.0f : 1.0f;
        for (int pass = 0; pass < 6; pass++) {
            bool hit = false;
            for (int j = a0; j < cmn && !hit; j++) {
                const MPart *b = &cm[j];
                if (j == i || (b->m != M_BOX && b->m != M_WEDGE)) continue;
                if (fabsf(fabsf(b->R[0]) - 1) > 0.01f || fabsf(b->R[4] - 1) > 0.01f) continue;   // square to the car only
                if (w->o[2] + r < b->o[2] - b->s[2] * 0.5f || w->o[2] - r > b->o[2] + b->s[2] * 0.5f) continue;
                if (w->o[1] + r < b->o[1] - b->s[1] * 0.5f || w->o[1] - r > b->o[1] + b->s[1] * 0.5f) continue;
                for (int f = -1; f <= 1 && !hit; f += 2) for (int q = -1; q <= 1 && !hit; q += 2)
                    if (fabsf(w->o[0] + q * hw - (b->o[0] + f * b->s[0] * 0.5f)) < 0.03f) hit = true;
            }
            if (!hit) break;
            w->o[0] -= sg * 0.06f; wheel_moves++;
        }
    }
}
static void lamps(float hw, float y, float zf, float zr, float w) {   // head lamps and tail lamps
    for (int s = -1; s <= 1; s += 2) {
        MPart *h = PD(M_BOX, w, 0.12f, 0.06f, s * (hw - w * 0.5f - 0.08f), y, zf, C3(250, 245, 210));
        h->f |= PF_GLOW;
        MPart *t = PD(M_BOX, w, 0.12f, 0.06f, s * (hw - w * 0.5f - 0.08f), y, zr, C3(210, 30, 30));
        t->f |= PF_GLOW;
    }
}

static const rgb_t PAINT[24] = {
    C3(200, 30, 30), C3(236, 236, 230), C3(176, 180, 186), C3(30, 30, 34), C3(240, 200, 30), C3(40, 80, 190), C3(40, 140, 70), C3(240, 120, 30),
    C3(30, 150, 150), C3(110, 50, 150), C3(230, 110, 160), C3(110, 25, 35), C3(25, 35, 80), C3(150, 210, 40), C3(230, 215, 170), C3(110, 70, 40),
    C3(110, 170, 230), C3(200, 160, 60), C3(100, 104, 110), C3(150, 220, 190), C3(240, 120, 100), C3(110, 120, 50), C3(200, 40, 140), C3(180, 100, 60)};
static const char *const PAINT_NAME[24] = {"Red", "White", "Steel", "Black", "Yellow", "Blue", "Green", "Orange", "Teal", "Purple", "Pink", "Maroon",
                                           "Navy", "Lime", "Cream", "Brown", "Sky", "Gold", "Gray", "Mint", "Coral", "Olive", "Magenta", "Copper"};
static const rgb_t RIM[6] = {C3(200, 204, 210), C3(40, 40, 44), C3(210, 170, 70), C3(240, 240, 240), C3(200, 40, 40), C3(160, 110, 60)};
static const char *const RIM_NAME[6] = {"Silver", "Black", "Gold", "White", "Red", "Bronze"};
static const rgb_t STRIPE[6] = {0, C3(240, 240, 240), C3(25, 25, 28), C3(210, 30, 30), C3(40, 80, 200), C3(220, 180, 60)};
static const char *const STRIPE_NAME[6] = {"None", "White", "Black", "Red", "Blue", "Gold"};
static const char *const WING_NAME[3] = {"None", "Lip", "Big Wing"};
static const char *const CAR_NAME[4] = {"Steel Wedge", "Low Wedge", "Wide Strakes", "The Fin"};

typedef struct { int model, paint, rim, wing, stripe; } CarSpec;
typedef struct { float hl, hw, hh, eye_y, eye_z, eye_x, top, accel, grip; } CarDims;
static const CarDims CDIM[4] = {
    {2.1f, 0.93f, 1.14f, 1.02f, -0.15f, -0.36f, 55, 9.0f, 7.5f},
    {2.08f, 1.0f, 1.07f, 0.92f, -0.2f, -0.38f, 76, 12.0f, 8.5f},
    {2.24f, 0.99f, 1.13f, 1.0f, -0.1f, -0.38f, 70, 11.0f, 8.0f},
    {2.75f, 1.0f, 1.27f, 1.07f, -0.3f, -0.4f, 62, 8.5f, 7.0f},   // The Fin: long, heavy, a cruiser
};
// ---------- color schemes: each car, building, trailer or load takes one, then each of its sections a random color from it
#define NSCH 28
static const rgb_t SCH[NSCH][5] = {
    {C3(196, 98, 62), C3(226, 200, 150), C3(138, 156, 116), C3(150, 70, 44), C3(240, 228, 204)},    // desert dusk
    {C3(30, 52, 96), C3(238, 238, 232), C3(120, 180, 226), C3(222, 204, 160), C3(236, 112, 94)},    // coast
    {C3(44, 88, 56), C3(110, 140, 70), C3(110, 76, 48), C3(232, 222, 196), C3(128, 128, 60)},       // forest
    {C3(250, 100, 190), C3(60, 220, 240), C3(186, 150, 240), C3(110, 50, 170), C3(150, 240, 200)},  // vaporwave
    {C3(230, 40, 150), C3(250, 130, 40), C3(250, 220, 60), C3(70, 30, 110), C3(24, 20, 34)},        // outrun
    {C3(60, 200, 220), C3(150, 220, 60), C3(130, 200, 250), C3(244, 250, 252), C3(40, 170, 110)},   // aqua gloss
    {C3(210, 30, 30), C3(240, 240, 240), C3(26, 26, 30), C3(220, 180, 60), C3(130, 134, 140)},      // racing
    {C3(40, 150, 150), C3(200, 36, 50), C3(240, 230, 200), C3(180, 184, 190), C3(220, 170, 40)},    // diner
    {C3(80, 110, 150), C3(240, 240, 236), C3(50, 54, 60), C3(190, 194, 198), C3(220, 206, 176)},    // nordic
    {C3(210, 100, 30), C3(120, 36, 40), C3(214, 170, 50), C3(110, 72, 44), C3(120, 120, 56)},       // autumn
    {C3(250, 226, 60), C3(150, 220, 50), C3(250, 140, 30), C3(246, 246, 240), C3(60, 150, 60)},     // citrus
    {C3(24, 24, 28), C3(240, 240, 238), C3(130, 132, 136), C3(180, 186, 194), C3(70, 72, 78)},      // black and white
    {C3(120, 76, 44), C3(226, 120, 40), C3(214, 170, 50), C3(130, 140, 60), C3(236, 222, 190)},     // seventies
    {C3(246, 180, 196), C3(170, 236, 210), C3(250, 236, 160), C3(170, 206, 246), C3(206, 180, 240)},// pastel
    {C3(92, 100, 60), C3(190, 176, 130), C3(160, 130, 90), C3(50, 70, 44), C3(34, 34, 30)},         // field
    {C3(20, 60, 130), C3(30, 150, 160), C3(150, 220, 210), C3(240, 246, 246), C3(16, 30, 70)},      // ocean
    {C3(100, 40, 140), C3(220, 180, 60), C3(30, 40, 90), C3(240, 236, 226), C3(120, 30, 46)},       // royal
    {C3(244, 244, 240), C3(250, 200, 30), C3(30, 50, 110), C3(240, 110, 30), C3(120, 124, 130)},    // work fleet
    {C3(230, 40, 60), C3(250, 150, 190), C3(250, 250, 246), C3(60, 200, 200), C3(250, 220, 70)},    // candy
    {C3(170, 96, 70), C3(200, 150, 70), C3(100, 74, 54), C3(170, 166, 152), C3(116, 120, 70)},      // earth
    {C3(250, 120, 100), C3(250, 190, 150), C3(220, 60, 140), C3(250, 170, 50), C3(130, 70, 170)},   // sunset
    {C3(60, 64, 70), C3(170, 80, 40), C3(150, 156, 164), C3(26, 26, 28), C3(240, 130, 30)},         // steel mill
    {C3(150, 226, 196), C3(196, 200, 206), C3(246, 248, 246), C3(40, 140, 130), C3(56, 60, 64)},    // mint chrome
    {C3(20, 30, 70), C3(190, 196, 206), C3(16, 16, 20), C3(160, 210, 246), C3(110, 70, 180)},       // midnight
    {C3(40, 200, 200), C3(250, 110, 160), C3(160, 230, 60), C3(250, 220, 60), C3(250, 250, 246)},   // tropic
    {C3(160, 56, 44), C3(236, 226, 200), C3(40, 80, 56), C3(30, 30, 32), C3(200, 170, 120)},        // brick town
    {C3(190, 110, 60), C3(70, 150, 130), C3(236, 226, 200), C3(100, 64, 40), C3(210, 170, 70)},     // copper
    {C3(40, 90, 250), C3(80, 250, 120), C3(240, 50, 200), C3(20, 20, 26), C3(250, 236, 60)},        // arcade
};
static int cur_sch;
static void scheme_pick(void) { cur_sch = (int)(rnd32() % NSCH); }
static rgb_t rnd_paint(void) { return SCH[cur_sch][rnd32() % 5]; }
static uint32_t paint_id;   // the world thing being drawn or broken, its parts with a role take colors from it, 0 for none
static inline uint32_t mix32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
static rgb_t role_col(uint32_t id, uint8_t role) {
    uint32_t h = mix32(id * 2654435761u + 77u);
    const rgb_t *sc = SCH[h % NSCH];
    int sec = role & 7, k = (int)(mix32(h + (uint32_t)sec * 0x9e3779b9u) % 5);
    if (sec == 2) { int k1 = (int)(mix32(h + 0x9e3779b9u) % 5); if (k == k1) k = (k + 1 + (int)((h >> 8) % 4)) % 5; }   // the second section never matches the first
    rgb_t c = sc[k];
    if (role & RL_SOFT) c = cmix(c, C3(214, 208, 196), 0.45f);
    if (role & RL_DARK) c = cscale(c, 0.62f);
    return c;
}
static inline rgb_t part_col(const MPart *q) { return paint_id && q->role ? role_col(paint_id, q->role) : q->col; }
static inline rgb_t part_col2(const MPart *q) { return paint_id && q->role && q->col2 == q->col ? role_col(paint_id, q->role) : q->col2; }
// gives the parts from index a on that are colored c1 or c2 the roles 1 and 2, so a parked copy takes its own colors
static void tag_roles(int a, rgb_t c1, rgb_t c2) {
    for (int i = a; i < cmn; i++) {
        if (cm[i].role) continue;
        if (cm[i].col == c1) cm[i].role = 1;
        else if (cm[i].col == c2) cm[i].role = 2;
    }
}
static rgb_t sports_paint;   // set for a traffic sports car, the garage paint is used when 0

// The sports cars' wheels: a little smaller and narrower than drawn first, so the body covers their tops and sides.
static void swheel(float x, float z, float d, float w, rgb_t rim) { wheel(x + (x < 0 ? 0.03f : -0.03f), z, d * 0.86f, w * 0.88f, rim); }
// One of the three sports cars, from the garage choices. Traffic uses the same shapes with random choices.
static void build_sports_parts(const CarSpec *c);
static void wheel_clear(int a0);
static void build_sports(const CarSpec *c) { int a0 = cmn; build_sports_parts(c); wheel_clear(a0); }
static void build_sports_parts(const CarSpec *c) {
    rgb_t col = sports_paint ? sports_paint : PAINT[c->paint % 24], rim = RIM[c->rim % 6], dark = C3(26, 26, 28);
    float L, W;
    MPart *p;
    if (c->model == 0) {
        L = 4.2f; W = 1.86f;
        p = P(BODY[BD_S1_LOW], W, 0.62f, L, 0, 0.28f, 0, col); p->f |= PF_FP;
        P(BODY[BD_S1_CAB], W * 0.84f, 0.52f, 2.55f, 0, 0.62f, -0.72f, col);
        PD(M_BOX, W + 0.03f, 0.14f, L * 0.98f, 0, 0.42f, 0, dark);   // the black band low on the sides
        for (int i = 0; i < 4; i++) PD(M_BOX, W * 0.7f, 0.03f, 0.12f, 0, 0.78f + i * 0.07f, -1.35f - i * 0.17f, dark)->f |= PF_DECAL;   // louvers
        lamps(W * 0.5f, 0.6f, L * 0.5f, -L * 0.5f, 0.42f);
        swheel(-W * 0.5f + 0.13f, 1.25f, 0.66f, 0.26f, rim); swheel(W * 0.5f - 0.13f, 1.25f, 0.66f, 0.26f, rim);
        swheel(-W * 0.5f + 0.13f, -1.3f, 0.7f, 0.3f, rim); swheel(W * 0.5f - 0.13f, -1.3f, 0.7f, 0.3f, rim);
    } else if (c->model == 1) {
        L = 4.15f; W = 2.0f;
        p = P(BODY[BD_S2_LOW], W, 0.6f, L, 0, 0.25f, 0, col); p->f |= PF_FP;
        P(BODY[BD_S2_CAB], W * 0.8f, 0.47f, 2.1f, 0, 0.6f, -0.5f, col);
        for (int s = -1; s <= 1; s += 2) {
            PD(M_WEDGE, 0.06f, 0.2f, 0.7f, s * (W * 0.5f), 0.62f, -0.55f, dark);   // side ducts
            P(M_BOX, 0.45f, 0.32f, 0.9f, s * (W * 0.5f - 0.32f), 0.86f, -1.25f, col);   // air boxes behind the cabin
        }
        lamps(W * 0.5f, 0.38f, L * 0.5f, -L * 0.5f, 0.5f);
        swheel(-W * 0.5f + 0.14f, 1.25f, 0.64f, 0.26f, rim); swheel(W * 0.5f - 0.14f, 1.25f, 0.64f, 0.26f, rim);
        swheel(-W * 0.5f + 0.16f, -1.3f, 0.7f, 0.36f, rim); swheel(W * 0.5f - 0.16f, -1.3f, 0.7f, 0.36f, rim);
    } else if (c->model == 3) {   // The Fin: tailfins of the real late fifties size, chrome bumpers, twin headlamps, bullet tail lamps
        L = 5.5f; W = 2.0f;
        rgb_t chrome = C3(214, 218, 224);
        p = P(BODY[BD_FIN_LOW], W, 0.6f, L, 0, 0.3f, 0, col); p->f |= PF_FP;
        P(BODY[BD_FIN_CAB], W * 0.86f, 0.4f, 2.0f, 0, 0.87f, -0.25f, col);
        float deck = 0.3f + 0.6f * 0.99f;
        for (int s = -1; s <= 1; s += 2) {
            PR(M_WEDGE, 0.12f, 0.3f, 1.8f, s * (W * 0.5f - 0.07f), deck + 0.15f, -L * 0.5f + 0.9f, 0, 0, s * 0.06f, col);   // the fin, rising gently to the back
            p = PR(M_CYL8, 0.13f, 0.08f, 0.13f, s * (W * 0.5f - 0.07f), deck + 0.12f, -L * 0.5f - 0.02f, 0, PI_F / 2, 0, C3(220, 30, 30)); p->f |= PF_GLOW | PF_DETAIL;   // bullet tail lamp
            PD(M_BOX, 0.03f, 0.05f, L * 0.62f, s * (W * 0.5f + 0.01f), 0.62f, -0.2f, chrome);   // the chrome spear along the side
            if (c->stripe > 0) PD(M_BOX, 0.025f, 0.16f, L * 0.42f, s * (W * 0.5f + 0.008f), 0.53f, -0.75f, STRIPE[c->stripe % 6])->f |= PF_DECAL;   // the side cove in a second color
            for (int t = 0; t < 2; t++) { p = PD(M_BOX, 0.2f, 0.17f, 0.05f, s * (W * 0.5f - 0.2f - t * 0.25f), 0.72f, L * 0.5f + 0.01f, C3(250, 245, 210)); p->f |= PF_GLOW; }   // twin headlamps
        }
        PD(M_BOX, W * 0.5f, 0.2f, 0.04f, 0, 0.62f, L * 0.5f + 0.01f, dark);   // grille
        for (int i = 0; i < 3; i++) PD(M_BOX, W * 0.5f, 0.025f, 0.05f, 0, 0.55f + i * 0.07f, L * 0.5f + 0.02f, chrome);
        PD(M_BOX, W + 0.06f, 0.14f, 0.16f, 0, 0.38f, L * 0.5f + 0.04f, chrome);   // front bumper
        PD(M_BOX, W + 0.06f, 0.14f, 0.16f, 0, 0.38f, -L * 0.5f - 0.04f, chrome);   // rear bumper
        PD(M_BOX, 0.05f, 0.06f, 0.25f, 0, deck + 0.03f, L * 0.5f - 0.2f, chrome);   // hood ornament
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), 1.6f, 0.7f, 0.24f, rim); wheel(s * (W * 0.5f - 0.15f), -1.55f, 0.7f, 0.24f, rim); }
    } else {
        L = 4.48f; W = 1.98f;
        p = P(BODY[BD_S3_LOW], W, 0.62f, L, 0, 0.26f, 0, col); p->f |= PF_FP;
        P(BODY[BD_S3_CAB], W * 0.78f, 0.52f, 1.9f, 0, 0.62f, -0.2f, col);
        P(M_BOX, W + 0.06f, 0.36f, 1.7f, 0, 0.5f, -1.25f, col);   // the wide hips
        for (int s = -1; s <= 1; s += 2) {
            PD(M_BOX, 0.04f, 0.32f, 1.5f, s * (W * 0.5f + 0.03f), 0.58f, -0.55f, dark);
            for (int i = 0; i < 5; i++) PD(M_BOX, 0.06f, 0.035f, 1.5f, s * (W * 0.5f + 0.05f), 0.45f + i * 0.065f, -0.55f, col);   // strakes
        }
        for (int i = 0; i < 4; i++) PD(M_BOX, W * 0.9f, 0.035f, 0.05f, 0, 0.42f + i * 0.07f, -L * 0.5f - 0.01f, dark);   // rear grille
        lamps(W * 0.5f, 0.55f, L * 0.5f, -L * 0.5f - 0.02f, 0.4f);
        swheel(-W * 0.5f + 0.14f, 1.35f, 0.64f, 0.26f, rim); swheel(W * 0.5f - 0.14f, 1.35f, 0.64f, 0.26f, rim);
        swheel(-W * 0.5f + 0.16f, -1.35f, 0.7f, 0.34f, rim); swheel(W * 0.5f - 0.16f, -1.35f, 0.7f, 0.34f, rim);
    }
    // the dash in front of the driver, only seen from inside
    const CarDims *cd = &CDIM[c->model % 4];
    p = P(M_BOX, W * 0.8f, 0.25f, 0.3f, 0, cd->eye_y - 0.315f, cd->eye_z + 0.45f, dark); p->f |= PF_FP;
    if (c->stripe > 0 && c->model != 3) {
        rgb_t sc = STRIPE[c->stripe % 6];
        int lb = c->model == 0 ? BD_S1_LOW : c->model == 1 ? BD_S2_LOW : BD_S3_LOW;
        float lh = c->model == 0 ? 0.62f : c->model == 1 ? 0.6f : 0.62f, ly = c->model == 1 ? 0.25f : c->model == 0 ? 0.28f : 0.26f;
        for (int s = -1; s <= 1; s += 2) { p = P(BODY[lb], 0.2f, lh + 0.015f, L + 0.01f, s * 0.2f, ly, 0, sc); p->f |= PF_DECAL | PF_FP; }
    }
    if (c->wing == 1) P(M_WEDGE, W * 0.9f, 0.08f, 0.25f, 0, c->model == 1 ? 1.02f : 0.95f, -L * 0.5f + 0.15f, col);
    if (c->wing == 2) {
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.06f, 0.3f, 0.12f, s * 0.55f, 1.05f, -L * 0.5f + 0.3f, dark);
        P(M_BOX, W * 0.95f, 0.05f, 0.42f, 0, 1.22f, -L * 0.5f + 0.28f, col);
    }
}

// ---------- traffic vehicles, with random parts and colors
enum { V_SEDAN, V_HATCH, V_WAGON, V_PICKUP, V_VAN, V_BOXTRUCK, V_RV, V_BUS, V_SPORT, V_SUV, V_COUPE, V_JEEP, V_MINI, V_LIMO, V_ICE, V_TOW, V_CLASSIC, V_POLICE, V_AMBUL, V_FIRE, V_RESCUE, V_KINDS };
#define V_EMERGENCY(k) ((k) >= V_POLICE && (k) <= V_RESCUE)
// Emergency lights: glowing parts in these exact colors flash, bright and dim in turn
static const rgb_t BEAC_R = C3(255, 36, 36), BEAC_RD = C3(96, 16, 16), BEAC_B = C3(40, 110, 255), BEAC_BD = C3(14, 34, 96), BEAC_W = C3(255, 255, 236), BEAC_WD = C3(96, 96, 88), BEAC_A = C3(255, 168, 24), BEAC_AD = C3(100, 64, 10);
// A car from My Collection is built with the paint and wheels its owner chose, when this is set
static bool veh_force_on;
static rgb_t veh_paint_force;
static int veh_rim_force = -1;

enum { T_NONE, T_BOAT, T_CAMPER, T_UTIL };
typedef struct { float hl, hw, hh; } Dims;
// Free model looks for some kinds (gr_hmodel.inc fills these at start). They are whole models of their own and never mix with built parts.
// veh_look picks one for the next build: 0 the built look, k the free look k-1. A saved or for sale vehicle keeps its own number.
#define CAR_FREE_MAX 14
typedef struct { MPart p[16]; MPart *fp; uint8_t n, fn, livery; float hl, hw, hh; } CarFree;
static CarFree car_free[V_KINDS][CAR_FREE_MAX];
static uint8_t car_free_n[V_KINDS];
static uint8_t veh_look;
#if defined(SDLGL) && !defined(__EMSCRIPTEN__)
static void load_step(int pct);   // the Loading picture while the game gets ready, in gr_sdl.inc
#else
#define load_step(pct) ((void)0)   // the web page shows its own
#endif
static void build_car_free(void);
static void build_bldg_free(void);

static void build_vehicle_parts(int kind, Dims *d) {
    scheme_pick();
    int a0 = cmn;
    rgb_t col = rnd_paint(), col2 = frand() < 0.45f ? rnd_paint() : col, rim = RIM[rnd32() % 6], dark = C3(28, 28, 30), chrome = C3(190, 194, 200);
    if (veh_force_on && veh_paint_force) col = col2 = veh_paint_force;
    if (veh_force_on && veh_rim_force >= 0) rim = RIM[veh_rim_force % 6];
    float L, W, H;
    MPart *p;
    if (veh_look && car_free_n[kind]) {   // a free model look: its own shape and colors, the body in this car's paint
        const CarFree *cf = &car_free[kind][(veh_look - 1) % car_free_n[kind]];
        for (int i = 0; i < cf->n; i++) {
            const MPart *q = &cf->p[i];
            p = P(q->m, 1, 1, 1, 0, 0, 0, q->role == 1 && (!cf->livery || (veh_force_on && veh_paint_force)) ? col : q->col);
            if (q->role == 1 && (!cf->livery || (veh_force_on && veh_paint_force))) p->role = 1;   // a taxi or bus keeps its own colors unless its owner paints it
        }
        L = cf->hl * 2; W = cf->hw * 2; H = cf->hh;
        if (V_EMERGENCY(kind)) {   // the same flashing bar as the built ones, on the roof
            rgb_t b1 = BEAC_R, b2 = kind == V_POLICE ? BEAC_B : BEAC_W;
            P(M_BOX, W * 0.6f, 0.1f, 0.3f, 0, H, -L * 0.05f, C3(24, 24, 28));
            for (int k = 0; k < 4; k++) P(M_BOX, W * 0.14f, 0.13f, 0.26f, (k - 1.5f) * W * 0.15f, H + 0.11f, -L * 0.05f, k < 2 ? b1 : b2)->f |= PF_GLOW;
            H += 0.25f;
        }
        if (!V_EMERGENCY(kind)) tag_roles(a0, col, col2);
        d->hl = L * 0.5f; d->hw = W * 0.5f; d->hh = H;
        return;
    }
    switch (kind) {
    case V_SEDAN: case V_HATCH: case V_WAGON: {
        L = kind == V_HATCH ? frange(3.7f, 4.1f) : frange(4.4f, 4.9f); W = frange(1.7f, 1.86f); H = 0.62f;
        P(BODY[BD_SEDAN], W, H, L, 0, 0.3f, 0, col);
        int cb = kind == V_SEDAN ? BD_CAB_SEDAN : kind == V_HATCH ? BD_CAB_HATCH : BD_CAB_WAGON;
        float cl = kind == V_SEDAN ? L * 0.5f : L * 0.62f, cz = kind == V_SEDAN ? -L * 0.08f : -L * 0.17f;
        P(BODY[cb], W * 0.9f, frange(0.46f, 0.56f), cl, 0, 0.86f, cz, col2);
        bool bl = frand() < 0.5f;
        PD(M_BOX, W + 0.04f, 0.16f, 0.18f, 0, 0.45f, L * 0.5f, bl ? dark : chrome);
        PD(M_BOX, W + 0.04f, 0.16f, 0.18f, 0, 0.45f, -L * 0.5f, bl ? dark : chrome);
        if (frand() < 0.25f) for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.05f, 0.05f, cl * 0.7f, s * W * 0.33f, 1.4f, cz, dark);   // roof rack
        if (frand() < 0.2f) PD(M_WEDGE, W * 0.85f, 0.07f, 0.22f, 0, 0.95f, -L * 0.5f + 0.15f, frand() < 0.5f ? dark : col);
        if (frand() < 0.06f) { p = PD(M_BOX, 0.5f, 0.22f, 0.25f, 0, 1.45f, cz, C3(250, 210, 40)); p->f |= PF_GLOW; }   // a taxi light
        lamps(W * 0.5f, 0.68f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        float wd = 0.64f;
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.32f, wd, 0.22f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.32f, wd, 0.22f, rim); }
        H = 1.45f;
        break;
    }
    case V_SPORT: {
        CarSpec c = {(int)(rnd32() % 4), 0, (int)(rnd32() % 6), (int)(rnd32() % 3), frand() < 0.3f ? 1 + (int)(rnd32() % 5) : 0};
        sports_paint = col;
        build_sports(&c);
        sports_paint = 0;
        for (int i = 0; i < cmn; i++) cm[i].f &= (uint8_t)~PF_FP;
        L = c.model == 3 ? 5.5f : 4.3f; W = c.model == 3 ? 2.0f : 1.95f; H = c.model == 3 ? 1.27f : 1.15f;
        break;
    }
    case V_PICKUP: {
        L = frange(5.2f, 5.8f); W = frange(1.9f, 2.0f);
        float fz = L * 0.5f, cabz = fz - 1.6f;
        P(M_BOX, W, 0.6f, 1.5f, 0, 0.85f, fz - 0.75f, col);   // hood
        P(BODY[BD_PICKCAB], W, 0.95f, 1.7f, 0, 0.85f, cabz - 0.4f, col2);
        P(M_BOX, W, 0.45f, L, 0, 0.62f, 0, col);   // frame and the lower body
        float bz0 = cabz - 1.25f, bl = L * 0.5f + bz0;
        P(M_BOX, 0.08f, 0.55f, bl, -W * 0.5f + 0.04f, 1.1f, bz0 - bl * 0.5f, col);
        P(M_BOX, 0.08f, 0.55f, bl, W * 0.5f - 0.04f, 1.1f, bz0 - bl * 0.5f, col);
        P(M_BOX, W, 0.55f, 0.08f, 0, 1.1f, -L * 0.5f + 0.04f, col);   // tailgate
        float r = frand();
        if (r < 0.3f) { p = P(M_BOX, W - 0.1f, 0.7f, bl, 0, 1.6f, bz0 - bl * 0.5f, frand() < 0.5f ? C3(236, 236, 230) : col); }   // a camper shell
        else if (r < 0.5f) { for (int i = 0; i < 2; i++) PD(M_BOX, W, 0.06f, 0.06f, 0, 2.05f, bz0 - 0.2f - i * (bl - 0.4f), dark); for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.06f, 0.06f, bl, s * W * 0.45f, 2.1f, bz0 - bl * 0.5f, dark); }   // ladder rack
        else if (r < 0.65f) { for (int i = 0, nc = irange(1, 3); i < nc; i++) P(M_BOX, frange(0.5f, 0.9f), frange(0.4f, 0.8f), frange(0.5f, 0.9f), frange(-0.4f, 0.4f), 1.1f + 0.3f, bz0 - frange(0.4f, bl - 0.4f), rnd_paint())->role = (uint8_t)(3 + i); }   // crates
        if (frand() < 0.3f) { p = PD(M_BOX, W * 0.7f, 0.1f, 0.14f, 0, 1.82f, cabz + 0.2f, C3(250, 200, 60)); p->f |= PF_GLOW; }   // light bar
        PD(M_BOX, W + 0.06f, 0.2f, 0.2f, 0, 0.6f, L * 0.5f, chrome);
        lamps(W * 0.5f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.32f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.32f, 0.78f, 0.28f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.3f, 0.78f, 0.28f, rim); }
        H = 1.85f;
        break;
    }
    case V_VAN: {
        L = frange(4.8f, 5.4f); W = 2.0f; H = 1.65f;
        P(BODY[BD_VAN], W, H, L, 0, 0.4f, 0, col);
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.4f, L * 0.55f, s * (W * 0.5f + 0.01f), 1.55f, -L * 0.05f, C3(40, 55, 75));
        if (col2 != col) for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.25f, L * 0.9f, s * (W * 0.5f + 0.015f), 0.9f, 0, col2)->f |= PF_DECAL;
        lamps(W * 0.5f, 0.8f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.33f, 0.7f, 0.24f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.32f, 0.7f, 0.24f, rim); }
        H = 2.05f;
        break;
    }
    case V_BOXTRUCK: {
        L = frange(7.0f, 8.0f); W = 2.4f;
        rgb_t boxc = frand() < 0.35f ? C3(236, 236, 230) : rnd_paint();
        P(BODY[BD_TRUCKCAB], W - 0.1f, 1.9f, 2.0f, 0, 0.55f, L * 0.5f - 1.0f, col);
        P(M_BOX, W, 2.7f, L - 2.2f, 0, 0.75f + 1.35f + 0.2f, -1.1f, boxc)->role = boxc == C3(236, 236, 230) ? 0 : 3;
        P(M_BOX, W - 0.4f, 0.35f, L, 0, 0.6f, 0, dark);
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.45f, L - 2.3f, s * (W * 0.5f + 0.01f), 1.6f, -1.1f, col2 == col ? rnd_paint() : col2)->f |= PF_DECAL;
        for (int i = cmn - 2; i < cmn; i++) if (cm[i].col != col && cm[i].col != col2) cm[i].role = 4;
        lamps(W * 0.5f - 0.05f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), L * 0.5f - 1.1f, 0.95f, 0.3f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.28f, 0.95f, 0.5f, rim); }
        H = 3.4f;
        break;
    }
    case V_RV: {
        L = frange(7.5f, 9.0f); W = 2.4f; H = 2.7f;
        rgb_t base = C3(236, 234, 222);
        P(BODY[BD_RV], W, H, L, 0, 0.6f, 0, base);
        for (int s = -1; s <= 1; s += 2) {
            PD(M_BOX, 0.03f, 0.22f, L * 0.92f, s * (W * 0.5f + 0.01f), 1.3f, -0.1f, col)->f |= PF_DECAL;
            PD(M_BOX, 0.03f, 0.12f, L * 0.92f, s * (W * 0.5f + 0.012f), 1.55f, -0.1f, col2 == col ? rnd_paint() : col2)->f |= PF_DECAL;
            if (cm[cmn - 1].col != col2) cm[cmn - 1].role = 4;
            PD(M_BOX, 0.03f, 0.45f, L * 0.4f, s * (W * 0.5f + 0.014f), 2.2f, -L * 0.15f, C3(40, 55, 75));
        }
        PD(M_BOX, 0.9f, 0.4f, 1.0f, 0, 3.5f, -L * 0.2f, C3(220, 220, 214));   // roof unit
        lamps(W * 0.5f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), L * 0.5f - 1.3f, 0.9f, 0.3f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.22f, 0.9f, 0.3f, rim); }
        H = 3.6f;
        break;
    }
    case V_SUV: {   // tall and boxy, sometimes a roof rack and a spare wheel on the back
        L = frange(4.5f, 5.0f); W = frange(1.9f, 2.0f);
        P(BODY[BD_SEDAN], W, 0.8f, L, 0, 0.45f, 0, col);
        P(BODY[BD_CAB_WAGON], W * 0.92f, frange(0.58f, 0.68f), L * 0.68f, 0, 1.2f, -L * 0.13f, col2);
        PD(M_BOX, W + 0.06f, 0.22f, L * 0.9f, 0, 0.5f, 0, dark);   // dark lower cladding
        if (frand() < 0.5f) for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.06f, 0.06f, L * 0.5f, s * W * 0.38f, 1.88f, -L * 0.13f, dark);
        if (frand() < 0.4f) PR(M_WHEEL, 0.72f, 0.25f, 0.72f, 0, 1.0f, -L * 0.5f - 0.14f, 0, PI_F / 2, 0, C3(30, 30, 32));
        lamps(W * 0.5f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.31f, 0.8f, 0.27f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.31f, 0.8f, 0.27f, rim); }
        H = 1.95f;
        break;
    }
    case V_COUPE: {   // low two door with a fastback
        L = frange(4.2f, 4.6f); W = 1.85f;
        P(BODY[BD_SEDAN], W, 0.55f, L, 0, 0.3f, 0, col);
        P(BODY[BD_S1_CAB], W * 0.84f, 0.46f, L * 0.48f, 0, 0.8f, -L * 0.06f, col2);
        if (frand() < 0.35f) P(M_WEDGE, W * 0.85f, 0.08f, 0.22f, 0, 0.9f, -L * 0.5f + 0.15f, frand() < 0.5f ? dark : col);
        if (frand() < 0.4f) for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.06f, L * 0.9f, s * (W * 0.5f + 0.01f), 0.62f, 0, chrome);
        lamps(W * 0.5f, 0.62f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.32f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.32f, 0.64f, 0.24f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.32f, 0.66f, 0.26f, rim); }
        H = 1.32f;
        break;
    }
    case V_JEEP: {   // an open top off roader with a roll bar and a spare wheel
        L = frange(3.8f, 4.2f); W = 1.8f;
        P(M_BOX, W, 0.75f, L, 0, 0.85f, 0, col);
        P(M_BOX, W * 0.9f, 0.2f, L * 0.36f, 0, 1.3f, L * 0.3f, col);   // the hood
        P(M_BOX, W * 0.9f, 0.5f, 0.06f, 0, 1.55f, L * 0.1f, C3(40, 55, 75));   // windshield
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.08f, 0.9f, 0.08f, s * W * 0.42f, 1.65f, -L * 0.15f, dark);
        P(M_BOX, W * 0.9f, 0.08f, 0.08f, 0, 2.1f, -L * 0.15f, dark);   // roll bar
        PD(M_BOX, W * 0.7f, 0.3f, 0.5f, 0, 1.35f, -L * 0.05f, C3(60, 50, 44));   // seats
        PR(M_WHEEL, 0.8f, 0.28f, 0.8f, 0, 1.1f, -L * 0.5f - 0.15f, 0, PI_F / 2, 0, C3(30, 30, 32));
        lamps(W * 0.5f, 1.05f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.25f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.05f), L * 0.32f, 0.86f, 0.32f, rim); wheel(s * (W * 0.5f - 0.05f), -L * 0.3f, 0.86f, 0.32f, rim); }
        H = 2.15f;
        break;
    }
    case V_MINI: {   // a tiny round city car
        L = frange(2.5f, 2.9f); W = 1.5f;
        P(M_ICO, W, 1.2f, L, 0, 0.95f, 0, col);
        PD(M_ICO, W * 0.9f, 0.5f, L * 0.75f, 0, 1.2f, -0.05f, C3(40, 55, 75));   // the window band
        if (col2 != col) PD(M_BOX, W * 0.8f, 0.06f, L * 0.4f, 0, 1.58f, -0.1f, col2);
        lamps(W * 0.45f, 0.75f, L * 0.48f, -L * 0.48f, 0.22f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.1f), L * 0.3f, 0.5f, 0.2f, rim); wheel(s * (W * 0.5f - 0.1f), -L * 0.3f, 0.5f, 0.2f, rim); }
        H = 1.58f;
        break;
    }
    case V_LIMO: {   // a long stretch car, black or white with dark windows
        L = frange(6.8f, 7.6f); W = 1.95f;
        rgb_t lc = frand() < 0.6f ? C3(24, 24, 28) : C3(240, 240, 236);
        P(BODY[BD_SEDAN], W, 0.6f, L, 0, 0.3f, 0, lc);
        P(BODY[BD_CAB_SEDAN], W * 0.9f, 0.5f, L * 0.66f, 0, 0.86f, -L * 0.05f, lc);
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.3f, L * 0.55f, s * (W * 0.45f), 1.08f, -L * 0.05f, C3(30, 34, 40));
        PD(M_BOX, W + 0.04f, 0.14f, 0.18f, 0, 0.45f, L * 0.5f, chrome); PD(M_BOX, W + 0.04f, 0.14f, 0.18f, 0, 0.45f, -L * 0.5f, chrome);
        lamps(W * 0.5f, 0.68f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.36f, 0.66f, 0.22f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.36f, 0.66f, 0.22f, rim); }
        H = 1.36f;
        break;
    }
    case V_ICE: {   // an ice cream truck: pastel van, a serving window, a big cone on the roof
        L = frange(5.0f, 5.6f); W = 2.1f; H = 1.95f;
        static const rgb_t IC[4] = {C3(250, 200, 220), C3(190, 230, 250), C3(250, 246, 200), C3(200, 246, 214)};
        rgb_t bc = IC[rnd32() % 4], sc = IC[(rnd32() % 3 + 1 + (bc == IC[0] ? 0 : 1)) % 4];
        P(BODY[BD_VAN], W, H, L, 0, 0.45f, 0, bc);
        for (int s = -1; s <= 1; s += 2) { PD(M_BOX, 0.03f, 0.18f, L * 0.9f, s * (W * 0.5f + 0.01f), 0.8f, 0, sc)->f |= PF_DECAL; PD(M_BOX, 0.03f, 0.7f, 1.4f, s * (W * 0.5f + 0.012f), 1.6f, -0.3f, C3(40, 55, 75)); }
        PR(M_CONE6, 0.7f, 1.0f, 0.7f, 0, 2.95f, -0.4f, 0, PI_F, 0, C3(214, 166, 100));   // the cone, point down
        P(M_ICO, 0.85f, 0.75f, 0.85f, 0, 3.6f, -0.4f, frand() < 0.5f ? C3(250, 170, 196) : C3(250, 244, 230));   // a scoop
        lamps(W * 0.5f, 0.85f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.33f, 0.74f, 0.25f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.32f, 0.74f, 0.25f, rim); }
        H = 4.0f;
        break;
    }
    case V_TOW: {   // a tow truck with a boom and a hook, amber lights on top
        L = frange(6.2f, 6.8f); W = 2.2f;
        P(BODY[BD_TRUCKCAB], W, 1.8f, 2.2f, 0, 0.55f, L * 0.5f - 1.1f, col);
        P(M_BOX, W, 0.4f, L - 2.2f, 0, 0.95f, -1.1f, dark);   // the bed
        PR(M_BOX, 0.25f, 0.25f, 2.6f, 0, 2.1f, -L * 0.5f + 1.0f, 0, 0.5f, 0, col2 == col ? C3(220, 180, 40) : col2);   // the boom
        PD(M_BOX, 0.05f, 0.9f, 0.05f, 0, 1.55f, -L * 0.5f - 0.1f, dark);   // the hook line
        p = PD(M_BOX, W * 0.7f, 0.12f, 0.2f, 0, 2.42f, L * 0.5f - 1.4f, C3(250, 170, 30)); p->f |= PF_GLOW;
        lamps(W * 0.5f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), L * 0.5f - 1.1f, 0.9f, 0.3f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.28f, 0.9f, 0.45f, rim); }
        H = 2.6f;
        break;
    }
    case V_CLASSIC: {   // a rounded forties style car with big fenders and chrome
        L = frange(4.6f, 5.0f); W = 1.85f;
        P(BODY[BD_SEDAN], W * 0.82f, 0.62f, L, 0, 0.42f, 0, col);
        P(BODY[BD_CAB_SEDAN], W * 0.78f, 0.6f, L * 0.42f, 0, 1.0f, -L * 0.1f, col2);
        for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) P(M_ICO, 0.5f, 0.75f, 1.35f, s * (W * 0.5f - 0.2f), 0.75f, e * L * 0.31f, col);   // fenders
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.3f, 0.06f, L * 0.36f, s * (W * 0.5f - 0.15f), 0.42f, 0, dark);   // running boards
        PD(M_BOX, W * 0.9f, 0.14f, 0.16f, 0, 0.48f, L * 0.5f + 0.05f, chrome); PD(M_BOX, W * 0.9f, 0.14f, 0.16f, 0, 0.48f, -L * 0.5f - 0.05f, chrome);
        PD(M_BOX, W * 0.3f, 0.32f, 0.04f, 0, 0.8f, L * 0.5f + 0.01f, chrome);   // grille
        lamps(W * 0.5f, 0.95f, L * 0.5f - 0.15f, -L * 0.5f + 0.1f, 0.2f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.2f), L * 0.31f, 0.7f, 0.22f, C3(240, 240, 236)); wheel(s * (W * 0.5f - 0.2f), -L * 0.31f, 0.7f, 0.22f, C3(240, 240, 236)); }
        H = 1.62f;
        break;
    }
    case V_POLICE: {   // a patrol car or a patrol SUV in one of four liveries, a light bar, a push bar
        int liv = (int)(rnd32() % 4);
        bool suv = frand() < 0.35f;
        rgb_t K2 = C3(24, 24, 28), Wt = C3(240, 240, 236);
        rgb_t body = liv == 0 ? K2 : liv == 1 ? Wt : liv == 2 ? C3(30, 70, 170) : C3(26, 34, 60);
        rgb_t door = liv == 0 ? Wt : liv == 1 ? C3(30, 70, 170) : liv == 2 ? Wt : C3(220, 180, 60);
        if (veh_force_on && veh_paint_force) body = veh_paint_force;
        L = suv ? frange(4.7f, 5.0f) : frange(4.6f, 4.9f); W = suv ? 1.98f : 1.84f;
        float ry;
        if (suv) { P(BODY[BD_SEDAN], W, 0.8f, L, 0, 0.45f, 0, body); P(BODY[BD_CAB_WAGON], W * 0.92f, 0.62f, L * 0.68f, 0, 1.2f, -L * 0.13f, liv == 0 ? Wt : body); ry = 1.9f; }
        else { P(BODY[BD_SEDAN], W, 0.62f, L, 0, 0.3f, 0, body); P(BODY[BD_CAB_SEDAN], W * 0.9f, 0.5f, L * 0.5f, 0, 0.86f, -L * 0.08f, liv == 0 ? Wt : body); ry = 1.43f; }
        float rz = suv ? -L * 0.08f : -L * 0.06f;
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, liv == 0 ? 0.45f : 0.16f, L * 0.42f, s * (W * 0.5f + 0.01f), suv ? 0.9f : 0.62f, -0.05f, door)->f |= PF_DECAL;
        P(M_BOX, W * 0.78f, 0.1f, 0.32f, 0, ry, rz, K2);
        for (int k = 0; k < 4; k++) P(M_BOX, W * 0.17f, 0.13f, 0.26f, (k - 1.5f) * W * 0.19f, ry + 0.11f, rz, k < 2 ? BEAC_R : BEAC_B)->f |= PF_GLOW;
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.14f, 0.08f, 0.04f, s * 0.22f, suv ? 0.75f : 0.55f, L * 0.5f + 0.13f, s < 0 ? BEAC_R : BEAC_B)->f |= PF_GLOW;   // grille lights
        PD(M_BOX, W * 0.66f, 0.38f, 0.1f, 0, suv ? 0.75f : 0.55f, L * 0.5f + 0.09f, K2);   // push bar
        PD(M_BOX, W + 0.04f, 0.16f, 0.18f, 0, 0.45f, -L * 0.5f, K2);
        lamps(W * 0.5f, suv ? 0.95f : 0.68f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        rgb_t rm = veh_force_on && veh_rim_force >= 0 ? rim : frand() < 0.6f ? C3(40, 40, 44) : C3(200, 204, 210);
        float wd = suv ? 0.8f : 0.66f;
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.32f, wd, 0.24f, rm); wheel(s * (W * 0.5f - 0.12f), -L * 0.32f, wd, 0.24f, rm); }
        H = suv ? 2.05f : 1.6f;
        break;
    }
    case V_AMBUL: {   // a box ambulance: white with a red or orange band, or bright yellow green with a blue check band
        int liv = (int)(rnd32() % 3);
        rgb_t base = liv == 2 ? C3(214, 230, 40) : C3(244, 244, 240), band = liv == 0 ? C3(210, 30, 30) : liv == 1 ? C3(245, 120, 30) : C3(30, 60, 170);
        if (veh_force_on && veh_paint_force) base = veh_paint_force;
        L = frange(6.2f, 6.8f); W = 2.2f;
        float bz = L * 0.5f - 2.1f;   // the front of the box
        P(BODY[BD_TRUCKCAB], W - 0.1f, 1.8f, 2.0f, 0, 0.55f, L * 0.5f - 1.0f, base);
        P(M_BOX, W, 2.3f, L - 2.1f, 0, 2.05f, -1.05f, base);
        P(M_BOX, W - 0.4f, 0.35f, L, 0, 0.6f, 0, dark);
        if (liv == 2) { for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 4; k++) PD(M_BOX, 0.03f, 0.36f, (L - 2.2f) / 4, s * (W * 0.5f + 0.01f), 1.55f, bz - (L - 2.2f) * (k + 0.5f) / 4, k & 1 ? C3(250, 250, 250) : band)->f |= PF_DECAL; }
        else for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.3f, L - 0.3f, s * (W * 0.5f + 0.01f), 1.4f, -0.15f, band)->f |= PF_DECAL;
        PD(M_BOX, W + 0.02f, 0.3f, 0.03f, 0, 1.4f, -L * 0.5f - 0.01f, band)->f |= PF_DECAL;
        PD(M_BOX, 0.8f, 1.0f, 0.03f, 0, 2.2f, -L * 0.5f - 0.02f, C3(40, 55, 75));   // back windows
        for (int k = 0; k < 4; k++) P(M_BOX, 0.22f, 0.16f, 0.12f, (k & 1) ? W * 0.5f - 0.14f : -W * 0.5f + 0.14f, 3.15f, (k & 2) ? -L * 0.5f + 0.06f : bz - 0.06f, (k & 2) ? BEAC_R : (k & 1) ? BEAC_W : BEAC_R)->f |= PF_GLOW;
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.4f, 0.12f, 0.2f, s * 0.3f, 2.5f, L * 0.5f - 1.2f, s < 0 ? BEAC_R : BEAC_W)->f |= PF_GLOW;
        lamps(W * 0.5f - 0.05f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), L * 0.5f - 1.1f, 0.9f, 0.3f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.28f, 0.9f, 0.45f, rim); }
        H = 3.3f;
        break;
    }
    case V_FIRE: {   // a fire engine: red, red with a white cab roof, or yellow green, with a ladder or a hose reel and tank
        int liv = (int)(rnd32() % 3);
        bool ladder = frand() < 0.5f;
        rgb_t base = liv == 2 ? C3(214, 230, 40) : C3(200, 28, 28), Wt = C3(244, 244, 240), metal = C3(200, 202, 208);
        if (veh_force_on && veh_paint_force) base = veh_paint_force;
        L = frange(8.5f, 9.4f); W = 2.5f;
        float cz = L * 0.5f - 1.3f;
        P(BODY[BD_TRUCKCAB], W, 2.1f, 2.6f, 0, 0.55f, cz, base);
        if (liv == 1) PD(M_BOX, W * 0.96f, 0.1f, 2.3f, 0, 2.66f, cz - 0.1f, Wt);
        P(M_BOX, W, 1.7f, L - 2.7f, 0, 1.75f, -1.35f, base);
        P(M_BOX, W - 0.4f, 0.4f, L, 0, 0.62f, 0, dark);
        for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) PD(M_BOX, 0.03f, 1.15f, (L - 3.1f) / 2 - 0.15f, s * (W * 0.5f + 0.01f), 1.7f, L * 0.5f - 2.8f - (L - 3.1f) * (k + 0.5f) / 2, metal);
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.12f, L - 0.4f, s * (W * 0.5f + 0.02f), 1.0f, -0.2f, liv == 2 ? C3(200, 30, 30) : Wt)->f |= PF_DECAL;
        if (ladder) {
            for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.08f, 0.1f, L - 1.4f, s * 0.42f, 2.75f, -0.4f, metal);
            for (int k = 0; k < 4; k++) PD(M_BOX, 0.84f, 0.05f, 0.08f, 0, 2.75f, L * 0.5f - 1.6f - k * (L - 2.4f) / 4, metal);
            P(M_CYL8, 1.0f, 0.3f, 1.0f, 0, 2.75f, -L * 0.5f + 0.9f, metal);
        } else {
            PR(M_CYL12, 0.9f, 1.2f, 0.9f, 0, 3.05f, -0.8f, 0, 0, PI_F / 2, metal);   // the hose reel
            P(M_BOX, W - 0.5f, 0.35f, 2.4f, 0, 2.78f, -L * 0.5f + 1.6f, base);
        }
        P(M_BOX, W * 0.78f, 0.1f, 0.3f, 0, 2.72f, cz + 0.6f, dark);
        for (int k = 0; k < 4; k++) P(M_BOX, W * 0.17f, 0.14f, 0.26f, (k - 1.5f) * W * 0.19f, 2.84f, cz + 0.6f, k == 0 || k == 3 ? BEAC_R : BEAC_W)->f |= PF_GLOW;
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.2f, 0.16f, 0.12f, s * (W * 0.5f - 0.15f), 2.65f, -L * 0.5f + 0.06f, BEAC_R)->f |= PF_GLOW;
        lamps(W * 0.5f - 0.05f, 0.95f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), cz, 1.0f, 0.32f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.2f, 1.0f, 0.5f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.33f, 1.0f, 0.5f, rim); }
        H = 3.4f;
        break;
    }
    case V_RESCUE: {   // a rescue truck: a red and white fire chief, an orange road rescue with a roof box, or a green and white park ranger
        int liv = (int)(rnd32() % 3);
        rgb_t base = liv == 0 ? C3(200, 28, 28) : liv == 1 ? C3(245, 130, 30) : C3(40, 110, 60), Wt = C3(240, 240, 232);
        if (veh_force_on && veh_paint_force) base = veh_paint_force;
        rgb_t top = liv == 1 ? base : Wt, band = liv == 0 ? C3(230, 190, 60) : liv == 1 ? Wt : C3(210, 190, 140);
        L = frange(4.8f, 5.2f); W = 2.0f;
        P(BODY[BD_SEDAN], W, 0.85f, L, 0, 0.5f, 0, base);
        P(BODY[BD_CAB_WAGON], W * 0.92f, 0.64f, L * 0.68f, 0, 1.3f, -L * 0.13f, top);
        PD(M_BOX, W + 0.06f, 0.22f, L * 0.9f, 0, 0.55f, 0, dark);
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.14f, L * 0.86f, s * (W * 0.5f + 0.02f), 1.05f, 0, band)->f |= PF_DECAL;
        float ry = 2.0f, rz = -L * 0.02f;
        if (liv == 1) P(M_BOX, W * 0.8f, 0.35f, L * 0.4f, 0, 2.15f, -L * 0.25f, C3(200, 202, 208));   // a roof box of tools
        P(M_BOX, W * 0.78f, 0.1f, 0.3f, 0, ry, rz + (liv == 1 ? 0.6f : 0), C3(24, 24, 28));
        rgb_t b1 = liv == 1 ? BEAC_A : BEAC_R, b2 = liv == 0 ? BEAC_W : liv == 1 ? BEAC_A : BEAC_B;
        for (int k = 0; k < 4; k++) P(M_BOX, W * 0.17f, 0.13f, 0.26f, (k - 1.5f) * W * 0.19f, ry + 0.11f, rz + (liv == 1 ? 0.6f : 0), k < 2 ? b1 : b2)->f |= PF_GLOW;
        PD(M_BOX, W * 0.7f, 0.4f, 0.1f, 0, 0.8f, L * 0.5f + 0.09f, C3(24, 24, 28));
        lamps(W * 0.5f, 1.0f, L * 0.5f + 0.01f, -L * 0.5f - 0.01f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.12f), L * 0.31f, 0.84f, 0.28f, rim); wheel(s * (W * 0.5f - 0.12f), -L * 0.31f, 0.84f, 0.28f, rim); }
        H = 2.15f;
        break;
    }
    default: {   // a bus
        L = 11.0f; W = 2.5f; H = 2.6f;
        rgb_t bc = frand() < 0.4f ? C3(245, 190, 20) : col;
        P(M_BOX, W, H, L, 0, 0.6f + H * 0.5f, 0, bc);
        for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.03f, 0.75f, L * 0.82f, s * (W * 0.5f + 0.01f), 2.4f, -0.3f, C3(40, 55, 75));
        PD(M_BOX, W * 0.9f, 0.9f, 0.03f, 0, 2.3f, L * 0.5f + 0.01f, C3(40, 55, 75));
        PD(M_BOX, W + 0.04f, 0.1f, L, 0, 1.3f, 0, C3(20, 20, 22))->f |= PF_DECAL;
        lamps(W * 0.5f, 1.0f, L * 0.5f + 0.02f, -L * 0.5f - 0.02f, 0.3f);
        for (int s = -1; s <= 1; s += 2) { wheel(s * (W * 0.5f - 0.15f), L * 0.5f - 2.2f, 1.0f, 0.3f, rim); wheel(s * (W * 0.5f - 0.15f), -L * 0.5f + 2.5f, 1.0f, 0.5f, rim); }
        H = 3.2f;
        break;
    }
    }
    if (!V_EMERGENCY(kind)) tag_roles(a0, col, col2);   // emergency liveries keep their colors when parked
    d->hl = L * 0.5f; d->hw = W * 0.5f; d->hh = H;
}
static void build_vehicle(int kind, Dims *d) { int a0 = cmn; build_vehicle_parts(kind, d); wheel_clear(a0); }

// A trailer, its hitch is at local z = 0 and it trails behind toward -z. Returns the distance from the hitch to the axle.
static float build_trailer(int kind, Dims *d) {
    rgb_t dark = C3(40, 40, 42), rim = RIM[rnd32() % 6];
    float L;
    scheme_pick();   // a trailer and its load have their own colors
    if (kind == T_BOAT) {
        L = frange(5.0f, 6.5f);
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.1f, 0.12f, L, s * 0.6f, 0.55f, -L * 0.5f - 0.6f, dark);
        P(M_BOX, 0.1f, 0.1f, 1.4f, 0, 0.5f, -0.7f, dark);   // tongue
        bool white = frand() < 0.45f;
        rgb_t hullc = white ? C3(240, 240, 236) : rnd_paint(), st = rnd_paint();
        P(BODY[BD_HULL], 2.0f, 1.0f, L, 0, 0.62f, -L * 0.5f - 0.6f, hullc)->role = white ? 0 : 5;
        MPart *sp = P(BODY[BD_HULL], 2.04f, 0.18f, L * 0.98f, 0, 1.3f, -L * 0.5f - 0.6f, st);
        sp->f |= PF_DECAL; sp->role = 6;
        PD(M_WEDGE, 1.3f, 0.4f, 0.3f, 0, 1.85f, -L * 0.5f, C3(40, 55, 75));   // windshield
        P(M_BOX, 0.35f, 0.9f, 0.4f, 0, 1.4f, -L - 0.75f, C3(30, 30, 34));   // outboard motor
        for (int s = -1; s <= 1; s += 2) wheel(s * 0.95f, -L * 0.6f - 0.6f, 0.6f, 0.2f, rim);
        d->hl = L * 0.5f + 0.6f; d->hw = 1.05f; d->hh = 2.1f;
        return L * 0.6f + 0.6f;
    }
    if (kind == T_CAMPER) {
        L = frange(4.5f, 6.5f);
        bool cream = frand() < 0.6f;
        rgb_t base = cream ? C3(236, 232, 220) : cmix(rnd_paint(), C3(236, 232, 220), 0.5f), st = rnd_paint();
        P(BODY[BD_CAMPER], 2.3f, 2.3f, L, 0, 0.45f, -L * 0.5f - 1.0f, base)->role = cream ? 0 : 5 | RL_SOFT;
        for (int s = -1; s <= 1; s += 2) {
            MPart *sp = PD(M_BOX, 0.03f, 0.2f, L * 0.95f, s * 1.16f, 1.1f, -L * 0.5f - 1.0f, st);
            sp->f |= PF_DECAL; sp->role = 6;
            PD(M_BOX, 0.03f, 0.5f, 0.9f, s * 1.16f, 1.9f, -L * 0.35f - 1.0f, C3(40, 55, 75));
        }
        P(M_BOX, 0.12f, 0.12f, 1.2f, 0, 0.55f, -0.6f, dark);
        for (int s = -1; s <= 1; s += 2) wheel(s * 1.1f, -L * 0.5f - 1.0f, 0.62f, 0.2f, rim);
        d->hl = L * 0.5f + 1.0f; d->hw = 1.15f; d->hh = 2.8f;
        return L * 0.5f + 1.0f;
    }
    L = frange(2.6f, 3.6f);   // an open utility trailer with a load of crates
    bool gray = frand() < 0.4f;
    rgb_t tc = gray ? C3(60, 62, 66) : rnd_paint();
    P(M_BOX, 1.8f, 0.12f, L, 0, 0.62f, -L * 0.5f - 1.0f, tc)->role = gray ? 0 : 5;
    for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.06f, 0.4f, L, s * 0.9f, 0.88f, -L * 0.5f - 1.0f, tc)->role = gray ? 0 : 5;
    P(M_BOX, 0.12f, 0.12f, 1.2f, 0, 0.55f, -0.6f, dark);
    int n = irange(2, 5);
    for (int i = 0; i < n; i++) {   // boxes in the trailer's colors, some plain cardboard
        float sz = frange(0.5f, 0.9f);
        bool card = frand() < 0.35f;
        P(M_BOX, sz, sz, sz, frange(-0.4f, 0.4f), 0.68f + sz * 0.5f + (i > 2 ? sz : 0), -1.0f - frange(0.4f, L - 0.4f), card ? C3(170, 120, 70) : rnd_paint())->role = card ? 0 : (uint8_t)(1 + i % 7);
    }
    for (int s = -1; s <= 1; s += 2) wheel(s * 1.0f, -L * 0.5f - 1.0f, 0.6f, 0.2f, rim);
    d->hl = L * 0.5f + 1.0f; d->hw = 1.0f; d->hh = 1.6f;
    return L * 0.5f + 1.0f;
}
