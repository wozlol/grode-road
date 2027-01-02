// The game: the player's car, traffic with trailers, rockets, blasts, flying and crumbling pieces, sparks and smoke,
// treasure maps and chests. Included by groderoad.c.

#define GRAV 15.0f

// ---------- ground heights kept in two grids, 8 m and 24 m, so the land is worked out once per point
typedef struct { int32_t ix, iz; float h; rgb_t col; uint8_t ok; } TCell;
#ifdef SDLGL
#define TC_N 128   // ground squares kept, enough for the farthest Draw Distance
#else
#define TC_N 64
#endif
static TCell *tcache[2];
static const float TC_SZ[2] = {8.0f, 24.0f};
static TCell *tcell(int lod, int ix, int iz) {
    TCell *c = &tcache[lod][(iz & (TC_N - 1)) * TC_N + (ix & (TC_N - 1))];
    if (!c->ok || c->ix != ix || c->iz != iz) {
        float s = TC_SZ[lod], x = ix * s, z = iz * s;
        BMix m;
        biome_mix(x, z, &m);
        c->h = ground_h_m(x, z, &m);
        c->col = ground_color(ix, iz, x + s * 0.5f, z + s * 0.5f, m.dom);
        c->ix = ix; c->iz = iz; c->ok = 1;
    }
    return c;
}
// The height of the drawn ground, on the same two triangles per square the picture uses.
static float mesh_h(float x, float z) {
    float fx = x / TC_SZ[0], fz = z / TC_SZ[0], x0 = floorf(fx), z0 = floorf(fz);
    int ix = (int)x0, iz = (int)z0;
    float u = fx - x0, w = fz - z0;
    float h00 = tcell(0, ix, iz)->h, h10 = tcell(0, ix + 1, iz)->h, h01 = tcell(0, ix, iz + 1)->h, h11 = tcell(0, ix + 1, iz + 1)->h;
    if (h00 < 0) h00 = 0;
    if (h10 < 0) h10 = 0;
    if (h01 < 0) h01 = 0;
    if (h11 < 0) h11 = 0;
    if (w >= u) return h00 + (h11 - h01) * u + (h01 - h00) * w;
    return h00 + (h10 - h00) * u + (h11 - h10) * w;
}
static float water_depth(float x, float z) {   // above zero where the land under the water surface is lower than it
    float h = ground_h(x, z);
    return h < 0 ? -h : 0;
}
// The top of any ramp at a point, or a very low number. A ramp counts only when the car is not far under its top.
// ramp_block is set when the point is on a ramp that is too tall to drive onto from there, like its back.
static bool ramp_block;
static float ramp_h(float x, float z, float yref) {
    int ccx = (int)floorf(x / CHUNK), ccz = (int)floorf(z / CHUNK);
    float best = -1e9f;
    for (int cz = ccz - 1; cz <= ccz + 1; cz++) for (int cx = ccx - 1; cx <= ccx + 1; cx++) {
        Chunk *c = chunk_get(cx, cz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            const Obj *o = &c->o[i];
            if (o->type != P_RAMP || !o->alive) continue;
            const RampDef *r = &RD[o->var % NRAMP];
            float dx = x - o->x, dz = z - o->z;
            if (fabsf(dx) > 14 || fabsf(dz) > 14) continue;
            float sy = sinf(o->yaw), cy = cosf(o->yaw), is = 1 / (o->sc > 0.1f ? o->sc : 1);
            float lz = (dx * sy + dz * cy) * is, lx = (dx * cy - dz * sy) * is;   // in the ramp's own size
            if (fabsf(lx) > r->w * 0.5f + 0.3f) continue;
            float h = ramp_prof(r, lz + ramp_len(r) * 0.5f);
            if (h < 0) continue;
            h = h * o->sc + o->y;
            if (yref > h - 1.0f) { if (h > best) best = h; }
            else ramp_block = true;
        }
    }
    return best;
}
// The flat roof of a building, as high as it really is drawn, or None (-1e9).
static float roof_top(const Obj *o, float *lx_ok_x, float *lx_ok_z) {
    const Model *md = &lib[o->type][o->var];
    if (o->type != P_BLDG || md->roof < 0) return -1e9f;
    float sx, sy;
    obj_stretch(o, &sx, &sy);
    if (lx_ok_x) { *lx_ok_x = md->rx * o->sc * sx * 0.95f; *lx_ok_z = md->rz * o->sc * sx * 0.95f; }
    return o->y + md->roof * o->sc * sy;
}
static bool above_roof(const Obj *o, float y) { float t = roof_top(o, NULL, NULL); return t > -1e8f && y > t - 0.6f; }   // a height up on its roof
// Roofs and parking garage decks and ramps under a point: the highest one no more than a step above yref.
static float struct_h(float x, float z, float yref) {
    int ccx = (int)floorf(x / CHUNK), ccz = (int)floorf(z / CHUNK);
    float best = -1e9f;
    for (int cz = ccz - 1; cz <= ccz + 1; cz++) for (int cx = ccx - 1; cx <= ccx + 1; cx++) {
        Chunk *c = chunk_get(cx, cz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            const Obj *o = &c->o[i];
            if (!o->alive || (o->type != P_BLDG && o->type != P_GARAGE)) continue;
            float dx = x - o->x, dz = z - o->z;
            if (fabsf(dx) > 40 || fabsf(dz) > 40) continue;
            float sy = sinf(o->yaw), cy = cosf(o->yaw);
            float lx = dx * cy - dz * sy, lz = dx * sy + dz * cy;
            if (o->type == P_BLDG) {
                const Model *md = &lib[o->type][o->var];
                float hx, hz, top = roof_top(o, &hx, &hz);
                if (top < -1e8f) continue;
                float sx, s2; obj_stretch(o, &sx, &s2);
                if (fabsf(lx - md->rox * o->sc * sx) > hx || fabsf(lz - md->roz * o->sc * sx) > hz) continue;
                if (yref > top - 1.0f && top > best) best = top;
                continue;
            }
            if (fabsf(lx) > GA_L * 0.5f || fabsf(lz) > GA_W * 0.5f) continue;   // a parking garage
            int n = garage_n[o->var & 7];
            bool lane = lz < -GA_W * 0.5f + GA_RW;
            for (int k = 1; k <= n; k++) {
                float h = o->y + (lane ? GA_H * (k - 1) + GA_H * (GA_L * 0.5f - lx) / GA_L : GA_H * k);
                if (yref > h - 0.9f && h > best) best = h;
            }
        }
    }
    return best;
}
// What a wheel stands on: the ground, a raised road when it is above the road's top, a ramp, a roof or a garage deck.
static float floor_at(float x, float z, float yref) {
    float g = mesh_h(x, z);
    float d = deck_h(x, z);
    if (d > g && yref > d - 1.6f) g = d;
    float r = ramp_h(x, z, yref);
    if (r > g) g = r;
    float s = struct_h(x, z, yref);
    if (s > g) g = s;
    float t = road_top(x, z, yref);
    return t > g ? t : g;
}

// ---------- game state
typedef enum { ST_TITLE, ST_PLAY, ST_MENU, ST_MAP, ST_HELP, ST_SHOP, ST_WORLD, ST_SKY, ST_CAR, ST_GFX, ST_CTRL, ST_FOUND, ST_STORE, ST_COLL, ST_RENAME, ST_WLIST, ST_NAV, ST_TOUCH, ST_RUMOR, ST_CARS } state_t;
static state_t state = ST_TITLE;
static bool driving;   // a drive has started since the program came up
static CarSpec spec = {0, 2, 0, 0, 0};
static int spec_pat, spec_patc;   // the garage car's pattern and its color, kept as gr_pat and gr_patc
static uint32_t pl_txid = 1;   // the texture id of the car being driven: 1 for the garage car, else one made from the bought car, so each car keeps its own textures
static uint8_t pl_pat;            // the pattern drawn on the player's car body now, 0 none
static rgb_t pl_patc, pl_c1, pl_c2;   // the pattern color, and the two body colors it goes on
static CarDims cdim_stock;        // the driven car's own numbers before the Shop changes them
static bool pl_emerg;             // the driven car has emergency lights
static MPart pcar[48];
static int pcn;
static CarDims cdim;

// ---------- the Shop: free tuning of how the car drives. Each row is a list of steps, Stock is what the car comes with.
enum { TU_TOP, TU_ACC, TU_CURVE, TU_GRIP, TU_BRAKE, TU_STEER, TU_SLIDE, TU_TOUGH, TU_AIR, TU_ROCKET, TU_TIRES, TU_N };   // TU_TIRES: 0 road tires, 1 off-road tires that keep full speed off the road
static const float TOP_MPH[9] = {90, 110, 130, 150, 170, 190, 210, 230, 250};
static const float ACC_V[10] = {5, 6.5f, 8, 9.5f, 11, 12.5f, 14, 16, 18, 21};
static const float GRIP_V[10] = {4, 5, 6, 7, 8, 9, 10, 11.5f, 13, 15};
static const float BRAKE_V[6] = {12, 16, 20, 25, 30, 36};
static const float STEER_V[5] = {0.6f, 0.8f, 1.0f, 1.2f, 1.45f};
static const float SLIDE_V[4] = {3.0f, 1.6f, 0.9f, 0.4f};    // side grip with the brake on
static const float TOUGH_V[5] = {1.6f, 1.0f, 0.6f, 0.3f, 0};  // how much of the damage counts
static const float AIR_V[3] = {0, 0.25f, 0.8f};             // steering in the air
static const float ROCKET_V[4] = {0.6f, 0.3f, 0.15f, 0.08f};  // seconds between rockets
static const int TU_COUNT[TU_N] = {9, 10, 5, 10, 6, 5, 4, 5, 3, 4, 2};
enum { CV_LOW, CV_EVEN, CV_TURBO, CV_ELECTRIC, CV_TRUCK };
static int tune[TU_N] = {2, 3, 1, 6, 3, 2, 1, 1, 1, 1, 0};
static int tune_preset;   // 0 Stock, then the presets, NPRESET means the rows were changed by hand
#define NPRESET 8
static const int PRESET[NPRESET][TU_N] = {
    {0},                                  // Stock, filled from the car
    {6, 7, 1, 8, 4, 3, 1, 1, 1, 1, 0},    // Supercar
    {4, 6, 0, 4, 2, 1, 2, 1, 1, 1, 0},    // Muscle Car
    {4, 5, 2, 7, 3, 3, 1, 1, 1, 1, 0},    // Tuner
    {3, 5, 1, 6, 3, 3, 2, 2, 2, 1, 1},    // Rally
    {3, 7, 3, 7, 3, 2, 1, 1, 1, 1, 0},    // Electric
    {8, 9, 1, 9, 5, 4, 1, 1, 1, 2, 0},    // Hypercar
    {1, 3, 4, 2, 1, 0, 1, 3, 2, 1, 1},    // Monster Truck
};
static int nearest(const float *v, int n, float x) { int b = 0; for (int i = 1; i < n; i++) if (fabsf(v[i] - x) < fabsf(v[b] - x)) b = i; return b; }
static void stock_tune(int *t) {
    const CarDims *d = &cdim_stock;
    t[TU_TOP] = nearest(TOP_MPH, 9, d->top * 2.237f); t[TU_ACC] = nearest(ACC_V, 10, d->accel); t[TU_CURVE] = CV_EVEN; t[TU_GRIP] = nearest(GRIP_V, 10, d->grip);
    t[TU_BRAKE] = 3; t[TU_STEER] = 2; t[TU_SLIDE] = 1; t[TU_TOUGH] = 1; t[TU_AIR] = 1; t[TU_ROCKET] = 1; t[TU_TIRES] = 0;
}
static void tune_apply(void) {   // the car's driving numbers from the Shop rows
    if (tune_preset == 0) stock_tune(tune);
    else if (tune_preset < NPRESET) memcpy(tune, PRESET[tune_preset], sizeof tune);
    cdim.top = TOP_MPH[tune[TU_TOP]] / 2.237f;
    cdim.accel = ACC_V[tune[TU_ACC]];
    cdim.grip = GRIP_V[tune[TU_GRIP]];
}
static float accel_curve(float u) {   // the pull at a share u of top speed, 1 is the car's acceleration figure
    if (u < 0) u = 0;
    if (u >= 1) return 0;
    switch (tune[TU_CURVE]) {
    case CV_LOW: return 1.3f * powf(1 - u, 1.4f);
    case CV_TURBO: return (0.6f + 0.75f * smooth01((u - 0.12f) / 0.3f)) * (1 - u * u);
    case CV_ELECTRIC: return u < 0.45f ? 1.4f : 1.4f * (1 - u) / 0.55f;
    case CV_TRUCK: return 0.85f * (1 - u);
    default: return 1 - u * u * u;
    }
}

static struct {
    v3 p, vel;
    float yaw, pitch, roll, vy, steer, hp, hurt_t, cd, water_t, spd;
    float sin_, yawrate, stop_t;   // eased steering input, turn rate, time held still on the brake
    bool rev;   // the brake has stopped the car and now backs it up
    bool air, dead, onroad, cruise;
    float cruise_v, cruise_i;   // the speed cruise holds in m/s, and the gas it has learned
    float dead_t;
    float W[9];
} pc;
static float shake, flash, game_t;
static int mayhem, best_mayhem, coins, unlocked, chests;
static char msg[48], msg2[48], msg3[48];   // msg3: a second line under msg2, in its own color
static uint16_t msg3_col;
static float msg_t, msg2_t;
static int cur_biome = -1, biome_wait;
static bool outlines = true;
static bool hand_on;   // the brake is on, for the HUD, not while backing up
static bool touch_on(void);
static int view, zoom = 1;   // view 0 first person, 1 third person. zoom is how far back the third person camera sits
static int hood = 1;      // first person: 0 the bumper, 1 the hood, 2 the driver's seat with the dash

static void say(const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_t = 2.4f; }
// Coverage: the world looks after you, like good insurance. A small gold line at the top right with the other short messages, never mid screen
static void cover(const char *s) { snprintf(msg2, sizeof msg2, "%s", s); msg2_t = 3.0f; msg3[0] = 0; }
// Costs: gas, repairs and getting a wrecked car back. Settings has a switch to turn them off for free play.
static int costs_v = -1;
static bool costs_on(void) { if (costs_v < 0) costs_v = settings_get("gr_costs", 1) ? 1 : 0; return costs_v; }
static void costs_set(bool on) { costs_v = on; settings_set("gr_costs", on); }
// Units in Settings: every speed, distance and height shown goes through these. The game itself counts in meters.
static int units_v = -1;
static bool metric(void) { if (units_v < 0) units_v = settings_get("gr_metric", 0) ? 1 : 0; return units_v; }
static void metric_set(bool on) { units_v = on; settings_set("gr_metric", on); }
static int u_speed(float mps) { return (int)(fabsf(mps) * (metric() ? 3.6f : 2.237f) + 0.5f); }
static int u_mph(float mph) { return (int)(mph * (metric() ? 1.609344f : 1) + 0.5f); }   // a speed kept in mph
static const char *u_sn(void) { return metric() ? "KM/H" : "MPH"; }
static float u_far(float km) { return metric() ? km : km * 0.621371f; }
static const char *u_fn(void) { return metric() ? "km" : "mi"; }
// Economy in Settings: how hard money is to make. Very Easy is free and loose. Each step up closes the gaps between towns, makes
// shows, sales and rumors move prices less, makes a store tire of one kind of thing sooner, and raises gas, repairs and towing.
typedef struct { const char *name; float pay, km, km_max, zone, spec, up, down; int gas; float fix; int tow, find0, find1, chest; } Eco;
static const Eco ECO[6] = {   // pay: share of the home price a store pays. km, km_max: more for each km a thing came, and the most of it. zone: from another kind of town. spec: size of shows, sales, trends
    {"Very Easy", 0.60f, 0.300f, 3.00f, 1.50f, 1.00f, 0.06f, 0.08f,  40, 2.0f,  200, 500, 250, 1000},   // up, down: each buy raises the price here, each sale lowers it
    {"Easy",      0.68f, 0.080f, 0.80f, 1.25f, 0.80f, 0.06f, 0.08f,  70, 2.5f,  250, 500, 150,  800},   // gas: a standard tank. fix: a point of damage. tow: getting a wreck back
    {"Normal",    0.76f, 0.045f, 0.45f, 1.14f, 0.65f, 0.07f, 0.09f, 120, 3.0f,  350, 400, 100,  600},   // find0, find1: the first prize, and how much more each one after pays. chest: a treasure
    {"Hard",      0.80f, 0.030f, 0.30f, 1.08f, 0.52f, 0.08f, 0.11f, 200, 4.0f,  500, 300,  50,  450},
    {"Very Hard", 0.82f, 0.022f, 0.22f, 1.05f, 0.44f, 0.09f, 0.13f, 320, 5.0f,  750, 250,  25,  300},
    {"Brutal",    0.84f, 0.016f, 0.16f, 1.03f, 0.38f, 0.10f, 0.15f, 500, 7.0f, 1000, 200,  10,  200},
};
static int eco_v = -1;
static int eco_lv(void) { if (eco_v < 0) { eco_v = settings_get("gr_eco", 2); if (eco_v < 0 || eco_v > 5) eco_v = 2; } return eco_v; }
static const Eco *eco(void) { return &ECO[eco_lv()]; }
static void eco_set(int v) { eco_v = v; settings_set("gr_eco", v); }
static int eco_pct(int p) { return (int)(p * eco()->spec + 0.5f); }   // a show, sale or rumor's percent at this Economy
// Prize Glow in Settings: 0 off, 1 a glow around each prize, 2 the glow and a beam of light above it, seen from far off.
static int prize_lv = -1;
static int prize_light(void) { if (prize_lv < 0) { prize_lv = settings_get("gr_pglow", 2); if (prize_lv < 0 || prize_lv > 2) prize_lv = 2; } return prize_lv; }
static void prize_light_set(int v) { prize_lv = v; settings_set("gr_pglow", v); }
// Gas: a standard tank goes 30 km on the road, and Gas Tank on Car Tuning fits a bigger one, free. Stores sell a fill-up. An empty
// tank stops the car, or sets it down when flying, and roadside gas costs double. Flying burns more for each km, faster jets most.
#define TANK_M 30000.0f
#define NTANK 4
static const int TANK_X[NTANK] = {1, 2, 4, 8};   // how many standard tanks it holds
static int tank_i = -1;
static int tank_ix(void) { if (tank_i < 0) { tank_i = settings_get("gr_tank", 0); if (tank_i < 0 || tank_i >= NTANK) tank_i = 0; } return tank_i; }
static float fuel = -1, fuel_saved;
static float fuel_lvl(void) { if (fuel < 0) { fuel = settings_get("gr_fuel", 1000) / 1000.0f; fuel_saved = fuel; } return fuel; }
static void fuel_put(float f) { fuel = fminf(1, fmaxf(0, f)); if (fabsf(fuel - fuel_saved) >= 0.01f || fuel <= 0 || fuel >= 1) { fuel_saved = fuel; settings_set("gr_fuel", (int32_t)(fuel * 1000 + 0.5f)); } }
// Getting a wrecked car back: a tow by Economy, $200 on Very Easy, plus a twentieth of the cash on hand, up to 7.5 tows. It is paid even when broke, so money can go below zero.
static int recover_cost(void) { int d = eco()->tow + (coins > 0 ? coins / 20 : 0); int most = eco()->tow * 15 / 2; return d > most ? most : d; }
// Money as shown: -$200 below zero, $200 above.
static const char *cash_s(int v) { static char b[4][16]; static int k; k = (k + 1) & 3; if (v < 0) snprintf(b[k], 16, "-$%d", -v); else snprintf(b[k], 16, "$%d", v); return b[k]; }
// Damage stays until it is paid for at a store while Costs are on. It is kept between drives.
static float hp_saved = -1;
static void hp_keep(void) { if (hp_saved < 0 || fabsf(pc.hp - hp_saved) >= 2 || pc.hp >= 100) { if (hp_saved != pc.hp) settings_set("gr_hp", (int32_t)lroundf(pc.hp)); hp_saved = pc.hp; } }
static void store_check(void);
static void seen_update(void);
static uint32_t veh_tex(uint32_t uid) { return hash2(uid, 0x7E57u) | 2u; }   // a traffic vehicle's texture seed, never 1, the garage car's
static Site near_st[4];   // the four nearest stores, nearest first, for the guide at the top
static int near_n;
static bool nav_on;   // the Navigator is taking the car to one store
static Site nav_st;
static void pop(const char *s) { snprintf(msg2, sizeof msg2, "%s", s); msg2_t = 1.2f; msg3[0] = 0; }
static void add_mayhem(int pts) { mayhem += pts; }   // kept for the saved spot only, never shown: money is the one score

