// How the birds are built and move. Included by gr_birds.inc.
// Each bird is shaped fresh every frame: a rounded body, a head on a neck, a tail that fans, legs, and wings with a shoulder, an elbow and a wrist.
// The wing pushes down spread wide with the tip trailing up, then the wrist folds and it comes up narrow with the hand drooping, as real wings do.
// Beats a second are measured ones for rooks (2.9) and jackdaws (4.0), the others set around them by size. Size 1 is a bird 0.7 m long.
typedef struct { float span, chord, tail, wedge, tipw, hz, on0, on1, off0, off1, vee, beak, beakh, stand; bool hops; rgb_t body, belly, wing, quill, head, bill; } BLook;   // span: one wing. on, off: seconds of beating, then of gliding
#define BK_K C3(38, 38, 48)
#define BK_Q C3(22, 22, 28)
static const BLook BLOOK[BK_N] = {
    {0.80f, 0.25f, 0.24f, 0.08f, 0.021f, 2.6f, 1.6f, 4.0f, 1.0f, 3.5f, 0.05f, 0.13f, 0.034f, 0.30f, false, BK_K, BK_K, BK_K, BK_Q, BK_K, C3(30, 30, 32)},
    {0.78f, 0.24f, 0.20f, 0.03f, 0.022f, 2.9f, 2.5f, 6.0f, 0.5f, 1.6f, 0.08f, 0.12f, 0.022f, 0.38f, false, BK_K, BK_K, BK_K, BK_Q, BK_K, C3(176, 174, 172)},
    {0.72f, 0.23f, 0.18f, 0.01f, 0.026f, 4.0f, 3.0f, 7.0f, 0.4f, 1.2f, 0.08f, 0.07f, 0.020f, 0.42f, false, C3(52, 53, 62), C3(66, 68, 76), C3(48, 49, 58), BK_Q, C3(128, 132, 142), C3(34, 34, 36)},
    {0.56f, 0.23f, 0.44f, 0.20f, 0.033f, 5.4f, 0.7f, 1.8f, 0.25f, 0.7f, 0.10f, 0.08f, 0.024f, 0.40f, true, BK_K, C3(240, 240, 236), C3(36, 62, 96), C3(24, 40, 62), BK_K, C3(30, 30, 32)},
    {0.58f, 0.23f, 0.26f, 0.05f, 0.032f, 4.8f, 0.8f, 2.0f, 0.3f, 0.8f, 0.10f, 0.07f, 0.022f, 0.46f, true, C3(78, 126, 214), C3(230, 232, 236), C3(66, 108, 206), C3(44, 74, 160), C3(78, 126, 214), C3(36, 36, 40)},
    {0.64f, 0.22f, 0.17f, 0.02f, 0.028f, 4.4f, 1.5f, 3.5f, 0.4f, 1.0f, 0.08f, 0.12f, 0.020f, 0.40f, true, C3(156, 156, 160), C3(168, 168, 172), C3(44, 44, 52), BK_Q, C3(164, 164, 168), C3(30, 30, 32)},
};
#define BIRD_SC 1.3f
#define BIRD_LEG 0.19f   // from the ground to the middle of the body, standing

