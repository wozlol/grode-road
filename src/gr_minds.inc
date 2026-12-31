// What animals are like. Included by gr_game.inc. Every animal near the car has a mind: a personality that is always the same for that
// animal, and something it is doing now. Most stand and graze most of the time. Most are shy: they watch the car, walk off slowly as it
// comes, and quicker the closer it gets. Some hardly care, some come to look, a few like you and follow, some race you or run in circles.
// Neighbors walk up and greet each other, some play chase, pairs keep together and little ones stay by a parent, or run round it.
// They walk around fences, walls, water and roads. A bump still sends one running for good (animal_flee), and nothing hurts them.
#define NMIND 56
enum { PS_SHY, PS_CALM, PS_CURIOUS, PS_FRIEND, PS_PLAY };
enum { MD_IDLE, MD_STROLL, MD_WATCH, MD_AWAY, MD_COME, MD_FOLLOW, MD_RACE, MD_ZOOM, MD_HOME, MD_VISIT, MD_GREET, MD_CHASE, MD_KID };
enum { GE_NONE, GE_GLANCE, GE_TILT, GE_NOD, GE_SHAKE, GE_NUZZLE };   // little head moves
typedef struct {
    Obj *o; uint32_t id; uint8_t per, st, blocked, runs, ge; int8_t kin, pal; uint32_t kinid, palid;
    bool alert, stop; float t, cool, wait, hx, hz, want, sp, sp1, gait, amt, look, look1, up, tilt, dip, gt, spin, jt, jd, js, jx, jz;   // want: the way it means to go. sp1: the speed it means to have. amt: how much the legs are going
} Mind;   // kin: the parent a little one follows, or the partner one stays with. pal: the one it is visiting or chasing. ge: a head move, for gt seconds. jt: leaping out of the car's way, seconds left of jd, js fast along jx jz
static Mind mind[NMIND];
static float mind_scan;
// How each kind is: how far off it notices, walking and top speed in m/s, how restless, then the chance in 100 of calm, curious, friendly, playful. The rest are shy.
typedef struct { float far, walk, top, busy; uint8_t calm, cur, fr, pl; } Kin;
static const Kin KIN[P_ELEPHANT - P_COW + 1] = {
    [0] = {30, 1.1f, 6, 0.6f, 24, 14, 6, 4},                     // cow
    [P_SHEEP - P_COW] = {34, 1.1f, 6, 0.7f, 8, 7, 5, 6},   [P_HORSE - P_COW] = {36, 1.5f, 14, 0.8f, 14, 16, 12, 16},
    [P_GOAT - P_COW] = {26, 1.2f, 7, 1.5f, 12, 24, 14, 20}, [P_PIG - P_COW] = {22, 1.0f, 5, 1.2f, 16, 22, 16, 10},
    [P_DEER - P_COW] = {52, 1.3f, 13, 0.9f, 2, 5, 1, 4},   [P_RABBIT - P_COW] = {24, 1.0f, 8, 2.0f, 3, 6, 3, 14},
    [P_DOG - P_COW] = {40, 1.6f, 11, 2.0f, 12, 12, 38, 26}, [P_CAT - P_COW] = {22, 1.1f, 9, 1.2f, 34, 14, 7, 10},
    [P_LIZARD - P_COW] = {18, 0.9f, 5, 0.8f, 26, 6, 2, 4}, [P_OSTRICH - P_COW] = {38, 1.7f, 15, 1.3f, 8, 16, 6, 28},
    [P_CAMEL - P_COW] = {26, 1.3f, 9, 0.5f, 44, 14, 6, 3}, [P_LLAMA - P_COW] = {30, 1.2f, 8, 0.8f, 16, 30, 10, 8},
    [P_BEAR - P_COW] = {30, 1.2f, 8, 0.8f, 46, 12, 2, 6},  [P_ZEBRA - P_COW] = {42, 1.4f, 13, 0.8f, 6, 7, 2, 14},
    [P_GIRAFFE - P_COW] = {40, 1.6f, 10, 0.5f, 34, 14, 4, 4}, [P_ELEPHANT - P_COW] = {36, 1.4f, 6, 0.6f, 42, 16, 7, 7},
};
static inline const Kin *kin_of(int type) { return &KIN[type - P_COW]; }
static inline float k_busy(const Obj *o) { return fminf(1.6f, 0.6f + 0.5f * kin_of(o->type)->busy); }
static int mind_person(const Obj *o) {
    static int force = -2; if (force == -2) force = getenv("GR_MOOD") ? atoi(getenv("GR_MOOD")) : -1;   // test: all of one personality
    if (force >= 0) return force;
    const Kin *k = kin_of(o->type);
    int r = (int)(hash3(o->id, 5077u, 91u) % 100);
    if ((r -= k->calm) < 0) return PS_CALM;
    if ((r -= k->cur) < 0) return PS_CURIOUS;
    if ((r -= k->fr) < 0) return PS_FRIEND;
    return (r -= k->pl) < 0 ? PS_PLAY : PS_SHY;
}
static Mind *mind_find(const Obj *o) { for (int i = 0; i < NMIND; i++) if (mind[i].o == o && mind[i].id == o->id) return &mind[i]; return NULL; }
// Can it stand here: not in the water, not on a road, not in a fence or a wall, and not up a cliff.
static bool mind_free(const Obj *o, float x, float z) {
    float g = ground_h(x, z);
    if (g < 0.7f || fabsf(g - o->y) > 1.2f + 0.8f * hypotf(x - o->x, z - o->z)) return false;
    float now = road_dist(o->x, o->z, NULL), then = road_dist(x, z, NULL);
    if (then < ROAD_HW + 2.5f && then < now) return false;
    float r = PT[o->type].crad * o->sc;
    int c0 = (int)floorf(x / CHUNK), c1 = (int)floorf(z / CHUNK);
    float fx = x - c0 * CHUNK, fz = z - c1 * CHUNK;
    for (int cz = c1 - (fz < 14); cz <= c1 + (fz > CHUNK - 14); cz++) for (int cx = c0 - (fx < 14); cx <= c0 + (fx > CHUNK - 14); cx++) {
        const Chunk *c = chunk_get(cx, cz);
        if (!c) return false;
        for (int i = 0; i < c->n; i++) {
            const Obj *q = &c->o[i];
            if (q == o || !q->alive || q->type == P_BRIDGE || q->type == P_LOOT || q->type == P_PRIZE) continue;
            float dx = x - q->x, dz = z - q->z, d2 = dx * dx + dz * dz;
            if (q->type == P_FFENCE || q->type == P_FENCE) {   // a long thin piece, along its own side to side line
                if (d2 > 36) continue;
                float cs = cosf(q->yaw), sn = sinf(q->yaw), u = dx * cs - dz * sn, w = dx * sn + dz * cs, ox = o->x - q->x, oz = o->z - q->z, w0 = ox * sn + oz * cs;
                if (fabsf(u) < 4.1f && (fabsf(w) < r + 0.25f || w * w0 < 0) && fabsf(w) <= fabsf(w0) + 1e-3f) return false;
                if (fabsf(u) < 4.1f && w * w0 < 0) return false;
                continue;
            }
            float R = (PT[q->type].crad > 0 ? PT[q->type].crad : lib[q->type][q->var].rad * 0.9f) * q->sc + r * 0.8f;
            if (is_animal(q->type)) R *= 0.8f;
            if (d2 < R * R) { float ox = o->x - q->x, oz = o->z - q->z; if (d2 < ox * ox + oz * oz) return false; }   // already too close: it may still step away
        }
    }
    return true;
}
static void mind_go(Mind *m, int st, float t, float sp) { m->st = (uint8_t)st; m->t = t; m->sp1 = sp; m->blocked = 0; }
static void mind_calm(Mind *m) { const Kin *k = kin_of(m->o->type); mind_go(m, MD_IDLE, frange(6, 26) / k->busy, 0); }
static void mind_away(Mind *m, float fx, float fz, float sp, float t) {   // off, away from a point, the same way as the herd round it
    Obj *o = m->o;
    float ax = o->x - fx, az = o->z - fz, l = hypotf(ax, az) + 0.01f; ax /= l; az /= l;
    for (int i = 0; i < NMIND; i++) {
        const Mind *q = &mind[i];
        if (!q->o || q == m || q->st != MD_AWAY || q->o->type != o->type) continue;
        float dx = q->o->x - o->x, dz = q->o->z - o->z;
        if (dx * dx + dz * dz < 18 * 18) { ax += sinf(q->want) * 0.5f; az += cosf(q->want) * 0.5f; }
    }
    if (m->st != MD_AWAY) m->want = atan2f(ax, az) + frange(-0.45f, 0.45f);
    mind_go(m, MD_AWAY, t, sp);
}
static Mind *mind_ref(int8_t i, uint32_t id) { return i >= 0 && mind[i].o && mind[i].id == id ? &mind[i] : NULL; }
static inline bool is_kid(const Obj *o) { return o->sc < (o->type == P_CAT ? 1.0f : 0.72f); }
static void mind_kin(Mind *m) {   // a little one's parent is the nearest grown one of its kind. Now and then two grown ones are a pair
    Obj *o = m->o; bool kid = is_kid(o);
    if (!kid && hash3(o->id, 611u, 3u) % 100 >= 28) return;
    float best = kid ? 18 * 18 : 11 * 11; int bi = -1;
    for (int i = 0; i < NMIND; i++) {
        const Mind *q = &mind[i];
        if (!q->o || q == m || q->o->type != o->type || is_kid(q->o) || (!kid && q->kin >= 0)) continue;
        float dx = q->hx - m->hx, dz = q->hz - m->hz, d2 = dx * dx + dz * dz;
        if (d2 < best) { best = d2; bi = i; }
    }
    if (bi >= 0) { m->kin = (int8_t)bi; m->kinid = mind[bi].id; }
}
static void mind_gesture(Mind *m, int g) { m->ge = (uint8_t)g; m->gt = g == GE_NOD ? 1.4f : g == GE_SHAKE ? 0.8f : g == GE_NUZZLE ? 2.2f : frange(0.8f, 2.5f); if (g == GE_GLANCE) m->look1 = frange(-0.9f, 0.9f); }
static bool mind_visit(Mind *m, float walk) {   // over to say hello to a neighbor. Dogs and cats visit anyone
    Obj *o = m->o; float best = 20 * 20; int bi = -1; bool any = o->type == P_DOG || o->type == P_CAT;
    for (int i = 0; i < NMIND; i++) {
        const Mind *q = &mind[i];
        if (!q->o || q == m || (!any && q->o->type != o->type) || q->st > MD_WATCH) continue;
        float dx = q->o->x - o->x, dz = q->o->z - o->z, d2 = (dx * dx + dz * dz) * frange(0.5f, 1.5f);
        if (d2 < best) { best = d2; bi = i; }
    }
    if (bi < 0) return false;
    m->pal = (int8_t)bi; m->palid = mind[bi].id; mind_go(m, MD_VISIT, 14, walk);
    return true;
}
static float mind_len(const Obj *o) { return (0.35f + PT[o->type].crad) * o->sc; }   // about half of how long it is
// With another animal: walking up, nose to nose, then sometimes a game of chase. True while it is busy with that.
static bool mind_social(Mind *m, float walk, float top) {
    if (m->st != MD_VISIT && m->st != MD_GREET && m->st != MD_CHASE) return false;
    Mind *q = mind_ref(m->pal, m->palid); Obj *o = m->o;
    if (!q || m->t <= 0) {
        if (q && m->st == MD_GREET && (m->per == PS_PLAY || q->per == PS_PLAY || is_kid(o)) && frand() < 0.7f) {   // a game: one runs, the other after it
            Mind *a = frand() < 0.5f ? m : q, *b = a == m ? q : m;
            float t = frange(4, 8), ta = kin_of(a->o->type)->top * 0.5f * fmaxf(0.6f, sqrtf(a->o->sc));
            a->spin = frand() < 0.5f ? 1 : -1; a->want = b->o->yaw + frange(-0.7f, 0.7f); mind_go(a, MD_ZOOM, t, ta);
            b->pal = (int8_t)(a - mind); b->palid = a->id; mind_go(b, MD_CHASE, t + 1, ta * 0.95f);
        } else mind_calm(m);
        return true;
    }
    float dx = q->o->x - o->x, dz = q->o->z - o->z, d = hypotf(dx, dz), near = mind_len(o) + mind_len(q->o);
    m->want = atan2f(dx, dz);
    if (m->st == MD_CHASE) { m->sp1 = d < near + 1 ? walk : fminf(top * 0.6f, q->sp + (d - near) * 0.5f); return true; }
    if (m->st == MD_VISIT) {
        if (q->st > MD_WATCH && q->st != MD_GREET) { mind_calm(m); return true; }
        if (d < near + 0.5f) {
            float t = frange(4, 9);
            mind_go(m, MD_GREET, t, 0);
            if (q->st <= MD_WATCH) { q->pal = (int8_t)(m - mind); q->palid = m->id; mind_go(q, MD_GREET, t + 0.5f, 0); }
        } else m->sp1 = fminf(walk, 0.3f + d - near);
        return true;
    }
    if (d > near + 4) mind_calm(m);
    else if (m->ge == GE_NONE && frand() < 0.4f) mind_gesture(m, frand() < 0.5f ? GE_NUZZLE : frand() < 0.5f ? GE_NOD : GE_TILT);
    return true;
}
// A little one: near its parent, catching up in a hurry, and playing round it while it grazes. True when it knows what to do.
static bool mind_kid(Mind *m, float walk, float top) {
    Mind *q = mind_ref(m->kin, m->kinid); Obj *o = m->o;
    if (!q || !is_kid(o)) return false;
    float side = o->id & 1 ? 1 : -1, gap = mind_len(q->o) + mind_len(o) + 0.3f + (o->id >> 3 & 3) * 0.45f, a = q->o->yaw + side * (1.7f + (o->id >> 5 & 3) * 0.35f);
    float gx = q->o->x + sinf(a) * gap - o->x, gz = q->o->z + cosf(a) * gap - o->z, g = hypotf(gx, gz), lag = 1.4f + (m->st == MD_KID ? 0 : 3.5f);
    bool off = q->sp > 0.4f || q->st == MD_AWAY;
    if (g > (off ? 1.0f : lag) + (m->st >= MD_ZOOM && !off ? 6 : 0)) { m->want = atan2f(gx, gz); mind_go(m, MD_KID, 2, clampf(q->sp + (g - 0.6f) * 0.8f, walk * 0.7f, fmaxf(top, q->sp + 1.5f))); return true; }
    if (m->st == MD_KID) { mind_calm(m); m->t = frange(2, 8); m->want = q->o->yaw; if (frand() < 0.4f) mind_gesture(m, GE_NUZZLE); return true; }
    if (m->st == MD_IDLE && m->t <= 0) {   // bored: a run round, or off to a brother or sister
        float r = frand();
        if (r < 0.35f) { m->spin = side; m->want = o->yaw + frange(-1, 1); mind_go(m, MD_ZOOM, frange(2, 4.5f), top * 0.55f); return true; }
        if (r < 0.7f && mind_visit(m, walk)) return true;
        m->want = o->yaw + frange(-1.5f, 1.5f); mind_go(m, MD_STROLL, frange(1, 2.5f), walk * 0.7f);
        return true;
    }
    return m->st == MD_ZOOM && m->t > 0;
}
static void mind_think(Mind *m, float d, float cs, float closing) {   // a few times a second: what to do next
    Obj *o = m->o;
    const Kin *k = kin_of(o->type);
    float big = fmaxf(0.7f, sqrtf(o->sc)), walk = k->walk * big, top = k->top * fminf(1.3f, big), eff = d - fmaxf(0, closing) * 0.45f;   // a car coming fast feels closer
    float far = k->far, dx = pc.p.x - o->x, dz = pc.p.z - o->z, to = atan2f(dx, dz);
    bool up = pc.p.y > o->y + 8;   // the car is high up in the air
    if (scare_t > 0 && hypotf(o->x - scare_p.x, o->z - scare_p.z) < 55) { mind_away(m, scare_p.x, scare_p.z, top * 0.9f, frange(2.5f, 5)); return; }
    float room = 4.2f + PT[o->type].crad * o->sc;
    if (m->per != PS_FRIEND && m->per != PS_PLAY ? eff < room + 2.5f : d < room && cs > 1) {   // right on top of it: it gets out of the way, whoever it is
        if (!up) { mind_away(m, pc.p.x, pc.p.z, m->per == PS_CALM && cs < 6 ? fmaxf(walk * 1.5f, 1.6f) : top * 0.75f, frange(1.2f, 2.4f)); return; }
    }
    if (up) d = eff = 1e3f;
    if (mind_kid(m, walk, top)) return;
    if (m->per != PS_SHY || eff > far * 0.52f) if (mind_social(m, walk, top)) return;
    switch (m->per) {
    case PS_SHY:
        if (eff < far * 0.3f) { mind_away(m, pc.p.x, pc.p.z, top * 0.75f, frange(1.6f, 3)); return; }
        if (eff < far * 0.52f) { mind_away(m, pc.p.x, pc.p.z, fminf(top * 0.4f, walk * 2.6f), frange(1.6f, 3.4f)); return; }
        if (eff < far * 0.8f && m->st != MD_WATCH) { if (m->st != MD_AWAY || m->t < 0.3f) mind_away(m, pc.p.x, pc.p.z, walk, frange(2.5f, 6)); return; }
        if (eff < far && m->st <= MD_STROLL) { mind_go(m, MD_WATCH, frange(1.2f, 4), 0); return; }
        break;
    case PS_CURIOUS:
        if (m->st == MD_COME) {   // it comes up, stops short and has a good look
            if (cs > 9 || d > far * 1.8f) { mind_go(m, MD_WATCH, 2, 0); m->cool = frange(8, 20); return; }
            if (d < room + 4.5f) { mind_go(m, MD_WATCH, frange(4, 9), 0); m->cool = frange(14, 40); return; }
            m->want = to; m->sp1 = d > 18 ? walk * 1.5f : walk * 0.9f; return;
        }
        if (d < far * 1.3f && cs < 5 && m->cool <= 0 && m->st != MD_AWAY) { mind_go(m, MD_COME, 14, walk); m->want = to; return; }
        if (d < far && m->st <= MD_STROLL) { mind_go(m, MD_WATCH, frange(2, 6), 0); return; }
        break;
    case PS_FRIEND:
        if (m->st == MD_FOLLOW) {
            float hd = hypotf(o->x - m->hx, o->z - m->hz);
            if (hd > 150 || d > 75) { mind_go(m, MD_WATCH, frange(3, 6), 0); m->cool = frange(20, 50); m->runs = 1; return; }   // too far from home: it looks after you, then walks back
            float gap = room + 3.5f, a = pc.yaw + (o->id & 1 ? 2.5f : -2.5f), tx = pc.p.x + sinf(a) * gap, tz = pc.p.z + cosf(a) * gap;   // a place behind you, to one side
            float gx = tx - o->x, gz = tz - o->z, g = hypotf(gx, gz);
            m->want = g > 1.5f ? atan2f(gx, gz) : to; m->sp1 = cs < 1 && d < gap + 3 ? 0 : g < 1.5f ? 0 : clampf(cs + (g - 3) * 0.6f, walk * 0.8f, top);
            return;
        }
        if (d < far * 1.1f && cs < k->top * 1.2f && m->cool <= 0) { mind_go(m, MD_FOLLOW, frange(25, 70), walk); return; }
        if (d < far && m->st <= MD_STROLL) { mind_go(m, MD_WATCH, frange(2, 5), 0); return; }
        break;
    case PS_PLAY:
        if (m->st == MD_RACE) {   // alongside, out on the grass, then it veers off
            m->sp1 = clampf(cs * 1.03f + 0.5f, walk * 2, top); m->want = pc.yaw + clampf((hypotf(dx, dz) - 13) * 0.04f, -0.5f, 0.5f) * (wrap_pi(to - pc.yaw) > 0 ? 1 : -1);
            if (cs < 2 || d > 60) mind_go(m, MD_ZOOM, frange(3, 6), top * 0.6f);
            return;
        }
        if (m->st == MD_ZOOM) return;
        if (d < far && m->cool <= 0) {
            m->cool = frange(18, 45); m->spin = frand() < 0.5f ? 1 : -1;
            if (cs > 4) mind_go(m, MD_RACE, frange(5, 11), top * 0.6f); else mind_go(m, MD_ZOOM, frange(3, 7), top * 0.55f);
            return;
        }
        if (d < far && m->st <= MD_STROLL) { mind_go(m, MD_WATCH, frange(1, 3), 0); return; }
        break;
    default:
        if (eff < far * 0.4f && m->st == MD_IDLE && frand() < 0.12f) { mind_go(m, MD_WATCH, frange(1, 3), 0); return; }   // it looks up, then goes back to the grass
        break;
    }
    if (m->t > 0) return;
    // nothing about the car: its own day. Mostly standing, then a few steps
    float hd = hypotf(o->x - m->hx, o->z - m->hz);
    if (m->runs && hd > 25) { m->want = atan2f(m->hx - o->x, m->hz - o->z); mind_go(m, MD_HOME, 20, walk * 1.3f); return; }
    m->runs = 0;
    if (m->st != MD_IDLE) { mind_calm(m); return; }
    if ((m->per == PS_PLAY || o->sc < 0.75f) && frand() < 0.12f * k->busy) { m->spin = frand() < 0.5f ? 1 : -1; mind_go(m, MD_ZOOM, frange(2, 4), top * 0.5f); return; }   // a sudden run round for the fun of it, the young ones too
    { Mind *q = mind_ref(m->kin, m->kinid); if (q && hypotf(q->o->x - o->x, q->o->z - o->z) > 9) { m->want = atan2f(q->o->x - o->x, q->o->z - o->z); mind_go(m, MD_STROLL, 6, walk); return; } }   // a pair keeps together
    if (frand() < 0.22f * k->busy && mind_visit(m, walk)) return;
    m->want = hd > 9 ? atan2f(m->hx - o->x, m->hz - o->z) + frange(-0.6f, 0.6f) : o->yaw + frange(-1.5f, 1.5f);
    mind_go(m, MD_STROLL, frange(1.5f, 6), walk * frange(0.6f, 0.95f));
}
// The car is coming straight at it: it leaps aside in time, off the car's path on the side it is nearer to, as fast as it takes.
static bool in_path(const Obj *o, float *side, float *need, float *tt) {   // need: how far aside it has to get. tt: seconds until the car is there
    float cs = hypotf(pc.vel.x, pc.vel.z);
    if (cs < 1.5f || pc.dead || pc.p.y > o->y + 3.5f + PT[o->type].hgt * o->sc) return false;
    float vx = pc.vel.x / cs, vz = pc.vel.z / cs, dx = o->x - pc.p.x, dz = o->z - pc.p.z, along = dx * vx + dz * vz, lat = dx * vz - dz * vx, R = PT[o->type].crad * o->sc + 1.75f;
    if (along < -R || along > cs * 1.7f + R + 3 || fabsf(lat) >= R) return false;
    *side = lat >= 0 ? 1 : -1; *need = R - fabsf(lat); *tt = fmaxf(0.05f, (along - R) / cs);
    return true;
}
static void mind_leap(Mind *m) {
    Obj *o = m->o; float side, need, tt;
    if (!in_path(o, &side, &need, &tt)) return;
    if (tt > 1.0f + need / 6 && m->jt <= 0) return;   // time enough: it does not move before it has to
    float cs = hypotf(pc.vel.x, pc.vel.z), px = pc.vel.z / cs, pz = -pc.vel.x / cs;
    if (m->jt <= 0) {
        if (!mind_free(o, o->x + px * side * (need + 0.3f), o->z + pz * side * (need + 0.3f)) && tt > 0.5f) {   // something there: over to the other side when there is time
            float n2 = 2 * (PT[o->type].crad * o->sc + 1.75f) - need;
            if (mind_free(o, o->x - px * side * n2, o->z - pz * side * n2)) { side = -side; need = n2; }
        }
        m->jx = px * side; m->jz = pz * side; m->alert = true; m->ge = GE_NONE;
        for (int i = 0; i < 3; i++) prt_add(PK_DUST, V3(o->x + frange(-0.4f, 0.4f), o->y + 0.1f, o->z + frange(-0.4f, 0.4f)), V3(-m->jx + frange(-0.5f, 0.5f), 0.7f, -m->jz + frange(-0.5f, 0.5f)), 0.3f * o->sc + 0.1f, 0.7f);
        m->js = 0;
    }
    m->js = fmaxf(m->js, clampf(need / fmaxf(tt * 0.62f, 0.05f), 3.5f, 26));
    m->jd = fmaxf(0.32f, need / m->js); m->jt = fmaxf(m->jt, m->jd);
}
static void minds_update(float dt) {
    float cs = vlen(pc.vel);
    for (int i = 0; i < NMIND; i++) if (mind[i].o && (mind[i].o->id != mind[i].id || !mind[i].o->alive || !is_animal(mind[i].o->type))) mind[i].o = NULL;   // its land was put away or made anew
    mind_scan -= dt;
    if (mind_scan <= 0) {   // who is near
        mind_scan = 0.3f;
        int cx = (int)floorf(pc.p.x / CHUNK), cz = (int)floorf(pc.p.z / CHUNK);
        for (int r = 0; r <= 2; r++) for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
            if (abs(dx) != r && abs(dz) != r) continue;
            Chunk *c = chunk_get(cx + dx, cz + dz);
            if (!c) continue;
            for (int i = 0; i < c->n; i++) {
                Obj *o = &c->o[i];
                if (!o->alive || !is_animal(o->type) || o->sc >= 3 || hypotf(o->x - pc.p.x, o->z - pc.p.z) > 105 || mind_find(o) || flee_find(o) >= 0) continue;
                for (int s = 0; s < NMIND; s++) if (!mind[s].o) {
                    Mind *m = &mind[s];
                    memset(m, 0, sizeof *m);
                    m->o = o; m->id = o->id; m->hx = o->x; m->hz = o->z; m->per = (uint8_t)mind_person(o); m->kin = m->pal = -1; m->want = o->yaw; m->gait = (o->id & 255) / 256.0f;
                    m->wait = frange(0, 0.4f); mind_calm(m); m->t *= frand();
                    break;
                }
            }
        }
    }
    static uint32_t tick; tick++;
    for (int s = 0; s < NMIND; s++) {
        Mind *m = &mind[s];
        Obj *o = m->o;
        if (!o) continue;
        float dx = pc.p.x - o->x, dz = pc.p.z - o->z, d = hypotf(dx, dz) + 0.01f;
        if (!o->alive || o->id != m->id || d > 135 || flee_find(o) >= 0) { m->o = NULL; continue; }
        m->t -= dt; m->cool -= dt; m->wait -= dt;
        mind_leap(m);
        if (m->jt > 0) {   // in the leap: over it goes, low and long, legs flying, then it walks off
            m->jt -= dt;
            o->x += m->jx * m->js * dt; o->z += m->jz * m->js * dt;
            float k = clampf(m->jt / fmaxf(m->jd, 0.01f), 0, 1);
            o->y = ground_h(o->x, o->z) + sinf(k * PI_F) * fminf(0.9f, 0.25f + 0.35f * o->sc);
            o->yaw = wrap_pi(o->yaw + clampf(wrap_pi(atan2f(m->jx, m->jz) - o->yaw), -7 * dt, 7 * dt));
            m->runs |= 2; m->amt = fminf(1, m->amt + dt * 6); m->up = fminf(1, m->up + dt * 5); m->gait += dt * 2.2f; m->sp = fminf(m->js, 3); m->look *= 1 - fminf(1, dt * 6);
            if (m->jt <= 0) { m->js = 0; o->y = ground_h(o->x, o->z); m->want = o->yaw; mind_away(m, pc.p.x, pc.p.z, kin_of(o->type)->top * 0.45f, frange(0.8f, 2)); }
            continue;
        }
        if (m->wait <= 0) {   // each one thinks in its own time, so a herd never moves as one
            m->wait = frange(0.18f, 0.5f);
            mind_think(m, d, cs, -(pc.vel.x * dx + pc.vel.z * dz) / d);
            if (m->t < 0 && m->st != MD_IDLE) { if (m->st == MD_FOLLOW) m->cool = frange(30, 80); mind_calm(m); }
            if (m->kin < 0 && frand() < 0.3f) mind_kin(m);
            // the head: on the car, or on the one it is with, else here and there, with little moves of its own
            const Mind *q = m->st >= MD_VISIT && m->st <= MD_CHASE ? mind_ref(m->pal, m->palid) : m->st == MD_KID ? mind_ref(m->kin, m->kinid) : NULL;
            bool see = m->st == MD_WATCH || m->st == MD_COME || m->st == MD_FOLLOW || (m->st == MD_AWAY && m->sp < 2 && frand() < 0.4f);
            if (q) m->look1 = clampf(wrap_pi(atan2f(q->o->x - o->x, q->o->z - o->z) - o->yaw), -0.9f, 0.9f);
            else if (see && m->ge != GE_GLANCE) m->look1 = clampf(wrap_pi(atan2f(dx, dz) - o->yaw), -1.0f, 1.0f);
            else if (!see && m->ge == GE_NONE && frand() < 0.15f) m->look1 = 0;
            m->alert = see || q;
            if (m->ge == GE_NONE && m->sp < 2.5f && frand() < 0.09f * k_busy(o)) {
                float r = frand();
                mind_gesture(m, r < 0.45f ? GE_GLANCE : r < (o->type == P_DOG || o->type == P_CAT || is_kid(o) ? 0.8f : 0.6f) ? GE_TILT : r < 0.85f ? GE_NOD : GE_SHAKE);
            }
            if (m->st == MD_WATCH && fabsf(wrap_pi(atan2f(dx, dz) - o->yaw)) > 1.4f && frand() < 0.3f) m->want = atan2f(dx, dz);   // turns to see better
            else if (m->st == MD_WATCH && m->sp1 == 0 && fabsf(wrap_pi(m->want - o->yaw)) < 0.1f) m->want = o->yaw;
        }
        if (m->st == MD_ZOOM) m->want += m->spin * 1.5f * dt * (0.6f + 0.6f * sinf(m->t * 1.7f));   // loops
        m->sp += clampf(m->sp1 - m->sp, -7 * dt, 5 * dt);
        float dy = wrap_pi(m->want - o->yaw), tr = m->sp > 3 ? 3.0f : m->st == MD_WATCH ? 0.9f : 1.6f, turn = clampf(dy, -tr * dt, tr * dt);
        if (m->sp1 > 0 || m->st == MD_WATCH) o->yaw = wrap_pi(o->yaw + turn); else turn = 0;
        if ((m->gt -= dt) <= 0) m->ge = GE_NONE;
        m->look += clampf((m->look1 - m->look) * 5, -2.6f, 2.6f) * dt;
        m->up += clampf((m->alert || (m->ge != GE_NONE && m->ge != GE_NUZZLE) ? 1.0f : 0) - m->up, -1.6f * dt, 2.4f * dt);
        m->tilt += ((m->ge == GE_TILT ? (o->id & 4 ? 0.32f : -0.32f) : 0) - m->tilt) * fminf(1, dt * 6);
        m->dip += ((m->ge == GE_NUZZLE ? 0.3f + 0.08f * sinf(m->gt * 7) : m->ge == GE_NOD ? 0.2f * sinf(m->gt * 9) : 0) - m->dip) * fminf(1, dt * 9);
        const HAnim *A = lib_hi_an[o->type] && lib_hi_nv[o->type] ? &lib_hi_an[o->type][o->var % lib_hi_nv[o->type]] : NULL;
        float go = m->sp * (fabsf(dy) > 1.2f ? 0.35f : 1);   // slow while it comes round
        if (go > 0.02f) {
            float sx = sinf(o->yaw), sz = cosf(o->yaw), ahead = 0.5f + go * 0.3f + PT[o->type].crad * o->sc * 0.5f;
            if ((m->stop || (tick + s) % 3 == 0 ? (m->stop = !mind_free(o, o->x + sx * ahead, o->z + sz * ahead)) : false)) {   // something in the way: round it, or stop and look
                static const float TRY[6] = {0.7f, -0.7f, 1.4f, -1.4f, 2.2f, -2.2f};
                bool ok = false;
                for (int k = 0; k < 6 && !ok; k++) { float a = o->yaw + TRY[k] * (o->id & 2 ? 1 : -1); if (mind_free(o, o->x + sinf(a) * ahead, o->z + cosf(a) * ahead)) { m->want = a; ok = true; } }
                go = 0; m->sp *= expf(-6 * dt);
                if (++m->blocked > 40 || !ok) { m->sp1 = 0; m->want = o->yaw; if (m->blocked > 40) { mind_go(m, MD_WATCH, frange(1, 3), 0); m->cool = fmaxf(m->cool, 6); } }
                else o->yaw = wrap_pi(o->yaw + clampf(wrap_pi(m->want - o->yaw), -2.4f * dt, 2.4f * dt));
            } else {
                if (m->blocked && frand() < 0.1f) m->blocked--;
                o->x += sx * go * dt; o->z += sz * go * dt; o->y = ground_h(o->x, o->z);
            }
        }
        // the legs: a walk, then the kind's own run once it is too fast to walk
        float mv = go + fabsf(turn) / fmaxf(dt, 1e-3f) * 0.35f * o->sc, leg = A && A->ok ? A->leg[0].p.y * o->sc : 0.4f, thr = 2.5f * sqrtf(fmaxf(leg, 0.1f) / 0.8f);
        bool run = mv > thr * (m->st == MD_IDLE ? 1 : 1.0f) || (m->runs & 2 && mv > thr * 0.8f);
        if (run != !!(m->runs & 2)) { m->runs ^= 2; m->amt = fminf(m->amt, 0.45f); }
        float sl = run ? anim_stride(o->type, o->var) : walk_stride(o->type, o->var);
        m->amt += clampf((mv > 0.06f ? 1.0f : 0) - m->amt, -3.5f * dt, 3.5f * dt);
        if (sl > 0) m->gait += fminf(mv / (sl * o->sc), 5) * dt;
        else if (go > 0.05f) o->y += fabsf(sinf(game_t * 9 + s)) * 0.08f * o->sc;   // the built looks have no moving legs and hop a little
        static int lg = -1; if (lg < 0) lg = getenv("GR_MINDLOG") != NULL;
        if (lg && fmodf(game_t, 1) < dt) { static const char *const PN[] = {"shy", "calm", "curious", "friendly", "playful"}, *const SN[] = {"idle", "stroll", "watch", "away", "come", "follow", "race", "zoom", "home", "visit", "greet", "chase", "kid"}; SDL_Log("mind %2d %s %-8s %-7s %5.1f m %4.1f m/s", o->type - P_COW, is_kid(o) ? "little" : m->kin >= 0 ? "paired" : "grown ", PN[m->per], SN[m->st], d, m->sp); }
    }
}
// Its little ones go with it when it runs off for good, the same way and just as fast.
static void family_flee(const Obj *o, v3 from) {
    int f = flee_find(o), p = -1;
    if (f < 0 || is_kid(o)) return;
    for (int i = 0; i < NMIND; i++) if (mind[i].o == o && mind[i].id == o->id) p = i;
    if (p < 0) return;
    for (int i = 0; i < NMIND; i++) {
        Mind *m = &mind[i];
        if (!m->o || m->o->id != m->id || !is_animal(m->o->type) || m->kin != p || m->kinid != o->id || !is_kid(m->o) || flee_find(m->o) >= 0) continue;
        Obj *k = m->o;
        m->o = NULL;
        animal_flee(k, from);
        int g = flee_find(k); f = flee_find(o);
        if (g >= 0 && f >= 0) { flee[g].dx = flee[f].dx; flee[g].dz = flee[f].dz; flee[g].top = flee[f].top; }
    }
}