// ---------- unlocks from treasure: paints 8 to 23, rims 2 to 5, the big wing, stripes 1 to 5
typedef struct { uint8_t cat, val; } Unlock;   // cat 0 paint, 1 rim, 2 wing, 3 stripe
static const Unlock UNL[] = {{0, 8}, {3, 1}, {1, 2}, {0, 9}, {3, 2}, {0, 10}, {2, 2}, {1, 3}, {0, 11}, {3, 3}, {0, 12}, {1, 4}, {0, 13}, {3, 4},
                             {0, 14}, {1, 5}, {0, 15}, {3, 5}, {0, 16}, {0, 17}, {0, 18}, {0, 19}, {0, 20}, {0, 21}, {0, 22}, {0, 23}};
#define NUNL ((int)(sizeof UNL / sizeof UNL[0]))
static bool is_unlocked(int cat, int val) {
    static const int BASE[4] = {8, 2, 2, 1};
    if (val < BASE[cat]) return true;
    for (int i = 0; i < unlocked && i < NUNL; i++) if (UNL[i].cat == cat && UNL[i].val == val) return true;
    return 0;
}

// ---------- pieces
typedef struct { const Mesh *m; float R[9]; float s[3]; v3 p, v, w; rgb_t col, col2; float life, max; uint8_t gen, rest, f, on, fast; } Debris;
#define MAXDEB 300
static Debris *deb;
static int deb_next;
static bool deb_fast;   // pieces put while this is set are rubble: they crumble at once and are gone in about three seconds
static Debris *deb_new(void) {
    for (int i = 0; i < MAXDEB; i++) { int k = (deb_next + i) % MAXDEB; if (!deb[k].on) { deb_next = (k + 1) % MAXDEB; return &deb[k]; } }
    Debris *d = &deb[deb_next];   // all in use, the next one in turn makes way
    deb_next = (deb_next + 1) % MAXDEB;
    return d;
}
static Debris *deb_put(const Mesh *m, const float *R, const float *s, v3 p, v3 v, rgb_t col, rgb_t col2, uint8_t f, int gen) {
    Debris *d = deb_new();
    memset(d, 0, sizeof *d);
    d->m = m; memcpy(d->R, R, 36); d->s[0] = s[0]; d->s[1] = s[1]; d->s[2] = s[2];
    d->p = p; d->v = v; d->w = vmul(rnd_dir(), frange(1.5f, 7.0f));
    d->col = col; d->col2 = col2; d->f = f & (PF_GLOW); d->gen = (uint8_t)gen; d->on = 1;
    float big = fmaxf(s[0], fmaxf(s[1], s[2]));
    d->max = frange(8, 12) + (big > 3 ? 4 : 0);
    if (deb_fast) { d->fast = 1; d->max = frange(1.8f, 2.4f); }
    return d;
}
// A part of a model becomes a free piece. Big boxes come apart into blocks first, so a building falls in chunks.
static void part_to_debris(const MPart *q, const float *W, v3 pos, float sc, v3 vel, v3 src, float kick, bool collapse) {
    float R[9];
    mat_mul(W, q->R, R);
    v3 c = vadd(pos, mat_v(W, V3(q->o[0] * sc, q->o[1] * sc, q->o[2] * sc)));
    float s[3] = {q->s[0] * sc, q->s[1] * sc, q->s[2] * sc};
    float big = fmaxf(s[0], fmaxf(s[1], s[2]));
    int n[3] = {1, 1, 1};
    if (q->m->box && big > 4.5f) {
        float cell = cbrtf(s[0] * s[1] * s[2] / 22.0f);
        if (cell < 3.5f) cell = 3.5f;
        for (int k = 0; k < 3; k++) { n[k] = (int)(s[k] / cell + 0.5f); n[k] = n[k] < 1 ? 1 : n[k] > 5 ? 5 : n[k]; }
    }
    float ps[3] = {s[0] / n[0], s[1] / n[1], s[2] / n[2]};
    for (int i = 0; i < n[0]; i++) for (int j = 0; j < n[1]; j++) for (int k = 0; k < n[2]; k++) {
        v3 lo = V3((i + 0.5f) * ps[0] - s[0] * 0.5f, (j + 0.5f) * ps[1] - s[1] * 0.5f, (k + 0.5f) * ps[2] - s[2] * 0.5f);
        v3 p = vadd(c, mat_v(R, lo));
        v3 dir = vnorm(vadd(vsub(p, src), V3(0, 0.5f, 0)));
        v3 v;
        deb_fast = collapse;
        if (collapse) v = vadd(vel, V3(frange(-2.5f, 2.5f) + dir.x * kick * 0.25f, frange(0, 2.5f), frange(-2.5f, 2.5f) + dir.z * kick * 0.25f));
        else v = vadd(vel, vadd(vmul(dir, kick * frange(0.5f, 1.1f)), V3(frange(-2, 2), frange(3, 9) * (kick > 1 ? 1 : 0.4f), frange(-2, 2))));
        deb_put(q->m, R, ps, p, v, part_col(q), part_col2(q), q->f, n[0] * n[1] * n[2] > 1 ? 1 : 0);
        deb_fast = false;
    }
}

// ---------- sparks, fire and smoke
enum { PK_FIRE, PK_SMOKE, PK_SPARK, PK_DUST, PK_SPLASH, PK_GLINT, PK_TRAIL, PK_MIST, PK_EMBER, PK_HAZE };   // HAZE: the soft glowing mist in a saucer beam   // MIST: the soft glow under a flying car, EMBER: a rocket's glowing wake
typedef struct { v3 p, v; float life, max, size, gy; uint8_t type, on; } Prt;
#define MAXPRT 900
static Prt *prt;
static int prt_next;
static void prt_add(int type, v3 p, v3 v, float size, float max) {
    Prt *q = &prt[prt_next];
    prt_next = (prt_next + 1) % MAXPRT;
    q->p = p; q->v = v; q->size = size; q->max = max; q->life = 0; q->type = (uint8_t)type; q->on = 1; q->gy = p.y - 30;
}
static void fireball(v3 p, float power) {
    int nf = (int)(26 * power), ns = (int)(12 * power), nk = (int)(14 * power);
    for (int i = 0; i < nf; i++) prt_add(PK_FIRE, vadd(p, vmul(rnd_dir(), frange(0, 1.5f * power))), vadd(vmul(rnd_dir(), frange(3, 11) * power), V3(0, 3, 0)), frange(0.5f, 1.3f) * (0.6f + 0.4f * power), frange(0.35f, 0.9f));
    for (int i = 0; i < ns; i++) prt_add(PK_SMOKE, vadd(p, vmul(rnd_dir(), frange(0, 2) * power)), V3(frange(-1.5f, 1.5f), frange(2, 5), frange(-1.5f, 1.5f)), frange(1.5f, 3) * power, frange(1.6f, 3.2f));
    for (int i = 0; i < nk; i++) prt_add(PK_SPARK, p, vadd(vmul(rnd_dir(), frange(8, 22)), V3(0, 6, 0)), 0.25f, frange(0.6f, 1.4f));
}
static void dust(v3 p, int n, float spread) {
    for (int i = 0; i < n; i++) prt_add(PK_DUST, vadd(p, V3(frange(-spread, spread), frange(0, 1), frange(-spread, spread))), V3(frange(-2, 2), frange(0.5f, 2.5f), frange(-2, 2)), frange(1, 2.4f), frange(0.8f, 1.8f));
}

// ---------- traffic
typedef struct {
    uint8_t on, kind, state, trailer;
    int8_t axis, dir;
    float turn_x, turn_z, turn_y;   // turning onto another road: how far from its lane there still, fading out
    int idx;
    float s, speed, want, hp, burn, fuse;
    v3 p, vel;
    float yaw, pitch, yawrate;
    Dims d;
    MPart parts[34];
    uint8_t np;
    Dims td;
    MPart tparts[22];
    uint8_t ntp;
    v3 tax;   // the trailer axle
    float tyaw, taxle;
    float bp, br, bz, vbp, vbr, vbz;   // the body on its springs: extra pitch, roll and bounce, and how fast each moves
    float pers, lat, pv, pyaw;   // its driver: 0 calm to 1 wobbly, where in the lane now, last speed and heading
    uint32_t uid;   // a number of its own, so a store can sell this very one
    uint8_t var;    // its look: the same kind and var build the same vehicle in a store
    uint8_t look;   // 0 the built look, k free model look k-1
    uint8_t who, act, brk, sig_i, sig, siren;   // siren: an emergency vehicle on a call, its lights flashing   // sig_i: the first of its four amber corner lamps, sig: which are lit, 1 left, 2 right, 3 both   // who drives: DR_ below. act: what it is doing now. brk: brake lights on
    float hit_t;   // when the player's car last hurt it, so a long scrape counts as one knock
    float act_t, cur, vy, still_t, lat_want, wait;   // time in this act, speed now, up and down speed when knocked loose, time sitting still, where in the lane it steers to
} Veh;
enum { DR_CALM, DR_HURRY, DR_TIMID, DR_DREAMY, DR_SHOW, DR_TRUCK };   // who drives: calm, in a hurry, timid, distracted, a show off, a trucker
enum { AC_CRUISE, AC_PASS, AC_PULL, AC_DODGE, AC_STARTLE, AC_BACK };  // cruising, passing a slow one, pulled over, dodging you, startled, getting back on the road
static const float DR_SPD[6] = {1.0f, 1.2f, 0.82f, 0.95f, 1.25f, 1.0f}, DR_GAP[6] = {22, 12, 32, 20, 10, 26}, DR_ACC[6] = {2.2f, 3.4f, 1.5f, 2.0f, 4.0f, 1.0f};
#define MAXVEH 14
static Veh *veh;
static float spawn_t;

static void veh_W(const Veh *v, float *W) { rot_ypr(v->yaw, v->pitch + v->bp, v->br, W); }
static inline bool veh_heavy(const Veh *v) { return (v->kind >= V_VAN && v->kind <= V_BUS) || v->kind == V_ICE || v->kind == V_TOW; }
// The springs: each part of the body swings toward where the road and the driving push it, heavy ones slower and further.
static void veh_springs(Veh *v, float tp, float tr, float dt) {
    bool hv = veh_heavy(v);
    float w = hv ? 4.2f : 6.5f, z = hv ? 0.32f : 0.42f;
    v->vbp += (w * w * (tp - v->bp) - 2 * z * w * v->vbp) * dt; v->bp += v->vbp * dt;
    v->vbr += (w * w * 0.8f * (tr - v->br) - 2 * z * w * v->vbr) * dt; v->br += v->vbr * dt;
    v->vbz += (w * w * (0 - v->bz) - 2 * z * w * v->vbz) * dt; v->bz += v->vbz * dt;
    v->bp = clampf(v->bp, -0.16f, 0.16f); v->br = clampf(v->br, hv ? -0.3f : -0.2f, hv ? 0.3f : 0.2f); v->bz = clampf(v->bz, -0.25f, 0.35f);
}
static v3 veh_hitch(const Veh *v) { v3 f = V3(sinf(v->yaw), 0, cosf(v->yaw)); return vadd(v->p, vmul(f, -v->d.hl)); }
static void trailer_follow(Veh *v) {
    v3 h = veh_hitch(v);
    v3 d = vsub(h, v->tax);
    d.y = 0;
    float l = vlen(d);
    if (l < 0.01f) return;
    d = vmul(d, 1 / l);
    v->tax = vsub(h, vmul(d, v->taxle));
    v->tax.y = h.y;
    v->tyaw = atan2f(d.x, d.z);
}

typedef struct { v3 p; float power, t; } Pending;
#define MAXPEND 24
static Pending pend[MAXPEND];
static void boom_later(v3 p, float power, float t) {
    for (int i = 0; i < MAXPEND; i++) if (pend[i].power <= 0) { pend[i].p = p; pend[i].power = power; pend[i].t = t; return; }
}

static void veh_explode(Veh *v, v3 src) {
    if (!v->on) return;
    float W[9];
    veh_W(v, W);
    for (int i = 0; i < v->np; i++) part_to_debris(&v->parts[i], W, v->p, 1, vmul(v->vel, 0.6f), src, 11, false);
    if (v->trailer) {
        float TW[9];
        rot_ypr(v->tyaw, 0, 0, TW);
        v3 h = veh_hitch(v);
        for (int i = 0; i < v->ntp; i++) part_to_debris(&v->tparts[i], TW, h, 1, vmul(v->vel, 0.5f), src, 8, false);
    }
    fireball(vadd(v->p, V3(0, 1, 0)), v->kind >= V_BOXTRUCK && v->kind <= V_BUS ? 2.0f : 1.4f);
    boom_later(vadd(v->p, V3(0, 1, 0)), 1.2f, 0.05f);
    add_mayhem(v->kind >= V_BOXTRUCK && v->kind <= V_BUS ? 400 : 250 + (v->trailer ? 150 : 0));
    flash = 0.5f;
    v->on = 0;
}
static void veh_brakes(Veh *v, bool on) {   // the tail lamps brighten when it slows
    if (v->brk == on) return;
    v->brk = on;
    for (int i = 0; i < v->np; i++) {
        MPart *q = &v->parts[i];
        if (!(q->f & PF_GLOW)) continue;
        if (on && q->col == C3(210, 30, 30)) q->col = C3(255, 70, 60);
        else if (!on && q->col == C3(255, 70, 60)) q->col = C3(210, 30, 30);
    }
}
static void veh_signal(Veh *v, int side, int i) {   // side: 0 off, -1 left, 1 right, 2 hazards. Blinks about once a second
    bool on = fmodf(game_t + i * 0.37f, 0.72f) < 0.36f;
    int lit = !on || side == 0 ? 0 : side == -1 ? 1 : side == 1 ? 2 : 3;
    if (lit == v->sig || !v->sig_i) return;
    v->sig = (uint8_t)lit;
    for (int k = 0; k < 4; k++) {   // front left, front right, back left, back right
        MPart *q = &v->parts[v->sig_i + k];
        bool l = (k & 1) ? (lit & 2) : (lit & 1);
        q->col = l ? C3(255, 170, 30) : C3(130, 80, 24);
        if (l) q->f |= PF_GLOW; else q->f &= (uint8_t)~PF_GLOW;
    }
}
// emergency lights: red, blue, white and amber lamps take turns, two flashes each, then the other side
static void beacons(MPart *p, int n, float t, bool on) {
    float ph = fmodf(t, 0.9f);
    bool a = ph < 0.09f || (ph > 0.18f && ph < 0.27f), b = (ph > 0.45f && ph < 0.54f) || (ph > 0.63f && ph < 0.72f);
    for (int i = 0; i < n; i++) {
        rgb_t c = p[i].col;
        if (c == BEAC_R || c == BEAC_RD) p[i].col = on && a ? BEAC_R : BEAC_RD;
        else if (c == BEAC_B || c == BEAC_BD) p[i].col = on && b ? BEAC_B : BEAC_BD;
        else if (c == BEAC_W || c == BEAC_WD) p[i].col = on && b ? BEAC_W : BEAC_WD;
        else if (c == BEAC_A || c == BEAC_AD) p[i].col = on && (a || b) ? BEAC_A : BEAC_AD;
    }
}
static void veh_loose(Veh *v, v3 push) {
    v->state = 1; v->still_t = 0;
    veh_brakes(v, true);
    v->vy = fmaxf(v->vy, fminf(6, push.y + vlen(push) * (veh_heavy(v) ? 0.06f : 0.14f)));   // a hard hit hops it off its wheels
    if (veh_heavy(v)) push = vmul(push, 0.55f);   // heavy ones take a hit with more weight
    v3 f = V3(sinf(v->yaw), 0, cosf(v->yaw)), r = V3(f.z, 0, -f.x);
    v->vbr += vdot(push, r) * 0.12f; v->vbp -= vdot(push, f) * 0.06f; v->vbz += fminf(2, vlen(push) * 0.08f);   // it rocks, dips and bounces
    v->vel = vadd(v->vel, push);
    v->yawrate += frange(-1.5f, 1.5f) * (vlen(push) * 0.12f + 0.3f);
}