// ---------- the shape being made
#define BDV 260
#define BDT 420
static float bdv[BDV * 3]; static uint16_t bdt[BDT * 3]; static uint8_t bdf[BDT];
static Mesh bdm = {.v = bdv, .t = bdt, .tf = bdf};
static inline int bvx(v3 p) { if (bdm.nv >= BDV) return 0; float *q = &bdv[bdm.nv * 3]; q[0] = p.x; q[1] = p.y; q[2] = p.z; return bdm.nv++; }
static inline v3 bvp(int i) { return V3(bdv[i * 3], bdv[i * 3 + 1], bdv[i * 3 + 2]); }
static void btr(int a, int b, int c, int slot, int edges) { if (bdm.nt >= BDT) return; uint16_t *t = &bdt[bdm.nt * 3]; t[0] = (uint16_t)a; t[1] = (uint16_t)b; t[2] = (uint16_t)c; bdf[bdm.nt++] = (uint8_t)(slot << 4 | edges); }
static void bout(int a, int b, int c, int slot, v3 from) {   // a face that looks away from a point inside
    v3 p = bvp(a), n = vcross(vsub(bvp(b), p), vsub(bvp(c), p));
    if (vdot(n, vsub(p, from)) >= 0) btr(a, b, c, slot, 0); else btr(a, c, b, slot, 0);
}
static void bup(int a, int b, int c, v3 up, int top, int under) {   // a thin face, one color seen from above and one from below
    v3 p = bvp(a), n = vcross(vsub(bvp(b), p), vsub(bvp(c), p));
    if (vdot(n, up) < 0) { int x = b; b = c; c = x; }
    btr(a, b, c, top, 0); btr(a, c, b, under, 0);
}
static int bring(v3 c, float w, float h, int n) { int i0 = bdm.nv; for (int k = 0; k < n; k++) { float a = PI_F / 2 + k * 2 * PI_F / n; bvx(V3(c.x + cosf(a) * w, c.y + sinf(a) * h, c.z)); } return i0; }
static void bskin(int r0, int r1, int n, v3 mid, int slot, int low) {   // between two rings, the lower faces in their own color
    for (int k = 0; k < n; k++) {
        int j = (k + 1) % n; float y = (k + 0.5f) / n; int s = y > 0.3f && y < 0.7f ? low : slot;
        bout(r0 + k, r0 + j, r1 + j, s, mid); bout(r0 + k, r1 + j, r1 + k, s, mid);
    }
}
static inline v3 b3(v3 a, v3 b, float t) { return vadd(a, vmul(vsub(b, a), t)); }

