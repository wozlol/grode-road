// Grode Road: corvids that do what corvids do. They walk and peck on the ground, sit on poles, fences and roofs,
// take off together when a car comes near or something blows up, fly off as a loose flock and land somewhere else.
// Ravens circle high on still air. Now and then a saucer gets them riled, and they all mob it.
#define NBIRD 32
enum { BS_GROUND, BS_FLY, BS_PERCH, BS_SOAR, BS_MOB, BS_BUDDY };
typedef struct { float ph, amp, gl, open, fan, leg, flare, flare_w, stand, cyc, hy, hp, hr, hyw, hpw, hrw, ht, hz, step, walk, fl, tflick, shake; uint8_t init, rest, hopping; } BAnim;   // its pose: ph where in the wing beat, amp how big the beat, gl gliding, open wings out, flare braking to land, h the head, ht until the next look
typedef struct { BAnim a; v3 p, v, goal, ctr; float yaw, pitch, bank, go, t, peck, roll, bold, want; float hop; uint8_t sp, st, on, perch, air; Obj *ride; uint32_t rideid; } Bird;   // roll: a tumble in the air, seconds left. go: walking, seconds left. bold: how near it lets the car come. ride: the animal whose back it sits on
static Bird bird[NBIRD];
static float bird_spawn_t;
static inline bool bird_flies(const Bird *b) { return b->st == BS_FLY || b->st == BS_SOAR || b->st == BS_MOB || (b->st == BS_BUDDY && b->air); }
#include "gr_birdrig.inc"
static float back_y(const Obj *o) {   // the top of an animal's back at size 1
    static float yy[P_ELEPHANT - P_COW + 1][NVAR]; int t = o->type, v = o->var % (lib_hi_nv[t] ? lib_hi_nv[t] : 1);
    if (!lib_hi_an[t] || !lib_hi_nv[t] || v >= NVAR || detail_level() == 0) return 0;
    float *y = &yy[t - P_COW][v];
    if (*y == 0) {
        const HAnim *A = &lib_hi_an[t][v]; const Model *m = &lib_hi[t][v];
        for (int i = 0; i < m->n; i++) for (int k = 0; k < m->p[i].m->nv; k++) { const float *q = &m->p[i].m->v[k * 3]; if (fabsf(q[2] - A->midz) < 0.12f * A->L && q[1] > *y) *y = q[1]; }
        if (*y == 0) *y = -1;
    }
    return *y;
}
static int bird_kind_at(float x, float z) {
    BMix bm; biome_mix(x, z, &bm);
    float r = frand();
    switch (bm.dom) {
    case B_CITY: return r < 0.55f ? BK_JACKDAW : r < 0.8f ? BK_ROOK : BK_MAGPIE;
    case B_PLAINS: return r < 0.4f ? BK_ROOK : r < 0.7f ? BK_MAGPIE : r < 0.85f ? BK_JACKDAW : BK_RAVEN;
    case B_FOREST: return r < 0.45f ? BK_JAY : r < 0.7f ? BK_MAGPIE : BK_RAVEN;
    case B_MOUNT: return r < 0.5f ? BK_RAVEN : r < 0.8f ? BK_NUTCRACKER : BK_JAY;
    case B_DESERT: return BK_RAVEN;
    default: return r < 0.5f ? BK_JACKDAW : BK_ROOK;
    }
}
// A place to sit near a point: the top of a pole, a lamp, a fence or a flat roof. Returns false when none is near.
static bool bird_perch_near(float x, float z, v3 *out) {
    Chunk *c = chunk_get((int)floorf(x / CHUNK), (int)floorf(z / CHUNK));
    if (!c) return false;
    for (int k = 0; k < 6; k++) {
        if (!c->n) return false;
        Obj *o = &c->o[rnd32() % c->n];
        if (!o->alive) continue;
        float y = -1e9f;
        if (o->type == P_POLE) y = o->y + 8.45f * o->sc;
        else if (o->type == P_LAMP) y = o->y + 7.0f * o->sc;
        else if (o->type == P_FFENCE || o->type == P_FENCE) y = o->y + 1.3f;
        else if (o->type == P_BLDG) y = roof_top(o, NULL, NULL);
        else if (o->type == P_BARN || o->type == P_SILO || o->type == P_WTOWER) y = obj_top(o);
        if (y < -1e8f) continue;
        *out = V3(o->x + frange(-0.4f, 0.4f), y, o->z + frange(-0.4f, 0.4f));
        return true;
    }
    return false;
}
static void bird_land_goal(Bird *b, float x, float z) {
    v3 q;
    b->perch = 0; b->ride = NULL;
    if (frand() < 0.45f && bird_perch_near(x, z, &q)) { b->goal = q; b->perch = 1; }
    else b->goal = V3(x, ground_h(x, z), z);
}
static void bird_take_off(Bird *b, v3 from) {
    if (b->st == BS_FLY || b->st == BS_MOB || b->st == BS_BUDDY) return;
    v3 d = vsub(b->p, from);
    d.y = 0;
    float l = vlen(d);
    d = l > 0.1f ? vmul(d, 1 / l) : V3(1, 0, 0);
    float a = atan2f(d.x, d.z) + frange(-0.6f, 0.6f), r = frange(60, 110);
    bird_land_goal(b, b->p.x + sinf(a) * r, b->p.z + cosf(a) * r);
    b->st = BS_FLY;
    b->v = vadd(vmul(d, 3), V3(0, 4.5f, 0));
    b->t = 0;
}
static void birds_flock(float x, float z) {   // a new group of one kind, on the ground or up on something
    int sp = bird_kind_at(x, z), n = sp == BK_RAVEN ? 1 + (int)(frand() * 2) : 3 + (int)(frand() * 6);
    bool soar = sp == BK_RAVEN && frand() < 0.5f;
    v3 perch;
    bool up = !soar && frand() < 0.35f && bird_perch_near(x, z, &perch);
    for (int i = 0, k = 0; i < NBIRD && k < n; i++) {
        Bird *b = &bird[i];
        if (b->on) continue;
        memset(b, 0, sizeof *b);
        b->on = 1; b->sp = (uint8_t)sp; k++;
        float bx = x + frange(-4, 4), bz = z + frange(-4, 4);
        b->yaw = frange(0, 6.28f); b->bold = frange(0.55f, 1.35f);
        if (!soar && k == 1 && sp != BK_JAY && sp != BK_NUTCRACKER) {   // the first one likes a ride on a broad back
            Chunk *c = chunk_get((int)floorf(x / CHUNK), (int)floorf(z / CHUNK));
            for (int q = 0; c && q < c->n; q++) { Obj *o = &c->o[q]; if (o->alive && is_animal(o->type) && o->sc >= 0.8f && o->sc < 3 && o->type != P_RABBIT && o->type != P_DOG && o->type != P_CAT && o->type != P_BEAR && o->type != P_LIZARD && o->type != P_OSTRICH && back_y(o) > 0 && frand() < 0.4f) { b->ride = o; b->rideid = o->id; b->st = BS_PERCH; b->p = V3(o->x, o->y + back_y(o) * o->sc, o->z); break; } }
            if (b->ride) continue;
        }
        if (soar) { b->st = BS_SOAR; b->ctr = V3(x, ground_h(x, z) + frange(30, 45), z); b->p = vadd(b->ctr, V3(25, 0, 0)); b->t = frange(0, 6.28f); }
        else if (up) { b->st = BS_PERCH; b->p = vadd(perch, V3(frange(-0.6f, 0.6f), 0, frange(-0.6f, 0.6f))); }
        else { b->st = BS_GROUND; b->p = V3(bx, ground_h(bx, bz), bz); b->t = frange(0, 2); }
    }
}
#include "gr_anames.inc"
#include "gr_buddy.inc"
static void birds_update(float dt) {
    int live = 0;
    for (int i = 0; i < NBIRD; i++) live += bird[i].on;
    bird_spawn_t -= dt;
    if (bird_spawn_t <= 0 && live < NBIRD - 8) {
        bird_spawn_t = frange(1.5f, 4);
        float a = pc.yaw + frange(-1.4f, 1.4f), d = frange(50, 120);
        float x = pc.p.x + sinf(a) * d, z = pc.p.z + cosf(a) * d;
        if (ground_h(x, z) > 0.6f) birds_flock(x, z);
    }
    buddy_update(dt);
    float cs = vlen(pc.vel);
    bool saucer = ufo.st != UF_OFF;
    for (int i = 0; i < NBIRD; i++) {
        Bird *b = &bird[i];
        if (!b->on) continue;
        v3 dp = vsub(b->p, pc.p);
        float d2 = dp.x * dp.x + dp.z * dp.z;
        if (d2 > 180 * 180) { b->on = 0; continue; }
        float scare = (cs > 10 ? 24 : cs > 1.5f ? 13 : 6) * b->bold;   // a parked car hardly bothers them
        if (b->roll > 0) b->roll = fmaxf(0, b->roll - dt);
        if (b->st == BS_BUDDY) goto wings;
        if ((b->st == BS_GROUND || b->st == BS_PERCH) && (d2 < scare * scare && fabsf(dp.y) < 12)) bird_take_off(b, pc.p);
        if ((b->st == BS_GROUND || b->st == BS_PERCH) && scare_t > 0 && vlen(vsub(b->p, scare_p)) < 60) bird_take_off(b, scare_p);
        if (saucer && ufo.mob && b->st != BS_MOB && vlen(vsub(b->p, ufo.p)) < 90) { b->st = BS_MOB; b->t = frange(0, 6.28f); }
        b->t += dt;
        switch (b->st) {
        case BS_GROUND:   // little walks and hops, pecking now and then
            b->peck = fmaxf(0, b->peck - dt);
            if (b->t > 0) {
                b->t = -frange(0.4f, 2.2f);
                float r = frand(); int m = -1;
                if (r < 0.14f) for (int k = 0; k < NBIRD && m < 0; k++) if (k != i && bird[k].on && bird[k].st == BS_GROUND && vlen(vsub(bird[k].p, b->p)) < 2.5f) m = k;
                if (m >= 0) {   // a squabble: it hops at a neighbor, who hops off
                    Bird *q = &bird[m]; float a = atan2f(q->p.x - b->p.x, q->p.z - b->p.z);
                    b->want = a; b->v = V3(sinf(a) * 1.6f, 1.6f, cosf(a) * 1.6f); b->go = q->go = 0;
                    q->want = a + PI_F; q->v = V3(sinf(a) * 2.6f, 2.4f, cosf(a) * 2.6f); q->t = -1.2f;
                }
                else if (r < 0.45f) { b->peck = 0.5f; b->go = 0; }
                else if (r < 0.6f) b->t = -frange(0.5f, 1.6f);   // stands and looks about
                else { float a = b->yaw + frange(-1.2f, 1.2f); if (cs < 1 && b->bold < 0.8f && d2 < 40 * 40 && d2 > 5 * 5) a = atan2f(-dp.x, -dp.z) + frange(-0.7f, 0.7f);   /* one that minds little comes to see what you are */ b->want = a; b->go = frange(0.6f, 2.2f); b->t = -b->go - frange(0, 0.8f); if (b->want == 0) b->want = 0.01f; }
            }
            {   // rooks, ravens and jackdaws walk, magpies, jays and nutcrackers bounce along on both feet
                float g0 = ground_h(b->p.x, b->p.z), sz = BK_SIZE[b->sp]; bool down = b->p.y <= g0 + 0.01f && b->v.y <= 0;
                b->a.hopping = BLOOK[b->sp].hops || !down;
                if (b->go > 0) {
                    b->go -= dt;
                    b->yaw = wrap_pi(b->yaw + clampf(wrap_pi(b->want - b->yaw) * 6, -5, 5) * dt);
                    if (BLOOK[b->sp].hops) { if (down) { if ((b->hop -= dt) <= 0) { b->hop = frange(0.05f, 0.16f); b->v = V3(sinf(b->yaw) * 1.5f * sz, 1.25f, cosf(b->yaw) * 1.5f * sz); } else b->v.x = b->v.z = 0; } }
                    else if (down) { float w = 0.75f * sz * fminf(1, b->go * 4); b->v.x = sinf(b->yaw) * w; b->v.z = cosf(b->yaw) * w; }
                } else if (b->want != 0) { float d = wrap_pi(b->want - b->yaw); b->yaw = wrap_pi(b->yaw + clampf(d * 14, -11, 11) * dt); if (fabsf(d) < 0.05f) b->want = 0; }
                if (b->go <= 0 && down) { b->v.x *= expf(-14 * dt); b->v.z *= expf(-14 * dt); }
            }
            b->v.y -= 9 * dt;
            b->p = vadd(b->p, vmul(b->v, dt));
            { float g = ground_h(b->p.x, b->p.z); if (b->p.y < g) { b->p.y = g; b->v.y = 0; } }
            break;
        case BS_PERCH:
            if (b->ride) {   // goes wherever the animal goes
                Obj *o = b->ride;
                if (o->id != b->rideid || !o->alive || flee_find(o) >= 0) { b->ride = NULL; bird_take_off(b, vsub(b->p, V3(0, 0, 1))); break; }
                b->p = V3(o->x, o->y + back_y(o) * o->sc, o->z);
                b->peck = fmaxf(0, b->peck - dt); if (frand() < dt * 0.25f) b->peck = 0.5f;
            }
            if (frand() < dt * 0.04f) bird_take_off(b, vadd(b->p, V3(frange(-1, 1), 0, frange(-1, 1))));
            if (frand() < dt * 0.2f) b->want = b->yaw + frange(-1.4f, 1.4f);   // shuffles round
            if (b->want != 0) { float d = wrap_pi(b->want - b->yaw); b->yaw += clampf(d * 9, -7, 7) * dt; if (fabsf(d) < 0.03f) b->want = 0; }
            break;
        case BS_SOAR: {   // slow wide circles on still air
            float w = 0.32f / BK_SIZE[b->sp] * 1.25f, a = b->t * w;
            v3 tgt = vadd(b->ctr, V3(cosf(a) * 26, sinf(b->t * 0.2f) * 3, sinf(a) * 26));
            b->v = vmul(vsub(tgt, b->p), 1.5f);
            b->p = vadd(b->p, vmul(b->v, dt));
            if (b->t > 40 && frand() < dt * 0.1f) { b->st = BS_PERCH; bird_take_off(b, b->p); }
            break;
        }
        case BS_MOB: {   // swirling round the saucer, calling it names
            if (!saucer) { b->st = BS_PERCH; bird_take_off(b, b->p); break; }
            float a = b->t * (1.6f + (i & 3) * 0.2f) + i;
            v3 tgt = vadd(ufo.p, V3(cosf(a) * (7 + (i & 3)), 1.5f * sinf(b->t * 2 + i), sinf(a) * (7 + (i & 3))));
            v3 want = vsub(tgt, b->p);
            b->v = vadd(b->v, vmul(vsub(vmul(want, 2.5f), b->v), fminf(1, dt * 3)));
            b->p = vadd(b->p, vmul(b->v, dt));
            break;
        }
        default: {   // flying to where it will land, up over the land, then gliding down
            v3 to = vsub(b->goal, b->p);
            float hd = sqrtf(to.x * to.x + to.z * to.z);
            float cruise = fmaxf(ground_h(b->p.x, b->p.z), b->goal.y) + (hd > 30 ? 12 + (i % 5) * 1.5f : hd * 0.3f);
            float sp = b->sp == BK_RAVEN ? 11 : b->sp <= BK_JACKDAW ? 10.5f : 8.5f;
            if (!BLOOK[b->sp].hops ? 0 : hd > 14) cruise += b->a.rest ? -1.3f : 0.9f;   // magpies, jays and nutcrackers dip between bursts of beats
            b->a.flare_w = hd < 7 ? clampf(1 - (hd - 1) / 6, 0, 1) : 0;   // rears back and beats hard to land softly
            v3 want = V3(to.x / (hd + 0.01f) * fminf(sp, hd * 1.2f + 1), (cruise - b->p.y) * 1.2f, to.z / (hd + 0.01f) * fminf(sp, hd * 1.2f + 1));
            { float q = 1.2f * fminf(1, hd / 12); want.x += sinf(b->t * 1.3f + i) * q; want.z += cosf(b->t * 1.1f + i * 2) * q; }   // a loose flock, never in step
            b->v = vadd(b->v, vmul(vsub(want, b->v), fminf(1, dt * 2.2f)));
            b->p = vadd(b->p, vmul(b->v, dt));
            if (hd < 0.28f && fabsf(b->p.y - b->goal.y) < 0.28f) { b->want = b->go = 0; b->v = V3(0, 0, 0); b->st = b->perch ? BS_PERCH : BS_GROUND; b->t = 0; }
            if (hd > 25 && b->roll <= 0 && (b->sp == BK_RAVEN || b->sp == BK_JACKDAW) && frand() < dt * 0.12f) b->roll = 0.9f;   // a tumble in the air, for fun
            if (b->t > 30) b->on = 0;
            break;
        }
        }
        wings:
        bird_anim(b, dt);
    }
    if (scare_t > 0) scare_t -= dt;
}
static void birds_draw(void) {
    static const char *bt; static int bi; if (!bi) { bi = 1; bt = getenv("GR_BIRDPOSE"); }
    if (bt) {   // test: "kind,mode,turn": twelve birds in rows in front of the view, one beat from left to right. mode 0 cruising, 1 climbing, 2 gliding, 3 landing, 4 standing, 5 walking, 6 every kind
        int kind = 0, mode = 0; float turn = 90; sscanf(bt, "%d,%d,%f", &kind, &mode, &turn);
        tx_skip = true;
        for (int k = 0; k < 12; k++) {
            Bird t; memset(&t, 0, sizeof t); t.sp = (uint8_t)(mode == 6 ? k % BK_N : kind); BAnim *A = &t.a; A->init = 1; A->ph = k / 12.0f; A->open = 1; A->amp = 0.62f; A->fan = 0.15f; t.st = BS_FLY; t.v = V3(0, 0, 9);
            if (mode == 1) { A->amp = 1; t.pitch = 0.35f; A->fan = 0.4f; } if (mode == 2) { A->gl = 1; A->fan = k / 12.0f; t.bank = (k - 6) * 0.08f; } if (mode == 3) { A->amp = 1; A->flare = 1; A->fan = 1; A->leg = 1; t.pitch = 0.75f; }
            if (mode == 4 || mode == 5 || (mode == 6 && k > 5)) { A->open = 0; A->stand = A->leg = 1; t.st = BS_GROUND; t.v = V3(0, 0, 0); t.pitch = BLOOK[t.sp].stand; A->hp = -t.pitch * 0.85f; if (mode != 5) A->hy = (k % 4 - 1.5f) * 0.6f; else { A->walk = 1; A->step = k / 12.0f; } }
            v3 c = V3((k % 4 - 1.5f) * 1.9f, (1 - k / 4) * 1.45f + 1.0f, 6.4f);
            t.p = vadd(cam_p, V3(camR[0] * c.x + camR[3] * c.y + camR[6] * c.z, camR[1] * c.x + camR[4] * c.y + camR[7] * c.z - 0.2f, camR[2] * c.x + camR[5] * c.y + camR[8] * c.z));
            t.yaw = atan2f(camR[6], camR[8]) + turn * PI_F / 180; bird_draw(&t, 6);
        }
        tx_skip = false; return;
    }
    tx_skip = true;
    for (int i = 0; i < NBIRD; i++) {
        Bird *b = &bird[i];
        if (!b->on) continue;
        float z;
        if (!sphere_visible(b->p, 1, &z) || z > 170) continue;
        bird_draw(b, z);
    }
    tx_skip = false;
}