// ---------- the player's car
static bool pc_lights_on(void);
static bool owned_car_build(void);
static void build_player(void) {
    pl_emerg = false;
    if (!owned_car_build()) {
        mset(pcar, 48);
        build_sports(&spec);
        pcn = cmn;
        cdim = CDIM[spec.model % 4];
        pl_c1 = pl_c2 = PAINT[spec.paint % 24];
        pl_pat = (uint8_t)spec_pat; pl_patc = PAINT[spec_patc % 24];
        pl_txid = 1;
    }
    cdim_stock = cdim;
    tune_apply();
}

static void player_W(float *W) { rot_ypr(pc.yaw, pc.pitch, pc.roll, W); }
static void player_explode(void) {
    if (pc.dead) return;
    float W[9];
    player_W(W);
    for (int i = 0; i < pcn; i++) if (!(pcar[i].f & PF_DECAL) || i < 3) part_to_debris(&pcar[i], W, pc.p, 1, vmul(pc.vel, 0.7f), vsub(pc.p, V3(0, 1, 0)), 10, false);
    fireball(vadd(pc.p, V3(0, 1, 0)), 1.8f);
    pc.dead = true; pc.dead_t = 0;
    flash = 1.0f; shake = 1.0f;
    int dd = costs_on() ? recover_cost() : 0;
    if (dd > 0) { coins -= dd; settings_set("gr_coins", coins); char b[48]; snprintf(b, sizeof b, "Car Recovered, %s Tow and Repair", cash_s(dd)); cover(b); }
    else cover("Insurance Policy Claim Filed");
    if (mayhem > best_mayhem) { best_mayhem = mayhem; settings_set("gr_best", best_mayhem); }
}
static void hurt(float d) {
    if (pc.dead || d <= 0) return;
#ifdef HOST
    printf("  hurt %.1f at %.0f %.0f speed %.1f\n", d, pc.p.x, pc.p.z, pc.spd);
#endif
    d *= TOUGH_V[tune[TU_TOUGH]];
    if (d <= 0) return;
    pc.hp -= d;
    pc.hurt_t = 0;
    if (pc.hp > 0) hp_keep();
    shake = fminf(1.2f, shake + d * 0.03f);
    if (pc.hp <= 0) { pc.hp = 0; player_explode(); return; }
    static float last_fb = -99;   // now and then after a hard knock, never every time
    if (d >= 12 && game_t - last_fb > 45 && frand() < 0.4f) { last_fb = game_t; cover("No-Fault Fender Bender"); }
}

// ---------- things in chunks
static void obj_world(const Obj *o, float *W, v3 *p) {
    float spin = o->type == P_SAUCER ? game_t * 0.7f : o->type == P_PRIZE ? game_t * 0.9f : 0;   // prizes turn
    rot_ypr(o->yaw + spin, 0, 0, W);
    *p = V3(o->x, o->y + (o->type == P_SAUCER ? sinf(game_t * 1.3f + (o->id & 15)) * 0.6f : o->type == P_PRIZE ? 0.3f + 0.25f * sinf(game_t * 2.5f + (o->id & 15)) : 0), o->z);
}
static void loot_take(Obj *o) {
    o->alive = 0;
    mark_dead(o->id);
    int pay = eco()->chest / 4;
    coins += pay;
    settings_set("gr_coins", coins);
    for (int i = 0; i < 24; i++) prt_add(PK_GLINT, V3(o->x, o->y + 1, o->z), vadd(vmul(rnd_dir(), frange(2, 6)), V3(0, 5, 0)), 0.3f, frange(0.6f, 1.4f));
    { char b[24]; snprintf(b, sizeof b, "Coins +%d", pay); say(b); }
}
static uint32_t found_mask[8];   // which prizes are on the Found list, one bit each for 256
static inline bool found_has(int k) { return found_mask[k >> 5] >> (k & 31) & 1; }
static int found_count(void) { int n = 0; for (int k = 0; k < NPRIZE; k++) n += found_has(k); return n; }
static void found_save(void) { settings_set("gr_found", (int32_t)found_mask[0]); for (int i = 1; i < 8; i++) { char b[12]; snprintf(b, sizeof b, "gr_found%d", i); settings_set(b, (int32_t)found_mask[i]); } }
static void prize_take(Obj *o) {
    o->alive = 0;
    prize_keep(o->id);   // gone for good in this world
    int np = settings_get("gr_przn", 0), pay = eco()->find0 + eco()->find1 * (np < 100000 ? np : 100000);   // each prize pays more than the one before, how much is by Economy
    settings_set("gr_przn", np + 1);
    coins += pay;
    settings_set("gr_coins", coins);
    int k = o->var % NPRIZE;
    bool first = !found_has(k);
    found_mask[k >> 5] |= 1u << (k & 31);
    found_save();
    for (int i = 0; i < 30; i++) prt_add(PK_GLINT, V3(o->x, o->y + 1, o->z), vadd(vmul(rnd_dir(), frange(2, 7)), V3(0, 6, 0)), 0.3f, frange(0.6f, 1.6f));
    char b[64];
    snprintf(b, sizeof b, first ? "Found %s, New, $%d" : "Found %s, $%d", prize_name(k), pay);
    if (first && found_count() == NPRIZE) snprintf(b, sizeof b, "All %d Prizes Found", NPRIZE);
    say(b);
}
// Animals that are hit run off: away from what hit them, faster and faster with little hops and dust, and keep going until they
// are far out of sight, then they are gone for good. Never hurt.
#define NFLEE 24
static struct { Obj *o; uint32_t id; float t, dx, dz, top, gait, t0; } flee[NFLEE];   // gait: strides run so far, it moves the legs
static int flee_find(const Obj *o) { for (int g = 0; g < NFLEE; g++) if (flee[g].o == o && flee[g].id == o->id) return g; return -1; }
static void flee_drop(int g) { if (flee[g].o) mark_dead_why(flee[g].id, 1); flee[g].o = NULL; }   // out of sight: not back in its old spot later
static void family_flee(const Obj *o, v3 from);
static void animal_flee(Obj *o, v3 from) {
    int g = flee_find(o);
    if (g < 0) {
        float best = -1;
        for (int k = 0; k < NFLEE; k++) { if (!flee[k].o) { g = k; break; } if (flee[k].t > best) { best = flee[k].t; g = k; } }   // all busy: the one running longest goes
        if (flee[g].o) { flee[g].o->alive = 0; flee_drop(g); }
        flee[g].o = o; flee[g].id = o->id; flee[g].t = 0; flee[g].t0 = 0; flee[g].gait = (o->id & 255) / 256.0f;
        flee[g].top = (9 + frand() * 5) * fminf(2.5f, 0.6f + o->sc * 0.4f);   // bigger ones run faster
        for (int i = 0; i < 10; i++) prt_add(PK_DUST, V3(o->x + frange(-1, 1), o->y + 0.5f, o->z + frange(-1, 1)), V3(frange(-2, 2), frange(1, 3), frange(-2, 2)), frange(1, 2), frange(0.8f, 1.5f));
    }
    float ex = o->x - from.x, ez = o->z - from.z, d = sqrtf(ex * ex + ez * ez);
    if (d < 0.01f) { ex = sinf(pc.yaw); ez = cosf(pc.yaw); d = 1; }
    float a = atan2f(ex / d, ez / d) + frange(-0.5f, 0.5f);   // away, a little to one side
    flee[g].dx = sinf(a); flee[g].dz = cosf(a);
    family_flee(o, from);
}
static bool in_path(const Obj *o, float *side, float *need, float *tt);
#define flee_path in_path
static void flee_update(float dt) {
    for (int g = 0; g < NFLEE; g++) {
        Obj *o = flee[g].o;
        if (!o) continue;
        if (!o->alive || o->id != flee[g].id) { flee_drop(g); continue; }   // its patch of land was put away
        flee[g].t += dt;
        float sp = fminf(flee[g].top, 3 + flee[g].t * 14);
        o->yaw += wrap_pi(atan2f(flee[g].dx, flee[g].dz) - o->yaw) * fminf(1, dt * 6);   // turns away, then runs
        { float side, need, tt; if (flee_path(o, &side, &need, &tt) && tt < 1.2f) { float cs = hypotf(pc.vel.x, pc.vel.z), px = pc.vel.z / cs * side, pz = -pc.vel.x / cs * side, js = clampf(need / fmaxf(tt * 0.6f, 0.05f), 2, 24) * dt; o->x += px * js; o->z += pz * js; float l = hypotf(flee[g].dx + px * dt * 6, flee[g].dz + pz * dt * 6) + 1e-4f; flee[g].dx = (flee[g].dx + px * dt * 6) / l; flee[g].dz = (flee[g].dz + pz * dt * 6) / l; } }   // never under the wheels
        o->x += flee[g].dx * sp * dt; o->z += flee[g].dz * sp * dt;
        float sl = anim_stride(o->type, o->var);
        if (sl > 0) flee[g].gait += fminf(sp / (sl * o->sc), 5.5f) * dt;   // the legs go exactly as fast as the ground passes, tiny ones only as fast as the eye can follow
        o->y = ground_h(o->x, o->z) + (sl > 0 && detail_level() > 0 ? 0 : fabsf(sinf(flee[g].t * 11)) * 0.25f * o->sc);   // the built looks have no moving legs and hop
        if (frand() < dt * 6) prt_add(PK_DUST, V3(o->x - flee[g].dx * o->sc * 1.1f + frange(-0.3f, 0.3f) * o->sc, o->y + 0.12f, o->z - flee[g].dz * o->sc * 1.1f + frange(-0.3f, 0.3f) * o->sc), V3(frange(-0.6f, 0.6f), frange(0.3f, 0.9f), frange(-0.6f, 0.6f)), o->sc * frange(0.18f, 0.36f), frange(0.6f, 1.0f));   // kicked up behind the back feet, never over the legs
        float cx = o->x - pc.p.x, cz = o->z - pc.p.z;
        if (getenv("GR_FLEELOG") && (int)(flee[g].t * 60) % 60 == 0) SDL_Log("flee %d: %.0f s, %.0f m from the car, %.1f m/s", g, flee[g].t, sqrtf(cx * cx + cz * cz), sp);
        if (cx * cx + cz * cz > 260.0f * 260.0f || flee[g].t > 90) { o->alive = 0; flee_drop(g); }   // far out of sight
    }
}
static void obj_destroy(Obj *o, v3 src, float kick) {
    if (!o->alive) return;
    if (o->type == P_LOOT) { loot_take(o); return; }
    if (o->type == P_PRIZE) { prize_take(o); return; }
    if (is_animal(o->type)) { animal_flee(o, src); return; }   // it runs off, never hurt
    o->alive = 0;
    mark_dead(o->id);
    const PType *t = &PT[o->type];
    const Model *md = &lib[o->type][o->var];
    float W[9];
    v3 p;
    obj_world(o, W, &p);
    bool collapse = t->cls == 2 && o->type != P_BOULDER && o->type != P_ROCK;
    paint_id = o->id;   // the pieces keep this thing's own colors
    for (int i = 0; i < md->n; i++) {
        if ((md->p[i].f & PF_DECAL) && collapse) continue;
        part_to_debris(&md->p[i], W, p, o->sc, V3(0, 0, 0), src, kick, collapse);
    }
    paint_id = 0;
    if (collapse) dust(vadd(p, V3(0, 1, 0)), 22, md->rad * o->sc * 0.6f);
    else for (int i = 0; i < 6; i++) prt_add(PK_SPARK, vadd(p, V3(0, 1, 0)), vadd(vmul(rnd_dir(), frange(4, 10)), V3(0, 4, 0)), 0.2f, frange(0.4f, 0.9f));
    if (t->boom) { boom_later(vadd(p, V3(0, md->hgt * o->sc * 0.4f, 0)), t->boom, frange(0.08f, 0.3f)); fireball(vadd(p, V3(0, 1, 0)), t->boom * 0.7f); }
    add_mayhem(t->pts);
}

// The blast: fire and smoke, then everything near gets hurt, pushed or blown apart. Things that burn go off a moment later.
static v3 scare_p;     // where something just blew up, birds near it take off
static float scare_t;
static void boom(v3 p, float power) {
    scare_p = p; scare_t = 0.5f;
    float R = 5 + 5 * power;
    fireball(p, power);
    float dpl = vlen(vsub(pc.p, p));
    if (dpl < 120) shake = fminf(1.4f, shake + power * 0.6f * (1 - dpl / 120));
    if (dpl < R && !pc.dead) hurt(14 * power * (1 - dpl / R));
    int c0x = (int)floorf((p.x - R - 40) / CHUNK), c1x = (int)floorf((p.x + R + 40) / CHUNK), c0z = (int)floorf((p.z - R - 40) / CHUNK), c1z = (int)floorf((p.z + R + 40) / CHUNK);
    for (int cz = c0z; cz <= c1z; cz++) for (int cx = c0x; cx <= c1x; cx++) {
        Chunk *c = chunk_get(cx, cz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            Obj *o = &c->o[i];
            if (!o->alive) continue;
            const Model *md = &lib[o->type][o->var];
            float rad = md->rad * o->sc;
            v3 op;
            float W[9];
            obj_world(o, W, &op);
            float cy = clampf(p.y, op.y, op.y + md->hgt * o->sc);
            float dx = p.x - op.x, dz = p.z - op.z, dh = sqrtf(dx * dx + dz * dz) - rad;
            if (dh < 0) dh = 0;
            float d = sqrtf(dh * dh + (p.y - cy) * (p.y - cy));
            if (d > R) continue;
            if (o->type == P_LOOT || o->type == P_BRIDGE) continue;
            o->hp -= 160 * power * (1 - d / R) + 10;
            o->flash = 0.15f;
            if (o->hp <= 0 || PT[o->type].cls == 0) obj_destroy(o, p, 6 + 7 * power);
        }
    }
    for (int i = 0; i < MAXVEH; i++) {
        Veh *v = &veh[i];
        if (!v->on) continue;
        float d = vlen(vsub(v->p, p));
        if (d > R + v->d.hl) continue;
        float k = 1 - clampf((d - v->d.hl * 0.5f) / R, 0, 1);
        v->hp -= 120 * power * k + 20;
        if (v->hp <= 0) { if (v->fuse <= 0) v->fuse = frange(0.05f, 0.25f); }   // it goes off a moment later
        else { veh_loose(v, vmul(vnorm(vsub(v->p, p)), 10 * k * power)); v->burn = 1; }
    }
    for (int i = 0; i < MAXDEB; i++) {
        Debris *d = &deb[i];
        if (!d->on) continue;
        v3 dd = vsub(d->p, p);
        float l = vlen(dd);
        if (l > R * 1.5f || l < 0.01f) continue;
        d->v = vadd(d->v, vadd(vmul(dd, (1 - l / (R * 1.5f)) * 14 * power / l), V3(0, 6 * power, 0)));
        d->w = vadd(d->w, vmul(rnd_dir(), 5));
        d->rest = 0;
    }
    if (!pc.dead && dpl < R * 1.4f) {
        v3 dd = vsub(pc.p, p);
        dd.y = 0;
        float l = vlen(dd);
        if (l > 0.1f) pc.vel = vadd(pc.vel, vmul(dd, 5 * power / l * (1 - dpl / (R * 1.4f))));
        if (power >= 1) { pc.vy = fminf(pc.vy + 4 * power * (1 - dpl / (R * 1.4f)), 7); pc.air = true; }
    }
}

// ---------- rockets
typedef struct { v3 p, v; float life; bool on; } Rocket;
#define MAXRKT 8
static Rocket rkt[MAXRKT];
static void fire_rocket(void) {
    if (pc.cd > 0 || pc.dead) return;
    for (int i = 0; i < MAXRKT; i++) if (!rkt[i].on) {
        float W[9];
        player_W(W);
        v3 f = V3(W[2], W[5], W[8]);
        static int side = 1;
        side = -side;
        rkt[i].p = vadd(pc.p, mat_v(W, V3(side * 0.6f, cdim.eye_y + 0.1f, cdim.hl * 0.5f)));
        rkt[i].v = vadd(vmul(vnorm(vadd(f, V3(0, 0.015f, 0))), 120), vmul(pc.vel, 1.0f));
        rkt[i].life = 3.0f; rkt[i].on = true;
        pc.cd = ROCKET_V[tune[TU_ROCKET]];
        return;
    }
}
static bool seg_circle(v3 a, v3 b, float cx, float cz, float r) {
    float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    float t = l2 > 1e-6f ? ((cx - a.x) * dx + (cz - a.z) * dz) / l2 : 0;
    t = clampf(t, 0, 1);
    float px = a.x + dx * t - cx, pz = a.z + dz * t - cz;
    return px * px + pz * pz <= r * r;
}
static void rockets_update(float dt) {
    for (int i = 0; i < MAXRKT; i++) {
        Rocket *r = &rkt[i];
        if (!r->on) continue;
        v3 a = r->p;
        r->v.y -= 1.5f * dt;
        r->p = vadd(r->p, vmul(r->v, dt));
        r->life -= dt;
        prt_add(PK_TRAIL, a, V3(frange(-0.5f, 0.5f), frange(0.3f, 1), frange(-0.5f, 0.5f)), 0.5f, 0.5f);
        prt_add(PK_EMBER, a, V3(frange(-0.8f, 0.8f), frange(-0.4f, 0.8f), frange(-0.8f, 0.8f)), 0.6f, frange(0.3f, 0.5f));   // a burning wake
        bool hit = r->life <= 0;
        v3 hp = r->p;
        if (!hit && r->p.y < floor_at(r->p.x, r->p.z, a.y)) hit = true;
        int cx0 = (int)floorf(fminf(a.x, r->p.x) / CHUNK) - 1, cx1 = (int)floorf(fmaxf(a.x, r->p.x) / CHUNK) + 1;
        int cz0 = (int)floorf(fminf(a.z, r->p.z) / CHUNK) - 1, cz1 = (int)floorf(fmaxf(a.z, r->p.z) / CHUNK) + 1;
        for (int cz = cz0; cz <= cz1 && !hit; cz++) for (int cx = cx0; cx <= cx1 && !hit; cx++) {
            Chunk *c = chunk_get(cx, cz);
            if (!c) continue;
            for (int k = 0; k < c->n && !hit; k++) {
                Obj *o = &c->o[k];
                if (!o->alive || o->type == P_BRIDGE) continue;
                const Model *md = &lib[o->type][o->var];
                float rad = (PT[o->type].crad > 0 && o->type != P_PINE && o->type != P_TREE ? PT[o->type].crad : md->rad * 0.8f) * o->sc;
                v3 op;
                float W[9];
                obj_world(o, W, &op);
                if (r->p.y < op.y - 1 || r->p.y > op.y + md->hgt * o->sc + 0.5f) continue;
                if (seg_circle(a, r->p, op.x, op.z, rad + 0.3f)) { hit = true; hp = r->p; }
            }
        }
        for (int k = 0; k < MAXVEH && !hit; k++) {
            Veh *v = &veh[k];
            if (!v->on) continue;
            if (r->p.y > v->p.y + v->d.hh + 0.5f) continue;
            v3 f = V3(sinf(v->yaw), 0, cosf(v->yaw));
            for (int s = -1; s <= 1 && !hit; s++) {
                v3 c = vadd(v->p, vmul(f, s * v->d.hl * 0.6f));
                if (seg_circle(a, r->p, c.x, c.z, v->d.hw + 0.8f)) hit = true;
            }
        }
        if (hit) { r->on = false; boom(hp, 1.0f); }
    }
}