// ---------- the pose
static void banim_look(Bird *b, float yaw, float pit, float roll) { b->a.hyw = yaw; b->a.hpw = pit; b->a.hrw = roll; }
// Works out how it holds itself this frame, from what it is doing. After its place and speed are known.
static void bird_anim(Bird *b, float dt) {
    BAnim *A = &b->a; const BLook *L = &BLOOK[b->sp];
    bool fly = bird_flies(b), sit = !fly;
    float hv = hypotf(b->v.x, b->v.z), e4 = 1 - expf(-4 * dt), e10 = 1 - expf(-10 * dt), e18 = 1 - expf(-20 * dt);
    if (!A->init) { A->init = 1; A->open = fly; A->ph = frand(); A->cyc = frange(L->on0, L->on1); A->ht = frand(); A->fl = frange(2, 9); A->gl = b->st == BS_SOAR; }
    bool hopfly = b->st == BS_GROUND && b->p.y > ground_h(b->p.x, b->p.z) + 0.16f;   // a leap in a squabble: wings out
    bool out = fly || hopfly || A->shake > 0;
    A->open += clampf((out ? 1 : 0) - A->open, -dt * 4.5f, dt * 9);
    A->fl -= dt; A->shake = fmaxf(0, A->shake - dt); A->tflick *= expf(-9 * dt);
    float want_leg = 1, want_fan = 0.12f, pit = 0, bank = 0;
    if (fly || hopfly) {
        // turning: it leans into the turn by as much as the turn needs
        if (hv > 0.3f && fly) {
            float dy = wrap_pi(atan2f(b->v.x, b->v.z) - b->yaw), turn = dy * fminf(1, dt * 6);
            b->yaw = wrap_pi(b->yaw + turn);
            bank = -clampf(atanf(fminf(hv, 14) * clampf(turn / fmaxf(dt, 1e-3f), -4, 4) / 9.8f), -0.95f, 0.95f);
        }
        float vy = b->v.y - (b->st == BS_BUDDY ? pc.vel.y : 0), fl = A->flare_w;
        A->flare += (fl - A->flare) * (1 - expf(-6 * dt));
        float power = clampf(0.30f + vy * 0.17f + (hv < 5 ? (5 - hv) * 0.09f : 0) + (b->t < 1.0f && b->st == BS_FLY ? 0.5f : 0) + A->flare * 0.6f, 0, 1.2f);
        if (b->st == BS_MOB) power = fmaxf(power, 0.7f);
        // beats for a while, then holds the wings out and glides, each kind in its own rhythm
        A->cyc -= dt;
        if (A->cyc <= 0) { A->rest = !A->rest; A->cyc = A->rest ? frange(L->off0, L->off1) : frange(L->on0, L->on1); }
        bool glide = b->st == BS_SOAR ? !(A->rest && fmodf(b->t, 11) < 1.4f) : (A->rest && power < 0.62f) || (vy < -1.4f && A->flare < 0.25f);
        if (b->roll > 0) glide = true;
        if (hopfly) { glide = false; power = 1; }
        A->gl += ((glide ? 1 : 0) - A->gl) * (1 - expf(-7 * dt));
        A->amp += (0.50f + 0.50f * power - A->amp) * (1 - expf(-6 * dt));
        A->ph += dt * L->hz * (0.86f + 0.34f * power) * (1 - 0.7f * A->gl);
        if (A->ph >= 1) A->ph -= floorf(A->ph);
        pit = clampf(atan2f(vy, hv + 0.8f) * 0.55f, -0.45f, 0.6f) + A->flare * 0.75f + (hv < 4 ? 0.12f * (4 - hv) * (1 - A->flare) : 0);
        want_leg = fmaxf(A->flare, b->st == BS_FLY && b->t < 0.5f ? 1 - b->t * 2 : 0); if (hopfly) want_leg = 1;
        want_fan = clampf(0.10f + A->flare * 0.9f + fabsf(bank) * 0.45f + (b->st == BS_SOAR ? 0.55f : 0) + (hv < 5 ? 0.3f : 0), 0, 1);
        A->stand += (0 - A->stand) * e10;
        // the head stays level and looks where it is going, with a glance now and then
        if ((A->ht -= dt) <= 0) { A->ht = frange(0.7f, 2.6f); if (frand() < 0.6f) banim_look(b, 0, 0, 0); else banim_look(b, frange(-0.6f, 0.6f), frange(-0.3f, 0.05f), 0); }
        A->hy += (A->hyw - A->hy) * e10; A->hp += (A->hpw - b->pitch * 0.8f - A->hp) * e10; A->hr += (-b->bank * 0.75f - A->hr) * e10;
        A->hz *= 1 - e10;
        A->flare_w = 0;
    } else {
        A->gl = 0; A->amp = 0.5f; A->flare *= 1 - e4; A->rest = 0;
        A->stand += (1 - A->stand) * e10;
        float pk = b->peck > 0 ? b->peck / 0.5f : 0;   // a peck: bends at the hip, two quick dabs, up again
        float bend = pk > 0 ? smooth01(fminf(1, fminf(pk, 1 - pk) * 4)) : 0, dab = pk > 0 ? fabsf(sinf(pk * 2 * PI_F)) : 0;
        pit = L->stand * (1 - bend) - bend * (0.62f + 0.2f * dab);
        // quick looks: the head snaps round, holds, snaps again, sometimes tilted to put one eye on something
        if ((A->ht -= dt) <= 0) {
            float r = frand(); A->ht = frange(0.25f, 1.7f);
            if (r < 0.25f) banim_look(b, 0, 0, 0); else if (r < 0.45f) banim_look(b, frange(-0.7f, 0.7f), 0, frange(-0.6f, 0.6f)); else banim_look(b, frange(-1.5f, 1.5f), frange(-0.25f, 0.3f), 0);
        }
        float hy = bend > 0.1f ? 0 : A->hyw, hp = -b->pitch * 0.85f * (1 - bend) - bend * 0.35f + (bend > 0.1f ? 0 : A->hpw);
        A->hy += (hy - A->hy) * e18; A->hp += (hp - A->hp) * e18; A->hr += ((bend > 0.1f ? 0 : A->hrw) - A->hr) * e18;
        // walking: the head stays put while the body goes under it, then shoots forward
        if (hv > 0.12f && b->st == BS_GROUND && !A->hopping) { A->step += hv * dt / (0.30f * BK_SIZE[b->sp] * BIRD_SC); A->step -= floorf(A->step); float q = fmodf(A->step * 2, 1); A->hz = q < 0.6f ? 0.035f - 0.07f * q / 0.6f : -0.035f + 0.07f * smooth01((q - 0.6f) / 0.4f); A->walk = fminf(1, A->walk + dt * 8); }
        else { A->hz *= 1 - e10; A->walk = fmaxf(0, A->walk - dt * 6); }
        if (A->fl <= 0) { A->fl = b->sp == BK_MAGPIE ? frange(0.8f, 3) : frange(3, 11); if (frand() < 0.8f) A->tflick = b->sp == BK_MAGPIE ? 0.55f : 0.3f; else A->shake = 0.32f; }
        pit += A->shake > 0 ? 0.05f * sinf(A->shake * 60) : 0;
    }
    A->leg += (want_leg - A->leg) * (1 - expf(-9 * dt)); A->fan += (want_fan - A->fan) * (1 - expf(-6 * dt));
    b->pitch += (pit - b->pitch) * (1 - expf(-(sit ? 16 : 7) * dt)); b->bank += (bank - b->bank) * (1 - expf(-5 * dt));
}
// One wing: the joints from the pose, then feathers on them. s is -1 left, 1 right.
static void bird_wing(const Bird *b, const BLook *L, float s, bool near) {
    const BAnim *A = &b->a;
    const float DF = 0.54f; float x, sw, up = 0, n;   // the push down takes a little longer than the way up
    if (A->ph < DF) { x = A->ph / DF; n = cosf(PI_F * x); sw = -sinf(PI_F * x); }
    else { x = (A->ph - DF) / (1 - DF); n = -cosf(PI_F * x); sw = sinf(PI_F * x); up = sinf(PI_F * powf(x, 0.75f)); }
    float g = A->gl, hv = hypotf(b->v.x, b->v.z), tum = b->roll > 0 ? sinf(PI_F * b->roll / 0.9f) : 0;
    float fast = b->st == BS_BUDDY ? 0 : clampf((hv - 9) * 0.05f + (-b->v.y - 1.5f) * 0.10f, 0, 0.5f);
    float th = lerpf(0.10f + A->amp * (n * 0.92f + 0.12f), L->vee + 0.02f * sinf(b->t * 1.7f + s), g);
    float fold = lerpf(up * (0.72f - 0.25f * (A->amp - 0.5f)), 0.06f + fast, g) + 0.7f * tum; fold = fmaxf(fold, 1 - A->open); if (fold > 1) fold = 1;
    float lag = lerpf(-sw * (sw < 0 ? 0.34f : 0.62f) * (0.6f + A->amp * 0.7f), 0.05f, g), tw = lerpf(-sw * (sw < 0 ? 0.24f : 0.42f), 0.03f, g), fwd = lerpf(0.22f * n * A->amp - A->flare * 0.35f, 0, g);
    float pa = 0.42f + fold * 0.95f + fwd, pf = -0.34f - fold * 0.95f + fwd, ph = 0.16f + fold * 1.15f + fwd, ta = th * 0.92f, tf = th + lag * 0.35f, tt = th + lag;
#define BDIR(t, p) V3(s * cosf(t) * cosf(p), sinf(t) * cosf(p), -sinf(p))
    v3 da = BDIR(ta, pa), df = BDIR(tf, pf), dh = BDIR(tt, ph);
#undef BDIR
    v3 na = V3(-s * sinf(ta), cosf(ta), 0), nf = V3(-s * sinf(tf), cosf(tf), 0), nh = V3(-s * sinf(tt), cosf(tt), 0), bk = V3(0, 0, -1);
    float ar = L->span * 0.25f, fr = L->span * 0.28f, hr = L->span * 0.52f, ch = L->chord;
    v3 S = V3(s * 0.065f, 0.055f, 0.115f), E = vadd(S, vmul(da, ar)), Wr = vadd(E, vmul(df, fr));
    v3 ca = vadd(vmul(bk, cosf(tw * 0.3f)), vmul(na, sinf(tw * 0.3f))), ce = vadd(vmul(bk, cosf(tw * 0.6f)), vmul(nf, sinf(tw * 0.6f))), cw = vadd(vmul(bk, cosf(tw)), vmul(nh, sinf(tw)));
    int cov = b->sp == BK_MAGPIE ? 10 : 0, sec = b->sp == BK_NUTCRACKER || b->sp == BK_JAY ? 10 : 5;
    // the arm: coverts over the front, long feathers behind, a little curved
    float cc[3] = {ch * 1.05f, ch * 0.86f, ch * 0.92f}; v3 J[3] = {S, E, Wr}, C[3] = {ca, ce, cw}, N[3] = {na, nf, nh}; int lead[3], midr[3], tr[3];
    for (int k = 0; k < 3; k++) {
        lead[k] = bvx(vadd(J[k], vmul(N[k], 0.004f)));
        midr[k] = bvx(vadd(vadd(J[k], vmul(C[k], cc[k] * 0.42f)), vmul(N[k], 0.022f)));
        tr[k] = bvx(vadd(J[k], vmul(C[k], cc[k])));
    }
    for (int k = 0; k < 2; k++) {
        bup(lead[k], lead[k + 1], midr[k + 1], nf, k ? 0 : cov, 7); bup(lead[k], midr[k + 1], midr[k], nf, k ? 0 : cov, 7);
        bup(midr[k], midr[k + 1], tr[k + 1], nf, k ? sec : 5, 8); bup(midr[k], tr[k + 1], tr[k], nf, k ? sec : 5, 8);
    }
    // the hand: feathers that fan from the wrist, with gaps between their tips, bending up as they push
    int nq = near ? 6 : 3; float spread = 1.42f, bend = lerpf(-sw * 0.10f * A->amp, 0.05f, g);
    static const float LEN[6] = {0.88f, 0.98f, 1.0f, 0.93f, 0.80f, 0.64f}; static const float LF[3] = {0.95f, 0.92f, 0.62f};
    v3 fl = vnorm(vsub(cw, vmul(dh, vdot(cw, dh))));   // across the hand, toward the back
    float to_c = acosf(clampf(vdot(cw, dh), -1, 1));   // from the hand round to the arm's own feathers
    for (int k = 0; k < nq; k++) {
        float t = (float)k / (nq - 1), an = t * fminf(to_c, spread), len = hr * (near ? LEN[k] : LF[k]);
        if (len < cc[2] * t) len = cc[2] * t;
        v3 d = vadd(vmul(dh, cosf(an)), vmul(fl, sinf(an))), w = vadd(vmul(fl, cosf(an)), vmul(dh, -sinf(an))), lift = vmul(nh, 0.0035f * (nq - k));
        float mw = (near ? 0.043f : 0.075f) * (1 - 0.35f * fold), ew = near ? L->tipw : 0.045f;
        v3 r = vadd(Wr, lift), m = vadd(vadd(Wr, vmul(d, len * 0.66f)), vadd(lift, vmul(nh, bend * 0.3f * len))), e = vadd(vadd(Wr, vmul(d, len)), vadd(lift, vmul(nh, bend * len)));
        int a = bvx(r), m0 = bvx(vadd(m, vmul(w, -mw))), m1 = bvx(vadd(m, vmul(w, mw))), e0 = bvx(vadd(e, vmul(w, -ew))), e1 = bvx(vadd(vadd(e, vmul(w, ew)), vmul(d, -0.03f)));
        int c = b->sp == BK_MAGPIE && k > 0 && k < nq - 1 ? 10 : 5;
        bup(a, m0, m1, nh, c, c == 10 ? 10 : 8); bup(m0, e0, e1, nh, k == 0 ? 5 : c == 10 ? 10 : 5, 8); bup(m0, e1, m1, nh, c, c == 10 ? 10 : 8);
    }
    {   // a small covert over the wrist, so the hand grows out of the arm
        v3 h = vadd(vadd(Wr, vmul(dh, hr * 0.34f)), vmul(nh, 0.026f)); int q = bvx(h), q2 = bvx(vadd(vadd(Wr, vmul(vadd(dh, fl), hr * 0.24f)), vmul(nh, 0.028f)));
        bup(lead[2], q, q2, nh, 0, 7); bup(lead[2], q2, midr[2], nh, 0, 7);
    }
}
static void bird_folded(const BLook *L, int sp, float s, float up) {   // a wing at rest along the side, the tips crossing over the tail
    v3 A0 = V3(s * 0.045f, 0.095f + up, 0.13f), A1 = V3(s * 0.062f, 0.108f + up, 0), A2 = V3(s * 0.034f, 0.074f + up, -0.20f), B0 = V3(s * 0.098f, 0.005f + up, 0.15f), B1 = V3(s * 0.126f, -0.028f + up, 0.02f), B2 = V3(s * 0.090f, -0.005f + up, -0.17f), T = V3(s * -0.012f, 0.045f + up, -0.30f - L->span * 0.14f), in = V3(0, 0, 0);
    int a0 = bvx(A0), a1 = bvx(A1), a2 = bvx(A2), c0 = bvx(B0), c1 = bvx(B1), c2 = bvx(B2), t = bvx(T), f = bvx(V3(s * 0.06f, 0.045f + up, 0.19f)), w = sp == BK_MAGPIE ? 10 : 0;
    bout(f, a0, c0, w, in); bout(a0, a1, c1, w, in); bout(a0, c1, c0, 0, in); bout(a1, a2, c2, 5, in); bout(a1, c2, c1, sp == BK_JAY || sp == BK_NUTCRACKER ? 10 : 5, in); bup(a2, t, c2, V3(s, 0.6f, 0), 5, 8);
}
static void bird_flush(const float *M, v3 t, rgb_t c, rgb_t c2) { if (bdm.nt) draw_mesh(&bdm, M, t, c, c2, 0, 0, false); bdm.nv = bdm.nt = 0; }
static void bird_draw(const Bird *b, float dist) {
    const BAnim *A = &b->a; const BLook *L = &BLOOK[b->sp];
    float sc = BK_SIZE[b->sp] * BIRD_SC, W[9], CW[9], M[9]; bool near = dist < 34 * det_mul();
    rot_ypr(b->yaw, b->pitch, b->bank + (b->roll > 0 ? 2 * PI_F * smooth01(1 - b->roll / 0.9f) : 0), W);
    // the body rises a little on each push of the wings and sinks on the way up
    float heave = A->open > 0.5f ? -0.045f * A->amp * cosf(2 * PI_F * (A->ph - 0.04f)) * (1 - A->gl) : 0, crouch = A->walk * 0.008f * cosf(A->step * 4 * PI_F);
    v3 pos = vadd(b->p, V3(0, (BIRD_LEG + heave + crouch) * sc, 0)), tc = to_cam(pos);
    mat_mul(camR, W, CW); for (int i = 0; i < 9; i++) M[i] = CW[i] * sc;
    int n = near ? 6 : 4; bdm.nv = bdm.nt = 0;
    static const float R[6][4] = {{-0.30f, 0.018f, 0.026f, 0.020f}, {-0.19f, 0.006f, 0.066f, 0.058f}, {-0.05f, -0.010f, 0.104f, 0.100f}, {0.08f, -0.006f, 0.108f, 0.110f}, {0.17f, 0.020f, 0.080f, 0.084f}, {0.235f, 0.046f, 0.056f, 0.058f}};
    static const uint8_t FAR[4] = {0, 1, 3, 5};
    int nr = near ? 6 : 4, pr = 0; v3 pm = V3(0, 0, 0);
    for (int k = 0; k < nr; k++) {
        const float *q = R[near ? k : FAR[k]]; int r = bring(V3(0, q[1], q[0]), q[2], q[3], n);
        if (k) bskin(pr, r, n, vmul(vadd(pm, V3(0, q[1], q[0])), 0.5f), 0, 5);
        pr = r; pm = V3(0, q[1], q[0]);
    }
    bird_flush(M, tc, L->body, b->sp == BK_MAGPIE || b->sp == BK_JAY || b->sp == BK_JACKDAW || b->sp == BK_NUTCRACKER ? L->belly : L->body);
    {   // the head, turning on the neck
        float H[9], WH[9], CH[9], MH[9]; rot_ypr(A->hy, A->hp, A->hr, H); mat_mul(W, H, WH); mat_mul(camR, WH, CH); for (int i = 0; i < 9; i++) MH[i] = CH[i] * sc;
        v3 piv = V3(0, 0.048f, 0.195f + A->hz), ht = vadd(pos, vmul(mat_v(W, piv), sc));
        int a = bring(V3(0, -0.004f, -0.02f), 0.060f, 0.064f, n), c = bring(V3(0, 0.014f, 0.055f), 0.066f, 0.066f, n), d = near ? bring(V3(0, 0.014f, 0.115f), 0.052f, 0.050f, n) : c, f = bring(V3(0, 0.004f, 0.155f), 0.022f, L->beakh, n), tip = bvx(V3(0, -0.012f, 0.150f + L->beak));
        bskin(a, c, n, V3(0, 0, 0.02f), 0, 0); if (near) bskin(c, d, n, V3(0, 0.014f, 0.08f), 0, 0);
        bskin(d, f, n, V3(0, 0.01f, 0.12f), 0, 0);
        for (int k = 0; k < n; k++) bout(f + k, f + (k + 1) % n, tip, 5, V3(0, 0, 0.15f));
        if (b->sp == BK_JAY) { int p = bvx(V3(0, 0.130f, -0.035f)), q = bvx(V3(0, 0.072f, 0.085f)), l = bvx(V3(-0.026f, 0.066f, 0.0f)), r = bvx(V3(0.026f, 0.066f, 0.0f)), z = bvx(V3(0, 0.05f, -0.03f)); v3 in = V3(0, 0.07f, 0.01f); bout(q, l, p, 0, in); bout(q, r, p, 0, in); bout(l, z, p, 0, in); bout(r, z, p, 0, in); }
        if (near) for (int s = -1; s <= 1; s += 2) {   // eyes: pale in a jackdaw, dark in the rest, with a glint
            v3 e = V3(s * 0.060f, 0.026f, 0.090f), in = V3(0, 0.02f, 0.09f); int q[6], c = b->sp == BK_JACKDAW ? 10 : 9; float r = b->sp == BK_JACKDAW ? 0.012f : 0.010f;
            for (int k = 0; k < 6; k++) q[k] = bvx(vadd(e, V3(-s * 0.004f * (cosf(k * 1.047f) > 0.4f), sinf(k * 1.047f) * r, cosf(k * 1.047f) * r)));
            for (int k = 1; k < 5; k++) bout(q[0], q[k], q[k + 1], c, in);
            e = vadd(e, V3(s * 0.003f, 0.003f, 0.002f)); r = 0.004f; int a0 = bvx(vadd(e, V3(0, r, 0))), a1 = bvx(vadd(e, V3(0, -r, r))), a2 = bvx(vadd(e, V3(0, -r, -r))); bout(a0, a1, a2, b->sp == BK_JACKDAW ? 9 : 10, in);
        }
        bird_flush(MH, to_cam(ht), L->head, L->bill);
    }
    // the tail: feathers that slide out into a fan
    {
        int nf = near ? 5 : 1; float fan = 0.05f + A->fan * 0.62f, dn = 0.05f - A->stand * 0.10f - A->flare * 0.55f + A->tflick; v3 up = V3(0, 1, 0);
        for (int k = 0; k < nf; k++) {
            float u = nf > 1 ? k * 0.5f - 1 : 0, a = u * fan, len = 0.05f + L->tail - fabsf(u) * L->wedge, w0 = nf > 1 ? 0.013f : 0.03f, w1 = nf > 1 ? 0.017f + 0.010f * A->fan : 0.045f + 0.10f * A->fan, y = 0.018f - 0.003f * fabsf(u);
            v3 r = V3(u * 0.012f, y, -0.255f), d = V3(sinf(a) * cosf(dn), sinf(dn), -cosf(a) * cosf(dn)), w = V3(cosf(a), 0, sinf(a)), e = vadd(r, vmul(d, len));
            int p0 = bvx(vadd(r, vmul(w, -w0))), p1 = bvx(vadd(r, vmul(w, w0))), q0 = bvx(vadd(e, vmul(w, -w1))), q1 = bvx(vadd(e, vmul(w, w1))), c = b->sp == BK_NUTCRACKER && (k == 0 || k == 4) ? 10 : 0;
            bup(p0, p1, q1, up, c, 7); bup(p0, q1, q0, up, c, 7);
        }
        bird_flush(M, tc, b->sp == BK_MAGPIE ? C3(30, 64, 78) : L->wing, L->quill);
    }
    float ruff = A->shake > 0 ? 0.006f * sinf(A->shake * 70) : 0;
    for (int s = -1; s <= 1; s += 2) { if (A->open > 0.45f) bird_wing(b, L, s, near); else bird_folded(L, b->sp, s, ruff); }
    bird_flush(M, tc, L->wing, L->quill);
    if (near && A->leg > 0.15f) {   // legs: planted under it when standing, stepping when it walks, reaching down to land
        float Y[9]; rot_ypr(b->yaw, 0, 0, Y); v3 up = V3(0, 1, 0);
        for (int s = -1; s <= 1; s += 2) {
            float st = fmodf(A->step + (s > 0 ? 0.5f : 0), 1), fz = st < 0.6f ? 0.09f - 0.18f * st / 0.6f : -0.09f + 0.18f * smooth01((st - 0.6f) / 0.4f), fy = st < 0.6f ? 0 : 0.05f * sinf((st - 0.6f) / 0.4f * PI_F);
            v3 foot = V3(s * 0.045f, -BIRD_LEG - heave - crouch + fy * A->walk, 0.01f + fz * A->walk), w = mat_v(Y, foot), fb = V3(W[0] * w.x + W[3] * w.y + W[6] * w.z, W[1] * w.x + W[4] * w.y + W[7] * w.z, W[2] * w.x + W[5] * w.y + W[8] * w.z);
            v3 air = V3(s * 0.05f, -0.10f - 0.10f * A->leg, -0.08f + 0.16f * A->leg), hip = V3(s * 0.045f, -0.075f, -0.035f); fb = b3(air, fb, A->stand);
            v3 knee = vadd(b3(hip, fb, 0.35f), V3(0, 0, -0.022f)), P0[3] = {hip, knee, fb};
            for (int k = 0; k < 2; k++) {
                float r = k ? 0.007f : 0.014f; int i0 = bdm.nv;
                for (int e = 0; e < 2; e++) for (int c = 0; c < 3; c++) { float a = c * 2.094f; bvx(vadd(P0[k + e], V3(cosf(a) * r, 0, sinf(a) * r))); }
                v3 mid = b3(P0[k], P0[k + 1], 0.5f);
                for (int c = 0; c < 3; c++) { int d = (c + 1) % 3; bout(i0 + c, i0 + d, i0 + 3 + d, k ? 5 : 0, mid); bout(i0 + c, i0 + 3 + d, i0 + 3 + c, k ? 5 : 0, mid); }
            }
            int h = bvx(vadd(fb, V3(0, 0.006f, -0.035f))), l = bvx(vadd(fb, V3(-0.028f, 0.004f, 0.045f))), m = bvx(vadd(fb, V3(0, 0.004f, 0.030f))), c = bvx(vadd(fb, V3(0, 0.004f, 0.062f))), r = bvx(vadd(fb, V3(0.028f, 0.004f, 0.045f))), z = bvx(vadd(fb, V3(0, 0.012f, 0)));
            bup(z, l, m, up, 5, 5); bup(z, m, c, up, 5, 5); bup(z, r, m, up, 5, 5); bup(z, h, m, up, 5, 5);
        }
        bird_flush(M, tc, b->sp == BK_MAGPIE || b->sp == BK_JAY || b->sp == BK_NUTCRACKER || b->sp == BK_JACKDAW ? L->body : L->wing, C3(44, 42, 46));
    }
}
