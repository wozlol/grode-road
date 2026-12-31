// A bird buddy: now and then a corvid takes a liking to you and comes along. It flies by the car, tumbles for fun, and sits on the hood when you
// stop. It only knows the land between two towns it likes, and turns back when you leave it. The same town always has the same friend.
// Sometimes a second one likes you too, and the two bicker, all noise and feathers, until one goes or they make up. No one is ever hurt.
static struct { int b; float t, end, still, hop, roll; v3 spot, from; float ht; bool on_car; char nm[12]; } bud[2] = {{.b = -1}, {.b = -1}};   // bud 0 the buddy, bud 1 the other one
static Site bud_a, bud_b;
static float bud_cool = 45, bud_spat, bud_rival = 40, bud_swap; static int bud_lead;
static const char *const BK_NAME[BK_N] = {"Raven", "Rook", "Jackdaw", "Magpie", "Jay", "Nutcracker"};
static float car_top(float x, float z) {   // how high the car is here, in its own space
    float y = 0;
    for (int i = 0; i < pcn; i++) {
        const MPart *q = &pcar[i];
        for (int k = 0; k < q->m->nv; k++) {
            float a = q->m->v[k * 3] * q->s[0], b = q->m->v[k * 3 + 1] * q->s[1], c = q->m->v[k * 3 + 2] * q->s[2];
            float vx = q->R[0] * a + q->R[1] * b + q->R[2] * c + q->o[0], vy = q->R[3] * a + q->R[4] * b + q->R[5] * c + q->o[1], vz = q->R[6] * a + q->R[7] * b + q->R[8] * c + q->o[2];
            if (fabsf(vx - x) < 0.45f && fabsf(vz - z) < 0.5f && vy > y) y = vy;
        }
    }
    return y > 0.3f ? y : cdim.hh;
}
static v3 bud_seat(int s) { return vadd(pc.p, mat_v(pc.W, bud[s].spot)); }
static void bud_spot(int s, bool roof) { float x = (s ? -0.4f : 0.4f) * cdim.hw, z = roof ? -0.1f * cdim.hl : 0.78f * cdim.hl; bud[s].spot = V3(x, car_top(x, z), z); }
static bool bud_land_ok(void) {   // still between its two towns
    float ax = bud_a.x, az = bud_a.z, bx = bud_b.x - ax, bz = bud_b.z - az, t = clampf(((pc.p.x - ax) * bx + (pc.p.z - az) * bz) / fmaxf(1, bx * bx + bz * bz), 0, 1);
    return hypotf(pc.p.x - ax - bx * t, pc.p.z - az - bz * t) < 700;
}
static void bud_bye(int s, bool say_so) {
    if (bud[s].b < 0) return;
    Bird *b = &bird[bud[s].b];
    if (b->on && b->st == BS_BUDDY) {
        const Site *h = hypotf(b->p.x - bud_a.x, b->p.z - bud_a.z) < hypotf(b->p.x - bud_b.x, b->p.z - bud_b.z) ? &bud_a : &bud_b;
        float a = atan2f(h->x - b->p.x, h->z - b->p.z);
        bird_land_goal(b, b->p.x + sinf(a) * 130, b->p.z + cosf(a) * 130);
        b->st = BS_FLY; b->t = 0; b->v = vadd(vmul(b->v, 0.5f), V3(0, 4, 0)); b->roll = 0.9f;
        if (say_so) { char m[40]; snprintf(m, sizeof m, "%s Went Home", bud[s].nm); pop(m); msg2_t = 3; }
    }
    bud[s].b = -1;
    if (s == 0) { bud_cool = frange(120, 300); if (bud[1].b >= 0) { bud[0] = bud[1]; bud[1].b = -1; bud_cool = 0; bud[0].end = frange(40, 120); bud[0].t = 0; } }   // the other one stays on a while
    bud_spat = 0;
}
static void bud_join(int s, int i) {
    Bird *b = &bird[i];
    float keep = car_top(0, 0); (void)keep;
    memset(&bud[s], 0, sizeof bud[s]);
    bud[s].b = i; bud[s].end = s ? frange(50, 120) : frange(150, 420); bud[s].hop = frange(2, 5); bud[s].roll = frange(5, 12);
    snprintf(bud[s].nm, sizeof bud[s].nm, "%s", ANAME[hash3(bud_a.key, (uint32_t)s, wseed + 0xB1Du) % NANAME]);
    b->st = BS_BUDDY; b->air = 1; b->ride = NULL; b->t = 0; b->v = V3(0, 4, 0); b->peck = 0;
    bud_spot(s, false);
}
static int bud_pick(float rmin, float rmax) {   // a bird sitting or walking near
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < NBIRD; i++) {
        const Bird *b = &bird[i];
        if (!b->on || (b->st != BS_GROUND && b->st != BS_PERCH)) continue;
        float d = vlen(vsub(b->p, pc.p));
        if (d > rmin && d < rmax && d < bd) { bd = d; best = i; }
    }
    return best;
}
static void buddy_update(float dt) {
    static int force = -1; if (force < 0) force = getenv("GR_BUDDY") ? atoi(getenv("GR_BUDDY")) : 0;   // test: 1 a buddy at once, 2 the other one too
    float cs = vlen(pc.vel);
    bool away = pc.dead || ufo_holds();
    if (force && bud[0].b < 0 && bud_cool > 1) bud_cool = 1;
    if (bud[0].b < 0) {
        bud_cool -= dt;
        if (bud_cool > 0 || away || cs > 14) return;
        bud_cool = 2;
        if (frand() > (force ? 1 : 0.14f)) return;
        int i = bud_pick(6, 70);
        if (i < 0 || !store_nearest(pc.p.x, pc.p.z, &bud_a)) return;
        static Site ss[24];
        int n = store_near(bud_a.x, bud_a.z, 5000, ss, 24); float bd = 1e9f; bool two = false;
        for (int k = 0; k < n; k++) { float d = hypotf(ss[k].x - bud_a.x, ss[k].z - bud_a.z); if (d > 200 && d < bd) { bd = d; bud_b = ss[k]; two = true; } }
        if (!two || !bud_land_ok()) return;
        bud_join(0, i);
        bud_rival = force == 2 ? 4 : frange(25, 90);
        char m[40]; snprintf(m, sizeof m, "%s the %s Likes You", bud[0].nm, BK_NAME[bird[i].sp]); pop(m); msg2_t = 3.5f;
    }
    if (bud[1].b < 0 && (bud_rival -= dt) <= 0) {   // jealous
        bud_rival = frange(30, 90);
        int i = bud_pick(4, 80);
        if (i >= 0 && !away && (force == 2 || frand() < 0.5f)) {
            bud_join(1, i); bud_spat = frange(12, 26); bud_swap = 0;
            char m[40]; snprintf(m, sizeof m, "%s Is Jealous", bud[1].nm); pop(m); msg2_t = 3;
        }
    }
    if (bud_spat > 0) {
        bud_spat -= dt;
        if ((bud_swap -= dt) <= 0) { bud_swap = frange(0.7f, 1.8f); bud_lead ^= 1; }   // whose turn it is to scold
        if (bud_spat <= 0) { bud_spat = 0; if (frand() < 0.55f) bud_bye(1, true); else { pop("They Made Up"); msg2_t = 3; } }
    }
    float fx = sinf(pc.yaw), fz = cosf(pc.yaw);
    for (int s = 1; s >= 0; s--) {
        if (bud[s].b < 0) continue;
        Bird *b = &bird[bud[s].b], *o = bud[1 - s].b >= 0 ? &bird[bud[1 - s].b] : NULL;
        if (!b->on || b->st != BS_BUDDY) { bud[s].b = -1; if (s == 0) bud_cool = frange(60, 200); continue; }
        bud[s].t += dt;
        if (away || bud[s].t > bud[s].end || !bud_land_ok() || vlen(vsub(b->p, pc.p)) > 170) { bud_bye(s, s == 0 || !bud_spat); continue; }
        bud[s].still = cs < 1.2f && !fly.on ? bud[s].still + dt : 0;
        bool spat = bud_spat > 0 && o;
        float side = s ? -1 : 1, w = b->t;
        if (bud[s].on_car) {
            bud[s].hop -= dt;
            if (bud[s].ht > 0) {   // a little hop to the next spot
                bud[s].ht = fmaxf(0, bud[s].ht - dt * 3.2f);
                float k = 1 - bud[s].ht; v3 q = bud_seat(s);
                b->p = vadd(vadd(bud[s].from, vmul(vsub(q, bud[s].from), k)), V3(0, sinf(k * PI_F) * 0.35f, 0));
            } else b->p = bud_seat(s);
            b->v = pc.vel; b->air = spat && bud_lead == s && fmodf(w, 0.9f) < 0.3f;   // wings out to look big
            b->peck = fmaxf(0, b->peck - dt);
            b->pitch = b->peck > 0 ? -0.6f * sinf(b->peck * 12.6f) : 0;
            float face = spat ? atan2f(o->p.x - b->p.x, o->p.z - b->p.z) : b->want;
            b->yaw += clampf(wrap_pi(face - b->yaw) * 8, -9, 9) * dt;
            if (bud[s].hop <= 0) {
                bud[s].hop = spat ? frange(0.4f, 1.1f) : frange(0.9f, 3.2f);
                float r = frand();
                if (spat) {   // one lunges, the other hops back, always a wing's length apart
                    bud[s].from = b->p; bud[s].ht = 1;
                    float x = (bud_lead == s ? 0.26f : 0.62f) * cdim.hw * side;
                    bud[s].spot.x = x; bud[s].spot.z = 0.78f * cdim.hl + frange(-0.25f, 0.2f); if (bud_lead == s) b->peck = 0.25f;
                } else if (r < 0.35f) b->want = pc.yaw + PI_F + frange(-1.0f, 1.0f);   // looks in at you
                else if (r < 0.6f) b->want = b->yaw + frange(-1.6f, 1.6f);
                else if (r < 0.8f) b->peck = 0.5f;
                else { bud[s].from = b->p; bud[s].ht = 1; bud_spot(s, bud[s].spot.z > 0.3f * cdim.hl && frand() < 0.5f); bud[s].spot.x += frange(-0.15f, 0.15f); }
            }
            if (cs > 6 || fly.on || (cs > 3 && frand() < dt * 0.6f)) { bud[s].on_car = false; b->air = 1; b->v = vadd(pc.vel, V3(fz * side * 3, 4.5f, -fx * side * 3)); }   // it rides along at a crawl, then takes off
            continue;
        }
        b->air = 1;
        v3 tgt;
        bool down = bud[s].still > 1.0f + s;
        if (down) tgt = vadd(bud_seat(s), V3(0, 0.02f, 0));
        else {
            float ahead = 5.5f + 3.5f * sinf(w * 0.31f), out = side * (3.4f + 1.4f * sinf(w * 0.53f)) * (o ? 1 : sinf(w * 0.17f) > -0.3f ? 1 : -1), up = 3.0f + 1.1f * sinf(w * 0.83f) + (view ? 0 : 0.6f);
            tgt = vadd(pc.p, V3(fx * ahead + fz * out, up, fz * ahead - fx * out));
            if (spat) {   // round and round each other, the scolder just behind
                float a = game_t * 3.4f + s * PI_F, r = bud_lead == s ? 1.1f : 1.9f; v3 mid = vadd(pc.p, V3(fx * 7, 4 + 0.8f * sinf(game_t * 2.1f + s * 2), fz * 7));
                tgt = vadd(mid, V3(cosf(a) * r * 1.4f, sinf(a * 1.7f) * 0.9f, sinf(a) * r * 1.4f));
            }
            if ((bud[s].roll -= dt) <= 0) { bud[s].roll = frange(6, 16); b->roll = 0.9f; }   // a tumble, just because
        }
        float g = ground_h(tgt.x, tgt.z) + 1.0f; if (!down && tgt.y < g) tgt.y = g;
        v3 to = vsub(tgt, b->p); float d = vlen(to), top = 38;
        v3 want = vadd(pc.vel, vmul(to, down ? fminf(3.0f, 7 / (d + 0.1f)) : fminf(1.7f, 13 / (d + 0.1f))));
        float l = vlen(want); if (l > top) want = vmul(want, top / l);
        b->v = vadd(b->v, vmul(vsub(want, b->v), fminf(1, dt * (spat ? 6 : 4))));
        b->p = vadd(b->p, vmul(b->v, dt));
        if (down && d < 0.35f) { bud[s].on_car = true; b->air = 0; bud[s].hop = frange(0.6f, 2); bud[s].ht = 0; b->want = pc.yaw + PI_F; b->bank = 0; }
        static int lg = -1; if (lg < 0) lg = getenv("GR_BUDLOG") != NULL;
        if (lg && fmodf(game_t, 1) < dt) SDL_Log("bud %d %s air %d d %.1f spat %.1f", s, bud[s].nm, b->air, vlen(vsub(b->p, pc.p)), bud_spat);
    }
}