// ---------- treasure maps
static struct { v3 p; bool on, ok; int moves; } chest;   // ok: checked clear of buildings once the land there is made
static bool soft_land;   // the next landing does no harm: after a saucer lets go, or when the gas runs out in the air
static bool fly_fall;    // flying was switched off: it drops, bounces, and is hurt by how hard it lands
static struct { bool on; float vf, vs, vy; } fly;   // flying: forward, sideways and up speeds
static void new_map(void) {
    for (int tries = 0; tries < 40; tries++) {
        float a = frange(0, 2 * PI_F), d = frange(250, 600);   // near enough that the drive there never gets dull
        float x = pc.p.x + sinf(a) * d, z = pc.p.z + cosf(a) * d;
        RoadHit rh;
        float rd = road_dist(x, z, &rh);
        if (rd > 70) {   // pull it toward the nearest road so it can be reached
            float tx, tz;
            v3 rp;
            road_point(rh.axis, rh.idx, !(rh.axis & 1) ? z : x, &rp, &tx, &tz);
            float off = frange(25, 60);
            x = rp.x + tz * off * rh.side; z = rp.z - tx * off * rh.side;
        } else if (rd < 22) continue;
        float h = ground_h(x, z);
        if (h < 0.6f) continue;
        chest.p = V3(x, h, z);
        chest.on = true; chest.ok = false; chest.moves = 0;
        return;
    }
    chest.p = V3(pc.p.x + 400, ground_h(pc.p.x + 400, pc.p.z), pc.p.z);
    chest.on = true; chest.ok = false; chest.moves = 0;
}
static void open_chest(void) {
    chests++;
    coins += eco()->chest;
    for (int i = 0; i < 50; i++) prt_add(PK_GLINT, vadd(chest.p, V3(0, 1, 0)), vadd(vmul(rnd_dir(), frange(3, 9)), V3(0, 7, 0)), 0.35f, frange(0.8f, 2.0f));
    if (unlocked < NUNL) {
        const Unlock *u = &UNL[unlocked++];
        char b[48];
        if (u->cat == 0) snprintf(b, sizeof b, "Treasure, New Paint %s", PAINT_NAME[u->val]);
        else if (u->cat == 1) snprintf(b, sizeof b, "Treasure, New Wheels %s", RIM_NAME[u->val]);
        else if (u->cat == 2) snprintf(b, sizeof b, "Treasure, New %s", WING_NAME[u->val]);
        else snprintf(b, sizeof b, "Treasure, New Stripe %s", STRIPE_NAME[u->val]);
        say(b);
        msg_t = 4;
    } else say("Treasure, Coins +1000");
    settings_set("gr_unl", unlocked);
    settings_set("gr_chests", chests);
    settings_set("gr_coins", coins);
    new_map();
}

// ---------- start, and back on the road
static void place_on_road(float x, float z, float yaw_pref) {
    fly.on = false;
    RoadHit rh;
    road_dist(x, z, &rh);
    float tx, tz;
    v3 p;
    road_point(rh.axis, rh.idx, !(rh.axis & 1) ? z : x, &p, &tx, &tz);
    float hy = atan2f(tx, tz);
    if (fabsf(wrap_pi(hy - yaw_pref)) > PI_F / 2) { hy = wrap_pi(hy + PI_F); tx = -tx; tz = -tz; }
    pc.p = V3(p.x + tz * 1.8f, 0, p.z - tx * 1.8f);
    pc.p.y = floor_at(pc.p.x, pc.p.z, p.y + 0.5f);
    pc.yaw = hy; pc.pitch = 0; pc.roll = 0;
    pc.vel = V3(0, 0, 0); pc.vy = 0; pc.spd = 0; pc.steer = 0; pc.air = false; pc.water_t = 0;
    pc.sin_ = 0; pc.yawrate = 0; pc.stop_t = 0; pc.cruise = false;
}
static void respawn(void) {
    if (pc.dead || pc.hp <= 0 || !costs_on()) pc.hp = 100;   // a recovered car comes back fixed. With Costs on, other damage stays
    pc.dead = false; pc.hurt_t = 0; hp_keep();
    build_player();
    place_on_road(pc.p.x, pc.p.z, pc.yaw);
}
// A saved spot from the last time, used by the next drive so it goes on where it left off
static bool have_spot;
static v3 spot_p;
static float spot_yaw;
static int32_t spot_mh;
static void spot_place(void) {
    pc.p = spot_p; pc.yaw = spot_yaw;
    respawn();   // on the nearest road first, which also clears speed
    if (ground_h(spot_p.x, spot_p.z) > 0.4f) {   // on land: right where it was, otherwise the road stays
        pc.p = V3(spot_p.x, 0, spot_p.z);
        pc.p.y = floor_at(pc.p.x, pc.p.z, mesh_h(pc.p.x, pc.p.z) + 0.5f);
        pc.yaw = spot_yaw;
    }
}
static void new_drive(void) {
    memset(deb, 0, sizeof(Debris) * MAXDEB);
    memset(prt, 0, sizeof(Prt) * MAXPRT);
    memset(veh, 0, sizeof(Veh) * MAXVEH);
    memset(rkt, 0, sizeof rkt);
    memset(pend, 0, sizeof pend);
    mayhem = 0;
    if (have_spot) {
        mayhem = spot_mh;
        chunks_update(spot_p.x, spot_p.z, 1000);
        spot_place();
        have_spot = false;
    } else {
        pc.p = V3(ns_x(0, 0), 0, 0);
        pc.yaw = 0;
        respawn();
    }
    chunks_update(pc.p.x, pc.p.z, 1000);
    new_map();
    cur_biome = -1;
}

// ---------- traffic
static void veh_spawn(void) {
    int n = 0;
    for (int i = 0; i < MAXVEH; i++) n += veh[i].on;
    BMix bm;
    biome_mix(pc.p.x, pc.p.z, &bm);
    int target = (int)((bm.dom == B_CITY ? 13 : 8) * WOV(WO_TRAFFIC) + 0.5f);
    if (target > MAXVEH) target = MAXVEH;
    if (n >= target) return;
    Veh *v = NULL;
    for (int i = 0; i < MAXVEH; i++) if (!veh[i].on) { v = &veh[i]; break; }
    if (!v) return;
    RoadHit rh;
    road_dist_main(pc.p.x, pc.p.z, &rh);   // traffic keeps to the main roads
    int axis = rh.axis, idx = rh.idx;
    if (frand() < 0.3f) {   // sometimes on the nearest road that crosses
        axis = rh.axis == 1 ? 0 : rh.axis == 0 ? 1 : frand() < 0.5f;
        idx = axis == 0 ? (int)floorf(pc.p.x / NS_SP + 0.5f) : (int)floorf(pc.p.z / EW_SP + 0.5f);
    }
    float s0 = !(axis & 1) ? pc.p.z : pc.p.x;
    float fwd = !(axis & 1) ? cosf(pc.yaw) : sinf(pc.yaw);
    float sgn = frand() < 0.65f ? (fwd >= 0 ? 1 : -1) : (fwd >= 0 ? -1 : 1);
    float s = s0 + sgn * frange(150, 320);
    if (axis >= 4 && (s < xr_lo(xr_city(idx), idx & 7) + 10 || s > xr_hi(xr_city(idx), idx & 7) - 10)) return;
    v3 p;
    float tx, tz;
    road_point(axis, idx, s, &p, &tx, &tz);
    float dpl = vlen(vsub(p, pc.p));
    if (dpl < 110 || dpl > 380) return;
    for (int i = 0; i < MAXVEH; i++) if (veh[i].on && vlen(vsub(veh[i].p, p)) < 30) return;
    memset(v, 0, sizeof *v);
    float r = frand();
    bool city = bm.dom == B_CITY;
    const float KW[V_KINDS] = {14, 8, 5, 14, 7, 7, 5, city ? 7.0f : 3.0f, 7, 10, 6, city ? 2.0f : 5.0f, city ? 5.0f : 2.0f, city ? 2.0f : 0.5f, city ? 2.0f : 0.6f, 2, 3, city ? 1.4f : 0.8f, city ? 0.8f : 0.5f, city ? 0.6f : 0.35f, 0.6f};   // how common each kind is, by the land
    float tw = 0; for (int k = 0; k < V_KINDS; k++) tw += KW[k];
    int kind = 0; r *= tw; while (kind < V_KINDS - 1 && r >= KW[kind]) r -= KW[kind++];
    if (getenv("GR_CARKIND")) kind = atoi(getenv("GR_CARKIND")) % V_KINDS;   // test: every vehicle this kind
    mset(v->parts, 34);
    {   // its look comes from its kind and var alone, so a store can show and sell this same vehicle
        static uint32_t next_uid = 1;
        v->uid = next_uid++;
        v->var = (uint8_t)(rnd32() & 255);
        uint32_t keep = rng;
        rng = hash3((uint32_t)kind, v->var, 7771u) | 1u;
        { uint32_t hl = hash3(v->uid, (uint32_t)kind, 0x100Cu); v->look = car_free_n[kind] && (hl % 5 < 2 || getenv("GR_CARLOOK")) ? (uint8_t)(1 + (hl >> 8) % car_free_n[kind]) : 0; }   // two in five of a kind with free looks
        veh_look = v->look;
        build_vehicle(kind, &v->d);
        veh_look = 0;
        rng = keep;
    }
    v->np = (uint8_t)cmn;
    v->kind = (uint8_t)kind;
    if (kind == V_PICKUP && frand() < 0.5f) {
        float q = frand();
        v->trailer = q < 0.5f ? T_BOAT : q < 0.85f ? T_CAMPER : T_UTIL;
    } else if ((kind == V_SEDAN || kind == V_WAGON || kind == V_VAN) && frand() < 0.12f) v->trailer = T_UTIL;
    else if (kind == V_RV && frand() < 0.3f) v->trailer = T_BOAT;
    if (cmn <= 30) {   // amber corner lamps for turn signals
        cmn = v->np;
        v->sig_i = (uint8_t)cmn;
        float ly = fminf(0.75f, v->d.hh * 0.5f), lx = v->d.hw - 0.08f, lz = v->d.hl + 0.01f;
        for (int k = 0; k < 4; k++) P(M_BOX, 0.18f, 0.1f, 0.05f, (k & 1) ? lx : -lx, ly, (k & 2) ? -lz : lz, C3(130, 80, 24));
        v->np = (uint8_t)cmn;
    }
    if (v->trailer) { mset(v->tparts, 22); v->taxle = build_trailer(v->trailer, &v->td); v->ntp = (uint8_t)cmn; }
    v->axis = (int8_t)axis; v->idx = idx; v->s = s;
    bool hwy = road_is_hwy(axis, idx);
    v->dir = (int8_t)(frand() < 0.5f ? 1 : -1);
    bool big = kind == V_BOXTRUCK || kind == V_RV || kind == V_BUS || v->trailer;
    if (V_EMERGENCY(kind)) v->siren = frand() < 0.6f;
    v->want = v->speed = V_EMERGENCY(kind) ? (v->siren ? (kind == V_FIRE ? frange(22, 26) : frange(27, 33)) : frange(18, 24)) : big || kind == V_ICE || kind == V_TOW ? frange(16, 22) : kind == V_SPORT ? frange(26, 34) : kind == V_MINI || kind == V_CLASSIC ? frange(17, 23) : frange(20, 27);
    if (hwy) v->want = v->speed = v->speed * 1.25f;   // highways run faster
    v->hp = big ? 160 : 100;
    v->on = 1;
    float lane = (road_is_hwy(axis, idx) ? 5.8f : 1.8f) * v->dir;   // a highway: the outer lane, passing in the inner one
    v->p = V3(p.x + tz * lane, p.y, p.z - tx * lane);
    v->yaw = atan2f(tx * v->dir, tz * v->dir);
    if (v->trailer) { v->tax = vsub(veh_hitch(v), V3(sinf(v->yaw) * v->taxle, 0, cosf(v->yaw) * v->taxle)); v->tyaw = v->yaw; }
}

// At the end of a beltway's side it goes on along the next one. At the end of a diagonal it turns onto the road there, either way.
static void veh_next_road(Veh *v) {
    const XCity *c = xr_city(v->idx); int w = v->idx & 7;
    bool hi = v->s > xr_hi(c, w) && v->dir > 0, lo = v->s < xr_lo(c, w) && v->dir < 0;
    if (!hi && !lo) return;
    if (w < 4) {
        if (w < 2) { v->s = c->cx + (w ? -1 : 1) * XJ * c->A; v->dir = w ? 1 : -1; v->axis = 5; w = hi ? 2 : 3; }
        else { v->s = c->cz + (w == 3 ? -1 : 1) * XJ * c->B; v->dir = w == 3 ? 1 : -1; v->axis = 4; w = hi ? 0 : 1; }
        v->idx = xr_idx(c->ix, c->iz, w);
        return;
    }
    v3 p; float tx, tz, x = hi ? c->x1 : c->x0;
    v->axis = c->ea[hi]; v->idx = c->ei[hi]; v->dir = frand() < 0.5f ? 1 : -1; v->s = v->axis ? x : hi ? c->z1 : c->z0;
    road_point(v->axis, v->idx, v->s, &p, &tx, &tz);
    float lane = ((road_is_hwy(v->axis, v->idx) ? 5.8f : 1.8f) + v->lat) * v->dir;
    v->turn_x = v->p.x - (p.x + tz * lane); v->turn_z = v->p.z - (p.z - tx * lane); v->turn_y = wrap_pi(v->yaw - atan2f(tx * v->dir, tz * v->dir));
}
static void veh_update(float dt) {
    tl_clock = game_t;
    if (pl_emerg) beacons(pcar, pcn, game_t, pc_lights_on());
    spawn_t -= dt;
    if (spawn_t <= 0) { spawn_t = 0.35f; veh_spawn(); }
    for (int i = 0; i < MAXVEH; i++) {
        Veh *v = &veh[i];
        if (!v->on) continue;
        float dpl = vlen(vsub(v->p, pc.p));
        if (dpl > 430) { v->on = 0; continue; }
        if (v->fuse > 0) { v->fuse -= dt; if (v->fuse <= 0) { veh_explode(v, vsub(v->p, V3(frange(-1, 1), 1, frange(-1, 1)))); continue; } }
        if (v->state == 0) {
            if (v->pers <= 0) {   // a new driver: who they are, from the kind of vehicle and chance
                v->pers = 0.01f + frand();
                float q = frand();
                v->who = V_EMERGENCY(v->kind) && v->siren ? DR_HURRY : veh_heavy(v) ? DR_TRUCK : v->kind == V_SPORT || v->kind == V_COUPE ? (q < 0.6f ? DR_SHOW : DR_HURRY) : v->kind == V_LIMO || v->kind == V_CLASSIC ? (q < 0.7f ? DR_CALM : DR_TIMID) : q < 0.4f ? DR_CALM : q < 0.62f ? DR_HURRY : q < 0.8f ? DR_TIMID : DR_DREAMY;
                v->speed *= DR_SPD[v->who] * (0.94f + v->pers * 0.12f);
                v->cur = v->speed; v->pv = v->cur; v->pyaw = v->yaw;
            }
            v3 f = V3(sinf(v->yaw), 0, cosf(v->yaw)), r = V3(f.z, 0, -f.x);
            v3 dp = vsub(pc.p, v->p);
            float fw = vdot(dp, f), lt = vdot(dp, r), want = v->speed, gap = DR_GAP[v->who];
            v->act_t += dt;
            // the car ahead in its lane, on the same road by distance along it, and on crossing roads by where it is
            Veh *ahead = NULL;
            float ad = 1e9f;
            for (int k = 0; k < MAXVEH; k++) {
                Veh *o = &veh[k];
                if (k == i || !o->on) continue;
                v3 d = vsub(o->p, v->p);
                float ofw = vdot(d, f), olt = vdot(d, r);
                if (ofw > 0 && ofw < gap + 10 + o->d.hl + v->cur * 1.7f && fabsf(olt) < 2.4f && ofw < ad) { ad = ofw; ahead = o; }
            }
            if (ahead) {   // brakes in time for a stopped line or a wreck too
                float room = fmaxf(0, ad - ahead->d.hl - v->d.hl - 3), go = ahead->state ? 0 : ahead->cur, need = (v->cur * v->cur - go * go) / (2 * fmaxf(room, 0.3f));
                if (need > 3) v->cur = fmaxf(go, v->cur - fminf(veh_heavy(v) ? 5.5f : 8.5f, need) * dt);
            }
            if (ahead) want = fminf(want, ahead->state ? 0 : fmaxf(0, ahead->cur - 1 + (ad - gap - ahead->d.hl - v->d.hl) * 0.5f));
            if (v->axis >= 4 || xr_any) {   // a stop for a beltway or a diagonal ahead
                float reach = 0, a = xr_stop_ahead(v->axis, v->idx, v->p.x, v->p.z, v->s, v->dir, 70, &reach);
                if (a < 70) { float line = a - reach - 3.5f - v->d.hl; if (line > -1.5f) want = fminf(want, fmaxf(2.0f, line * 0.5f)); }
                if (v->turn_x * v->turn_x + v->turn_z * v->turn_z > 1) want = fminf(want, 7);
            }
            if (v->axis < 2) {   // a traffic light ahead: stop at the line for red, and for yellow when there is room to stop
                float best = 1e9f; int bk = 0, bj = 0;
                if (v->axis == 0) { int j = (int)floorf(v->s / EW_SP + 0.5f); for (int jj = j - 1; jj <= j + 1; jj++) { float xc, zc; if (tl_at(v->idx, jj, &xc, &zc)) { float a = (zc - v->s) * v->dir; if (a > 0 && a < best) { best = a; bk = v->idx; bj = jj; } } } }
                else { int k = (int)floorf(v->s / NS_SP + 0.5f); for (int kk = k - 1; kk <= k + 1; kk++) { float xc, zc; if (tl_at(kk, v->idx, &xc, &zc)) { float a = (xc - v->s) * v->dir; if (a > 0 && a < best) { best = a; bk = kk; bj = v->idx; } } } }
                if (best < 70) {
                    float line = best - (v->axis == 0 ? ROAD_HW : road_hw(0, bk)) - 3.5f - v->d.hl;   // meters to the stop line, from its front
                    int st = tl_state(bk, bj, v->axis);
                    if ((st == 2 || (st == 1 && line > v->cur * 0.9f)) && line > -1.5f) want = fminf(want, fmaxf(0, line * 0.55f));
                }
            }
            if (v->axis < 2 && !(v->axis == 0 && road_is_hwy(0, v->idx))) {   // a stop sign ahead: slow to a crawl at the line, look, go on
                int c0 = (int)floorf(v->s / (v->axis == 0 ? EW_SP : NS_SP) + 0.5f);
                for (int c = c0 - 1; c <= c0 + 1; c++) {
                    int k = v->axis == 0 ? v->idx : c, j = v->axis == 0 ? c : v->idx;
                    if (tl_at(k, j, NULL, NULL) || bridge_on(k, j)) continue;
                    float xc, zc; xing_pos(k, j, &xc, &zc);
                    float a = ((v->axis == 0 ? zc : xc) - v->s) * v->dir;
                    if (a <= 0 || a > 70) continue;
                    float line = a - (v->axis == 0 ? ROAD_HW : road_hw(0, k)) - 3.5f - v->d.hl;
                    if (line > -1.5f) want = fminf(want, fmaxf(2.0f, line * 0.5f));
                }
            }
            // the player in the way: found along the road, so bends and side-on cars count too. Most see you from far off and stop in time.
            // A few wild ones look up late. One that waits long enough goes round when the other lane is clear.
            bool wild = v->pers > 0.94f && (v->who == DR_HURRY || v->who == DR_SHOW || v->who == DR_DREAMY), block = false;
            float pd = 1e9f, ps = 0, round = -3.6f;   // round: how far over it has to go to clear them. pd: meters from its front to the player, and how fast the player goes its way
            if (!pc.dead && !fly.on) {
                v3 rp; float px2, pz2; float s2 = !(v->axis & 1) ? pc.p.z : pc.p.x;
                if (fabsf(s2 - v->s) < 140) {
                    road_point(v->axis, v->idx, s2, &rp, &px2, &pz2);
                    float al = !(v->axis & 1) ? pz2 : px2, off = ((pc.p.x - rp.x) * pz2 - (pc.p.z - rp.z) * px2) * v->dir - (road_is_hwy(v->axis, v->idx) ? 5.8f : 1.8f) - v->lat;
                    float dy = pc.yaw - atan2f(px2, pz2), hw = 0.95f * fabsf(cosf(dy)) + 2.2f * fabsf(sinf(dy)), hl = 2.2f * fabsf(cosf(dy)) + 0.95f * fabsf(sinf(dy));
                    pd = (s2 - v->s) * v->dir / fmaxf(0.3f, fabsf(al)) - v->d.hl - hl;
                    ps = (pc.vel.x * px2 + pc.vel.z * pz2) * v->dir;
                    float side = (pc.vel.x * pz2 - pc.vel.z * px2) * v->dir * clampf(pd / fmaxf(6, v->cur), 0, 1.2f);   // where it will be by then: a car crossing its path counts too
                    float w = v->d.hw + hw + 0.35f;
                    round = clampf(off + v->lat - w - 0.6f, -5.5f, -3.6f);
                    block = pd > -1 && fabsf(pc.p.y - rp.y) < 4 && (fabsf(off) < w || (off * (off + side) < 0) || fabsf(off + side) < w);
                }
            }
            { static int nb = -1; if (nb < 0) nb = getenv("GR_NOBRAKE") != NULL; if (nb) { block = false; pd = 1e9f; } }   // test: as if nobody saw the player
            v->wait = block && v->cur < 0.6f && fabsf(ps) < 1 ? v->wait + dt : v->act == AC_PASS ? v->wait : 0;
            if (block && v->act != AC_PASS && pd < (wild ? 14 : 130)) {
                float room = fmaxf(0, pd - 3), go = fmaxf(0, ps), most = veh_heavy(v) ? 5.5f : 8.5f;
                want = fminf(want, sqrtf(go * go + 2 * (wild ? 6 : veh_heavy(v) ? 2.6f : 3.4f) * room));   // the speed it can still stop from
                float need = (v->cur * v->cur - go * go) / (2 * fmaxf(room, 0.3f));
                if (v->cur > want && need > 2) v->cur = fmaxf(want, v->cur - fminf(most, need * 1.1f) * dt);   // on the brakes, hard if it has to
                if (need > most && pd < 25 && v->act != AC_DODGE) { v->act = AC_DODGE; v->act_t = 0; }   // cannot stop in time: it steers for the shoulder too
                if (v->wait > 4 + v->pers * 4 && !veh_heavy(v)) {   // it has waited: round you, slowly, once nothing comes the other way
                    bool clear = true;
                    for (int k = 0; k < MAXVEH && clear; k++) { Veh *o = &veh[k]; if (k == i || !o->on) continue; v3 d = vsub(o->p, v->p); float ofw = vdot(d, f), olt = vdot(d, r); if (ofw > -10 && ofw < 90 && olt < -1 && olt > -7) clear = false; }
                    if (clear) { v->act = AC_PASS; v->act_t = 0; }
                }
            }
            if (v->act == AC_PASS && pd > -8 && pd < 90 && fabsf(ps) < v->speed) {   // passing a line of cars with the player at the front of it: slow, and wide enough
                float go = fmaxf(5, ps + 4), room = fmaxf(0, pd - 6), need = (v->cur * v->cur - go * go) / (2 * fmaxf(room, 0.3f));
                if (v->cur > go && need > 2) v->cur = fmaxf(go, v->cur - fminf(8.5f, need * 1.1f) * dt);
                if (fabsf(pd) < 5 && block) v->cur = fmaxf(0, v->cur - 9 * dt);   // not clear yet: it waits rather than touch
            }
            // slow behind them, dodge when they come at us in our lane
            if (!pc.dead && fw > 0 && fw < gap + 8 && fabsf(lt) < 2.4f) { float ps = vdot(pc.vel, f); want = fminf(want, fmaxf(0, ps + (fw - gap * 0.5f) * 0.6f)); }
            float close = ps < -4 ? vdot(vsub(pc.vel, v->vel), vmul(dp, -1.0f / (vlen(dp) + 0.1f))) : 0;   // how fast the player comes at us head on
            if (!pc.dead && !fly.on && fw > 4 && fw < 45 && fabsf(lt) < 3.2f && close > 8 && v->act != AC_DODGE) { v->act = AC_DODGE; v->act_t = 0; }
            switch (v->act) {
            case AC_CRUISE:
                v->lat_want = (v->who == DR_DREAMY || v->pers > 0.8f ? 0.45f : 0.15f) * sinf(game_t * (0.25f + v->pers * 0.35f) + i * 2.3f);   // drifting a little, the dreamy ones more
                if (v->who == DR_DREAMY && frand() < dt * 0.05f) { v->act = AC_STARTLE; v->act_t = 0; }   // looks up, brakes for nothing
                if ((v->who == DR_CALM || v->who == DR_TIMID) && !ahead && frand() < dt * 0.006f) { v->act = AC_PULL; v->act_t = 0; }   // stops by the road a while
                if (!v->siren) {   // lights flashing behind: move over and let it by, for traffic and for the player
                    bool yield = pc_lights_on() && !pc.dead && fw < -3 && fw > -50 && fabsf(lt) < 2.6f;
                    for (int k = 0; k < MAXVEH && !yield; k++) { Veh *o = &veh[k]; if (k == i || !o->on || !o->siren || o->state) continue; v3 d = vsub(o->p, v->p); float ofw = vdot(d, f), olt = vdot(d, r); if (ofw < -3 && ofw > -50 && fabsf(olt) < 2.6f) yield = true; }
                    if (yield) { v->act = AC_PULL; v->act_t = 0; }
                }
                if ((v->who == DR_HURRY || v->who == DR_SHOW) && ahead && !ahead->state && ahead->cur < v->speed - 3 && ad < gap + 20) {   // stuck behind a slow one: pass when the other lane is clear
                    bool clear = !(fw > 0 && fw < 120 && lt < -1 && lt > -6);
                    for (int k = 0; k < MAXVEH && clear; k++) { Veh *o = &veh[k]; if (k == i || !o->on || o == ahead) continue; v3 d = vsub(o->p, v->p); float ofw = vdot(d, f), olt = vdot(d, r); if (ofw > -10 && ofw < 130 && olt < -1 && olt > -6) clear = false; }
                    if (clear) { v->act = AC_PASS; v->act_t = 0; }
                }
                break;
            case AC_PASS: {
                v->lat_want = pd > -8 && pd < 90 ? round : -3.6f; want = v->wait > 0 || (pd > -8 && pd < 40) ? 5 : v->speed + 6;
                bool done = true;
                for (int k = 0; k < MAXVEH; k++) { Veh *o = &veh[k]; if (k == i || !o->on) continue; v3 d = vsub(o->p, v->p); float ofw = vdot(d, f), olt = vdot(d, r); if (ofw > -14 && ofw < 6 && olt > 1.5f && olt < 6) done = false; if (ofw > 0 && ofw < 40 && olt > -6 && olt < -1 && v->act_t > 0.5f) { v->act = AC_CRUISE; v->act_t = 0; } }
                if (pd > -2 * v->d.hl - 7 && pd < 70 && fabsf(ps) < 3) done = false;   // still beside the player
                if ((done && v->act_t > 2) || v->act_t > 12) { v->wait = 0; v->act = AC_CRUISE; v->act_t = 0; }
                if (ahead && ad < 8) want = fminf(want, ahead->cur);
                break;
            }
            case AC_PULL:
                v->lat_want = 2.7f; want = v->act_t < 2 ? v->speed * 0.4f : 0;
                if (v->act_t > 6 + v->pers * 8) { v->act = AC_CRUISE; v->act_t = 0; }
                break;
            case AC_DODGE:
                v->lat_want = 2.4f; want = fminf(want, v->who == DR_TIMID ? 0 : v->speed * 0.5f);
                if (v->act_t > 2.5f && !(fw > 0 && fw < 30 && fabsf(lt) < 3)) { v->act = v->who == DR_TIMID ? AC_PULL : AC_CRUISE; v->act_t = 0; }
                break;
            case AC_STARTLE:
                want = v->speed * 0.35f;
                if (v->act_t > 1.2f) { v->act = AC_CRUISE; v->act_t = 0; }
                break;
            case AC_BACK:
                v->lat_want = 0; want = fminf(want, 9);
                if (fabsf(v->lat) < 0.3f || v->act_t > 6) { v->act = AC_CRUISE; v->act_t = 0; }
                break;
            }
            float rate = want < v->cur ? DR_ACC[v->who] * 1.6f : DR_ACC[v->who] * (veh_heavy(v) ? 0.6f : 1);   // brakes harder than it speeds up, heavy ones slow to get going
            float before = v->cur;
            v->cur += (want - v->cur) * (1 - expf(-rate * 0.5f * dt));
            veh_brakes(v, v->cur < before - dt * 1.5f || (v->cur < 1 && want < 1));
            float dl = v->lat_want - v->lat;
            if (V_EMERGENCY(v->kind)) beacons(v->parts, v->np, game_t + i * 0.31f, v->siren);
            veh_signal(v, (v->act == AC_PASS || v->act == AC_PULL || v->act == AC_BACK || v->act == AC_DODGE) && fabsf(dl) > 0.35f ? (dl > 0 ? 1 : -1) : 0, i);   // signals before and while it moves over
            float sp = v->cur * (1 + (v->act == AC_CRUISE ? 0.06f * v->pers * sinf(game_t * 0.3f + i * 1.7f) : 0));   // some ease on and off the gas
            v3 p;
            float tx, tz;
            road_point(v->axis, v->idx, v->s, &p, &tx, &tz);
            float along = !(v->axis & 1) ? tz : tx;
            v->s += v->dir * sp * dt * fabsf(along);
            if (v->axis >= 4) veh_next_road(v);
            road_point(v->axis, v->idx, v->s, &p, &tx, &tz);
            float before_lat = v->lat;
            v->lat += clampf((v->lat_want - v->lat) * (1 - expf(-1.3f * dt)), -2.2f * dt, 2.2f * dt);   // steers over smoothly
            float latv = (v->lat - before_lat) / fmaxf(dt, 1e-3f);
            float lane = ((road_is_hwy(v->axis, v->idx) ? 5.8f : 1.8f) + v->lat) * v->dir;
            float sh = clampf(v->lat - 1.0f, 0, 2) * 0.12f;   // on the gravel shoulder it sits a little lower
            v3 np = V3(p.x + tz * lane, p.y + ROAD_LIFT - sh, p.z - tx * lane);   // on the road surface, raised road and bridge decks too
            np.x += v->turn_x; np.z += v->turn_z;
            { float k = expf(-1.5f * dt); v->turn_x *= k; v->turn_z *= k; v->turn_y *= k; }
            v3 pa, pb;
            float t2, z2;
            road_point(v->axis, v->idx, v->s + v->dir * 2.2f, &pa, &t2, &z2);
            road_point(v->axis, v->idx, v->s - v->dir * 2.2f, &pb, &t2, &z2);
            float pit = atan2f(pa.y - pb.y, 4.4f);   // nose along the road, up and over bridges
            if (WOV(WO_RAMPS) > 0 && dpl < 150) {
                float rh = ramp_h(np.x, np.z, np.y + 1.5f);
                if (rh > np.y) {
                    float fx = tx * v->dir * 2, fz = tz * v->dir * 2, ra = fmaxf(ramp_h(np.x + fx, np.z + fz, rh + 1.5f), np.y), rb = fmaxf(ramp_h(np.x - fx, np.z - fz, rh + 1.5f), np.y);
                    np.y = rh; pit = atan2f(ra - rb, 4);
                }
            }
            float vy = (np.y - v->p.y) / fmaxf(dt, 1e-3f);
            if (vy - v->vel.y > 3) v->vbz -= (vy - v->vel.y) * 0.05f;   // a sudden step up squashes the springs
            v->vel = vmul(vsub(np, v->p), 1 / fmaxf(dt, 1e-3f));
            v->p = np;
            v->yaw = atan2f(tx * v->dir, tz * v->dir) + atan2f(latv, fmaxf(sp, 3)) + v->turn_y;   // pointed where it steers
            v->pitch = pit;
            float acc = (sp - v->pv) / fmaxf(dt, 1e-3f), yr = wrap_pi(v->yaw - v->pyaw) / fmaxf(dt, 1e-3f);
            v->pv = sp; v->pyaw = v->yaw;
            float hv = veh_heavy(v) ? 1.8f : 1;
            if (frand() < dt * sp * (v->lat > 1.2f ? 0.2f : 0.05f)) { v->vbz += frange(0.15f, 0.5f) / hv; v->vbp += frange(-0.25f, 0.25f) / hv; v->vbr += frange(-0.15f, 0.15f); }   // bumps, more on the gravel
            veh_springs(v, clampf(acc * 0.012f * hv, -0.1f, 0.1f), clampf(-sp * yr * 0.012f * hv, -0.16f, 0.16f), dt);
        } else {
            v->p = vadd(v->p, vmul(v->vel, dt));
            float k = expf(-(veh_heavy(v) ? 0.9f : 1.3f) * dt);   // heavy ones slide on longer, slowed by their weight
            v->vel.x *= k; v->vel.z *= k;
            v->yaw += v->yawrate * dt;
            v->yawrate *= expf(-1.6f * dt);
            float g = floor_at(v->p.x, v->p.z, v->p.y + 0.5f);
            v->vy -= 16 * dt; v->p.y += v->vy * dt;
            if (v->p.y <= g) {   // lands with weight: a bounce, the springs squash, then it settles
                if (v->vy < -3) { v->vbz += v->vy * 0.06f; v->vbp += frange(-0.4f, 0.4f); v->vbr += frange(-0.4f, 0.4f); for (int q = 0; q < 6; q++) prt_add(PK_DUST, vadd(v->p, V3(frange(-1.5f, 1.5f), 0.2f, frange(-1.5f, 1.5f))), V3(frange(-2, 2), frange(0.5f, 2), frange(-2, 2)), frange(1, 1.8f), frange(0.8f, 1.4f)); }
                v->p.y = g; v->vy = v->vy < -3 ? -v->vy * 0.25f : 0;
            }
            v->pitch *= 0.9f;
            veh_springs(v, 0, -v->yawrate * 0.04f, dt);   // it rocks and settles, spinning leans it over
            veh_signal(v, v->hp > 30 ? 2 : 0, i);   // hazard lights after a crash
            if (v->burn != 0 && v->hp > 0) {
                if (frand() < dt * 12) prt_add(PK_SMOKE, vadd(v->p, V3(frange(-1, 1), v->d.hh, frange(-1, 1))), V3(frange(-0.5f, 0.5f), frange(2, 4), frange(-0.5f, 0.5f)), frange(1, 2), frange(1.5f, 2.5f));
                if (v->hp < 35) {   // badly hurt: it catches fire and burns down. Lightly hurt: it only smokes
                    if (frand() < dt * 8) prt_add(PK_FIRE, vadd(v->p, V3(frange(-1, 1), v->d.hh * 0.8f, frange(-1, 1))), V3(0, frange(1, 3), 0), frange(0.8f, 1.4f), 0.5f);
                    v->hp -= 9 * dt;
                    if (v->hp <= 0) veh_explode(v, vsub(v->p, V3(0, 1, 0)));
                }
            }
            // a driver who is fine gets going again: after sitting still a few seconds near its road, it steers back on
            float hs = sqrtf(v->vel.x * v->vel.x + v->vel.z * v->vel.z);
            v->still_t = hs < 1 && v->p.y <= g + 0.05f ? v->still_t + dt : 0;
            if (v->on && v->still_t > 3 && v->burn == 0 && v->hp > 30 && !v->trailer) {
                RoadHit rh;
                float d = road_dist(v->p.x, v->p.z, &rh);
                if (d < ROAD_HW + 6) {
                    v3 rp; float tx, tz;
                    float s2 = !(rh.axis & 1) ? v->p.z : v->p.x;
                    road_point(rh.axis, rh.idx, s2, &rp, &tx, &tz);
                    v3 fy = V3(sinf(v->yaw), 0, cosf(v->yaw));
                    int dir = fy.x * tx + fy.z * tz >= 0 ? 1 : -1;
                    float side = ((v->p.x - rp.x) * tz - (v->p.z - rp.z) * tx) * dir;   // how far right of the middle, for its new direction
                    v->axis = (int8_t)rh.axis; v->idx = rh.idx; v->s = s2; v->dir = (int8_t)dir;
                    v->lat = clampf(side - 1.8f, -4, 3); v->lat_want = 0;
                    v->state = 0; v->act = AC_BACK; v->act_t = 0; v->cur = 0; v->pv = 0; v->vel = V3(0, 0, 0); v->vy = 0;
                    v->yawrate = 0; v->pyaw = atan2f(tx * dir, tz * dir); v->yaw = v->pyaw;
                    veh_brakes(v, false);
                }
            }
        }
        if (v->on && v->trailer) trailer_follow(v);
    }
}

// ---------- updates of the pieces and the sparks
static void debris_update(float dt) {
    for (int i = 0; i < MAXDEB; i++) {
        Debris *d = &deb[i];
        if (!d->on) continue;
        d->life += dt;
        if (d->life > d->max) { d->on = 0; continue; }
        if (d->fast) {   // rubble shrinks away from the start, as fast as it falls and crumbles
            float k = expf(-dt * 0.8f);
            d->s[0] *= k; d->s[1] *= k; d->s[2] *= k;
        }
        float hs[3] = {d->s[0] * 0.5f, d->s[1] * 0.5f, d->s[2] * 0.5f};
        float ext = fabsf(d->R[3]) * hs[0] + fabsf(d->R[4]) * hs[1] + fabsf(d->R[5]) * hs[2];
        float sink = d->fast ? 1.0f : 1.5f;
        if (d->life > d->max - sink) { d->p.y -= dt * (0.4f + ext) * (d->fast ? 2.2f : 1); continue; }   // sinks into the ground at the end
        if (d->rest) {
            if (!pc.dead && fabsf(d->p.x - pc.p.x) < 2.2f && fabsf(d->p.z - pc.p.z) < 2.2f && vlen(pc.vel) > 4) {   // kicked by the car
                d->rest = 0;
                d->v = vadd(vmul(pc.vel, frange(0.6f, 1.1f)), V3(frange(-2, 2), frange(3, 6), frange(-2, 2)));
                d->w = vmul(rnd_dir(), frange(4, 10));
            }
            continue;
        }
        d->v.y -= GRAV * dt;
        d->p = vadd(d->p, vmul(d->v, dt));
        float wl = vlen(d->w);
        if (wl > 0.01f) {
            float M[9], R2[9];
            mat_axis_angle(vmul(d->w, 1 / wl), wl * dt, M);
            mat_mul(M, d->R, R2);
            memcpy(d->R, R2, 36);
            if ((i + (int)(game_t * 30)) % 16 == 0) mat_ortho(d->R);
        }
        float g = mesh_h(d->p.x, d->p.z);
        if (d->p.y > g + 3) { float dk = deck_h(d->p.x, d->p.z); if (dk > g && d->p.y > dk - 1) g = dk; }   // pieces land on a bridge
        if (d->p.y - ext < g) {
            float imp = -d->v.y;
            d->p.y = g + ext;
            float big = fmaxf(d->s[0], fmaxf(d->s[1], d->s[2]));
            if ((imp > 5.5f || (d->fast && imp > 1.0f)) && d->m->box && d->gen < 3 && big > 0.7f) {   // it lands hard and crumbles, rubble at any landing
                int ax = d->s[0] >= d->s[1] && d->s[0] >= d->s[2] ? 0 : d->s[1] >= d->s[2] ? 1 : 2;
                float ns[3] = {d->s[0], d->s[1], d->s[2]};
                ns[ax] *= 0.5f;
                int ax2 = (ax + 1) % 3;
                if (ns[ax2] < ns[(ax + 2) % 3]) ax2 = (ax + 2) % 3;
                bool four = big > 1.6f;
                if (four) ns[ax2] *= 0.5f;
                Debris parent = *d;
                d->on = 0;
                int np = four ? 4 : 2;
                for (int k = 0; k < np; k++) {
                    float lo[3] = {0, 0, 0};
                    lo[ax] = (k & 1 ? 0.5f : -0.5f) * ns[ax];
                    if (four) lo[ax2] = (k & 2 ? 0.5f : -0.5f) * ns[ax2];
                    v3 p = vadd(parent.p, mat_v(parent.R, V3(lo[0], lo[1], lo[2])));
                    v3 v = V3(parent.v.x * 0.5f + frange(-2.5f, 2.5f), imp * frange(0.15f, 0.4f), parent.v.z * 0.5f + frange(-2.5f, 2.5f));
                    deb_fast = parent.fast;
                    Debris *nd = deb_put(parent.m, parent.R, ns, p, v, parent.col, parent.col2, parent.f, parent.gen + 1);
                    deb_fast = false;
                    if (parent.fast) { nd->life = parent.life; nd->max = parent.max; }   // the pieces keep the time left
                }
                if (big > 1.2f) dust(V3(parent.p.x, g, parent.p.z), 3, big * 0.5f);
                continue;
            }
            d->v.y = imp * 0.32f;
            d->v.x *= 0.62f; d->v.z *= 0.62f;
            d->w = vadd(vmul(d->w, 0.55f), vmul(rnd_dir(), imp * 0.2f));
            if (imp < 2.0f && d->v.x * d->v.x + d->v.z * d->v.z < 1.5f) { d->rest = 1; d->v = V3(0, 0, 0); d->w = V3(0, 0, 0); }
        }
    }
}
static void prt_update(float dt) {
    for (int i = 0; i < MAXPRT; i++) {
        Prt *q = &prt[i];
        if (!q->on) continue;
        q->life += dt;
        if (q->life >= q->max) { q->on = 0; continue; }
        switch (q->type) {
        case PK_FIRE: q->v = vmul(q->v, expf(-3 * dt)); q->v.y += 3 * dt; q->size *= 1 + 0.6f * dt; break;
        case PK_SMOKE: case PK_TRAIL: q->v = vmul(q->v, expf(-0.8f * dt)); q->v.y += 0.6f * dt; q->size *= 1 + 0.7f * dt; break;
        case PK_SPARK: case PK_SPLASH: case PK_GLINT: q->v.y -= GRAV * dt; break;
        case PK_MIST: q->v = vmul(q->v, expf(-1.2f * dt)); q->size *= 1 + 0.9f * dt; break;   // slows, spreads and hangs in the air
        case PK_EMBER: q->v = vmul(q->v, expf(-2.5f * dt)); q->size *= 1 + 1.5f * dt; break;
        case PK_HAZE: q->v = vmul(q->v, expf(-0.5f * dt)); q->size *= 1 + 0.8f * dt; break;
        default: q->v.y -= 2 * dt; q->v = vmul(q->v, expf(-1.5f * dt)); break;
        }
        q->p = vadd(q->p, vmul(q->v, dt));
    }
}

// ---------- the player's driving
static void collide_objects(void) {
    int ccx = (int)floorf(pc.p.x / CHUNK), ccz = (int)floorf(pc.p.z / CHUNK);
    for (int cz = ccz - 1; cz <= ccz + 1; cz++) for (int cx = ccx - 1; cx <= ccx + 1; cx++) {
        Chunk *c = chunk_get(cx, cz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            Obj *o = &c->o[i];
            if (!o->alive) continue;
            const PType *t = &PT[o->type];
            if (t->cls == 3) continue;
            const Model *md = &lib[o->type][o->var];
            float W[9];
            v3 op;
            obj_world(o, W, &op);
            if (t->cls == 4) {   // the pillars of a bridge
                if (pc.p.y > op.y + BR_H - 1.5f) continue;
                for (int a = -1; a <= 1; a += 2) for (int sd = -1; sd <= 1; sd += 2) {
                    v3 q = vadd(op, mat_v(W, V3(sd * 3.4f, 0, a * 7.5f)));
                    float dx = pc.p.x - q.x, dz = pc.p.z - q.z, d2 = dx * dx + dz * dz, R = 0.85f + 1.2f;
                    if (d2 >= R * R) continue;
                    float d = sqrtf(d2) + 1e-4f;
                    v3 n = V3(dx / d, 0, dz / d);
                    float vn = vdot(pc.vel, n);
                    if (vn < 0) { pc.vel = vsub(pc.vel, vmul(n, vn * 1.45f)); if (-vn > 5) hurt((-vn - 5) * 1.5f); }
                    pc.p.x = q.x + n.x * R; pc.p.z = q.z + n.z * R;
                }
                continue;
            }
            if (pc.p.y + 1.2f < op.y || pc.p.y > obj_top(o) || above_roof(o, pc.p.y)) continue;   // over the top, or up on the roof
            float rad = (t->crad > 0 ? t->crad : md->rad * 0.85f) * o->sc + 1.2f;
            float dx = pc.p.x - op.x, dz = pc.p.z - op.z, d2 = dx * dx + dz * dz;
            if (d2 >= rad * rad) continue;
            float d = sqrtf(d2) + 1e-4f;
            v3 n = V3(dx / d, 0, dz / d);
            float vn = vdot(pc.vel, n), into = -vn;
            if (o->type == P_LOOT) { loot_take(o); continue; }
            if (o->type == P_PRIZE) { prize_take(o); continue; }
            if (is_animal(o->type)) { if (flee_find(o) < 0) animal_flee(o, pc.p); continue; }   // bumped: it runs off away from the car
            if (t->cls == 0 || (t->cls == 1 && into > 12)) {
                v3 src = vsub(op, vmul(pc.vel, 0.08f));
                src.y = op.y;
                obj_destroy(o, src, fmaxf(4, into * 0.9f));
                pc.vel = vmul(pc.vel, t->cls == 0 ? 0.97f : 0.82f);
                if (t->cls == 1) hurt(2 + into * 0.08f);
                continue;
            }
            if (into > 0) {
                pc.vel = vsub(pc.vel, vmul(n, vn * 1.45f));
                if (into > 5) { hurt((into - 5) * 1.5f); o->hp -= into * 4; o->flash = 0.15f; for (int k = 0; k < 6; k++) prt_add(PK_SPARK, vsub(pc.p, vmul(n, 1)), vadd(vmul(rnd_dir(), 6), V3(0, 3, 0)), 0.2f, 0.6f); }
                if (o->hp <= 0) obj_destroy(o, vsub(op, n), 4);
            }
            pc.p.x = op.x + n.x * rad; pc.p.z = op.z + n.z * rad;
        }
    }
}
static void collide_vehicles(void) {
    for (int i = 0; i < MAXVEH; i++) {
        Veh *v = &veh[i];
        if (!v->on) continue;
        for (int part = 0; part < 2; part++) {
            if (part == 1 && !v->trailer) break;
            float yaw = part ? v->tyaw : v->yaw, hl = part ? v->td.hl : v->d.hl, hw = part ? v->td.hw : v->d.hw;
            v3 f = V3(sinf(yaw), 0, cosf(yaw)), r = V3(f.z, 0, -f.x);
            v3 c = part ? vsub(veh_hitch(v), vmul(f, hl)) : v->p;
            v3 d = vsub(pc.p, c);
            if (fabsf(d.y) > 4) continue;
            float lz = clampf(vdot(d, f), -hl + hw, hl - hw);
            v3 q = vadd(c, vmul(f, lz));
            v3 dd = vsub(pc.p, q);
            dd.y = 0;
            float l = vlen(dd), R = hw + 1.05f;
            if (l >= R) continue;
            v3 n = l > 1e-3f ? vmul(dd, 1 / l) : r;
            v3 rv = vsub(pc.vel, v->vel);
            float vn = vdot(rv, n);
            pc.p = vadd(pc.p, vmul(n, R - l));
            if (vn >= 0) continue;
            float heavy = v->kind >= V_BOXTRUCK && v->kind <= V_BUS ? 0.7f : 0.45f;
            pc.vel = vsub(pc.vel, vmul(n, vn * (1 + heavy) * 0.9f));
            if (v->state == 0) veh_loose(v, vmul(n, vn * (1 - heavy) * 1.1f));
            else v->vel = vadd(v->vel, vmul(n, vn * (1 - heavy) * 1.1f));
            float hit = -vn; if (hit > 3 && getenv("GR_HITLOG")) SDL_Log("HIT %.1f m/s, its speed %.1f, state %d, who %d, pers %.2f, kind %d", hit, vlen(v->vel), v->state, v->who, v->pers, v->kind);   // closing speed in meters a second: a bump under 7 mph does nothing, damage grows faster than the speed, over 54 mph it blows up at once
            if (hit > 3 && game_t - v->hit_t > 0.5f) { v->hit_t = game_t; v->hp -= powf(hit - 3, 1.5f) * 1.2f; }
            if (hit > 4) { hurt((hit - 4) * 1.1f); for (int k = 0; k < 8; k++) prt_add(PK_SPARK, q, vadd(vmul(rnd_dir(), 7), V3(0, 3, 0)), 0.2f, 0.7f); }
            if (hit > 24 || v->hp <= 0) veh_explode(v, pc.p);
            else if (v->hp < 50) v->burn = 1;
            break;
        }
    }
}

static void player_update(float dt, float gas, float brake, float steer_in, bool hb) {
    if (pc.dead) {
        pc.dead_t += dt;
        if (pc.dead_t > 4.0f) respawn();
        return;
    }
    pc.hurt_t += dt;
    if (!pc.dead && pc.hp < 50 && frand() < dt * (50 - pc.hp) * 0.12f)   // a beaten car smokes a little, more as it gets worse
        prt_add(PK_SMOKE, vadd(pc.p, mat_v(pc.W, V3(frange(-0.4f, 0.4f), 0.7f, 1.4f))), V3(frange(-0.3f, 0.3f), frange(1, 2), frange(-0.3f, 0.3f)), frange(0.5f, 1.0f), frange(0.8f, 1.4f));
    if (pc.hurt_t > 6 && pc.hp < 100 && !costs_on()) {   // with Costs on, damage is fixed at a store
        static bool low_seen;   // badly dented, then mended by itself: sometimes the policy takes the credit
        if (pc.hp < 60) low_seen = true;
        pc.hp = fminf(100, pc.hp + 4 * dt);
        if (pc.hp >= 100 && low_seen) { low_seen = false; if (frand() < 0.5f) cover("Dents Covered, Good as New"); }
    }
    if (pc.cruise) {   // cruise holds the speed it was set at, easing the gas on and off, and Up still pulls harder
        float vnow = vdot(pc.vel, V3(sinf(pc.yaw), 0, cosf(pc.yaw)));
        pc.cruise_i = clampf(pc.cruise_i + (pc.cruise_v - vnow) * dt * 0.4f, -0.5f, 0.8f);   // learns the gas this road needs
        gas = fmaxf(gas, clampf((pc.cruise_v - vnow) * 0.8f + 0.2f + pc.cruise_i, 0, 1));
    }
    v3 f = V3(sinf(pc.yaw), 0, cosf(pc.yaw)), r = V3(f.z, 0, -f.x);
    float vf = vdot(pc.vel, f), vl = vdot(pc.vel, r);
    RoadHit rh;
    float rd = road_dist(pc.p.x, pc.p.z, &rh);
    pc.onroad = rd < ROAD_HW + 0.6f || pc.p.y > mesh_h(pc.p.x, pc.p.z) + 1.5f;   // a bridge or a ramp counts as road
    if (getenv("GR_GAS")) {   // test: full gas straight ahead, off the road, the speed logged each second
        static float gt; static bool moved;
        if (!moved) { moved = true; pc.p = vadd(pc.p, V3(cosf(pc.yaw) * 60, 0, -sinf(pc.yaw) * 60)); pc.p.y = mesh_h(pc.p.x, pc.p.z) + 0.5f; }
        gas = 1; gt += dt; if (gt > 1) { gt = 0; SDL_Log("gas: %.0f mph, on road %d, tires %d", vf * 2.237f, pc.onroad, tune[TU_TIRES]); }
    }
    float wd = water_depth(pc.p.x, pc.p.z);
    float top = cdim.top * (pc.onroad || tune[TU_TIRES] ? 1 : 0.62f);   // off-road tires keep full speed on dirt and grass
    bool no_gas = false;
    if (costs_on()) {   // gas burns with the distance driven, and an empty tank stops the car
        float f = fuel_lvl();
        if (f > 0) fuel_put(f - sqrtf(pc.vel.x * pc.vel.x + pc.vel.z * pc.vel.z) * dt / (TANK_M * TANK_X[tank_ix()]));
        no_gas = fuel <= 0;
        static int warned;   // 1 low, 2 empty
        int w = fuel <= 0 ? 2 : fuel < 0.15f ? 1 : 0;
        if (w > warned) cover(w == 2 ? "Out of Gas, Call Roadside for Gas" : "Gas Low, Fill Up at a Store");
        warned = w;
        if (no_gas) { gas = 0; pc.cruise = false; }
    }
    float sm = STEER_V[tune[TU_STEER]];
    // the steering input eases in, so a tap is a small turn and a hold builds smoothly, and lets go a little faster
    float rate = steer_in == 0 ? 4.5f : steer_in * pc.sin_ < 0 ? 6.0f : 3.0f * sm;
    float tgt = steer_in;
    if (pc.sin_ < tgt) pc.sin_ = fminf(tgt, pc.sin_ + rate * dt);
    else pc.sin_ = fmaxf(tgt, pc.sin_ - rate * dt);
    float sin_curve = (pc.sin_ < 0 ? -1 : 1) * powf(fabsf(pc.sin_), 1.6f);   // gentle near the middle, full at the end
    float smax = 0.55f * sm / (1 + fabsf(vf) / 14);
    pc.steer = sin_curve * smax;
    // Brake and Handbrake are one thing: a slide that stops the car, and then reverse. Once backing up, letting go and pressing again backs up more.
    const float going = hypotf(vf, vl);
    if (hb) brake = 1;
    if (vf > 0.5f || (brake == 0 && going < 0.3f)) pc.rev = false;
    hb = brake > 0 && !pc.rev && going > 0.6f;
    if (!pc.air) {
        float brk = BRAKE_V[tune[TU_BRAKE]];
        if (gas > 0) {
            if (vf < -0.3f) vf = fminf(0, vf + brk * 1.15f * dt);   // rolling back: brakes hard to a stop, then pulls forward
            else {
                float a = cdim.accel * accel_curve(vf / top) * gas;
                if (vf < 5) a *= 1.35f;   // a firm launch from a stop
                vf += a * dt;
            }
        }
        if (brake > 0) {
            if (hb) {   // straight on it stops hard, the more it is steered the longer it slides
                float d = (brk + (fminf(brk, 7) - brk) * fabsf(pc.sin_)) * dt;
                vf = vf > 0 ? fmaxf(0, vf - d) : fminf(0, vf + d); pc.stop_t = 0;
            }
            else {   // stopped: a short hold, then reverse
                pc.stop_t += dt;
                if (!no_gas && (pc.stop_t > 0.3f || pc.rev)) { pc.rev = true; vf -= 8 * brake * dt; }
            }
        } else pc.stop_t = 0;
        if (vf < -14) vf = -14;
        float drag = (pc.onroad || tune[TU_TIRES] ? 0.04f : 0.32f) * vf + (vf > 0 ? 0.5f : vf < 0 ? -0.5f : 0);
        if (gas == 0 && brake == 0 && fabsf(vf) < 0.6f) vf = 0;
        else vf -= drag * dt;
        float grip = hb ? SLIDE_V[tune[TU_SLIDE]] : pc.onroad || tune[TU_TIRES] ? cdim.grip : cdim.grip * 0.55f;
        vl *= expf(-grip * dt);
        float want = vf * tanf(pc.steer) / 2.6f * (hb ? 1.35f : 1);
        if (fabsf(vf) < 0.8f && gas == 0 && brake == 0) want = sin_curve * 0.9f;   // stopped: turns on the spot, slowly
        float lim = (hb ? 14.0f : 10.0f + cdim.grip * 0.6f) / fmaxf(fabsf(vf), 1);   // no sharper than the tires can hold
        want = clampf(want, -lim, lim);
        pc.yawrate += (want - pc.yawrate) * (1 - expf(-9 * dt));
        pc.yaw += pc.yawrate * dt;
        // hills slow the car going up and speed it going down
        float hf = floor_at(pc.p.x + f.x * 1.5f, pc.p.z + f.z * 1.5f, pc.p.y + 0.6f), hb2 = floor_at(pc.p.x - f.x * 1.5f, pc.p.z - f.z * 1.5f, pc.p.y + 0.6f);
        vf -= GRAV * 0.55f * (hf - hb2) / 3.0f * dt;
    } else {
        pc.yawrate *= expf(-3 * dt);
        pc.yaw += (pc.yawrate + vf * tanf(pc.steer) / 2.6f * AIR_V[tune[TU_AIR]]) * dt;
    }
    if (wd > 0.4f) { vf *= expf(-2.5f * dt); vl *= expf(-2.5f * dt); }
    f = V3(sinf(pc.yaw), 0, cosf(pc.yaw)); r = V3(f.z, 0, -f.x);
    v3 hv = vadd(vmul(f, vf), vmul(r, vl));
    pc.vel.x = hv.x; pc.vel.z = hv.z;
    v3 was = pc.p;
    pc.p.x += pc.vel.x * dt; pc.p.z += pc.vel.z * dt;
    pc.spd = vf;
    // up and down: the car follows the ground, and leaves it over a crest when it is going fast enough
    ramp_block = false;
    float g = floor_at(pc.p.x, pc.p.z, pc.p.y + 0.6f);
    {   // the rails of a bridge keep the car on its top
        int j = (int)floorf(pc.p.z / EW_SP + 0.5f);
        float zr = ew_z(j, pc.p.x), xc, zc, L = lift_ew(j, pc.p.x, &xc, &zc);
        if (L > BR_H * 0.85f && fabsf(pc.p.x - xc) < 22 && pc.p.y > road_h(pc.p.x, zr) + L - 1.2f && fabsf(pc.p.z - zr) > 5.0f && fabsf(was.z - zr) <= 5.05f) {
            float side = pc.p.z > zr ? 1 : -1;
            if (pc.vel.z * side > 6) hurt((pc.vel.z * side - 6) * 1.2f);
            pc.p.z = zr + side * 5.0f;
            if (pc.vel.z * side > 0) pc.vel.z *= -0.3f;
            for (int k = 0; k < 4; k++) prt_add(PK_SPARK, pc.p, vadd(vmul(rnd_dir(), 5), V3(0, 2, 0)), 0.2f, 0.5f);
        }
    }
    if (g > pc.p.y + 0.9f || ramp_block) {   // too tall to drive up, like the back of a ramp: it stops the car
        pc.p.x = was.x; pc.p.z = was.z;
        if (fabsf(vf) > 6) hurt((fabsf(vf) - 6) * 0.8f);
        pc.vel.x *= -0.2f; pc.vel.z *= -0.2f;
        vf *= -0.2f; pc.spd = vf;
        g = floor_at(pc.p.x, pc.p.z, pc.p.y + 0.6f);
    }
    if (wd > 0) g = fmaxf(g - 0.6f, -0.6f);
    if (pc.air) {
        pc.vy -= GRAV * dt;
        pc.p.y += pc.vy * dt;
        pc.pitch += (-0.12f - pc.pitch) * dt * 0.8f;
        if (pc.p.y <= g) {
            float imp = -pc.vy;
            pc.p.y = g; pc.air = false; pc.vy = 0;
            if (soft_land) { soft_land = false; imp = fminf(imp, 13); }
            if (imp > 13) { hurt((imp - 13) * 1.6f); shake = fminf(1.2f, shake + imp * 0.03f); dust(pc.p, 6, 1.5f); }
            if (fly_fall && !pc.dead) {   // up again off its springs, less each time, rocking a little
                if (getenv("GR_FLYLOG")) SDL_Log("landed at %.1f m/s, health %.0f", imp, pc.hp);
                if (imp > 3) {
                    pc.air = true; pc.vy = fminf(imp * 0.34f, 7); pc.p.y = g + 0.02f;
                    pc.pitch += frange(-0.05f, 0.05f) * fminf(imp / 6, 2); pc.roll += frange(-0.06f, 0.06f) * fminf(imp / 6, 2);
                    shake = fminf(1.2f, shake + imp * 0.015f);
                    for (int k = 0; k < 6; k++) prt_add(PK_DUST, vadd(pc.p, V3(frange(-1.2f, 1.2f), 0.1f, frange(-2, 2))), V3(frange(-2, 2), frange(0.5f, 1.5f), frange(-2, 2)), 0.6f, 0.8f);
                } else fly_fall = false;
            }
        }
    } else {
        // the upward speed is the slope just driven over, so a sudden step is a bump, not a launch
        float hbk = floor_at(pc.p.x - f.x * 1.5f, pc.p.z - f.z * 1.5f, pc.p.y + 0.6f);
        float ball = pc.p.y + pc.vy * dt - 0.5f * GRAV * dt * dt;   // where the car would be flying freely
        if (g < ball - 0.08f && fabsf(vf) > 6) { pc.air = true; pc.vy -= GRAV * dt; pc.p.y = ball; }   // the ground falls away faster than the car drops
        else { pc.vy = clampf(vf * (g - hbk) / 1.5f, -30, 30); pc.p.y = g; }
    }
    if (!pc.air) {
        float yr = pc.p.y + 0.6f;
        float hf = floor_at(pc.p.x + f.x * 1.5f, pc.p.z + f.z * 1.5f, yr), hb3 = floor_at(pc.p.x - f.x * 1.5f, pc.p.z - f.z * 1.5f, yr);
        float hr = floor_at(pc.p.x + r.x * 0.9f, pc.p.z + r.z * 0.9f, yr), hl = floor_at(pc.p.x - r.x * 0.9f, pc.p.z - r.z * 0.9f, yr);
        float tp = atan2f(hf - hb3, 3.0f), tr = atan2f(hl - hr, 1.8f) + vl * 0.012f;
        pc.pitch += (tp - pc.pitch) * (1 - expf(-10 * dt));
        pc.roll += (tr - pc.roll) * (1 - expf(-10 * dt));
    }
    if (wd > 0.4f && pc.p.y < -0.6f) {   // really under the water, not jumping or on a bridge over it
        pc.water_t += dt;
        if (fabsf(vf) > 3 && frand() < dt * 30) prt_add(PK_SPLASH, vadd(pc.p, vmul(f, 2.2f)), V3(frange(-3, 3), frange(3, 7), frange(-3, 3)), 0.4f, 0.8f);
        if (pc.water_t > 2.5f) { respawn(); cover("Free Water Recovery Policy"); return; }
    } else pc.water_t = 0;
    if (!pc.onroad && !pc.air && fabsf(vf) > 8 && frand() < dt * 14) prt_add(PK_DUST, vsub(pc.p, vmul(f, 2.2f)), V3(frange(-1, 1), frange(0.5f, 1.5f), frange(-1, 1)), 0.9f, 0.9f);
    collide_objects();
    collide_vehicles();
    // Once the land around the treasure is made, make sure nothing solid stands on it and it is not in water. If it is, move it to the roadside nearby.
    if (chest.on && !chest.ok) {
        int ccx = (int)floorf(chest.p.x / CHUNK), ccz = (int)floorf(chest.p.z / CHUNK);
        float gh = ground_h(chest.p.x, chest.p.z);
        bool made = true, blocked = gh < 0.6f;
        for (int k = 0; k < 4; k++) if (fabsf(ground_h(chest.p.x + (k == 0 ? 4 : k == 1 ? -4 : 0), chest.p.z + (k == 2 ? 4 : k == 3 ? -4 : 0)) - gh) > 2.2f) blocked = true;   // too steep to drive up to
        for (int dz = -1; dz <= 1 && made; dz++) for (int dx = -1; dx <= 1 && made; dx++) {
            Chunk *c = chunk_get(ccx + dx, ccz + dz);
            if (!c) { made = false; break; }
            for (int i = 0; i < c->n; i++) {
                const Obj *o = &c->o[i];
                if (!o->alive || PT[o->type].cls == 3 || PT[o->type].cls == 4 || o->type == P_LOOT) continue;
                float r = (PT[o->type].crad > 0 ? PT[o->type].crad : lib[o->type][o->var].rad) * o->sc * 1.15f + 2.5f, ex = o->x - chest.p.x, ez = o->z - chest.p.z;
                if (ex * ex + ez * ez < r * r) blocked = true;
            }
        }
        if (made && !blocked) chest.ok = true;
        else if (made) {
            if (++chest.moves > 24) new_map();
            else {
                RoadHit rh;
                road_dist(chest.p.x, chest.p.z, &rh);
                float tx, tz;
                v3 rp;
                road_point(rh.axis, rh.idx, (!(rh.axis & 1) ? chest.p.z : chest.p.x) + frange(-40, 40), &rp, &tx, &tz);
                float off = frange(14, 30) * (frand() < 0.5f ? -1 : 1);
                float x = rp.x + tz * off, z = rp.z - tx * off;
                chest.p = V3(x, ground_h(x, z), z);
            }
        }
    }
    if (chest.on && fabsf(pc.p.x - chest.p.x) < 3.2f && fabsf(pc.p.z - chest.p.z) < 3.2f && fabsf(pc.p.y - chest.p.y) < 3) open_chest();
    player_W(pc.W);
}

// The saucer. Now and then a hovering saucer near the car wakes up, chases it and beams it up, then wanders the land carrying it.
// Press Handbrake or Fly to break free, or hit it with a rocket. While carried, steering turns the car, D-pad Up and Down tip it up and down, rockets fire where it points.
enum { UF_OFF, UF_CHASE, UF_BEAM, UF_CARRY, UF_LEAVE };
static struct { int st, var; v3 p, v, goal; float t, cool, pull; bool was_hand, mob; } ufo = {.cool = 25};   // mob: the ravens go after this one   // pull: 0 to 1, how far the car has dragged it down
static bool ufo_holds(void) { return ufo.st == UF_CARRY; }
// the top of anything tall near a point, so a low flight passes over it
static float top_near(float x, float z, float r) {
    float top = ground_h(x, z);
    int ccx = (int)floorf(x / CHUNK), ccz = (int)floorf(z / CHUNK);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        Chunk *c = chunk_get(ccx + dx, ccz + dz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            const Obj *o = &c->o[i];
            if (!o->alive || o->type == P_SAUCER) continue;
            const Model *md = &lib[o->type][o->var];
            float ex = o->x - x, ez = o->z - z, rr = md->rad * o->sc + r;
            if (ex * ex + ez * ez < rr * rr) top = fmaxf(top, o->y + md->hgt * o->sc * 1.35f);
        }
    }
    return top;
}
static void ufo_release(void) {   // the car drops at normal speed, and that landing does no harm
    pc.air = true; pc.vy = 0; soft_land = true;
    if (ufo_holds()) cover("Alien Abduction Covered");
    ufo.st = UF_LEAVE; ufo.t = 0;
}
static void ufo_wake(void) {
    int ccx = (int)floorf(pc.p.x / CHUNK), ccz = (int)floorf(pc.p.z / CHUNK);
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) {
        Chunk *c = chunk_get(ccx + dx, ccz + dz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            Obj *o = &c->o[i];
            if (!o->alive || o->type != P_SAUCER) continue;
            float ex = o->x - pc.p.x, ez = o->z - pc.p.z;
            if (ex * ex + ez * ez > 140 * 140) continue;
            o->alive = 0;   // it leaves its spot and comes back next time the land is made
            ufo.st = UF_CHASE; ufo.mob = frand() < 0.35f; ufo.var = o->var; ufo.p = V3(o->x, o->y, o->z); ufo.v = V3(0, 0, 0); ufo.t = 0;
            return;
        }
    }
}
static void ufo_steer_to(v3 goal, float top, float acc, float dt) {
    v3 d = vsub(goal, ufo.p);
    float l = sqrtf(vdot(d, d));
    v3 want = l > 0.1f ? vmul(d, fminf(top, l * 1.2f) / l) : V3(0, 0, 0);
    v3 dv = vsub(want, ufo.v);
    float m = sqrtf(vdot(dv, dv));
    if (m > acc * dt) dv = vmul(dv, acc * dt / m);
    ufo.v = vadd(ufo.v, dv);
    ufo.p = vadd(ufo.p, vmul(ufo.v, dt));
    float g = ground_h(ufo.p.x, ufo.p.z);
    if (ufo.p.y < g + 8) ufo.p.y = g + 8;
}
static void ufo_update(float dt, float tilt, float steer, bool hand) {   // tilt: D-pad Up 1, Down -1
    if (ufo.st == UF_OFF) {
        ufo.cool -= dt;
        if (ufo.cool <= 0 && !pc.dead) { ufo.cool = 3; ufo_wake(); }
        return;
    }
    ufo.t += dt;
    // break free: a press of Brake or Handbrake
    bool freed = hand && !ufo.was_hand && (ufo.st == UF_BEAM || ufo.st == UF_CARRY);
    ufo.was_hand = hand;
    // a rocket that comes close brings it down
    for (int i = 0; i < MAXRKT; i++) if (rkt[i].on && ufo.st != UF_LEAVE) {
        v3 d = vsub(rkt[i].p, ufo.p);
        if (vdot(d, d) < 6 * 6) {
            rkt[i].on = false;
            boom(ufo.p, 2.5f);
            add_mayhem(3000);
            if (ufo.st == UF_CARRY || ufo.st == UF_BEAM) ufo_release();
            ufo.st = UF_OFF; ufo.cool = frange(60, 120);
            return;
        }
    }
    float ph = sqrtf((ufo.p.x - pc.p.x) * (ufo.p.x - pc.p.x) + (ufo.p.z - pc.p.z) * (ufo.p.z - pc.p.z));
    switch (ufo.st) {
    case UF_CHASE:
        ufo_steer_to(vadd(vadd(pc.p, V3(0, 12, 0)), vmul(pc.vel, 0.6f)), 34, 14, dt);
        if (pc.dead || ph > 450 || ufo.t > 50) { ufo.st = UF_LEAVE; ufo.t = 0; }
        else if (ph < 5 && ufo.p.y - pc.p.y < 18) { ufo.st = UF_BEAM; ufo.t = 0; fly.on = false; ufo.pull = 0; }
        break;
    case UF_BEAM: {   // the car rises into the beam, and can still be torn loose
        ufo_steer_to(vadd(pc.p, V3(0, 12, 0)), 12, 10, dt);
        pc.air = true;
        pc.vy = fminf(pc.vy + 9 * dt + GRAV * dt, 5);
        pc.vel = vadd(pc.vel, vmul(vsub(V3(ufo.v.x, 0, ufo.v.z), pc.vel), fminf(1, dt * 2)));
        snprintf(msg2, sizeof msg2, "%s or Fly Breaks Free", touch_on() ? "Handbrake" : "Brake"); msg2_t = 0.5f;
        if (freed || ph > 14) { ufo_release(); break; }
        if (pc.p.y > ufo.p.y - 5) { ufo.st = UF_CARRY; ufo.t = 0; ufo.goal = pc.p; }
        break;
    }
    case UF_CARRY: {   // it wanders far and high, the car hanging below, steering turns the car to look around
        float gx = ufo.goal.x - ufo.p.x, gz = ufo.goal.z - ufo.p.z;
        if (gx * gx + gz * gz < 40 * 40) { float a = frange(0, 6.28f), d = frange(300, 800); ufo.goal = V3(ufo.p.x + sinf(a) * d, 0, ufo.p.z + cosf(a) * d); }
        // Looking far down while holding Down drags it toward the land, slowly, like a fight. Let go and it drifts back up.
        if (tilt < 0 && pc.pitch < -0.9f) ufo.pull = fminf(1, ufo.pull + 0.3f * dt);
        else ufo.pull = fmaxf(0, ufo.pull - 0.2f * dt);
        {   // about 30 m over the land, higher than flying usually goes but low enough to see what passes below, and over anything tall ahead
            v3 ah = vadd(ufo.p, vmul(V3(ufo.v.x, 0, ufo.v.z), 1.5f));
            float gh = ground_h(ufo.p.x, ufo.p.z), tall = fmaxf(top_near(ufo.p.x, ufo.p.z, 8), top_near(ah.x, ah.z, 8)) + 12;
            float hi = fmaxf(gh + 30 + 3 * sinf(ufo.t * 0.3f), tall), lo = fmaxf(gh + 9, tall);
            ufo.goal.y = hi - (hi - lo) * ufo.pull;
        }
        ufo_steer_to(ufo.goal, 20, 6, dt);
        pc.yaw += steer * 1.4f * dt;
        pc.p = vadd(ufo.p, V3(sinf(ufo.t * 0.9f) * 0.4f, -5, cosf(ufo.t * 0.7f) * 0.4f));
        pc.vel = V3(ufo.v.x, 0, ufo.v.z); pc.vy = 0; pc.air = true; pc.spd = 0;
        pc.pitch = clampf(pc.pitch + tilt * 1.1f * dt, -1.3f, 0.45f);   // D-pad Up and Down look up and down, rockets follow
        pc.roll += (sinf(ufo.t * 0.8f) * 0.06f - pc.roll) * dt;
        player_W(pc.W);
        snprintf(msg2, sizeof msg2, "%s or Fly Breaks Free", touch_on() ? "Handbrake" : "Brake"); msg2_t = 0.5f;
        if (ufo.mob && ufo.t > 7 && !freed) { ufo_release(); cover("Neighborhood Raven Watch Freed You"); break; }   // some saucers, the ravens drive it off
        if (freed || ufo.t > 75) ufo_release();
        break;
    }
    case UF_LEAVE:
        ufo_steer_to(vadd(ufo.p, V3(ufo.v.x, 60, ufo.v.z)), 40, 16, dt);
        if (ufo.t > 5) { ufo.st = UF_OFF; ufo.cool = frange(60, 120); }
        break;
    }
    if ((ufo.st == UF_BEAM || ufo.st == UF_CARRY) && frand() < dt * 14) {   // the beam: soft glowing mist drifting up from the car
        float k = frand();
        prt_add(PK_HAZE, vadd(vadd(pc.p, vmul(vsub(ufo.p, pc.p), k)), V3(frange(-1, 1), 0, frange(-1, 1))), V3(frange(-0.3f, 0.3f), 2.5f, frange(-0.3f, 0.3f)), 1.3f, 1.4f);
    }
}
// Flying: the car lifts off and hovers. Arrows or D-pad Up and Down tip the nose to move forward and back. Left and Right turn it
// on the spot while hovering still, and roll and bank it into a turn when moving. There is no direct turning. Gas climbs, Brake sinks.
// Let go and it levels itself and slows to a hover. It never goes below 2 m over the ground. Fly again to land, softly.
static void fly_toggle(void) {
    if (pc.dead) return;
    if (!fly.on && costs_on() && fuel_lvl() <= 0) { pop("No Gas to Fly"); return; }
    if (ufo_holds() || ufo.st == UF_BEAM) { ufo.st = UF_LEAVE; ufo.t = 0; fly.on = false; }   // Fly breaks free of a saucer and flies off
    fly.on = !fly.on;
    if (fly.on) {
        fly_fall = false;
        v3 f = V3(sinf(pc.yaw), 0, cosf(pc.yaw));
        fly.vf = vdot(pc.vel, f) * 0.6f; fly.vs = 0; fly.vy = 4;
        pc.air = true; pc.vy = 0;   // cruise stays on and holds the same speed in the air
        snprintf(msg2, sizeof msg2, "Flying, Hold Fly to Climb"); msg2_t = 2.5f;
    } else {
        pc.air = true; pc.vy = fly.vy * 0.3f; fly_fall = true; soft_land = false;
    }
}
// Fly Speed on the Car Tuning page: top speeds in the air, named for famous American jets of about that speed. Kept apart from the presets
#define NFLYSP 6
static const float FLY_MPH[NFLYSP] = {70, 440, 690, 1200, 1650, 2200};
static const char *const FLY_NAME[NFLYSP] = {"Hover", "A-10 Thunderbolt II", "F-86 Sabre", "F-35 Lightning II", "F-15 Eagle", "SR-71 Blackbird"};
static int fly_sp;
static const float FLY_BURN[NFLYSP] = {1.5f, 1.6f, 1.7f, 1.8f, 1.9f, 2.0f};   // gas for each km in the air, against 1 on the road
static void fly_update(float dt, float pitch_in, float roll_in, float climb, float sink) {
    if (costs_on()) {   // hovering still burns like slow driving, and an empty tank sets the car down softly
        float was = fuel_lvl(), m = fmaxf(8, sqrtf(fly.vf * fly.vf + fly.vs * fly.vs)) * FLY_BURN[fly_sp] * dt;
        fuel_put(was - m / (TANK_M * TANK_X[tank_ix()]));
        if (was >= 0.15f && fuel < 0.15f) cover("Gas Low, Fill Up at a Store");
        if (fuel <= 0) { cover("Out of Gas, Setting Down"); fly_toggle(); fly_fall = false; soft_land = true; return; }
    }
    float fs = FLY_MPH[fly_sp] / 70.0f;   // 70 mph is the first, the others are this many times faster
    float k = fminf(1, dt * 3);
    if (pc.cruise && pitch_in == 0) pitch_in = clampf(pc.cruise_v / (31.5f * fs), -1, 1);   // cruise tips the nose just enough to hold its speed, Up and Down still take over
    pc.pitch += (-pitch_in * 0.45f - pc.pitch) * k;
    // Hovering still, Left and Right turn on the spot like the car on the ground, with the same roll as a moving turn.
    // Moving at all, they roll, slide and bank into a turn exactly as before.
    float hov = clampf(1 - fabsf(fly.vf) / 2.5f, 0, 1);
    static float yr;
    pc.roll += (roll_in * 0.6f - pc.roll) * k;
    v3 f = V3(sinf(pc.yaw), 0, cosf(pc.yaw)), r = V3(f.z, 0, -f.x);
    fly.vf += (-pc.pitch * 70 * fs - fly.vf) * fminf(1, dt * (fs > 1 ? 0.8f : 1.2f));
    fly.vs += (pc.roll * 18 * (1 - hov) - fly.vs) * fminf(1, dt * 1.5f);
    fly.vy += ((climb - sink) * 9 - fly.vy) * fminf(1, dt * 2.5f);
    yr += (roll_in * 0.9f * hov - yr) * (1 - expf(-9 * dt));   // the same turn rate as turning on the spot on the ground
    pc.yaw += (yr + pc.roll * (fly.vf / (fabsf(fly.vf) + 8)) * 1.2f) * dt;
    pc.vel = vadd(vmul(f, fly.vf), vmul(r, fly.vs));
    pc.p = vadd(pc.p, vmul(pc.vel, dt));
    pc.p.y += fly.vy * dt;
    float g = floor_at(pc.p.x, pc.p.z, pc.p.y + 1) + 2;
    if (pc.p.y < g) { pc.p.y += (g - pc.p.y) * fminf(1, dt * 8); if (fly.vy < 0) fly.vy = 0; }
    float gt = ground_h(pc.p.x, pc.p.z) + 220;
    if (pc.p.y > gt) { pc.p.y = gt; if (fly.vy > 0) fly.vy = 0; }
    // bump off buildings, trees and the rest instead of passing through
    int ccx = (int)floorf(pc.p.x / CHUNK), ccz = (int)floorf(pc.p.z / CHUNK);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        Chunk *c = chunk_get(ccx + dx, ccz + dz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            const Obj *o = &c->o[i];
            if (!o->alive || PT[o->type].cls == 3 || PT[o->type].cls == 4) continue;
            const Model *md = &lib[o->type][o->var];
            float rad = (PT[o->type].crad > 0 ? PT[o->type].crad : md->rad * 0.8f) * o->sc + 1.2f, ex = pc.p.x - o->x, ez = pc.p.z - o->z, d2 = ex * ex + ez * ez;
            if (d2 > rad * rad || pc.p.y > obj_top(o) - 0.3f || above_roof(o, pc.p.y) || pc.p.y < o->y - 1) continue;   // only what is really as high as the car
            if (fs > 1 && (PT[o->type].cls == 0 || PT[o->type].cls == 1 || is_animal(o->type))) { obj_destroy((Obj *)o, pc.p, fminf(30, fabsf(fly.vf) * 0.1f)); continue; }   // at jet speeds small things break apart, animals run off, buildings still stop it
            float d = sqrtf(d2) + 1e-3f;
            pc.p.x = o->x + ex / d * rad; pc.p.z = o->z + ez / d * rad;
            float into = (pc.vel.x * -ex + pc.vel.z * -ez) / d;
            if (into > 6) { shake = fminf(1, shake + 0.3f); for (int s = 0; s < 10; s++) prt_add(PK_SPARK, pc.p, vadd(vmul(rnd_dir(), frange(4, 10)), V3(0, 3, 0)), 0.2f, frange(0.4f, 0.9f)); fly.vf *= 0.3f; fly.vs *= 0.3f; }
        }
    }
    pc.spd = fly.vf; pc.vy = 0; pc.air = true;
    player_W(pc.W);
    if (frand() < dt * 30) prt_add(PK_MIST, vadd(pc.p, mat_v(pc.W, V3(frange(-0.8f, 0.8f), 0, frange(-1.6f, 1.6f)))), V3(frange(-0.6f, 0.6f), frange(-2.2f, -1.0f), frange(-0.6f, 0.6f)), frange(0.8f, 1.3f), frange(1.6f, 2.6f));   // a glowing mist that falls away under the car
}
#include "gr_minds.inc"
// Giants: a really big animal out in the fields. When the car comes near it turns and runs off, then is gone in a cloud of dust.
#define NGIANT 4
static struct { Obj *o; uint32_t id; float t, dx, dz, gait; } giant[NGIANT];
static float gait_of(const Obj *o, float *phase) {   // how much this animal is running, 0 to 1, and how far through its stride it is
    int g = flee_find(o);
    if (g >= 0) { *phase = flee[g].gait; return fminf(1, flee[g].t0 + flee[g].t * 3 + 0.02f); }
    if (o->sc >= 3) for (g = 0; g < NGIANT; g++) if (giant[g].o == o && giant[g].id == o->id) { *phase = giant[g].gait; return fminf(1, giant[g].t * 2 + 0.02f); }
    const Mind *m = mind_find(o);
    if (m) { an_x.look = m->look + (m->ge == GE_SHAKE ? 0.35f * sinf(m->gt * 22) : 0); an_x.alert = m->up; an_x.tilt = m->tilt; an_x.dip = m->dip; an_x.walk = !(m->runs & 2); *phase = m->gait; return m->amt; }
    an_x.look = 0.5f * sinf(game_t * 0.23f + (o->id & 63)) * sinf(game_t * 0.09f + (o->id & 31));
    return 0;
}
static void giant_update(float dt) {
    int ccx = (int)floorf(pc.p.x / CHUNK), ccz = (int)floorf(pc.p.z / CHUNK);
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) {
        Chunk *c = chunk_get(ccx + dx, ccz + dz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            Obj *o = &c->o[i];
            if (!o->alive || o->sc < 3 || !is_animal(o->type) || flee_find(o) >= 0) continue;
            float ex = o->x - pc.p.x, ez = o->z - pc.p.z, d = sqrtf(ex * ex + ez * ez) + 0.01f;
            if (d > 40 + o->sc * 4) continue;   // it runs before you can reach it
            bool have = false;
            for (int g = 0; g < NGIANT; g++) if (giant[g].o == o && giant[g].id == o->id) have = true;
            if (have) continue;
            for (int g = 0; g < NGIANT; g++) if (!giant[g].o) { giant[g].o = o; giant[g].id = o->id; giant[g].t = 0; giant[g].gait = 0; giant[g].dx = ex / d; giant[g].dz = ez / d; break; }
        }
    }
    for (int g = 0; g < NGIANT; g++) {
        Obj *o = giant[g].o;
        if (!o) continue;
        if (!o->alive || o->id != giant[g].id) { giant[g].o = NULL; continue; }
        giant[g].t += dt;
        float sp = (4 + giant[g].t * 10) * o->sc * 0.5f;
        o->yaw += wrap_pi(atan2f(giant[g].dx, giant[g].dz) - o->yaw) * fminf(1, dt * 3);   // turns away, then runs
        { float sl = anim_stride(o->type, o->var); if (sl > 0) giant[g].gait += sp / (sl * o->sc) * dt; }
        o->x += giant[g].dx * sp * dt; o->z += giant[g].dz * sp * dt;
        o->y = ground_h(o->x, o->z);
        if (frand() < dt * 20) prt_add(PK_DUST, V3(o->x + frange(-1, 1) * o->sc, o->y + 0.3f * o->sc, o->z + frange(-1, 1) * o->sc), V3(frange(-2, 2), frange(1, 3), frange(-2, 2)), o->sc * frange(0.5f, 0.9f), frange(1.2f, 2.2f));
        if (giant[g].t > 1.8f) { float gt = giant[g].gait; animal_flee(o, pc.p); int f = flee_find(o); if (f >= 0) { flee[f].gait = gt; flee[f].t0 = 1; } giant[g].o = NULL; }   // keeps running until it is far out of sight
    }
}
static void world_update(float dt) {
    game_t += dt;
    for (int i = 0; i < MAXPEND; i++) {
        if (pend[i].power <= 0) continue;
        pend[i].t -= dt;
        if (pend[i].t > 0) continue;
        v3 p = pend[i].p;
        float pw = pend[i].power;
        pend[i].power = 0;
        boom(p, pw);
    }
    veh_update(dt);
    giant_update(dt);
    minds_update(dt);
    flee_update(dt);
    rockets_update(dt);
    debris_update(dt);
    prt_update(dt);
    if (shake > 0) shake = fmaxf(0, shake - dt * 1.6f);
    if (flash > 0) flash = fmaxf(0, flash - dt * 2.5f);
    if (msg_t > 0) msg_t -= dt;
    if (msg2_t > 0) msg2_t -= dt;
    {   // every half second: the four nearest stores. Coming up to one shows its name
        static float t;
        static uint32_t at_key;
        if ((t -= dt) <= 0) {
            t = 0.5f;
            static Site ss[160];
            int n = store_near(pc.p.x, pc.p.z, 4200, ss, 160);
            near_n = 0;
            if (nav_on) {   // at the store's front the Navigator is done
                float fx = nav_st.x + sinf(nav_st.yaw) * 10, fz = nav_st.z + cosf(nav_st.yaw) * 10, ax = pc.p.x - fx, az = pc.p.z - fz;
                if (ax * ax + az * az < 30 * 30) { char b[48]; nav_on = false; snprintf(b, sizeof b, "Arrived at %s", store_name(nav_st.x, nav_st.z)); pop(b); msg2_t = 3; at_key = nav_st.key; }
            }
            for (int k = 0; k < 4 && n > 0; k++) {
                int bi = 0; float bd = 1e18f;
                for (int i = 0; i < n; i++) { float d = (ss[i].x - pc.p.x) * (ss[i].x - pc.p.x) + (ss[i].z - pc.p.z) * (ss[i].z - pc.p.z); if (d < bd) { bd = d; bi = i; } }
                near_st[near_n++] = ss[bi];
                ss[bi] = ss[--n];
            }
        }
        if (near_n) {
            float dx = near_st[0].x - pc.p.x, dz = near_st[0].z - pc.p.z;
            if (dx * dx + dz * dz < 26 * 26) { if (at_key != near_st[0].key) { char b[48]; snprintf(b, sizeof b, "%s", store_name(near_st[0].x, near_st[0].z)); pop(b); msg2_t = 3; at_key = near_st[0].key;
                rgb_t zc = ZONE_COL[near_st[0].zone]; snprintf(msg3, sizeof msg3, "%s, %s", town_name(near_st[0].x, near_st[0].z), ZONE_NAME[near_st[0].zone]); msg3_col = rgb565(CR(zc), CG(zc), CB(zc)); } }   // the town and its kind under the store's name
            else if (dx * dx + dz * dz > 60 * 60 && at_key == near_st[0].key) at_key = 0;
        }
        store_check();
        seen_update();
    }
    if (chest.on && frand() < dt * 6) prt_add(PK_GLINT, vadd(chest.p, V3(frange(-0.6f, 0.6f), 1.2f, frange(-0.6f, 0.6f))), V3(0, frange(1, 3), 0), 0.25f, 0.7f);
    // a banner when the land changes
    BMix bm;
    biome_mix(pc.p.x, pc.p.z, &bm);
    if (bm.w[bm.dom] > 0.62f && bm.dom != cur_biome) {
        if (++biome_wait > 20) {
            cur_biome = bm.dom; biome_wait = 0;
        }
    } else biome_wait = 0;
}
