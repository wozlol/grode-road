// The world. It is made from the world number as you drive, so the same place always looks the same.
// Land: large biome cells blend into each other. Roads: a grid of winding roads, north to south every 1536 m and
// east to west every 1024 m. Near a road the ground follows the smooth base height, so the road climbs gentle hills while
// the land away from it can be rough. Things beside the road are made per 64 m chunk. Included by groderoad.c.

static uint32_t wseed = 777u;   // the world number, kept in the settings

// ---------- the World page: how the land is made. Each row has five steps, the middle one is normal.
enum { WO_HILLS, WO_CURVES, WO_RAMPS, WO_BRIDGES, WO_OBST, WO_TRAFFIC, WO_SCENERY, WO_AREA, WO_SAUCERS, WO_N };
static int wo[WO_N] = {2, 2, 2, 2, 2, 2, 2, 2, 2};
static bool wo_any_start = false;   // a new world starts in a city unless Start Area is Anywhere
static const float WO_VAL[WO_N][5] = {
    {0.3f, 0.65f, 1.0f, 1.5f, 2.2f},       // hills, height of the land
    {0.25f, 0.6f, 1.0f, 1.5f, 2.0f},       // road curves
    {0, 0.03f, 0.07f, 0.14f, 0.28f},       // ramps, chance in each piece of land near a road
    {0, 0.25f, 0.5f, 0.8f, 1.0f},          // bridges, chance at each crossing
    {0, 0.04f, 0.09f, 0.16f, 0.26f},       // things lying on the road
    {0, 0.4f, 1.0f, 1.35f, 1.7f},          // traffic
    {0.3f, 0.6f, 1.0f, 1.3f, 1.6f},        // scenery
    {500, 800, 1100, 1600, 2400},          // area size in meters
    {0, 0.02f, 0.05f, 0.1f, 0.18f},        // saucers
};
#define WOV(i) (WO_VAL[i][wo[i]])

enum { B_CITY, B_MOUNT, B_BEACH, B_PLAINS, B_DESERT, B_FOREST, NB };
static const char *const BNAME[NB] = {"City", "Mountains", "Beach", "Plains", "Desert", "Forest"};
typedef struct { float lift, roll, ridge, dune, blend; } BParam;
static const BParam BP[NB] = {
    {4, 0.4f, 0, 0, 14},    // city
    {36, 5, 62, 0, 34},     // mountains
    {-10, 1.0f, 0, 1.5f, 20},   // beach
    {2, 3.5f, 0, 0, 30},    // plains
    {6, 1.2f, 7, 6, 26},    // desert
    {9, 7, 5, 0, 24},       // forest
};
#define BCELL WOV(WO_AREA)
static int biome_cell(int ix, int iz) {
    if (ix == 0 && iz == 0 && !wo_any_start) return B_CITY;   // the drive starts in a city unless Start Area is Anywhere
    return (int)(hash3((uint32_t)ix, (uint32_t)iz, wseed * 7919u + 3u) % NB);
}
typedef struct { BParam p; float w[NB]; int dom; } BMix;
static void biome_mix(float x, float z, BMix *m) {
    float fx = x / BCELL, fz = z / BCELL, x0 = floorf(fx), z0 = floorf(fz);
    int ix = (int)x0, iz = (int)z0;
    float tx = smooth01(fx - x0), tz = smooth01(fz - z0);
    float w[4] = {(1 - tx) * (1 - tz), tx * (1 - tz), (1 - tx) * tz, tx * tz};
    int b[4] = {biome_cell(ix, iz), biome_cell(ix + 1, iz), biome_cell(ix, iz + 1), biome_cell(ix + 1, iz + 1)};
    memset(m, 0, sizeof *m);
    for (int i = 0; i < 4; i++) {
        const BParam *q = &BP[b[i]];
        m->p.lift += q->lift * w[i]; m->p.roll += q->roll * w[i]; m->p.ridge += q->ridge * w[i]; m->p.dune += q->dune * w[i]; m->p.blend += q->blend * w[i];
        m->w[b[i]] += w[i];
    }
    m->dom = 0;
    for (int i = 1; i < NB; i++) if (m->w[i] > m->w[m->dom]) m->dom = i;
}

// ---------- roads
#define NS_SP 1536.0f
#define EW_SP 1024.0f
#define ROAD_HW 4.4f
#define HWY_HW 8.2f   // a highway: two lanes each way
static inline bool road_is_hwy(int axis, int idx) { return axis == 0 ? ((idx % 3) + 3) % 3 == 1 : axis >= 4 && (idx & 7) < 4; }   // every third north to south road, and the beltways
// City streets: inside a city, straight streets fill in between the main roads, north to south every 219 m and east to
// west every 205 m. They are road kinds 2 and 3, and the numbers that fall on a main road are left out.
#define ST_NDIV 7
#define ST_EDIV 5
#define ST_NS (NS_SP / ST_NDIV)
#define ST_EW (EW_SP / ST_EDIV)
#define ST_EXT 0.42f   // how far from a city's middle the streets reach, in city squares
#define STREET_HW 3.6f
static inline bool street_on(float x, float z) {   // the middle of a city, where the streets are
    float fx = x / BCELL, fz = z / BCELL;
    int ix = (int)floorf(fx + 0.5f), iz = (int)floorf(fz + 0.5f);
    return fabsf(fx - ix) < ST_EXT && fabsf(fz - iz) < ST_EXT && biome_cell(ix, iz) == B_CITY;
}
static inline bool street_num_ns(int m) { return ((m % ST_NDIV) + ST_NDIV) % ST_NDIV != 0; }
static inline bool street_num_ew(int n) { return ((n % ST_EDIV) + ST_EDIV) % ST_EDIV != 0; }
static inline float road_hw(int axis, int idx) { return axis == 2 || axis == 3 ? STREET_HW : road_is_hwy(axis, idx) ? HWY_HW : ROAD_HW; }
static inline float road_extra(int axis, int idx) { return road_hw(axis, idx) - ROAD_HW; }   // how much wider than a plain road
static float ns_x(int k, float z) { return k * NS_SP + WOV(WO_CURVES) * 230 * fbm1(z * (1 / 900.0f) + k * 17.31f, 3, 0.42f, wseed + 51) + WOV(WO_CURVES) * 46 * vnoise(z * (1 / 170.0f) + k * 5.17f, wseed + 52); }
static float ew_z(int j, float x) { return j * EW_SP + WOV(WO_CURVES) * 160 * fbm1(x * (1 / 820.0f) + j * 11.73f, 3, 0.42f, wseed + 61) + WOV(WO_CURVES) * 34 * vnoise(x * (1 / 150.0f) + j * 3.31f, wseed + 62); }
#include "gr_loops.inc"
typedef struct { float d; int axis, idx; float side; } RoadHit;   // axis 0 runs north to south, 1 east to west, 2 and 3 city streets, 4 and 5 beltways and diagonals. An even axis is measured along z, an odd one along x. side 1 is to the right of the road's direction
static float road_dist_ex(float x, float z, RoadHit *rh, bool streets) {
    float best = 1e9f;
    int ba = 0, bi = 0;
    float bs = 1;
    int k0 = (int)floorf(x / NS_SP + 0.5f);
    for (int k = k0 - 1; k <= k0 + 1; k++) {
        float xc = ns_x(k, z);
        float ex = road_extra(0, k);
        if (fabsf(x - xc) - ex > best * 1.8f + 2) continue;
        float sl = (ns_x(k, z + 1) - ns_x(k, z - 1)) * 0.5f;
        float d = fabsf(x - xc) / sqrtf(1 + sl * sl) - ex;   // a highway's edge counts the same as a plain road's
        if (d < best) { best = d; ba = 0; bi = k; bs = x > xc ? 1 : -1; }
    }
    int j0 = (int)floorf(z / EW_SP + 0.5f);
    for (int j = j0 - 1; j <= j0 + 1; j++) {
        float zc = ew_z(j, x);
        if (fabsf(z - zc) > best * 1.8f + 2) continue;
        float sl = (ew_z(j, x + 1) - ew_z(j, x - 1)) * 0.5f;
        float d = fabsf(z - zc) / sqrtf(1 + sl * sl);
        if (d < best) { best = d; ba = 1; bi = j; bs = z > zc ? -1 : 1; }
    }
    xr_near(x, z);
    if (xr_any) for (int q = 0; q < 4; q++) for (int w = 0; w < 5; w++) {
        const XCity *c = xr_c[q];
        if (!xr_has(c, w)) continue;
        float s = xr_axis(w) == 4 ? z : x, o = xr_axis(w) == 4 ? x : z, more = w < 4 ? 40 : 0, ex = w < 4 ? HWY_HW - ROAD_HW : 0, sl;
        if (s < xr_lo(c, w) - more || s > xr_hi(c, w) + more || xr_box(c, w, o) > best * 2 + 24) continue;
        float f = xr_eval(c, w, s, &sl), d = fabsf(o - f) / sqrtf(1 + sl * sl) - ex;
        if (d < best) { best = d; ba = xr_axis(w); bi = xr_idx(c->ix, c->iz, w); bs = (o > f) == (ba == 4) ? 1 : -1; }
    }
    if (streets && street_on(x, z)) {   // a city street counts as narrower than a plain road
        float ex = STREET_HW - ROAD_HW;
        int m = (int)floorf(x / ST_NS + 0.5f), n = (int)floorf(z / ST_EW + 0.5f);
        if (street_num_ns(m)) { float d = fabsf(x - m * ST_NS) - ex; if (d < best) { best = d; ba = 2; bi = m; bs = x > m * ST_NS ? 1 : -1; } }
        if (street_num_ew(n)) { float d = fabsf(z - n * ST_EW) - ex; if (d < best) { best = d; ba = 3; bi = n; bs = z > n * ST_EW ? -1 : 1; } }
    }
    if (rh) { rh->d = best; rh->axis = ba; rh->idx = bi; rh->side = bs; }
    return best;
}
static float road_dist(float x, float z, RoadHit *rh) { return road_dist_ex(x, z, rh, true); }
static float road_dist_main(float x, float z, RoadHit *rh) { return road_dist_ex(x, z, rh, false); }   // main roads only, where traffic drives
// A point on a road and its direction of travel, from the road and the distance along it (z for north to south roads, x for the others).
static void road_point(int axis, int idx, float s, v3 *p, float *tx, float *tz);

// Traffic lights stand at crossings in the city, where neither road goes over the other. Each light runs a 24 second
// cycle: north to south green 9 s, yellow 3 s, then red while east to west has its turn. Each crossing starts at its own time.
static bool bridge_on(int k, int j);
static uint32_t tl_cache_key[64];
static int8_t tl_cache_v[64];
static float tl_cache_x[64], tl_cache_z[64];
static bool tl_at(int k, int j, float *xc, float *zc) {
    uint32_t key = hash3((uint32_t)k, (uint32_t)j, wseed * 7u + 3u + (uint32_t)(WOV(WO_CURVES) * 977)) | 1u;
    int ci = (int)(key & 63);
    if (tl_cache_key[ci] != key) {
        float z = ew_z(j, k * NS_SP), x = ns_x(k, z);
        z = ew_z(j, x); x = ns_x(k, z);
        BMix m;
        biome_mix(x, z, &m);
        tl_cache_key[ci] = key; tl_cache_x[ci] = x; tl_cache_z[ci] = z;
        tl_cache_v[ci] = (int8_t)(m.dom == B_CITY && m.w[B_CITY] > 0.55f && !bridge_on(k, j));
    }
    if (xc) *xc = tl_cache_x[ci];
    if (zc) *zc = tl_cache_z[ci];
    return tl_cache_v[ci];
}
static float tl_clock;   // seconds of play, the traffic lights run on it
// Where two main roads meet on the level, the crossing in the middle of each.
static uint32_t xp_key[64];
static float xp_x[64], xp_z[64];
static void xing_pos(int k, int j, float *xc, float *zc) {   // kept for the 64 crossings looked at last, the lookup runs every frame
    uint32_t key = hash3((uint32_t)k, (uint32_t)j, wseed * 5u + 11u + (uint32_t)(WOV(WO_CURVES) * 977)) | 1u;
    int ci = (int)(key & 63);
    if (xp_key[ci] != key) {
        float z = ew_z(j, k * NS_SP), x = ns_x(k, z);
        z = ew_z(j, x); x = ns_x(k, z);
        xp_key[ci] = key; xp_x[ci] = x; xp_z[ci] = z;
    }
    *xc = xp_x[ci]; *zc = xp_z[ci];
}
// How a crossing is run, for the road coming in: XG_STOP it has a stop line (a light or a stop sign), XG_WALK crosswalks.
// Two plain roads in the country are a four way stop. A plain road meeting a highway stops for it, the highway goes on.
// City streets get crosswalks and no line.
enum { XG_STOP = 1, XG_WALK = 2, XG_SIGN = 4 };
// The crossing nearest s on a road, within 40 m: where it is along the road, how wide the other road is, and how it is run.
static void road_xz(int axis, int idx, float s, float *x, float *z, float *sl) {   // where a main road, beltway or diagonal is at s, and its slope
    if (axis >= 4) { float v = xr_at(idx, s, sl); *x = axis == 4 ? v : s; *z = axis == 4 ? s : v; }
    else if (axis & 1) { *x = s; *z = axis == 1 ? ew_z(idx, s) : idx * ST_EW; *sl = axis == 1 ? (ew_z(idx, s + 1) - ew_z(idx, s - 1)) * 0.5f : 0; }
    else { *z = s; *x = axis == 0 ? ns_x(idx, s) : idx * ST_NS; *sl = axis == 0 ? (ns_x(idx, s + 1) - ns_x(idx, s - 1)) * 0.5f : 0; }
}
static bool xing_find(int axis, int idx, float s, float *sc, float *ohw, int *how) {
    float best = 40; bool got = false;
#define XG_CAND(c, w, h) do { float d_ = fabsf((c) - s); if (d_ < best) { best = d_; *sc = (c); *ohw = (w); *how = (h); got = true; } } while (0)
    if (axis == 0) {
        int j = (int)floorf(s / EW_SP + 0.5f); float xc, zc;
        if (fabsf(s - j * EW_SP) < 400 && !bridge_on(idx, j)) {
            xing_pos(idx, j, &xc, &zc);
            bool tl = tl_at(idx, j, NULL, NULL);
            XG_CAND(zc, ROAD_HW, tl ? XG_STOP | XG_WALK : road_is_hwy(0, idx) ? 0 : XG_STOP | XG_SIGN);
        }
        float x = ns_x(idx, s); int n = (int)floorf(s / ST_EW + 0.5f);
        if (street_num_ew(n) && street_on(x, n * ST_EW)) XG_CAND(n * ST_EW, STREET_HW, XG_WALK);
    } else if (axis == 1) {
        int k = (int)floorf(s / NS_SP + 0.5f); float xc, zc;
        if (fabsf(s - k * NS_SP) < 500 && !bridge_on(k, idx)) {
            xing_pos(k, idx, &xc, &zc);
            bool tl = tl_at(k, idx, NULL, NULL);
            XG_CAND(xc, road_hw(0, k), tl ? XG_STOP | XG_WALK : XG_STOP | XG_SIGN);
        }
        float z = ew_z(idx, s); int m = (int)floorf(s / ST_NS + 0.5f);
        if (street_num_ns(m) && street_on(m * ST_NS, z)) XG_CAND(m * ST_NS, STREET_HW, XG_WALK);
    } else if (axis == 2) {
        float x = idx * ST_NS; int n = (int)floorf(s / ST_EW + 0.5f), j = (int)floorf(s / EW_SP + 0.5f);
        if (street_num_ew(n) && street_on(x, n * ST_EW)) XG_CAND(n * ST_EW, STREET_HW, XG_WALK);
        XG_CAND(ew_z(j, x), ROAD_HW, XG_WALK);
    } else if (axis == 3) {
        float z = idx * ST_EW; int m = (int)floorf(s / ST_NS + 0.5f), k = (int)floorf(s / NS_SP + 0.5f);
        if (street_num_ns(m) && street_on(m * ST_NS, z)) XG_CAND(m * ST_NS, STREET_HW, XG_WALK);
        XG_CAND(ns_x(k, z), road_hw(0, k), XG_WALK);
    }
    {   // where a beltway or a diagonal is part of it: a slanted crossing is longer along the road
        float x, z, sl; road_xz(axis, idx, s, &x, &z, &sl);
        xr_near(x, z);
        if (xr_any) for (int k = 0; k < 4; k++) for (int i = 0; i < xr_c[k]->nc; i++) {
            const XCity *c = xr_c[k]; const XCross *q = &c->c[i]; int me = xr_idx(c->ix, c->iz, q->w), ma = xr_axis(q->w);
            if (fabsf(q->x - x) + fabsf(q->z - z) > 90) continue;
            bool self = axis == ma && idx == me, other = axis == q->oaxis && idx == q->oidx;
            if (!self && !other) continue;
            bool st = xc_stop(c, q, other), street = q->oaxis == 2 || q->oaxis == 3;
            float w = (road_hw(self ? q->oaxis : ma, self ? q->oidx : me) + road_hw(axis, idx) * q->cs) / q->sn / sqrtf(1 + sl * sl);
            XG_CAND(self ? q->s : q->so, w, st ? XG_STOP | XG_SIGN : street && q->w == 4 ? XG_WALK : 0);
        }
    }
#undef XG_CAND
    return got;
}
static int tl_state(int k, int j, int axis) {   // 0 green, 1 yellow, 2 red, for traffic on that road
    float t = fmodf(tl_clock + (hash3((uint32_t)k, (uint32_t)j, 991u) % 2400) * 0.01f, 24.0f);
    if (axis == 1) t = fmodf(t + 12, 24.0f);
    return t < 9 ? 0 : t < 12 ? 1 : 2;
}

// ---------- ground height
// The smooth land the roads follow: long rises plus shorter crests that throw the car into the air at speed.
static float base_h(float x, float z, const BMix *m) {
    return WOV(WO_HILLS) * (15 * fbm2(x * (1 / 620.0f), z * (1 / 620.0f), 2, wseed + 11) + 7 * fbm2(x * (1 / 190.0f), z * (1 / 190.0f), 2, wseed + 13)) + m->p.lift;
}
static float detail_h(float x, float z, const BMix *m) {
    float d = 0;
    float hm = WOV(WO_HILLS);
    if (m->p.roll > 0.05f) d += hm * m->p.roll * fbm2(x * (1 / 105.0f), z * (1 / 105.0f), 2, wseed + 21);
    if (m->p.ridge > 0.5f) {
        float r = 0, a = 1, n = 0, fx = x * (1 / 300.0f), fz = z * (1 / 300.0f);
        for (int o = 0; o < 3; o++) { float v = 1 - fabsf(vnoise2(fx, fz, wseed + 31 + o)); r += v * v * a; n += a; a *= 0.5f; fx *= 2.1f; fz *= 2.1f; }
        d += hm * m->p.ridge * (r / n - 0.2f);
    }
    if (m->p.dune > 0.3f) d += hm * m->p.dune * (0.5f + 0.5f * sinf(x * 0.05f + z * 0.018f + 4 * vnoise2(x * (1 / 160.0f), z * (1 / 160.0f), wseed + 41)));
    return d;
}
static inline float road_level(float b) { return b < 1.5f ? 1.5f : b; }

// Bridges: at some crossings the east to west road climbs over the north to south one. It rises over BR_RUN meters,
// stays up BR_FLAT meters either side of the crossing, and the land beside it is raised into an embankment, except
// in a cut where the lower road passes under.
#define BR_H 8.5f
#define BR_FLAT 24.0f
#define BR_RUN 110.0f
#define BR_CUT 10.0f   // the lower road keeps its own level this far either side of its middle, then the land rises over BR_SLOPE
#define BR_SLOPE 6.0f
static bool bridge_on(int k, int j) {
    if (WOV(WO_BRIDGES) <= 0) return false;
    return (hash3((uint32_t)k, (uint32_t)j, wseed * 131u + 9u) & 0xFFFF) < (uint32_t)(WOV(WO_BRIDGES) * 65535);
}
// The lift of road j at x, and the crossing it belongs to.
static float lift_ew(int j, float x, float *xc_out, float *zc_out) {
    if (WOV(WO_BRIDGES) <= 0) return 0;
    int k = (int)floorf(x / NS_SP + 0.5f);
    float zc = ew_z(j, x), xc = ns_x(k, zc);
    if (fabsf(x - xc) > BR_FLAT + BR_RUN + 60) return 0;
    if (!bridge_on(k, j)) return 0;
    zc = ew_z(j, xc); xc = ns_x(k, zc);
    if (xc_out) *xc_out = xc;
    if (zc_out) *zc_out = zc;
    float s = fabsf(x - xc);
    if (s > BR_FLAT + BR_RUN) return 0;
    return BR_H * (1 - smooth01((s - BR_FLAT) / BR_RUN));
}
// How much the land at a point is raised by a bridge's embankment.
static float bank_lift(float x, float z) {
    if (WOV(WO_BRIDGES) <= 0) return 0;
    int j = (int)floorf(z / EW_SP + 0.5f);
    float dE = fabsf(z - ew_z(j, x));
    if (dE > 26) return 0;
    float xc, zc, L = lift_ew(j, x, &xc, &zc);
    if (L <= 0) return 0;
    int k = (int)floorf(xc / NS_SP + 0.5f);
    float dN = fabsf(x - ns_x(k, z)) - road_extra(0, k);   // a highway passing under gets a wider cut
    return L * smooth01((dN - BR_CUT) / BR_SLOPE) * (1 - smooth01((dE - 6) / 18));
}
static float ground_h_m(float x, float z, const BMix *m) {
    float b = base_h(x, z, m);
    float d = road_dist(x, z, NULL);
    float dip = 0.9f * (1 - smooth01((d - ROAD_HW - 0.3f) / 2.6f));   // the land dips just under the raised road and its shoulders
    float near = road_level(b) + bank_lift(x, z) - dip;
    float mask = smooth01((d - 7.0f) / m->p.blend);
    if (mask <= 0) return near;
    return lerpf(near, b + detail_h(x, z, m), mask);
}
static float ground_h(float x, float z) { BMix m; biome_mix(x, z, &m); return ground_h_m(x, z, &m); }
static float road_h(float x, float z) { BMix m; biome_mix(x, z, &m); return road_level(base_h(x, z, &m)); }
// What the car stands on, water counts as a floor just under the surface

// Where two roads cross on a slope, the lesser one takes the height of the other across its width, so they meet flush.
static float meet_h(float h, float x, float z, float qx, float qz, float ox, float oz, float hw) {
    float e = fabsf((x - qx) * oz - (z - qz) * ox), w = 1 - smooth01((e - hw - 1) / 14), al = (x - qx) * ox + (z - qz) * oz;
    return w <= 0 || fabsf(al) > 30 ? h : lerpf(h, road_h(qx + ox * al, qz + oz * al), w);
}
static float xr_level(int axis, int idx, float x, float z, float h) {
    xr_near(x, z);
    if (xr_any) for (int k = 0; k < 4; k++) for (int i = 0; i < xr_c[k]->nc; i++) {
        const XCross *q = &xr_c[k]->c[i];
        if (fabsf(q->x - x) + fabsf(q->z - z) > 45) continue;
        int ma = xr_axis(q->w), me = xr_idx(xr_c[k]->ix, xr_c[k]->iz, q->w); bool self = axis == ma && idx == me, other = axis == q->oaxis && idx == q->oidx;
        if (!self && !other) continue;
        bool less = q->end || road_rank(ma, me) <= road_rank(q->oaxis, q->oidx);   // the beltway or diagonal is the lesser one
        if (self && less) h = meet_h(h, x, z, q->x, q->z, q->ox, q->oz, road_hw(q->oaxis, q->oidx));
        else if (other && !less) h = meet_h(h, x, z, q->x, q->z, q->tx, q->tz, road_hw(ma, me));
    }
    return h;
}
static void road_point_at(int axis, int idx, float s, v3 *p, float *tx, float *tz);
static void road_point(int axis, int idx, float s, v3 *p, float *tx, float *tz) {
    road_point_at(axis, idx, s, p, tx, tz);
    if (axis == 1) {   // and where it crosses a north to south road on the level
        int k = (int)floorf(s / NS_SP + 0.5f); float xc, zc;
        if (!bridge_on(k, idx)) { xing_pos(k, idx, &xc, &zc); if (fabsf(xc - s) < 45) { float d = (ns_x(k, zc + 1) - ns_x(k, zc - 1)) * 0.5f, l = sqrtf(1 + d * d); p->y = meet_h(p->y, p->x, p->z, xc, zc, d / l, 1 / l, road_hw(0, k)); } }
    }
    p->y = xr_level(axis, idx, p->x, p->z, p->y);
}
static void road_point_at(int axis, int idx, float s, v3 *p, float *tx, float *tz) {
    if (axis >= 4) { float x, z, d; road_xz(axis, idx, s, &x, &z, &d); float l = sqrtf(1 + d * d); *p = V3(x, road_h(x, z), z); *tx = axis == 4 ? d / l : 1 / l; *tz = axis == 4 ? 1 / l : d / l; return; }
    if (axis == 2) { float x = idx * ST_NS; *p = V3(x, road_h(x, s), s); *tx = 0; *tz = 1; return; }
    if (axis == 3) { float z = idx * ST_EW; *p = V3(s, road_h(s, z), z); *tx = 1; *tz = 0; return; }
    if (axis == 0) {
        float x = ns_x(idx, s), d = (ns_x(idx, s + 1) - ns_x(idx, s - 1)) * 0.5f, l = sqrtf(1 + d * d);
        *p = V3(x, road_h(x, s), s); *tx = d / l; *tz = 1 / l;
    } else {
        float z = ew_z(idx, s), d = (ew_z(idx, s + 1) - ew_z(idx, s - 1)) * 0.5f, l = sqrtf(1 + d * d);
        *p = V3(s, road_h(s, z) + lift_ew(idx, s, NULL, NULL), z); *tx = 1 / l; *tz = d / l;
    }
}

// Roads sit a little above the land on a low bank, with gravel shoulders sloping down, so the land never cuts through them.
#define ROAD_LIFT 0.3f
static float road_top_one(int axis, int idx, float x, float z, float yref) {
    float s = !(axis & 1) ? z : x, tx, tz;
    v3 p;
    road_point(axis, idx, s, &p, &tx, &tz);
    float d = fabsf((x - p.x) * tz - (z - p.z) * tx), hw = road_hw(axis, idx);   // across the road
    if (d > hw + 2.6f) return -1e9f;
    float h = p.y + ROAD_LIFT - fmaxf(0, d - hw) * 0.42f;
    return yref > h - 1.5f ? h : -1e9f;
}
static float road_top(float x, float z, float yref) {   // the highest road surface or shoulder at a point that the height yref can stand on
    int k = (int)floorf(x / NS_SP + 0.5f), j = (int)floorf(z / EW_SP + 0.5f);
    float a = fabsf(x - ns_x(k, z)) < road_hw(0, k) + 4 ? road_top_one(0, k, x, z, yref) : -1e9f;
    float b = fabsf(z - ew_z(j, x)) < ROAD_HW + 4 ? road_top_one(1, j, x, z, yref) : -1e9f;
    float r = a > b ? a : b;
    if (street_on(x, z)) {
        int m = (int)floorf(x / ST_NS + 0.5f), n = (int)floorf(z / ST_EW + 0.5f);
        if (street_num_ns(m) && fabsf(x - m * ST_NS) < STREET_HW + 4) { float h = road_top_one(2, m, x, z, yref); if (h > r) r = h; }
        if (street_num_ew(n) && fabsf(z - n * ST_EW) < STREET_HW + 4) { float h = road_top_one(3, n, x, z, yref); if (h > r) r = h; }
    }
    xr_near(x, z);
    if (xr_any) for (int q = 0; q < 4; q++) for (int w = 0; w < 5; w++) {
        const XCity *c = xr_c[q];
        if (!xr_has(c, w)) continue;
        float s = xr_axis(w) == 4 ? z : x, sl, more = w < 4 ? 20 : 0;
        if (s < xr_lo(c, w) - more || s > xr_hi(c, w) + more) continue;
        if (xr_box(c, w, xr_axis(w) == 4 ? x : z) > 26 || fabsf((xr_axis(w) == 4 ? x : z) - xr_eval(c, w, s, &sl)) > 26) continue;
        float h = road_top_one(xr_axis(w), xr_idx(c->ix, c->iz, w), x, z, yref); if (h > r) r = h;
    }
    return r;
}
// The top of a raised road at a point, or a very low number where there is none.
static float deck_h(float x, float z) {
    if (WOV(WO_BRIDGES) <= 0) return -1e9f;
    int j = (int)floorf(z / EW_SP + 0.5f);
    float zr = ew_z(j, x);
    if (fabsf(z - zr) > ROAD_HW + 1.5f) return -1e9f;
    float L = lift_ew(j, x, NULL, NULL);
    if (L < 0.3f) return -1e9f;
    return road_h(x, zr) + L;
}

// ---------- ground colors
static inline bool woods_at(float x, float z) { return vnoise2(x / 700, z / 700, wseed + 61) > 0.05f; }
static inline bool savanna_at(float x, float z) { return vnoise2(x / 800, z / 800, wseed + 67) > 0.1f; }   // big patches of the desert land are golden grass savanna
static rgb_t ground_color(int ix, int iz, float cx, float cz, int dom) {
    uint32_t h = hash3((uint32_t)ix, (uint32_t)iz, wseed + 99);
    float j = ((h & 255) / 255.0f - 0.5f) * 0.12f;
    rgb_t c;
    switch (dom) {
    case B_CITY: c = (h >> 8) % 5 == 0 ? C3(96, 132, 80) : C3(150, 150, 144); break;
    case B_MOUNT: {   // pine green with lighter meadows and now and then a patch of wildflowers
        float m = vnoise2(cx / 90, cz / 90, wseed + 31);
        c = m > 0.35f ? ((h >> 12) % 9 == 0 ? C3(170, 120, 190) : C3(112, 156, 78)) : C3(78, 118, 66);
        break;
    }
    case B_BEACH: c = C3(222, 204, 150); break;
    case B_PLAINS: {   // farm fields: rows of different widths, each field its own crop
        int row = (int)floorf(cz / 56);
        float w = 36 + (hash2((uint32_t)row, wseed + 5) % 5) * 14;   // 36 to 92 m wide in this row
        uint32_t f = hash3((uint32_t)(int)floorf((cx + row * 23.0f) / w), (uint32_t)row, wseed + 7) % 16;
        static const rgb_t FIELD[16] = {C3(118, 168, 72), C3(140, 178, 70), C3(206, 184, 96), C3(148, 112, 80), C3(104, 152, 64), C3(226, 196, 60),
                                        C3(170, 196, 90), C3(120, 92, 70), C3(218, 210, 150), C3(92, 140, 60), C3(150, 120, 190), C3(196, 80, 64),
                                        C3(236, 214, 80), C3(132, 160, 96), C3(184, 150, 90), C3(110, 170, 110)};
        c = FIELD[f];   // greens, wheat, plowed earth, sunflowers, lavender and poppies
        if (((ix + iz) & 1) && (f == 3 || f == 7)) c = cscale(c, 0.9f);   // furrows
        break;
    }
    case B_DESERT: {   // sand with paler drifts and red rock flats, or golden savanna grass with red earth
        float m = vnoise2(cx / 120, cz / 120, wseed + 41);
        if (savanna_at(cx, cz)) { static const rgb_t SV[4] = {C3(204, 176, 96), C3(190, 164, 86), C3(176, 160, 92), C3(212, 186, 110)}; c = m > 0.45f ? C3(178, 112, 72) : SV[(h >> 9) & 3]; break; }
        c = m > 0.4f ? C3(196, 112, 78) : m < -0.35f ? C3(236, 212, 168) : C3(222, 170, 110);
        break;
    }
    default: {   // forest floor with clearings, fallen leaves in the autumn woods
        float m = vnoise2(cx / 70, cz / 70, wseed + 51);
        if (woods_at(cx, cz)) { static const rgb_t LF[4] = {C3(150, 104, 52), C3(176, 140, 62), C3(104, 120, 58), C3(160, 80, 46)}; c = LF[(h >> 9) & 3]; if (m > 0.45f) c = C3(120, 150, 70); }
        else c = m > 0.45f ? C3(96, 140, 70) : C3(54, 98, 52);
        break;
    }
    }
    return cscale(c, 1 + j);
}

// ---------- the things in the world
enum { P_PINE, P_TREE, P_PALM, P_CACTUS, P_ROCK, P_BOULDER, P_MESA, P_BLDG, P_HOUSE, P_BARN, P_SILO, P_HAY, P_FENCE, P_SIGN, P_POLE, P_LAMP,
       P_BOARD, P_PUMP, P_FUEL, P_WTOWER, P_UMBR, P_LIFEG, P_SHACK, P_CABIN, P_LOGS, P_DERRICK, P_MAILBOX, P_HYDRANT, P_CONE, P_BARREL,
       P_RANGER, P_SAUCER, P_PARKED, P_PARKBOAT, P_BUSSTOP, P_WINDMILL, P_TUMBLE, P_LOOT, P_RAMP, P_BRIDGE, P_BIRCH, P_AUTUMN, P_YUCCA, P_JOSHUA, P_GARAGE,
       P_COW, P_SHEEP, P_HORSE, P_GOAT, P_PIG, P_DEER, P_RABBIT, P_DOG, P_CAT, P_LIZARD, P_OSTRICH, P_CAMEL, P_LLAMA, P_BEAR, P_ZEBRA, P_GIRAFFE, P_ELEPHANT,
       P_FFENCE, P_PRIZE, P_BIRD, P_ACACIA, P_STORE, P_TLIGHT, P_FOUNTAIN, P_PLANTER, P_DUMPSTER, P_GANTRY, P_COUNT };
static inline bool is_animal(int t) { return t >= P_COW && t <= P_ELEPHANT; }
static inline bool is_plant(int t) { return t == P_ACACIA || t == P_PINE || t == P_TREE || t == P_PALM || t == P_CACTUS || t == P_BIRCH || t == P_AUTUMN || t == P_YUCCA || t == P_JOSHUA; }
// crad: the collision radius when the model's own is too big, like a tree crown. cls: 0 breaks at a touch, 1 breaks when hit fast, 2 stops the car,
// 3 is driven over (ramps), 4 is a bridge, never broken, only its pillars stop the car.
// boom: how big the blast when it is destroyed. pts: mayhem points. lod: how far it is drawn.
typedef struct { float crad, hgt; int16_t hp; uint8_t cls, boom; uint16_t pts, lod; } PType;
static const PType PT[P_COUNT] = {
    [P_PINE] = {0.5f, 9, 40, 1, 0, 60, 240}, [P_BIRCH] = {0.35f, 9, 30, 1, 0, 60, 240}, [P_AUTUMN] = {0.5f, 8, 40, 1, 0, 60, 240}, [P_YUCCA] = {0.4f, 2, 10, 0, 0, 30, 170}, [P_JOSHUA] = {0.5f, 6, 30, 1, 0, 50, 220}, [P_TREE] = {0.5f, 8, 40, 1, 0, 60, 240}, [P_PALM] = {0.4f, 8, 30, 1, 0, 60, 240},
    [P_CACTUS] = {0.5f, 4, 10, 0, 0, 40, 170}, [P_ROCK] = {0, 1.6f, 50, 1, 0, 50, 150}, [P_BOULDER] = {0, 5, 180, 2, 0, 250, 380},
    [P_MESA] = {0, 30, 700, 2, 0, 2500, 700}, [P_BLDG] = {0, 20, 500, 2, 0, 1500, 560}, [P_HOUSE] = {0, 6, 220, 2, 0, 600, 420},
    [P_BARN] = {0, 8, 260, 2, 0, 800, 460}, [P_SILO] = {0, 14, 220, 2, 1, 700, 460}, [P_HAY] = {0, 1.4f, 6, 0, 0, 30, 150},
    [P_FENCE] = {0, 1.2f, 4, 0, 0, 20, 120}, [P_SIGN] = {0.3f, 3, 4, 0, 0, 30, 130}, [P_POLE] = {0.3f, 9, 25, 1, 0, 80, 200},
    [P_LAMP] = {0.25f, 7, 12, 1, 0, 60, 160}, [P_BOARD] = {0, 9, 60, 1, 0, 300, 380}, [P_PUMP] = {0, 2, 8, 0, 2, 500, 170},
    [P_FUEL] = {0, 3.5f, 30, 1, 3, 900, 320}, [P_WTOWER] = {0, 16, 180, 2, 1, 900, 480}, [P_UMBR] = {0.3f, 2.4f, 3, 0, 0, 25, 120},
    [P_LIFEG] = {0, 4, 30, 1, 0, 200, 260}, [P_SHACK] = {0, 3.5f, 70, 1, 0, 300, 320}, [P_CABIN] = {0, 5, 140, 2, 0, 500, 380},
    [P_LOGS] = {0, 1.2f, 30, 1, 0, 80, 150}, [P_DERRICK] = {0, 14, 120, 2, 2, 1200, 480}, [P_MAILBOX] = {0.25f, 1.2f, 2, 0, 0, 15, 90},
    [P_HYDRANT] = {0.25f, 0.8f, 2, 0, 0, 20, 90}, [P_CONE] = {0.3f, 0.7f, 1, 0, 0, 10, 100}, [P_BARREL] = {0.4f, 1.0f, 4, 0, 1, 150, 120},
    [P_RANGER] = {0, 12, 120, 2, 0, 700, 440}, [P_SAUCER] = {0, 2.5f, 60, 1, 3, 3000, 650}, [P_PARKED] = {0, 1.5f, 40, 1, 1, 250, 200},
    [P_PARKBOAT] = {0, 2.0f, 50, 1, 1, 400, 280}, [P_BUSSTOP] = {0, 2.6f, 18, 1, 0, 120, 150}, [P_WINDMILL] = {0, 12, 60, 1, 0, 500, 420},
    [P_TUMBLE] = {0.4f, 0.8f, 1, 0, 0, 10, 100}, [P_LOOT] = {0.9f, 1, 1, 0, 0, 0, 200},
    [P_RAMP] = {0, 2, 60, 3, 0, 300, 420}, [P_BRIDGE] = {0, 10, 30000, 4, 0, 0, 900}, [P_GARAGE] = {0, 14, 30000, 3, 0, 0, 620},
    [P_COW] = {0.9f, 1.8f, 1, 0, 0, 0, 170}, [P_SHEEP] = {0.6f, 1.1f, 1, 0, 0, 0, 150}, [P_HORSE] = {0.8f, 2.4f, 1, 0, 0, 0, 170}, [P_GOAT] = {0.5f, 1.2f, 1, 0, 0, 0, 140},
    [P_PIG] = {0.6f, 0.9f, 1, 0, 0, 0, 140}, [P_DEER] = {0.6f, 2, 1, 0, 0, 0, 170}, [P_RABBIT] = {0.3f, 0.5f, 1, 0, 0, 0, 90},
    [P_DOG] = {0.4f, 0.8f, 1, 0, 0, 0, 120}, [P_CAT] = {0.4f, 0.7f, 1, 0, 0, 0, 120}, [P_LIZARD] = {0.5f, 0.5f, 1, 0, 0, 0, 120}, [P_OSTRICH] = {0.5f, 2.4f, 1, 0, 0, 0, 180},
    [P_CAMEL] = {0.8f, 2.3f, 1, 0, 0, 0, 200}, [P_LLAMA] = {0.5f, 1.9f, 1, 0, 0, 0, 170}, [P_BEAR] = {0.7f, 1.4f, 1, 0, 0, 0, 170}, [P_ZEBRA] = {0.7f, 2.0f, 1, 0, 0, 0, 180},
    [P_GIRAFFE] = {0.8f, 5.2f, 1, 0, 0, 0, 260}, [P_ELEPHANT] = {1.4f, 3.2f, 1, 0, 0, 0, 260}, [P_ACACIA] = {0.5f, 7, 40, 1, 0, 60, 260}, [P_FFENCE] = {0, 1.3f, 4, 0, 0, 20, 130},
    [P_PRIZE] = {1.0f, 2, 1, 0, 0, 0, 260}, [P_BIRD] = {0, 0.3f, 1, 0, 0, 0, 0}, [P_STORE] = {0, 9, 30000, 2, 0, 0, 900}, [P_TLIGHT] = {0.25f, 6, 12, 1, 0, 60, 300}, [P_GANTRY] = {0.3f, 8, 400, 2, 0, 0, 700}, [P_FOUNTAIN] = {2.6f, 3, 40, 1, 0, 200, 260}, [P_PLANTER] = {0.8f, 1.1f, 3, 0, 0, 20, 130},
    [P_DUMPSTER] = {1.1f, 1.6f, 8, 0, 0, 60, 170},
};
#define GA_L 32.0f   // a parking garage: length, width, level height and the ramp lane on one long side
#define GA_W 20.0f
#define GA_H 3.4f
#define GA_RW 5.0f
static uint8_t garage_n[8];
typedef struct { MPart *p; uint8_t n, nph, fn; MPart *fp; float rad, hgt, roof, rx, rz, rox, roz; float ph[2][6]; } Model;   // fp, fn: the light version for far off, when it has one: the same whole thing in fewer faces
//   // ph: photo panels, middle x y z, half width and height, the way it faces   // roof: the top of its widest high part, which a car can land on, rx rz its half sizes, rox roz where it sits
#ifdef SDLGL
#define NVAR 32   // every plant and building drawn from 32 random shapes, then stretched and tinted for each one placed
#else
#define NVAR 8
#endif
#define NPRIZE_ALL 256   // prizes have 256 looks, everything else NVAR
static Model *lib[P_COUNT];
static uint16_t lib_nv[P_COUNT];   // looks made of each kind, 256 for prizes
static uint16_t lib_free0[P_COUNT];   // where the free model looks start for a kind that has them, after every built look, else 0
static inline bool free_kind(int t) { return t == P_PARKED || t == P_PARKBOAT || t == P_CABIN || t == P_SHACK || t == P_LIFEG || t == P_PLANTER; }   // small things with free looks after the built ones
#define LIB_FREE_MAX 80   // for the first set of free buildings, whose numbers are kept in saved games
#define LIB_FREE_ALL 150   // with the second set after them
#ifdef SDLGL
#define LIB_CAP 44000
#else
#define LIB_CAP 4200
#endif
static MPart *lib_store;
static int lib_used;
static float ph_tmp[2][6];
static int ph_tn;
static void lib_photo(float x, float y, float z, float hw, float hh, float yaw) { if (ph_tn < 2) { float *q = ph_tmp[ph_tn++]; q[0] = x; q[1] = y; q[2] = z; q[3] = hw; q[4] = hh; q[5] = yaw; } }   // a photo on the model, facing yaw
static void lib_begin(void) { ph_tn = 0; mset(lib_store + lib_used, LIB_CAP - lib_used > 48 ? 48 : LIB_CAP - lib_used); }
static void lib_end(int type) {
    if (lib_nv[type] >= (type == P_PRIZE ? NPRIZE_ALL : type == P_BLDG ? NVAR * 2 : NVAR)) return;
    Model *m = &lib[type][lib_nv[type]++];
    m->p = cm; m->n = (uint8_t)cmn;
    m->nph = (uint8_t)ph_tn; memcpy(m->ph, ph_tmp, sizeof ph_tmp); ph_tn = 0;
    float r = 0, h = 0;
    for (int i = 0; i < cmn; i++) {
        const MPart *q = &cm[i];
        float ex = fabsf(q->o[0]) + 0.5f * fmaxf(q->s[0], q->s[2]), ez = fabsf(q->o[2]) + 0.5f * fmaxf(q->s[0], q->s[2]);
        if (type == P_PRIZE) {   // prizes count turned parts by their real reach, so a lying pin is as wide as it is long
            ex = fabsf(q->o[0]) + 0.5f * (fabsf(q->R[0]) * q->s[0] + fabsf(q->R[1]) * q->s[1] + fabsf(q->R[2]) * q->s[2]);
            ez = fabsf(q->o[2]) + 0.5f * (fabsf(q->R[6]) * q->s[0] + fabsf(q->R[7]) * q->s[1] + fabsf(q->R[8]) * q->s[2]);
        }
        float rr = sqrtf(ex * ex + ez * ez) * 0.85f, hh = type == P_PRIZE ? q->o[1] + 0.5f * (fabsf(q->R[3]) * q->s[0] + fabsf(q->R[4]) * q->s[1] + fabsf(q->R[5]) * q->s[2]) : q->o[1] + 0.5f * fmaxf(q->s[1], fmaxf(q->s[0], q->s[2]));
        if (rr > r) r = rr;
        if (hh > h) h = hh;
    }
    m->rad = r; m->hgt = h;
    m->roof = -1;
    for (int i = 0; i < cmn; i++) {   // a flat top wide enough to park on: antennas, signs and spires do not count
        const MPart *q = &cm[i];
        float hx = 0.5f * (fabsf(q->R[0]) * q->s[0] + fabsf(q->R[2]) * q->s[2]), hz = 0.5f * (fabsf(q->R[6]) * q->s[0] + fabsf(q->R[8]) * q->s[2]);
        float top = q->o[1] + 0.5f * q->s[1];
        if (hx >= 2.5f && hz >= 2.5f && top > m->roof) { m->roof = top; m->rx = hx; m->rz = hz; m->rox = q->o[0]; m->roz = q->o[2]; }
    }
    int big = 0;   // the biggest part goes first, it is the one drawn far away
    float bv = 0;
    for (int i = 0; i < cmn; i++) { float v = cm[i].s[0] * cm[i].s[1] * cm[i].s[2]; if (v > bv && !(cm[i].f & PF_DECAL)) { bv = v; big = i; } }
    if (big) { MPart t = cm[0]; cm[0] = cm[big]; cm[big] = t; }
    lib_used += cmn;
}

typedef struct { float w, L, H, T; uint8_t two, look, odds; } RampDef;   // look: 0 steel, 1 planks, 2 mound, 3 carrier, 4 stunt
#define NRAMP 8
static const RampDef RD[NRAMP] = {
    {3.4f, 6.5f, 0.9f, 0, 0, 0, 4},   // gentle steel ramp
    {2.8f, 4.5f, 0.9f, 0, 0, 1, 3},   // planks on crates
    {6.0f, 7, 1.2f, 2, 1, 2, 3},      // low dirt mound, up and down
    {3.0f, 5, 1.6f, 9, 0, 3, 1},      // car carrier trailer with its ramp down
    {4.5f, 7, 1.8f, 0, 0, 4, 2},      // stunt ramp
    {3.4f, 3.2f, 1.4f, 0, 0, 0, 2},   // steep steel kicker
    {4.5f, 4, 2.8f, 0, 0, 4, 1},      // a crazy steep stunt ramp
    {2.8f, 1.9f, 1.3f, 0, 0, 1, 1},   // a crazy plank kicker
};
static inline uint32_t g32(void);
static int ramp_pick(void) {   // the steep and crazy ones are rarer
    int sum = 0;
    for (int i = 0; i < NRAMP; i++) sum += RD[i].odds;
    int r = (int)(g32() % (uint32_t)sum);
    for (int i = 0; i < NRAMP; i++) { r -= RD[i].odds; if (r < 0) return i; }
    return 0;
}
static inline float ramp_len(const RampDef *r) { return r->L + r->T + (r->two ? r->L : 0); }
// The height of a ramp above its foot at a point along it, u from 0 at the low end, or below zero when off it.
static float ramp_prof(const RampDef *r, float u) {
    if (u < 0) return -1;
    if (u < r->L) return r->H * u / r->L;
    if (u < r->L + r->T) return r->H;
    if (r->two && u < 2 * r->L + r->T) return r->H * (1 - (u - r->L - r->T) / r->L);
    return -1;
}
static void build_hi(void);
static void build_ramps(void) {
    for (int v = 0; v < NRAMP; v++) {
        const RampDef *r = &RD[v];
        float tl = ramp_len(r), z0 = -tl * 0.5f;
        lib_begin();
        switch (r->look) {
        case 0:
            PR(M_WEDGE, r->w, r->H, r->L, 0, r->H * 0.5f, 0, PI_F, 0, 0, C3(150, 152, 158));
            P(M_BOX, r->w + 0.06f, 0.14f, 0.35f, 0, r->H - 0.06f, tl * 0.5f - 0.18f, C3(240, 200, 40));
            for (int s = -1; s <= 1; s += 2) PR(M_WEDGE, 0.12f, r->H, r->L, s * (r->w * 0.5f + 0.06f), r->H * 0.5f, 0, PI_F, 0, 0, C3(40, 40, 44));
            break;
        case 1:
            PR(M_WEDGE, r->w, r->H, r->L, 0, r->H * 0.5f, 0, PI_F, 0, 0, C3(150, 110, 66));
            for (int i = 0; i < 2; i++) P(M_BOX, 0.9f, r->H * 0.9f, 0.9f, (i ? 0.9f : -0.9f), r->H * 0.45f, tl * 0.5f - 0.6f, C3(120, 84, 50));
            break;
        case 2:
            PR(M_WEDGE, r->w, r->H, r->L, 0, r->H * 0.5f, z0 + r->L * 0.5f, PI_F, 0, 0, C3(140, 108, 72));
            P(M_BOX, r->w, r->H, r->T, 0, r->H * 0.5f, z0 + r->L + r->T * 0.5f, C3(128, 98, 66));
            PR(M_WEDGE, r->w, r->H, r->L, 0, r->H * 0.5f, z0 + r->L + r->T + r->L * 0.5f, 0, 0, 0, C3(134, 102, 70));
            break;
        case 3: {
            scheme_pick();
            rgb_t paint = rnd_paint();
            PR(M_WEDGE, r->w, r->H, r->L, 0, r->H * 0.5f, z0 + r->L * 0.5f, PI_F, 0, 0, C3(120, 122, 128));
            P(M_BOX, r->w, 0.3f, r->T, 0, r->H - 0.15f, z0 + r->L + r->T * 0.5f, paint)->role = 1;
            for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.2f, 0.5f, r->T, s * (r->w * 0.5f - 0.1f), r->H - 0.5f, z0 + r->L + r->T * 0.5f, C3(50, 50, 54));
            for (int a = 0; a < 2; a++) for (int s = -1; s <= 1; s += 2) PR(M_WHEEL, 0.9f, 0.35f, 0.9f, s * (r->w * 0.5f - 0.2f), 0.45f, z0 + r->L + r->T * (a ? 0.75f : 0.6f), 0, 0, PI_F / 2, C3(30, 30, 32));
            break;
        }
        default:
            PR(M_WEDGE, r->w, r->H, r->L, 0, r->H * 0.5f, 0, PI_F, 0, 0, C3(200, 40, 36));
            for (int s = -1; s <= 1; s += 2) PR(M_WEDGE, 0.15f, r->H, r->L, s * (r->w * 0.5f + 0.08f), r->H * 0.5f, 0, PI_F, 0, 0, C3(236, 236, 232));
            P(M_BOX, r->w + 0.4f, 0.2f, 0.5f, 0, r->H - 0.1f, tl * 0.5f - 0.25f, C3(236, 236, 232));
            break;
        }
        lib_end(P_RAMP);
    }
}
// Bridge models: local z runs along the raised road, the lower road passes across under the middle.
static void build_bridges(void) {
    for (int v = 0; v < 2; v++) {
        lib_begin();
        rgb_t con = C3(176, 172, 164), dark = C3(140, 136, 130), beam = v ? C3(60, 104, 150) : con;
        float L = 44, W = 11;
        P(M_BOX, W, 1.1f, L, 0, BR_H - 0.6f, 0, beam);
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.35f, 0.9f, L, s * (W * 0.5f - 0.15f), BR_H + 0.4f, 0, v ? beam : C3(196, 192, 186));
        for (int a = -1; a <= 1; a += 2) for (int s = -1; s <= 1; s += 2) P(M_BOX, 1.2f, BR_H - 1.1f, 1.2f, s * 3.4f, (BR_H - 1.1f) * 0.5f, a * 7.5f, con);
        for (int a = -1; a <= 1; a += 2) P(M_BOX, 0.9f, 0.8f, W - 1, 0, BR_H - 1.5f, a * 7.5f, dark);   // the beams across the pillars
        for (int a = -1; a <= 1; a += 2) P(M_BOX, W + 0.6f, BR_H, 10, 0, BR_H * 0.5f, a * 17.0f, dark);   // the walls the slopes end in
        if (v) for (int i = -4; i <= 4; i++) for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.25f, 1.8f, 0.25f, s * (W * 0.5f - 0.15f), BR_H + 0.9f, i * 4.6f, beam);
        lib_end(P_BRIDGE);
    }
}

static const rgb_t BLDG_C[8] = {C3(170, 170, 164), C3(200, 186, 150), C3(150, 72, 52), C3(92, 122, 150), C3(74, 78, 88), C3(222, 222, 214), C3(84, 140, 140), C3(208, 142, 112)};
// Building fronts. A window box that runs right through the building shows on two opposite faces, so each one covers a pair.
static const rgb_t GLASS_C[8] = {C3(40, 56, 76), C3(60, 90, 110), C3(30, 34, 40), C3(150, 130, 70), C3(110, 70, 50), C3(90, 120, 150), C3(70, 110, 90), C3(52, 60, 96)};
static MPart *fwin(float sx, float sy, float sz, float ox, float oy, float oz, rgb_t gl) { MPart *p = PD(M_BOX, sx, sy, sz, ox, oy, oz, gl); p->f |= PF_DECAL | PF_WIN; return p; }
// style: 0 bands, 1 tall vertical strips, 2 grid, 3 glass walls with floor lines, 4 staggered small windows, 5 diagonal stripes
static void facade(float w, float h, float d, float ox, float y0, float oz, rgb_t body, rgb_t gl, int style) {
    float e = 0.12f;
    if (style == 0) {
        int nb = (int)(h / frange(2.6f, 4.2f));
        if (nb > 8) nb = 8;
        float bh = frange(0.7f, 1.8f);
        for (int i = 0; i < nb; i++) fwin(w + e, bh, d + e, ox, y0 + 2.2f + i * (h - 3) / (nb ? nb : 1), oz, gl);
    } else if (style == 1 || style == 2) {
        int nv = irange(2, 5);
        float sw = frange(0.5f, 1.6f), top = h - (style == 1 ? frange(1, 3) : 1.5f), bot = style == 1 ? frange(1.5f, 3.5f) : 2;
        if (style == 2) {   // glass bands first, then piers in the body color over them
            int nb = (int)(h / 3.2f);
            if (nb > 6) nb = 6;
            for (int i = 0; i < nb; i++) fwin(w + e, 1.5f, d + e, ox, y0 + 2.4f + i * (h - 3) / (nb ? nb : 1), oz, gl);
            for (int i = 0; i < nv; i++) {
                float fx = (i + 0.5f) / nv - 0.5f;
                PD(M_BOX, 0.5f, top - bot, d + 0.26f, ox + fx * w, y0 + (top + bot) * 0.5f, oz, body)->f |= PF_DECAL;
                PD(M_BOX, w + 0.26f, top - bot, 0.5f, ox, y0 + (top + bot) * 0.5f, oz + fx * d, body)->f |= PF_DECAL;
            }
            return;
        }
        for (int i = 0; i < nv; i++) {
            float fx = (i + 0.5f) / nv - 0.5f;
            fwin(sw, top - bot, d + e, ox + fx * w * 0.86f, y0 + (top + bot) * 0.5f, oz, gl);
            fwin(w + e, top - bot, sw, ox, y0 + (top + bot) * 0.5f, oz + fx * d * 0.86f, gl);
        }
    } else if (style == 3) {
        fwin(w + 0.08f, h - 1.6f, d + 0.08f, ox, y0 + h * 0.5f + 0.4f, oz, gl);
        int nl = (int)(h / 3.6f);
        if (nl > 8) nl = 8;
        for (int i = 1; i <= nl; i++) PD(M_BOX, w + 0.2f, 0.35f, d + 0.2f, ox, y0 + 1.2f + i * (h - 1.6f) / (nl + 1), oz, body)->f |= PF_DECAL;
    } else if (style == 4) {
        int nr = (int)(h / 3.5f), nc = 3;
        if (nr > 4) nr = 4;
        float ww = frange(1.0f, 2.2f), wh = frange(1.0f, 1.8f);
        for (int r = 0; r < nr; r++) for (int k = 0; k < nc; k++) {
            float fx = (k + (r & 1 ? 0.75f : 0.25f)) / nc - 0.5f, yy = y0 + 2 + r * (h - 3) / nr;
            fwin(ww, wh, d + e, ox + fx * w * 0.9f, yy, oz, gl);
            if (k < 2) fwin(w + e, wh, ww, ox, yy, oz + fx * d * 0.9f, gl);
        }
    } else {
        int nb = irange(3, 6);
        float tilt = frange(0.15f, 0.35f) * (frand() < 0.5f ? -1 : 1);
        for (int i = 0; i < nb; i++) { MPart *p = PR(M_BOX, w + e, 0.9f, d + e, ox, y0 + 2 + i * (h - 3) / nb, oz, 0, 0, tilt, gl); p->f |= PF_DECAL | PF_WIN | PF_DETAIL; }
    }
}
// Round towers: rings of glass, or tall strips all the way round.
static void facade_round(float dm, float h, float ox, float y0, float oz, rgb_t gl, int style) {
    if (style == 0) {
        int nb = (int)(h / frange(2.8f, 4));
        if (nb > 8) nb = 8;
        float bh = frange(0.8f, 1.6f);
        for (int i = 0; i < nb; i++) fwin(dm + 0.15f, bh, dm + 0.15f, ox, y0 + 2.2f + i * (h - 3) / (nb ? nb : 1), oz, gl)->m = M_CYL12;
    } else {
        int ns = irange(6, 10);
        for (int i = 0; i < ns; i++) {
            float a = i * 6.28f / ns, r = dm * 0.5f;
            MPart *p = PR(M_BOX, frange(0.6f, 1.0f), h - 3, 0.2f, ox + sinf(a) * r, y0 + h * 0.5f, oz + cosf(a) * r, a, 0, 0, gl);
            p->f |= PF_DECAL | PF_WIN | PF_DETAIL;
        }
    }
}
static void build_farm(void);
static void build_animals(void);
static void build_prizes(void);
static void build_tlights(void);
static void build_district_bldgs(void);
static void build_street_things(void);
static void build_stores(void);
static void build_gantries(void);
static void build_animals2(void);
static void build_props(void) {
    for (int t = 0; t < P_COUNT; t++) if (!lib[t]) lib[t] = xalloc(sizeof(Model) * ((t == P_PRIZE ? NPRIZE_ALL : t == P_BLDG ? NVAR * 2 : NVAR) + (t == P_BLDG || t == P_HOUSE ? LIB_FREE_ALL : free_kind(t) ? LIB_FREE_MAX : 0)));
    rgb_t trunk = C3(100, 70, 45), glass = C3(40, 56, 76);
    // Every model is drawn from random sizes, counts and colors, so no two look alike. Every trunk goes 1.2 m into the ground.
    for (int v = 0; v < NVAR; v++) {   // pines: spruce, fir, sparse, lopsided, from blue to yellow greens
        lib_begin();
        float h = frange(5, 13), tr = frange(0.15f, 0.5f), wide = frange(0.7f, 2.0f);
        static const rgb_t PG[5] = {C3(36, 92, 52), C3(44, 104, 58), C3(52, 96, 92), C3(78, 112, 52), C3(30, 76, 50)};
        rgb_t g = cmix(PG[irange(0, 4)], PG[irange(0, 4)], frand());
        g = cscale(g, frange(0.82f, 1.15f));
        float tw = frange(0.32f, 0.6f);
        P(M_CYL6, tw, h * tr + 1.2f, tw, 0, h * tr * 0.5f - 0.6f, 0, cmix(trunk, C3(70, 56, 46), frand()));
        int n = irange(2, 6);
        float ox = 0, oz = 0, lean = frange(0, 0.25f), la = frange(0, 6.28f);
        for (int i = 0; i < n; i++) {
            float k = (float)(n - i) / n, w = k * wide * 2.6f + 0.6f + frange(-0.2f, 0.2f), th = h * (1 - tr) / n * frange(1.4f, 1.9f);
            ox = sinf(la) * lean * i; oz = cosf(la) * lean * i;
            P(M_CONE6, w, th, w * frange(0.85f, 1.15f), ox, h * tr + i * h * (1 - tr) / n + th * 0.45f, oz, cscale(g, 1 + i * frange(0.05f, 0.14f)));
        }
        lib_end(P_PINE);
    }
    for (int v = 0; v < NVAR; v++) {   // birches: one to three slim white trunks, small light crowns
        lib_begin();
        int nt = irange(1, 3);
        rgb_t bark = C3(226, 224, 214), g = cmix(C3(120, 168, 70), v % 4 == 0 ? C3(214, 190, 70) : C3(160, 196, 90), frand());
        for (int t = 0; t < nt; t++) {
            float h = frange(6, 11), yaw = frange(0, 6.28f), tilt = nt > 1 ? frange(0.04f, 0.18f) : frange(0, 0.06f);
            v3 a = V3(0, -1.2f, 0), d = V3(cosf(yaw) * sinf(tilt), cosf(tilt), -sinf(yaw) * sinf(tilt));
            v3 e = vadd(a, vmul(d, h * 0.75f + 1.2f)), m = vmul(vadd(a, e), 0.5f);
            PR(M_CYL6, 0.26f, h * 0.75f + 1.2f, 0.26f, m.x, m.y, m.z, yaw, 0, tilt, bark);
            for (int i = 0; i < 2; i++) { v3 b = vadd(a, vmul(d, 1.2f + h * (0.2f + i * 0.25f))); PD(M_BOX, 0.29f, 0.12f, 0.29f, b.x, b.y, b.z, C3(40, 40, 40)); }
            int nc = irange(2, 4);
            for (int i = 0; i < nc; i++) P(M_ICO, h * frange(0.22f, 0.32f), h * frange(0.22f, 0.34f), h * frange(0.22f, 0.32f), e.x + frange(-0.7f, 0.7f), e.y - h * 0.12f * i, e.z + frange(-0.7f, 0.7f), cscale(g, frange(0.9f, 1.15f)));
        }
        lib_end(P_BIRCH);
    }
    static const rgb_t AU[8] = {C3(214, 92, 40), C3(232, 150, 40), C3(200, 50, 40), C3(236, 196, 60), C3(170, 70, 50), C3(224, 120, 60), C3(150, 150, 60), C3(240, 170, 80)};
    for (int t = 0; t < 2; t++) for (int v = 0; v < NVAR; v++) {   // round trees, then autumn trees: one or two trunks, crowns of one to four clumps, tall poplars now and then
        lib_begin();
        float h = frange(4.5f, 9.5f);
        bool poplar = t == 0 && v % 6 == 5;
        rgb_t g = t ? cmix(AU[irange(0, 7)], AU[irange(0, 7)], frand()) : C3(irange(56, 116), irange(116, 166), irange(38, 74));
        rgb_t bark = t ? C3(84, 60, 44) : trunk;
        if (poplar) {
            P(M_CYL6, 0.4f, h * 0.3f + 1.2f, 0.4f, 0, h * 0.15f - 0.6f, 0, bark);
            P(M_ICO, h * 0.32f, h * 1.1f, h * 0.32f, 0, h * 0.8f, 0, g);
            lib_end(P_TREE);
            continue;
        }
        int nt = v % 5 == 4 ? 2 : 1;
        for (int k = 0; k < nt; k++) {
            float yaw = frange(0, 6.28f), tilt = nt > 1 ? frange(0.2f, 0.35f) : frange(0, 0.1f), len = h * frange(0.4f, 0.55f) + 1.2f;
            v3 a = V3(0, -1.2f, 0), d = V3(cosf(yaw) * sinf(tilt), cosf(tilt), -sinf(yaw) * sinf(tilt));
            v3 e = vadd(a, vmul(d, len)), m = vmul(vadd(a, e), 0.5f);
            PR(M_CYL6, frange(0.4f, 0.6f), len, frange(0.4f, 0.6f), m.x, m.y, m.z, yaw, 0, tilt, bark);
            int nc = irange(1, 4);
            float cw = h * frange(0.5f, 0.72f) / (nt > 1 ? 1.3f : 1);
            for (int i = 0; i < nc; i++) {
                float s = i ? frange(0.5f, 0.8f) : 1;
                rgb_t cc = t && frand() < 0.4f ? AU[irange(0, 7)] : cscale(g, frange(0.9f, 1.15f));
                P(M_ICO, cw * s, cw * s * frange(0.75f, 1.0f), cw * s, e.x + (i ? frange(-0.4f, 0.4f) * cw : 0), e.y + cw * 0.3f + (i ? frange(0, 0.35f) * cw : 0), e.z + (i ? frange(-0.4f, 0.4f) * cw : 0), cc);
            }
        }
        lib_end(t ? P_AUTUMN : P_TREE);
    }
    for (int v = 0; v < NVAR; v++) {   // palms: one or two, curved trunks, five to eight fronds
        lib_begin();
        int np = v % 4 == 3 ? 2 : 1;
        PR(M_CYL6, 0.38f, 1.2f, 0.38f, 0, -0.6f, 0, 0, 0, 0, trunk);
        for (int k = 0; k < np; k++) {
            float lean = frange(0.05f, 0.22f) + k * 0.15f, x = 0, y = 0, yaw = k ? frange(0, 6.28f) : 0, seg = frange(2.2f, 3.0f);
            int ns = irange(3, 4);
            for (int i = 0; i < ns; i++) {
                float l = lean * (i + 1);
                float cx = x + sinf(l) * seg * 0.5f, cy = y + cosf(l) * seg * 0.5f;
                PR(M_CYL6, 0.34f, seg, 0.34f, cosf(yaw) * cx, cy, -sinf(yaw) * cx, yaw, 0, l, cmix(trunk, C3(150, 130, 100), frand()));
                x += sinf(l) * seg; y += cosf(l) * seg;
            }
            float tx = cosf(yaw) * x, tz = -sinf(yaw) * x;
            int nf = irange(5, 8);
            rgb_t fc = C3(irange(50, 80), irange(126, 160), irange(50, 70));
            float droop = frange(-0.55f, -0.2f), fl = frange(2.4f, 3.4f);
            for (int i = 0; i < nf; i++) { float a = i * 6.28f / nf + frange(-0.2f, 0.2f); PR(M_WEDGE, 0.7f, 0.12f, fl, tx + sinf(a) * fl * 0.4f, y - 0.2f, tz + cosf(a) * fl * 0.4f, a + PI_F, droop, 0, cscale(fc, frange(0.9f, 1.1f))); }
        }
        lib_end(P_PALM);
    }
    for (int v = 0; v < NVAR; v++) {   // cacti: saguaro, barrel, prickly pear, organ pipe and ocotillo
        lib_begin();
        rgb_t g = C3(irange(60, 90), irange(116, 150), irange(60, 84));
        int kind = v % 5;
        if (kind == 0) {   // saguaro: a tall column with none to four arms
            float h = frange(3, 6.5f), r = frange(0.5f, 0.75f);
            P(M_CYL6, r, h + 1.2f, r, 0, h * 0.5f - 0.6f, 0, g);
            int na = irange(0, 4);
            for (int i = 0; i < na; i++) {
                float a = frange(0, 6.28f), ay = frange(h * 0.3f, h * 0.65f), out = frange(0.6f, 1.1f), up = frange(0.8f, h - ay + 0.4f);
                float ca = cosf(a), sa = sinf(a);
                PR(M_CYL6, r * 0.75f, out, r * 0.75f, ca * out * 0.5f, ay, -sa * out * 0.5f, a, 0, PI_F / 2, g);
                P(M_CYL6, r * 0.7f, up, r * 0.7f, ca * out, ay + up * 0.5f - r * 0.3f, -sa * out, cscale(g, 1.05f));
            }
        } else if (kind == 1) {   // barrel: squat and ribbed, sometimes a ring of flowers on top
            int nb = irange(1, 3);
            for (int i = 0; i < nb; i++) {
                float s = frange(0.6f, 1.2f), x = i ? frange(-1, 1) : 0, z = i ? frange(-1, 1) : 0;
                P(M_CYL8, s, s * frange(0.9f, 1.6f) + 0.4f, s, x, s * 0.5f - 0.2f, z, g);
                P(M_ICO, s * 1.02f, s * 0.6f, s * 1.02f, x, s * frange(0.9f, 1.3f) - 0.1f, z, cscale(g, 1.08f));
                if (frand() < 0.5f) PD(M_ICO, s * 0.45f, s * 0.2f, s * 0.45f, x, s * 1.3f, z, frand() < 0.5f ? C3(240, 200, 60) : C3(230, 90, 120));
            }
        } else if (kind == 2) {   // prickly pear: flat paddles growing from paddles, some with red fruit
            int np = irange(5, 11);
            v3 at[12];
            at[0] = V3(0, 0, 0);
            for (int i = 0; i < np; i++) {
                v3 b = i ? at[irange(0, i - 1)] : V3(0, -0.2f, 0);
                float a = frange(0, 6.28f), s = frange(0.6f, 0.9f), tilt = frange(-0.6f, 0.6f);
                v3 c = vadd(b, V3(sinf(tilt) * s * 0.6f * cosf(a), s * 0.6f, sinf(tilt) * s * 0.6f * -sinf(a)));
                PR(M_ICO, s, s * 1.2f, 0.22f, c.x, c.y, c.z, a, 0, tilt, cscale(g, frange(0.92f, 1.12f)));
                at[i] = vadd(c, V3(0, s * 0.4f, 0));
                if (frand() < 0.25f) PD(M_ICO, 0.18f, 0.22f, 0.18f, at[i].x, at[i].y + 0.1f, at[i].z, C3(200, 40, 80));
            }
        } else if (kind == 3) {   // organ pipe: many columns from one base
            int nc = irange(5, 10);
            for (int i = 0; i < nc; i++) {
                float a = i * 6.28f / nc + frange(-0.3f, 0.3f), d = frange(0.3f, 0.9f), h = frange(1.8f, 4.5f), tilt = frange(0.02f, 0.14f);
                float x = sinf(a) * d, z = cosf(a) * d;
                PR(M_CYL6, 0.32f, h + 1.2f, 0.32f, x + sinf(a) * tilt * h * 0.5f, h * 0.5f - 0.6f, z + cosf(a) * tilt * h * 0.5f, a - PI_F / 2, 0, tilt, cscale(g, frange(0.9f, 1.1f)));
            }
        } else {   // ocotillo: thin long canes fanning out, red flower tips in bloom
            int nc = irange(7, 12);
            bool bloom = frand() < 0.5f;
            rgb_t cane = C3(irange(90, 120), irange(100, 120), irange(70, 90));
            for (int i = 0; i < nc; i++) {
                float a = frange(0, 6.28f), tilt = frange(0.1f, 0.45f), len = frange(3, 5.5f);
                v3 d = V3(cosf(a) * sinf(tilt), cosf(tilt), -sinf(a) * sinf(tilt)), e = vmul(d, len), m = vmul(e, 0.5f);
                PR(M_CYL6, 0.12f, len + 0.6f, 0.12f, m.x, m.y - 0.3f, m.z, a, 0, tilt, cane);
                if (bloom) PD(M_CONE6, 0.25f, 0.6f, 0.25f, e.x, e.y, e.z, C3(230, 60, 40));
            }
        }
        lib_end(P_CACTUS);
    }
    for (int v = 0; v < NVAR; v++) {   // yuccas: a ball of sharp leaves on a short trunk or none, sometimes a cream flower stalk
        lib_begin();
        int nh = v % 3 == 2 ? irange(2, 3) : 1;
        rgb_t g = C3(irange(80, 120), irange(120, 150), irange(70, 100));
        for (int k = 0; k < nh; k++) {
            float x = k ? frange(-1.2f, 1.2f) : 0, z = k ? frange(-1.2f, 1.2f) : 0, th = frand() < 0.5f ? 0 : frange(0.5f, 1.8f);
            if (th > 0) P(M_CYL6, 0.3f, th + 1.2f, 0.3f, x, th * 0.5f - 0.6f, z, C3(110, 90, 70));
            float ll = frange(0.8f, 1.3f);
            int nl = irange(9, 13);
            for (int i = 0; i < nl; i++) {
                float a = frange(0, 6.28f), tilt = frange(0.1f, 1.3f);
                v3 d = V3(cosf(a) * sinf(tilt), cosf(tilt), -sinf(a) * sinf(tilt));
                PR(M_CONE6, 0.16f, ll, 0.16f, x + d.x * ll * 0.5f, th + 0.1f + d.y * ll * 0.5f, z + d.z * ll * 0.5f, a, 0, tilt, cscale(g, frange(0.85f, 1.15f)));
            }
            if (frand() < 0.4f) { float sh = frange(1.2f, 2.2f); P(M_CYL6, 0.06f, sh, 0.06f, x, th + sh * 0.5f, z, C3(120, 140, 80)); P(M_ICO, 0.3f, 0.7f, 0.3f, x, th + sh, z, C3(240, 236, 210)); }
        }
        lib_end(P_YUCCA);
    }
    for (int v = 0; v < NVAR; v++) {   // Joshua trees: a shaggy trunk that forks into crooked arms, a spiky tuft on every tip
        lib_begin();
        rgb_t bark = C3(irange(100, 130), irange(90, 110), irange(70, 84)), leaf = C3(irange(80, 110), irange(116, 140), irange(60, 80));
        float th = frange(1.6f, 3.5f);
        P(M_CYL6, 0.5f, th + 1.2f, 0.5f, 0, th * 0.5f - 0.6f, 0, bark);
        int na = irange(2, 4);
        for (int i = 0; i < na; i++) {
            v3 a = V3(0, th - 0.2f, 0);
            float yaw = i * 6.28f / na + frange(-0.5f, 0.5f);
            int ns = irange(1, 2);
            for (int s = 0; s < ns; s++) {
                float tilt = s ? frange(0.1f, 0.5f) : frange(0.5f, 1.0f), len = frange(1.0f, 2.2f);
                v3 d = V3(cosf(yaw) * sinf(tilt), cosf(tilt), -sinf(yaw) * sinf(tilt)), e = vadd(a, vmul(d, len)), m = vmul(vadd(a, e), 0.5f);
                PR(M_CYL6, 0.32f - s * 0.06f, len + 0.2f, 0.32f - s * 0.06f, m.x, m.y, m.z, yaw, 0, tilt, bark);
                a = e; yaw += frange(-0.8f, 0.8f);
            }
            P(M_ICO, 0.6f, 0.5f, 0.6f, a.x, a.y + 0.1f, a.z, cscale(leaf, 0.85f));
            for (int k = 0; k < 4; k++) { float b = frange(0, 6.28f), tl = frange(0.2f, 1.1f); v3 d = V3(cosf(b) * sinf(tl), cosf(tl), -sinf(b) * sinf(tl)); PR(M_CONE6, 0.18f, 0.8f, 0.18f, a.x + d.x * 0.5f, a.y + 0.1f + d.y * 0.5f, a.z + d.z * 0.5f, b, 0, tl, leaf); }
        }
        lib_end(P_JOSHUA);
    }
    for (int v = 0; v < NVAR; v++) {   // rocks: one to three lumps
        lib_begin();
        float s = frange(1.4f, 2.8f);
        rgb_t c = C3(irange(104, 150), irange(98, 130), irange(90, 116));
        int n = irange(1, 3);
        for (int i = 0; i < n; i++) { float k = i ? frange(0.4f, 0.7f) : 1; PR(M_ICO, s * 1.3f * k, s * k * frange(0.7f, 1.1f), s * 1.1f * k, i ? frange(-s, s) * 0.6f : 0, s * 0.35f * k, i ? frange(-s, s) * 0.6f : 0, frange(0, 3), frange(-0.3f, 0.3f), 0, cscale(c, frange(0.9f, 1.1f))); }
        lib_end(P_ROCK);
    }
    for (int v = 0; v < NVAR; v++) {   // boulders: two to four big lumps
        lib_begin();
        float s = frange(4.5f, 8.5f);
        rgb_t c = C3(irange(110, 140), irange(104, 124), irange(96, 112));
        int n = irange(2, 4);
        for (int i = 0; i < n; i++) { float k = i ? frange(0.45f, 0.75f) : 1; PR(M_ICO, s * 1.3f * k, s * k * frange(0.7f, 1.0f), s * 1.2f * k, i ? frange(-s, s) * 0.5f : 0, s * 0.35f * k, i ? frange(-s, s) * 0.5f : 0, frange(0, 3), frange(-0.3f, 0.3f), 0, cscale(c, frange(0.88f, 1.08f))); }
        lib_end(P_BOULDER);
    }
    for (int v = 0; v < 3; v++) {   // mesas, layers of red rock
        lib_begin();
        float w = frange(28, 46), d = frange(24, 40), h = frange(18, 32);
        static const rgb_t L3[4] = {C3(176, 96, 62), C3(196, 120, 74), C3(160, 84, 56), C3(206, 138, 88)};
        float y = 0;
        for (int i = 0; i < 4; i++) { float lh = h / 4, k = 1 - i * 0.07f; P(M_BOX, w * k, lh, d * k, 0, y + lh * 0.5f, 0, L3[i]); y += lh; }
        lib_end(P_MESA);
    }
    for (int v = 0; v < NVAR; v++) {   // city buildings: square, round or now and then a strange shape, each front its own window pattern and glass
        lib_begin();
        float w = frange(10, 18), d = frange(10, 18), h = v % 4 == 0 ? frange(8, 14) : frange(16, 46);
        rgb_t c = frand() < 0.7f ? BLDG_C[irange(0, 7)] : cmix(BLDG_C[irange(0, 7)], BLDG_C[irange(0, 7)], frand());
        bool tall = h > 15;
        rgb_t gl = GLASS_C[irange(0, 7)];
        if (c == BLDG_C[3] || c == BLDG_C[6]) gl = cscale(c, 0.55f);
        uint8_t role = tall ? 1 | RL_SOFT : 1;
        float y = 0, tw = w, td = d, ox = 0, oz = 0;
        int odd = tall && frand() < 0.16f ? irange(1, 4) : 0;   // 1 twisted, 2 stacked offset, 3 needle, 4 wider at the top
        if (odd == 1) {
            int ns = irange(5, 8);
            float sh = h / ns, tw2 = frange(0.08f, 0.2f);
            for (int i = 0; i < ns; i++) {
                PR(M_BOX, w, sh, d, 0, i * sh + sh * 0.5f, 0, i * tw2, 0, 0, c)->role = role;
                PR(M_BOX, w + 0.14f, sh * 0.4f, d + 0.14f, 0, i * sh + sh * 0.55f, 0, i * tw2, 0, 0, gl)->f |= PF_DECAL | PF_WIN | PF_DETAIL;
            }
            y = h; tw = w * 0.5f; td = d * 0.5f;
        } else if (odd == 2) {
            int ns = 3;
            for (int i = 0; i < ns; i++) {
                float sh = h / ns, sx = (i & 1 ? 1 : -1) * w * frange(0.15f, 0.3f);
                P(M_BOX, w, sh, d, sx, i * sh + sh * 0.5f, 0, cscale(c, 1 - i * 0.05f))->role = role;
                facade(w, sh, d, sx, i * sh, 0, c, gl, irange(0, 3));
            }
            y = h; tw = w * 0.6f; td = d * 0.6f;
        } else if (odd == 3) {
            float r = frange(3, 5), pod = frange(9, 14);
            P(M_CYL12, r, h, r, 0, h * 0.5f, 0, c)->role = role;
            P(M_CYL12, pod, pod * 0.35f, pod, 0, h + pod * 0.17f, 0, cscale(c, 1.1f))->role = 2 | RL_DARK;
            PD(M_CYL12, pod + 0.15f, pod * 0.15f, pod + 0.15f, 0, h + pod * 0.17f, 0, gl)->f |= PF_DECAL | PF_WIN;
            PD(M_CYL6, 0.3f, 8, 0.3f, 0, h + pod * 0.35f + 4, 0, C3(170, 170, 176));
            P(M_BOX, w * 0.6f, 4, d * 0.6f, 0, 2, 0, c)->role = role;
            y = h + pod * 0.35f; tw = 0;
        } else if (odd == 4) {
            int nt = 3;
            for (int i = 0; i < nt; i++) {
                float k = 0.75f + i * 0.2f, sh = h / nt;
                P(M_BOX, w * k, sh, d * k, 0, i * sh + sh * 0.5f, 0, c)->role = role;
                facade(w * k, sh, d * k, 0, i * sh, 0, c, gl, irange(0, 2));
            }
            y = h; tw = w * 0.9f; td = d * 0.9f;
        } else {
            bool round = tall && frand() < 0.22f;
            int nt = tall ? irange(1, 3) : 1;
            for (int t = 0; t < nt; t++) {
                float th = t == nt - 1 ? h - y : (h - y) * frange(0.45f, 0.7f);
                if (th < 3) th = 3;
                if (round) {
                    float dm = fminf(tw, td);
                    P(M_CYL12, dm, th, dm, ox, y + th * 0.5f, oz, t ? cscale(c, frange(0.92f, 1.06f)) : c)->role = role;
                    facade_round(dm, th, ox, y, oz, gl, irange(0, 1));
                } else {
                    P(M_BOX, tw, th, td, ox, y + th * 0.5f, oz, t ? cscale(c, frange(0.92f, 1.06f)) : c)->role = role;
                    int st = irange(0, 5);
                    if (st == 5 && frand() < 0.6f) st = irange(0, 4);   // diagonal stripes, less often
                    facade(tw, th, td, ox, y, oz, t ? cscale(c, 0.95f) : c, gl, st);
                }
                y += th;
                float k = frange(0.6f, 0.85f);
                ox += frange(-1, 1) * tw * (1 - k) * 0.5f; oz += frange(-1, 1) * td * (1 - k) * 0.5f;
                tw *= k; td *= k;
            }
            if (round && frand() < 0.5f) { P(M_ICO, fminf(tw, td) / 0.8f, fminf(tw, td) * 0.6f, fminf(tw, td) / 0.8f, ox, y, oz, cscale(c, 0.85f))->role = 2 | RL_DARK; tw = 0; }
        }
        if (tw > 0) {   // roof things
            int roof = irange(0, 5);
            if (roof == 0 || roof == 3) PD(M_CYL6, 2.2f, 2.0f, 2.2f, ox - tw * 0.25f, y + 1.4f, oz + td * 0.2f, C3(140, 110, 80));
            if (roof == 1 || roof == 3) { float ah = frange(4, 10); PD(M_CYL6, 0.18f, ah, 0.18f, ox + tw * 0.2f, y + ah * 0.5f, oz, C3(150, 150, 156)); PD(M_BOX, 0.4f, 0.4f, 0.4f, ox + tw * 0.2f, y + ah, oz, C3(255, 60, 50))->f |= PF_GLOW; }
            if (roof == 2 && tall) P(M_PYR, tw * 0.7f, frange(4, 9), td * 0.7f, ox, y + 2.5f, oz, cscale(c, 0.8f))->role = 2 | RL_DARK;
            if (roof == 4 && tall) PD(M_DISC, tw * 0.6f, 0.15f, tw * 0.6f, ox, y + 0.1f, oz, C3(60, 62, 66));
            if (roof == 5 || roof == 0) PD(M_BOX, tw * 0.3f, 1.6f, td * 0.3f, ox + tw * 0.15f, y + 0.8f, oz - td * 0.1f, cscale(c, 0.8f))->role = 2 | RL_DARK;
            if (roof != 2 && frand() < 0.3f) {   // a billboard up on the roof, facing the street
                float bw = fminf(tw * 0.9f, 10), bh = bw * 0.45f, by = y + 1.4f + bh * 0.5f, bz = oz + td * 0.25f;
                for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.25f, 1.6f + bh * 0.5f, 0.25f, ox + s * bw * 0.35f, y + (1.6f + bh * 0.5f) * 0.5f, bz - 0.2f, C3(90, 90, 96));
                MPart *f = P(M_BOX, bw, bh, 0.25f, ox, by, bz, C3(30, 30, 34)); f->f |= PF_LIT;
                lib_photo(ox, by, bz + 0.14f, bw * 0.47f, bh * 0.45f, 0);
            }
        }
        if (h < 22 && tw > 0 && frand() < 0.25f) {   // a big photo high on a side wall
            float s = frand() < 0.5f ? -1 : 1, pw = fminf(d * 0.35f, 4.5f), py = fminf(h * 0.6f, 9);
            P(M_BOX, 0.2f, pw * 1.6f, pw * 2.1f, s * (w * 0.5f + 0.1f), py, 0, C3(30, 30, 34))->f |= PF_LIT;
            lib_photo(s * (w * 0.5f + 0.22f), py, 0, pw * 0.98f, pw * 0.74f, s * PI_F / 2);
        }
        if (odd != 3 && frand() < 0.5f) PD(M_BOX, w * frange(0.4f, 0.8f), 0.3f, 2.2f, 0, 3.4f, d * 0.5f + 1.1f, C3(irange(40, 200), irange(40, 120), irange(40, 80)))->role = 3;
        P(M_BOX, 3, 2.6f, 0.3f, 0, 1.3f, d * 0.5f + 0.1f, C3(60, 50, 40))->role = 3 | RL_DARK;
        lib_end(P_BLDG);
    }
    load_step(22);
    build_district_bldgs();
    for (int v = 0; v < NVAR; v++) {   // houses: one or two floors, steep or low roofs, porches, garages, chimneys
        lib_begin();
        float w = frange(6.5f, 11), d = frange(6.5f, 9.5f), h = frand() < 0.3f ? frange(5.4f, 6.4f) : frange(2.8f, 3.6f), rh = frange(1.2f, 3.2f);
        rgb_t c = cmix(PAINT[irange(0, 23)], C3(230, 225, 210), frange(0.3f, 0.65f)), rc = cmix(C3(90, 60, 50), C3(70, 72, 80), frand());
        P(M_BOX, w, h, d, 0, h * 0.5f, 0, c)->role = 1 | RL_SOFT;
        P(M_ROOF, w + 0.6f, rh, d + 0.6f, 0, h + rh * 0.5f, 0, rc)->role = 2 | RL_DARK;
        float dx = frange(-0.25f, 0.25f) * w;
        P(M_BOX, 1.0f, 2.0f, 0.12f, dx, 1.0f, d * 0.5f + 0.05f, C3(irange(80, 160), irange(50, 90), irange(30, 60)))->role = 3;
        int floors = h > 5 ? 2 : 1, nw = irange(1, 2);
        for (int f = 0; f < floors; f++) for (int s = -nw; s <= nw; s++) if (s) PD(M_BOX, 1.1f, 1.0f, 0.1f, s * w * 0.42f / nw, 1.6f + f * 2.7f, d * 0.5f + 0.05f, glass)->f |= PF_WIN;
        if (frand() < 0.7f) PD(M_BOX, 0.7f, rh + 0.8f, 0.7f, frange(-0.35f, 0.35f) * w, h + rh * 0.6f, -d * 0.2f, C3(irange(120, 160), irange(60, 80), irange(50, 60)));
        if (frand() < 0.45f) {   // porch
            P(M_BOX, w * 0.6f, 0.15f, 1.8f, dx, h * (floors > 1 ? 0.45f : 0.85f), d * 0.5f + 0.9f, rc)->role = 2 | RL_DARK;
            for (int s = -1; s <= 1; s += 2) PD(M_BOX, 0.15f, h * (floors > 1 ? 0.45f : 0.85f), 0.15f, dx + s * w * 0.28f, h * (floors > 1 ? 0.225f : 0.425f), d * 0.5f + 1.7f, C3(236, 232, 222));
        }
        if (frand() < 0.4f) {   // garage on one side
            float s = frand() < 0.5f ? -1 : 1, gw = frange(3.4f, 4.4f);
            P(M_BOX, gw, 2.8f, d * 0.85f, s * (w + gw) * 0.5f, 1.4f, 0, cscale(c, 0.95f))->role = 1 | RL_SOFT;
            PD(M_BOX, gw * 0.75f, 2.1f, 0.1f, s * (w + gw) * 0.5f, 1.05f, d * 0.425f + 0.05f, C3(220, 220, 214));
        }
        lib_end(P_HOUSE);
    }
    lib_begin(); PR(M_CYL8, 1.5f, 1.4f, 1.5f, 0, 0.75f, 0, 0, 0, PI_F / 2, C3(214, 186, 92)); lib_end(P_HAY);
    lib_begin(); P(M_BOX, 1.2f, 1.2f, 1.6f, 0, 0.6f, 0, C3(214, 186, 92)); lib_end(P_HAY);
    for (int v = 0; v < 2; v++) {   // fence pieces
        lib_begin();
        rgb_t c = v ? C3(240, 240, 236) : C3(120, 90, 60);
        for (int i = -1; i <= 1; i++) P(M_BOX, 0.15f, 1.2f, 0.15f, i * 1.8f, 0.6f, 0, c);
        P(M_BOX, 3.8f, 0.12f, 0.08f, 0, 0.9f, 0, c); P(M_BOX, 3.8f, 0.12f, 0.08f, 0, 0.5f, 0, c);
        lib_end(P_FENCE);
    }
    static const rgb_t SIGN_C[4] = {C3(40, 120, 60), C3(240, 200, 30), C3(240, 240, 236), C3(200, 40, 40)};
    for (int v = 0; v < 4; v++) { lib_begin(); P(M_BOX, 0.1f, 2.6f, 0.1f, 0, 1.3f, 0, C3(150, 150, 154)); P(M_BOX, v == 1 ? 1.0f : 1.6f, v == 1 ? 1.0f : 0.9f, 0.06f, 0, 2.5f, 0.06f, SIGN_C[v]); lib_end(P_SIGN); }
    lib_begin(); P(M_CYL6, 0.3f, 9, 0.3f, 0, 4.5f, 0, C3(110, 80, 55)); P(M_BOX, 2.4f, 0.16f, 0.16f, 0, 8.3f, 0, C3(110, 80, 55)); PD(M_BOX, 0.12f, 0.25f, 0.12f, 1, 8.5f, 0, C3(120, 140, 120)); lib_end(P_POLE);
    lib_begin(); P(M_CYL6, 0.2f, 7, 0.2f, 0, 3.5f, 0, C3(90, 94, 100)); P(M_BOX, 0.12f, 0.12f, 1.6f, 0, 6.9f, 0.8f, C3(90, 94, 100)); P(M_BOX, 0.4f, 0.15f, 0.6f, 0, 6.8f, 1.5f, C3(250, 240, 200))->f |= PF_GLOW; lib_end(P_LAMP);
    for (int v = 0; v < 4; v++) {   // billboards
        lib_begin();
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.3f, 5, 0.3f, s * 2.5f, 2.5f, 0, C3(110, 110, 114));
        MPart *f = P(M_BOX, 8, 3.8f, 0.25f, 0, 6.6f, 0, rnd_paint()); f->f |= PF_LIT; f->role = 1;
        lib_photo(0, 6.6f, 0.14f, 3.75f, 1.7f, 0); lib_photo(0, 6.6f, -0.14f, 3.75f, 1.7f, PI_F);   // a cute animal photo on each face
        lib_end(P_BOARD);
    }
    for (int v = 0; v < 2; v++) { lib_begin(); rgb_t c = v ? C3(200, 40, 40) : C3(240, 240, 236); P(M_BOX, 0.8f, 1.6f, 0.6f, 0, 0.8f, 0, c); P(M_BOX, 0.5f, 0.4f, 0.62f, 0, 1.2f, 0, C3(30, 30, 34)); P(M_BOX, 0.9f, 0.2f, 0.7f, 0, 1.7f, 0, v ? C3(240, 240, 236) : C3(40, 90, 190)); lib_end(P_PUMP); }
    lib_begin(); PR(M_CYL8, 2.6f, 6, 2.6f, 0, 2.0f, 0, PI_F / 2, 0, PI_F / 2, C3(236, 236, 230)); for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.3f, 0.8f, 2.2f, s * 2, 0.4f, 0, C3(80, 80, 84)); P(M_BOX, 6.1f, 0.4f, 2.62f, 0, 2.0f, 0, C3(200, 40, 40))->f |= PF_DECAL; lib_end(P_FUEL);
    for (int v = 0; v < 4; v++) { lib_begin(); P(M_CYL6, 0.08f, 2.2f, 0.08f, 0, 1.1f, 0, C3(230, 230, 230)); P(M_CONE6, 2.4f, 0.7f, 2.4f, 0, 2.3f, 0, rnd_paint())->role = 1; lib_end(P_UMBR); }
    lib_begin(); for (int i = 0; i < 4; i++) P(M_BOX, 0.15f, 2, 0.15f, i & 1 ? 0.8f : -0.8f, 1, i & 2 ? 0.8f : -0.8f, C3(240, 240, 236)); P(M_BOX, 2, 1.4f, 2, 0, 2.7f, 0, C3(230, 60, 50))->role = 1; P(M_ROOF, 2.4f, 0.8f, 2.4f, 0, 3.8f, 0, C3(240, 240, 236))->role = 2; lib_end(P_LIFEG);
    for (int v = 0; v < 3; v++) { lib_begin(); rgb_t c = v == 0 ? C3(80, 170, 190) : v == 1 ? C3(240, 200, 120) : C3(200, 120, 160); P(M_BOX, 4, 2.6f, 3.2f, 0, 1.3f, 0, c)->role = 1; PR(M_WEDGE, 4.6f, 0.8f, 3.8f, 0, 3.0f, 0, PI_F, 0, 0, C3(110, 80, 60))->role = 2 | RL_DARK; PD(M_BOX, 1.6f, 0.9f, 0.1f, 0, 1.6f, 1.62f, glass)->f |= PF_WIN; lib_end(P_SHACK); }
    for (int v = 0; v < 3; v++) { lib_begin(); P(M_BOX, 6, 3, 5, 0, 1.5f, 0, C3(130, 86, 52)); P(M_ROOF, 6.6f, 2.2f, 5.6f, 0, 4.1f, 0, C3(70, 60, 54)); P(M_BOX, 0.8f, 3, 0.8f, 2.5f, 4.2f, 0, C3(130, 126, 120)); PD(M_BOX, 1, 1.9f, 0.1f, -1, 0.95f, 2.52f, C3(80, 50, 30)); PD(M_BOX, 1.1f, 0.9f, 0.1f, 1.3f, 1.7f, 2.52f, glass)->f |= PF_WIN; lib_end(P_CABIN); }
    lib_begin(); for (int i = 0; i < 3; i++) PR(M_CYL6, 0.5f, 4, 0.5f, (i - 1) * 0.5f, 0.25f + (i == 1 ? 0.45f : 0), 0, 0, PI_F / 2, 0, C3(130, 90, 55)); lib_end(P_LOGS);
    lib_begin(); for (int i = 0; i < 4; i++) PR(M_BOX, 0.25f, 14, 0.25f, i & 1 ? 1.4f : -1.4f, 7, i & 2 ? 1.4f : -1.4f, 0, i & 2 ? -0.1f : 0.1f, i & 1 ? -0.1f : 0.1f, C3(70, 70, 74)); P(M_BOX, 3.2f, 0.25f, 3.2f, 0, 2, 0, C3(70, 70, 74)); P(M_BOX, 2.2f, 0.25f, 2.2f, 0, 8, 0, C3(70, 70, 74)); P(M_BOX, 1, 1, 1, 0, 14, 0, C3(40, 40, 44));
    P(M_BOX, 1, 1.8f, 1, 4.5f, 0.9f, 0, C3(60, 60, 64)); PR(M_BOX, 0.4f, 0.4f, 4.4f, 4.5f, 2.2f, 0, PI_F / 2, 0.25f, 0, C3(240, 200, 30)); lib_end(P_DERRICK);
    lib_begin(); P(M_BOX, 0.08f, 1, 0.08f, 0, 0.5f, 0, C3(110, 80, 55)); P(M_BOX, 0.3f, 0.3f, 0.55f, 0, 1.12f, 0, C3(50, 60, 110))->role = 1; lib_end(P_MAILBOX);
    lib_begin(); P(M_CYL6, 0.35f, 0.7f, 0.35f, 0, 0.35f, 0, C3(210, 40, 36)); P(M_ICO, 0.36f, 0.3f, 0.36f, 0, 0.72f, 0, C3(210, 40, 36)); PD(M_BOX, 0.6f, 0.12f, 0.12f, 0, 0.45f, 0, C3(200, 200, 200)); lib_end(P_HYDRANT);
    lib_begin(); P(M_CONE6, 0.5f, 0.7f, 0.5f, 0, 0.35f, 0, C3(250, 120, 20)); P(M_BOX, 0.6f, 0.06f, 0.6f, 0, 0.03f, 0, C3(250, 120, 20)); lib_end(P_CONE);
    for (int v = 0; v < 2; v++) { lib_begin(); P(M_CYL8, 0.7f, 1.0f, 0.7f, 0, 0.5f, 0, v ? C3(40, 110, 200) : C3(210, 40, 30))->role = 1; PD(M_CYL8, 0.72f, 0.08f, 0.72f, 0, 0.75f, 0, C3(240, 200, 30))->role = 2; lib_end(P_BARREL); }
    lib_begin(); for (int i = 0; i < 4; i++) PR(M_BOX, 0.3f, 10, 0.3f, i & 1 ? 1.6f : -1.6f, 5, i & 2 ? 1.6f : -1.6f, 0, i & 2 ? -0.06f : 0.06f, i & 1 ? -0.06f : 0.06f, C3(120, 86, 56)); P(M_BOX, 4, 2.4f, 4, 0, 11, 0, C3(130, 96, 60)); P(M_PYR, 5, 1.8f, 5, 0, 13.1f, 0, C3(90, 70, 50)); lib_end(P_RANGER);
    for (int v = 0; v < 3; v++) {   // flying saucers
        lib_begin();
        rgb_t hull = v == 0 ? C3(190, 196, 206) : v == 1 ? C3(120, 200, 120) : C3(170, 150, 210);
        P(M_CONE6, 9, 1.2f, 9, 0, 0.6f, 0, hull);
        PR(M_CONE6, 9, 0.9f, 9, 0, -0.45f, 0, 0, PI_F, 0, cscale(hull, 0.75f));
        P(M_ICO, 3.4f, 2.4f, 3.4f, 0, 1.2f, 0, C3(120, 220, 240));
        for (int i = 0; i < 6; i++) { MPart *l = PD(M_BOX, 0.5f, 0.35f, 0.5f, cosf(i * 1.047f) * 3.9f, 0.05f, sinf(i * 1.047f) * 3.9f, i & 1 ? C3(250, 230, 80) : C3(250, 80, 80)); l->f |= PF_GLOW | PF_SPIN; }
        lib_end(P_SAUCER);
    }
    for (int v = 0; v < 8; v++) {   // parked cars
        lib_begin();
        Dims d;
        static const int PK[8] = {V_SEDAN, V_HATCH, V_WAGON, V_PICKUP, V_VAN, V_SPORT, V_SEDAN, V_SPORT};
        build_vehicle(PK[v], &d);
        lib_end(P_PARKED);
    }
    for (int v = 0; v < 3; v++) {   // a pickup with a boat or a camper behind, parked
        lib_begin();
        Dims d, td;
        build_vehicle(V_PICKUP, &d);
        int a = cmn;
        float ax = build_trailer(v == 1 ? T_CAMPER : T_BOAT, &td);
        (void)ax;
        for (int i = a; i < cmn; i++) cm[i].o[2] -= d.hl;
        lib_end(P_PARKBOAT);
    }
    for (int v = 0; v < 2; v++) { lib_begin(); P(M_BOX, 3, 0.1f, 1.6f, 0, 2.6f, 0, C3(60, 120, 170))->role = 1; for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.1f, 2.5f, 0.1f, s * 1.4f, 1.25f, -0.7f, C3(160, 160, 166)); P(M_BOX, 2.8f, 1.8f, 0.05f, 0, 1.4f, -0.75f, C3(120, 160, 190)); P(M_BOX, 2, 0.1f, 0.4f, 0, 0.5f, -0.5f, C3(110, 80, 55)); lib_photo(0, 1.45f, -0.72f, 1.2f, 0.75f, 0); lib_photo(0, 1.45f, -0.78f, 1.2f, 0.75f, PI_F); lib_end(P_BUSSTOP); }
    build_farm(); build_animals(); build_animals2(); build_prizes(); build_stores(); build_tlights(); build_street_things(); build_gantries();
    for (int v = 0; v < 6; v++) {   // parking garages: two to four open decks, the ramps run up one long side, all parallel
        static const uint8_t GN[6] = {2, 3, 3, 4, 2, 4};
        int n = GN[v];
        garage_n[v] = (uint8_t)n;
        lib_begin();
        rgb_t con = cmix(C3(176, 172, 164), C3(150, 154, 160), frand()), stripe = rnd_paint();
        for (int k = 1; k <= n; k++) {
            P(M_BOX, GA_L, 0.35f, GA_W - GA_RW, 0, GA_H * k - 0.18f, GA_RW * 0.5f, con);   // the deck
            PR(M_BOX, sqrtf(GA_L * GA_L + GA_H * GA_H), 0.3f, GA_RW, 0, GA_H * (k - 0.5f) - 0.15f, -GA_W * 0.5f + GA_RW * 0.5f, 0, 0, atanf(GA_H / GA_L), cscale(con, 0.92f));   // its ramp
            P(M_BOX, GA_L, 0.9f, 0.25f, 0, GA_H * k + 0.45f, GA_W * 0.5f - 0.12f, k == n ? stripe : con)->role = k == n ? 1 : 0;   // the wall along the far side
            PD(M_BOX, GA_L, 0.3f, 0.27f, 0, GA_H * k - 0.5f, GA_W * 0.5f - 0.1f, stripe)->role = 1;   // a colored band on each level
        }
        for (int i = -1; i <= 1; i++) for (int j = 0; j < 3; j++) {   // columns through every level
            float z = j == 0 ? -GA_W * 0.5f + 0.3f : j == 1 ? -GA_W * 0.5f + GA_RW + 0.2f : GA_W * 0.5f - 0.3f;
            P(M_BOX, 0.6f, GA_H * n, 0.6f, i * (GA_L * 0.5f - 0.3f), GA_H * n * 0.5f, z, con);
        }
        P(M_BOX, 1.6f, 2.2f, 0.2f, GA_L * 0.5f - 1.2f, GA_H * n + 1.6f, GA_W * 0.5f - 0.3f, C3(40, 90, 200))->f |= PF_LIT;   // the P sign
        P(M_BOX, 0.6f, 1.2f, 0.22f, GA_L * 0.5f - 1.4f, GA_H * n + 1.6f, GA_W * 0.5f - 0.25f, C3(250, 250, 250))->f |= PF_LIT;
        lib_end(P_GARAGE);
    }
    lib_begin(); P(M_ICO, 1.0f, 0.8f, 1.0f, 0, 0.4f, 0, C3(150, 120, 70)); lib_end(P_TUMBLE);
    lib_begin(); P(M_BOX, 1.2f, 0.7f, 0.8f, 0, 0.35f, 0, C3(120, 76, 40)); P(M_BOX, 1.24f, 0.3f, 0.84f, 0, 0.82f, 0, C3(220, 180, 60)); PD(M_BOX, 0.2f, 0.2f, 0.05f, 0, 0.65f, 0.42f, C3(40, 40, 40)); lib_end(P_LOOT);
    load_step(23);
    build_ramps();
    build_bridges();
    build_hi();   // last, once every built look is made
    load_step(91);
    build_car_free();
    load_step(92);
    build_bldg_free();
}

// ---------- chunks of things, made when they come near, kept while near
#define CHUNK 64.0f
#ifdef SDLGL
#define CHN 64   // room for things out to the farthest Draw Distance
#else
#define CHN 16
#endif
#ifdef SDLGL
#define CHMAX 48   // room for herds, field fences and prizes
#else
#define CHMAX 16
#endif
static int ch_rad = 6;   // how many chunks out things are made and drawn, follows the Draw Distance
#define CH_RAD ch_rad
typedef struct { float x, y, z, yaw, sc; uint32_t id; float hp, flash; uint8_t type, var, alive; } Obj;
// Plants, buildings, houses, barns and rocks are stretched by their own number: sx across, sy in height. Drawing and touching both use it.
static void obj_stretch(const Obj *o, float *sx, float *sy) {
    *sx = *sy = 1;
    bool pl = is_plant(o->type), bl = o->type == P_BLDG || o->type == P_HOUSE || o->type == P_BARN || o->type == P_ROCK || o->type == P_BOULDER;
    uint32_t hh = o->id * 2654435761u;
    if (is_animal(o->type)) { *sx = 0.9f + (hh & 255) / 255.0f * 0.2f; *sy = 0.92f + ((hh >> 8) & 255) / 255.0f * 0.16f; return; }   // a little longer or stockier, taller or lower
    if (!pl && !bl) return;
    *sy = pl ? 0.8f + (hh & 255) / 255.0f * 0.45f : o->type == P_BLDG ? 0.85f + (hh & 255) / 255.0f * 0.5f : 0.9f + (hh & 255) / 255.0f * 0.2f;
    *sx = 0.88f + ((hh >> 8) & 255) / 255.0f * 0.26f;
}
static float obj_top(const Obj *o) { float sx, sy; obj_stretch(o, &sx, &sy); return o->y + lib[o->type][o->var].hgt * o->sc * sy; }
typedef struct { int32_t cx, cz; uint8_t n, ok; Obj o[CHMAX]; } Chunk;
static Chunk *chunks;
#define NDEAD 1024
static uint32_t dead_ids[NDEAD];
static int dead_n, dead_pos;
static uint32_t dead_seed;   // the world the list belongs to: another world starts with nothing destroyed
static void dead_check(void) { if (dead_seed != wseed) { dead_seed = wseed; dead_n = dead_pos = 0; } }
static uint8_t dead_why[NDEAD];   // 0 blown up, 1 ran off
static void mark_dead_why(uint32_t id, int why) { dead_check(); dead_ids[dead_pos] = id; dead_why[dead_pos] = (uint8_t)why; dead_pos = (dead_pos + 1) % NDEAD; if (dead_n < NDEAD) dead_n++; }
static void mark_dead(uint32_t id) { mark_dead_why(id, 0); }
static int dead_reason(uint32_t id) { dead_check(); for (int i = 0; i < dead_n; i++) if (dead_ids[i] == id) return dead_why[i]; return -1; }   // -1 still there, it comes back once the list moves past it
static bool is_dead(uint32_t id) { dead_check(); for (int i = 0; i < dead_n; i++) if (dead_ids[i] == id) return true; return false; }
// Prizes picked up stay picked up in this world: their numbers are kept in their own little file, and in a saved game.
// The number comes from the piece of land and the prize's place in it, never from what else stands there, so a change of Detail does not bring one back.
#define NTAKEN 8192   // past this many the oldest comes back
static uint32_t tk_id[NTAKEN], tk_seed;
static int tk_n;
static bool tk_loaded;
static void blob_save(const char *name, const char *txt);
static char *blob_load(const char *name);
static uint32_t prize_id(int cx, int cz, int k) { return hash3((uint32_t)cx, (uint32_t)cz, (uint32_t)k * 7919u + 0x9A12Eu); }   // k 0 on the ground, 1 and up on garages and roofs
static void taken_load(void) {   // the first line is the world they belong to, another world starts with none
    if (tk_loaded && tk_seed == wseed) return;
    tk_loaded = true; tk_seed = wseed; tk_n = 0;
    char *s = blob_load("taken");
    if (!s) return;
    char *c = s, *e;
    if ((uint32_t)strtoul(c, &e, 16) == wseed && e != c)
        for (c = e; tk_n < NTAKEN; c = e) { uint32_t v = (uint32_t)strtoul(c, &e, 16); if (e == c) break; tk_id[tk_n++] = v; }
    free(s);
}
static bool prize_taken(uint32_t id) { taken_load(); for (int i = 0; i < tk_n; i++) if (tk_id[i] == id) return true; return false; }
static void prize_keep(uint32_t id) {
    if (prize_taken(id)) return;
    if (tk_n >= NTAKEN) { memmove(tk_id, tk_id + 1, sizeof tk_id[0] * (NTAKEN - 1)); tk_n = NTAKEN - 1; }
    tk_id[tk_n++] = id;
    size_t cap = (size_t)tk_n * 10 + 16, o = 0;
    char *b = malloc(cap);
    if (!b) return;
    o += (size_t)snprintf(b + o, cap - o, "%x\n", (unsigned)wseed);
    for (int i = 0; i < tk_n; i++) o += (size_t)snprintf(b + o, cap - o, "%x\n", (unsigned)tk_id[i]);
    blob_save("taken", b);
    free(b);
}
static inline Chunk *chunk_slot(int cx, int cz) { return &chunks[(cz & (CHN - 1)) * CHN + (cx & (CHN - 1))]; }

typedef struct { uint8_t type, w, dmin, dmax, band; } Spawn;   // band: placed at dmin from the road, facing it
static const Spawn SP_CITY[] = {{P_BLDG, 46, 13, 90, 0}, {P_GARAGE, 2, 16, 80, 0}, {P_HOUSE, 6, 14, 60, 0}, {P_LAMP, 12, 7, 7, 1}, {P_HYDRANT, 5, 7, 7, 1}, {P_BUSSTOP, 3, 8, 8, 1}, {P_BOARD, 4, 14, 30, 0}, {P_BOARD, 2, 15, 15, 1},
                                {P_PARKED, 14, 6, 6, 1}, {P_MAILBOX, 3, 7, 7, 1}, {P_TREE, 5, 9, 40, 0}, {P_PUMP, 3, 12, 30, 0}, {P_BARREL, 3, 8, 20, 0}, {P_FUEL, 1, 15, 40, 0}, {0, 0, 0, 0, 0}};
static const Spawn SP_MOUNT[] = {{P_PINE, 50, 9, 255, 0}, {P_BIRCH, 5, 9, 255, 0}, {P_YUCCA, 3, 8, 255, 0}, {P_ROCK, 12, 8, 255, 0}, {P_BOULDER, 6, 12, 255, 0}, {P_CABIN, 3, 16, 120, 0}, {P_SIGN, 4, 7, 7, 1}, {P_POLE, 4, 9, 9, 1}, {P_RANGER, 1, 30, 255, 0}, {P_LOGS, 3, 10, 80, 0}, {0, 0, 0, 0, 0}};
static const Spawn SP_BEACH[] = {{P_PALM, 30, 8, 120, 0}, {P_UMBR, 18, 10, 200, 0}, {P_LIFEG, 4, 20, 200, 0}, {P_SHACK, 5, 12, 60, 0}, {P_PARKBOAT, 4, 6, 6, 1}, {P_PARKED, 6, 6, 6, 1}, {P_SIGN, 3, 7, 7, 1}, {P_FENCE, 3, 9, 9, 1}, {P_BARREL, 2, 10, 60, 0}, {0, 0, 0, 0, 0}};
static const Spawn SP_PLAINS[] = {{P_BARN, 4, 20, 160, 0}, {P_SILO, 3, 24, 160, 0}, {P_HAY, 18, 10, 255, 0}, {P_FENCE, 14, 9, 9, 1}, {P_TREE, 16, 10, 255, 0}, {P_HOUSE, 4, 16, 90, 0}, {P_WTOWER, 1, 30, 200, 0},
                                  {P_WINDMILL, 3, 20, 200, 0}, {P_POLE, 8, 9, 9, 1}, {P_MAILBOX, 3, 7, 7, 1}, {P_SIGN, 3, 7, 7, 1}, {P_FUEL, 1, 20, 100, 0},
                                  {P_PARKED, 3, 12, 60, 0}, {P_BOARD, 3, 16, 16, 1}, {P_SHACK, 2, 16, 120, 0}, {P_BARREL, 3, 10, 80, 0}, {P_ROCK, 4, 10, 255, 0},
                                  {P_BOULDER, 2, 20, 255, 0}, {P_LOGS, 2, 14, 120, 0}, {P_DERRICK, 1, 40, 255, 0}, {P_CABIN, 1, 20, 140, 0}, {P_BUSSTOP, 1, 8, 8, 1}, {0, 0, 0, 0, 0}};
static const Spawn SP_DESERT[] = {{P_CACTUS, 30, 8, 255, 0}, {P_YUCCA, 12, 7, 255, 0}, {P_JOSHUA, 9, 10, 255, 0}, {P_ROCK, 10, 8, 255, 0}, {P_MESA, 2, 70, 255, 0}, {P_DERRICK, 3, 25, 255, 0}, {P_TUMBLE, 8, 6, 60, 0}, {P_POLE, 6, 9, 9, 1}, {P_SIGN, 4, 7, 7, 1},
                                  {P_PUMP, 2, 12, 20, 0}, {P_FUEL, 2, 16, 40, 0}, {P_BOULDER, 3, 15, 255, 0}, {P_SHACK, 2, 14, 80, 0}, {P_BARREL, 3, 10, 80, 0},
                                  {P_PARKED, 2, 12, 60, 0}, {P_BOARD, 2, 16, 16, 1}, {P_WTOWER, 1, 30, 200, 0}, {P_WINDMILL, 1, 25, 200, 0}, {0, 0, 0, 0, 0}};
static const Spawn SP_FOREST[] = {{P_PINE, 40, 8, 255, 0}, {P_TREE, 36, 8, 255, 0}, {P_LOGS, 5, 10, 100, 0}, {P_CABIN, 3, 16, 100, 0}, {P_RANGER, 1, 30, 255, 0}, {P_ROCK, 6, 9, 255, 0}, {P_SIGN, 3, 7, 7, 1}, {0, 0, 0, 0, 0}};
// The second kind of forest: autumn woods of reds and golds with birches, chosen in big patches of the forest land.
static const Spawn SP_WOODS[] = {{P_AUTUMN, 36, 8, 255, 0}, {P_BIRCH, 24, 8, 255, 0}, {P_TREE, 12, 8, 255, 0}, {P_PINE, 6, 9, 255, 0}, {P_LOGS, 5, 10, 100, 0}, {P_CABIN, 3, 16, 100, 0},
                                 {P_ROCK, 6, 9, 255, 0}, {P_SIGN, 3, 7, 7, 1}, {P_HAY, 2, 12, 80, 0}, {0, 0, 0, 0, 0}};
static const Spawn SP_SAVANNA[] = {{P_ACACIA, 22, 9, 255, 0}, {P_ROCK, 8, 9, 255, 0}, {P_BOULDER, 5, 14, 255, 0}, {P_YUCCA, 3, 8, 255, 0}, {P_SHACK, 1, 14, 80, 0}, {P_POLE, 5, 9, 9, 1}, {P_SIGN, 3, 7, 7, 1},
                                   {P_WTOWER, 1, 30, 200, 0}, {P_WINDMILL, 1, 25, 200, 0}, {P_FUEL, 1, 16, 40, 0}, {0, 0, 0, 0, 0}};
// Parts of a city are upscale or run-down, from a slow noise over the land: shiny towers, street trees and fountains
// in one, old brick walk-ups, warehouses, dumpsters and power poles in the other.
static const Spawn SP_CITY_UP[] = {{P_BLDG, 50, 13, 90, 0}, {P_GARAGE, 2, 16, 80, 0}, {P_LAMP, 14, 7, 7, 1}, {P_TREE, 10, 8, 8, 1}, {P_PLANTER, 8, 9, 9, 1}, {P_HYDRANT, 4, 7, 7, 1},
                                   {P_BUSSTOP, 3, 8, 8, 1}, {P_FOUNTAIN, 3, 16, 40, 0}, {P_PARKED, 10, 6, 6, 1}, {P_TREE, 6, 10, 40, 0}, {P_BOARD, 2, 15, 15, 1}, {0, 0, 0, 0, 0}};
static const Spawn SP_CITY_RUN[] = {{P_BLDG, 40, 13, 70, 0}, {P_HOUSE, 6, 14, 50, 0}, {P_POLE, 8, 8, 8, 1}, {P_LAMP, 4, 7, 7, 1}, {P_DUMPSTER, 7, 9, 30, 0}, {P_BARREL, 6, 8, 30, 0},
                                    {P_FENCE, 5, 9, 9, 1}, {P_PARKED, 10, 6, 6, 1}, {P_BOARD, 5, 14, 30, 0}, {P_HYDRANT, 3, 7, 7, 1}, {P_MAILBOX, 2, 7, 7, 1}, {P_PUMP, 2, 12, 30, 0}, {0, 0, 0, 0, 0}};
static inline float city_tone(float x, float z) { return vnoise2(x * (1 / 650.0f), z * (1 / 650.0f), wseed * 5u + 77u); }   // over 0.25 upscale, under -0.25 run-down
static const Spawn *const SPAWNS[NB] = {SP_CITY, SP_MOUNT, SP_BEACH, SP_PLAINS, SP_DESERT, SP_FOREST};
static const uint8_t TRIES[NB] = {22, 13, 12, 15, 12, 20};

static uint32_t grng;
static inline uint32_t g32(void) { grng ^= grng << 13; grng ^= grng >> 17; grng ^= grng << 5; return grng; }
static inline float gf(void) { return (g32() & 0xFFFFFF) / 16777216.0f; }

// ---------- zones and stores: every zone has its own color, and stores stand beside the roads now and then
enum { ZN_CITY, ZN_MOUNT, ZN_BEACH, ZN_FARM, ZN_DESERT, ZN_PINE, ZN_AUTUMN, ZN_SAVANNA, ZN_N };
static const char *const ZONE_NAME[ZN_N] = {"City", "Mountain", "Beach", "Farm", "Desert", "Pine Forest", "Autumn Woods", "Savanna"};
static const rgb_t ZONE_COL[ZN_N] = {C3(255, 80, 200), C3(110, 190, 255), C3(40, 235, 215), C3(250, 225, 50), C3(255, 140, 40), C3(80, 230, 90), C3(255, 70, 60), C3(185, 120, 255)};
static int zone_at(float x, float z) {
    BMix m;
    biome_mix(x, z, &m);
    switch (m.dom) {
    case B_CITY: return ZN_CITY;
    case B_MOUNT: return ZN_MOUNT;
    case B_BEACH: return ZN_BEACH;
    case B_PLAINS: return ZN_FARM;
    case B_DESERT: return savanna_at(x, z) ? ZN_SAVANNA : ZN_DESERT;
    default: return woods_at(x, z) ? ZN_AUTUMN : ZN_PINE;
    }
}
#define ST_SP 1300.0f   // along each road, one stretch this long has room for one store
typedef struct { float x, z, yaw; int8_t zone, var; bool ok; uint32_t key; } Site;
static Site site_cache[512];
static bool store_site(int axis, int idx, int m, Site *out) {   // the store on one stretch of road, if that stretch has one
    uint32_t key = hash3((uint32_t)axis * 7919u + (uint32_t)idx, (uint32_t)m, wseed * 13u + 7u) | 1u;
    Site *c = &site_cache[(key ^ (key >> 13)) & 511];
    if (c->key == key) { *out = *c; return c->ok; }
    uint32_t h = hash3((uint32_t)axis * 131u + (uint32_t)idx, (uint32_t)m, wseed * 17u + 99u);
    float u = (h & 0xFFFF) / 65536.0f, side = (h >> 16) & 1 ? 1.0f : -1.0f, off = road_hw(axis, idx) + 17;
    float s = m * ST_SP + 250 + u * (ST_SP - 500), tx, tz;
    v3 p;
    road_point(axis, idx, s, &p, &tx, &tz);
    Site st;
    memset(&st, 0, sizeof st);
    st.key = key;
    st.x = p.x + tz * off * side; st.z = p.z - tx * off * side;
    st.yaw = atan2f(-tz * side, tx * side);   // its front faces the road
    float g = ground_h(st.x, st.z);
    bool ok = ((h >> 24) & 7) != 0 && g > 0.8f && fabsf(st.x) + fabsf(st.z) > 220 && road_dist(st.x, st.z, NULL) > off - 3 && deck_h(p.x, p.z) < -1e8f && bank_lift(p.x, p.z) <= 0;
    for (int k = 0; k < 4 && ok; k++) if (fabsf(ground_h(st.x + (k & 1 ? 9 : -9), st.z + (k & 2 ? 9 : -9)) - g) > 2.5f) ok = false;   // flat enough to stand on
    if (ok) { st.zone = (int8_t)zone_at(st.x, st.z); st.var = (int8_t)((h >> 20) & 3); }
    st.ok = ok;
    *c = st; *out = st;
    return ok;
}
static int store_near(float x, float z, float R, Site *out, int max) {   // the stores within R of a point
    int n = 0;
    int kr = (int)(R / NS_SP) + 1, k0 = (int)floorf(x / NS_SP + 0.5f), jr = (int)(R / EW_SP) + 1, j0 = (int)floorf(z / EW_SP + 0.5f);
    for (int axis = 0; axis < 2; axis++) {
        int c0 = axis == 0 ? k0 : j0, cr = axis == 0 ? kr : jr;
        float along = axis == 0 ? z : x;
        int m0 = (int)floorf((along - R) / ST_SP), m1 = (int)floorf((along + R) / ST_SP);
        for (int i = c0 - cr; i <= c0 + cr; i++) for (int m = m0; m <= m1; m++) {
            Site st;
            if (!store_site(axis, i, m, &st)) continue;
            float dx = st.x - x, dz = st.z - z;
            if (dx * dx + dz * dz > R * R) continue;
            if (n < max) out[n++] = st;
        }
    }
    return n;
}
static Site ch_st[6];   // stores near the piece of land being made: nothing else is put on their lot
static int ch_ns;

static int detail_level(void);   // the Detail setting, 0 Low. Free model buildings only from Medium up
static bool bf_all;   // test: every city building and house a free model one
static int force_var = -1;   // a chosen variant for the next chunk_add, ramps need theirs
static bool add_free;   // the next chunk_add skips the keep-apart check, for a prize on a garage or roof
static Obj *chunk_add(Chunk *c, int type, float x, float z, float yaw, float sc, float dy) {
    int fv = force_var;
    force_var = -1;
    if (c->n >= CHMAX || lib_nv[type] == 0) return NULL;
    uint32_t id = hash3((uint32_t)c->cx, (uint32_t)c->cz, (uint32_t)c->n * 977u + 13u);
    int nv = type == P_BLDG && lib_nv[type] > NVAR ? NVAR : lib_nv[type];   // the upscale and run-down buildings only where they are asked for
    int var = fv >= 0 && fv < lib_nv[type] ? fv : (int)(g32() % (uint32_t)nv);
    if (fv < 0 && lib_free0[type] && lib_nv[type] > lib_free0[type] && detail_level() > 0) { uint32_t hf = hash3(id, (uint32_t)type, 0xB1D6u); if (hf % 5 < (free_kind(type) ? 3u : 2u) || bf_all) var = lib_free0[type] + (int)((hf >> 8) % (uint32_t)(lib_nv[type] - lib_free0[type])); }   // two in five a free model building, three in five a free model of a small thing, picked from its spot alone so every other spot stays as it was
    const Model *md = &lib[type][var];
    float rad = md->rad * sc;
    if (type != P_STORE) for (int i = 0; i < ch_ns; i++) { float dx = ch_st[i].x - x, dz = ch_st[i].z - z; if (dx * dx + dz * dz < (rad + 15) * (rad + 15)) return NULL; }
    for (int i = 0; i < c->n && !add_free; i++) {   // keep away from the others in this chunk
        float dx = c->o[i].x - x, dz = c->o[i].z - z, r2 = lib[c->o[i].type][c->o[i].var].rad * c->o[i].sc;
        if (dx * dx + dz * dz < (rad + r2) * (rad + r2) * 0.6f) return NULL;
    }
    if (type != P_STORE && type != P_BRIDGE && type != P_TLIGHT && !(type == P_LAMP && add_free) && type != P_RAMP && PT[type].hgt > 0) {   // never standing on a beltway or a diagonal
        RoadHit h; float d = road_dist(x, z, &h);
        if (h.axis >= 4 && d < ROAD_HW + 0.6f + (PT[type].crad > 0 ? PT[type].crad * sc : rad * 0.75f)) return NULL;
    }
    Obj *o = &c->o[c->n++];
    memset(o, 0, sizeof *o);
    o->id = id; o->type = (uint8_t)type; o->var = (uint8_t)var; o->x = x; o->z = z; o->yaw = yaw; o->sc = sc;
    o->hp = PT[type].hp * (type == P_BLDG ? 0.5f + md->hgt / 40 : 1);
    float gy = ground_h(x, z);
    if (is_plant(type)) {   // a tree stands on the lowest ground around its trunk
        for (int k = 0; k < 4; k++) { float g = ground_h(x + (k & 1 ? 0.8f : -0.8f) * sc, z + (k & 2 ? 0.8f : -0.8f) * sc); if (g < gy) gy = g; }
        gy -= 0.1f;
    } else if (rad > 4) {   // big things sit on the lowest of their corners
        for (int k = 0; k < 4; k++) { float g = ground_h(x + (k & 1 ? rad : -rad) * 0.6f, z + (k & 2 ? rad : -rad) * 0.6f); if (g < gy) gy = g; }
    }
    o->y = gy + dy;
    o->alive = !is_dead(id);
    return o;
}

#include "gr_life.inc"
#include "gr_hmodel.inc"

static void gen_chunk(Chunk *c, int cx, int cz) {
    c->cx = cx; c->cz = cz; c->n = 0; c->ok = 1;
    grng = hash3((uint32_t)cx, (uint32_t)cz, wseed * 31u + 5u) | 1u;
    float x0 = cx * CHUNK, z0 = cz * CHUNK;
    BMix bm;
    biome_mix(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f, &bm);
    int dom = bm.dom;
    float tone = dom == B_CITY ? city_tone(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f) : 0;
    const Spawn *sp = dom == B_CITY && tone > 0.25f ? SP_CITY_UP : dom == B_CITY && tone < -0.25f ? SP_CITY_RUN : dom == B_FOREST && woods_at(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f) ? SP_WOODS : dom == B_DESERT && savanna_at(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f) ? SP_SAVANNA : SPAWNS[dom];
    // a bridge whose crossing lies in this piece goes in first, so nothing else is put where it stands
    if (WOV(WO_BRIDGES) > 0) {
        int k = (int)floorf((x0 + CHUNK * 0.5f) / NS_SP + 0.5f), j = (int)floorf((z0 + CHUNK * 0.5f) / EW_SP + 0.5f);
        float xc, zc;
        if (lift_ew(j, ns_x(k, ew_z(j, x0 + CHUNK * 0.5f)), &xc, &zc) > 0 && xc >= x0 && xc < x0 + CHUNK && zc >= z0 && zc < z0 + CHUNK) {
            float d = (ew_z(j, xc + 1) - ew_z(j, xc - 1)) * 0.5f;
            force_var = (int)(g32() % 2);
            Obj *o = chunk_add(c, P_BRIDGE, xc, zc, atan2f(1, d), 1, 0);
            if (o) o->y = road_h(xc, zc);
        }
    }
    {   // a store whose lot lies in this piece
        ch_ns = store_near(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f, CHUNK * 0.71f + 30, ch_st, 6);
        for (int i = 0; i < ch_ns; i++) {
            Site *st = &ch_st[i];
            if (st->x < x0 || st->x >= x0 + CHUNK || st->z < z0 || st->z >= z0 + CHUNK) continue;
            force_var = st->zone * 4 + st->var;
            chunk_add(c, P_STORE, st->x, st->z, st->yaw, 1, 0);
        }
    }
    {   // traffic lights at the city crossings in this chunk: four poles, one for each way in
        int k0 = (int)floorf(x0 / NS_SP + 0.5f) - 1, j0 = (int)floorf(z0 / EW_SP + 0.5f) - 1;
        for (int k = k0; k <= k0 + 2; k++) for (int j = j0; j <= j0 + 2; j++) {
            float xc, zc;
            if (!tl_at(k, j, &xc, &zc) || xc < x0 || xc >= x0 + CHUNK || zc < z0 || zc >= z0 + CHUNK) continue;
            float hn = road_hw(0, k) + 1.6f, he = ROAD_HW + 2.2f;
            static const float SX[4] = {1, -1, -1, 1}, SZ[4] = {-1, 1, -1, 1};
            for (int q = 0; q < 4; q++) {   // 0 and 1 face the north to south road, 2 and 3 the east to west one
                float px = xc + SX[q] * (q < 2 ? hn : hn + 0.6f), pz = zc + SZ[q] * (q < 2 ? he + 0.6f : he);
                static const float YW[4] = {0, PI_F, PI_F / 2, -PI_F / 2};
                add_free = true; force_var = q < 2 ? 0 : 1;
                Obj *o = chunk_add(c, P_TLIGHT, px, pz, YW[q], 1, 0);
                add_free = false; force_var = -1;
                if (o) o->y = ground_h(px, pz);
            }
        }
    }
    {   // stop signs at the country crossings: all four ways for two plain roads, only the plain road where it meets a highway
        int k0 = (int)floorf(x0 / NS_SP + 0.5f) - 1, j0 = (int)floorf(z0 / EW_SP + 0.5f) - 1;
        for (int k = k0; k <= k0 + 2; k++) for (int j = j0; j <= j0 + 2; j++) {
            float xc, zc;
            if (tl_at(k, j, NULL, NULL) || bridge_on(k, j)) continue;
            xing_pos(k, j, &xc, &zc);
            if (xc < x0 || xc >= x0 + CHUNK || zc < z0 || zc >= z0 + CHUNK) continue;
            for (int q = 0; q < 4; q++) {
                int axis = q >> 1, sd = q & 1 ? 1 : -1;
                if (axis == 0 && road_is_hwy(0, k)) continue;
                float hw = road_hw(axis, axis ? j : k), ow = axis ? road_hw(0, k) : ROAD_HW, s = (axis ? xc : zc) + sd * (ow + 3.8f), tx, tz;
                v3 p;
                road_point(axis, axis ? j : k, s, &p, &tx, &tz);
                float o = -sd * (hw + 1.4f), px = p.x + tz * o, pz = p.z - tx * o;
                add_free = true; force_var = 2;
                Obj *ob = chunk_add(c, P_TLIGHT, px, pz, atan2f(tx, tz) + (sd > 0 ? PI_F : 0), 1, 0);
                add_free = false; force_var = -1;
                if (ob) ob->y = ground_h(px, pz);
            }
        }
    }
    xr_near(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f);
    if (xr_any) for (int a = 0; a < 4; a++) for (int i = 0; i < xr_c[a]->nc; i++) {   // and where a beltway or diagonal meets a main road
        const XCity *xc = xr_c[a]; const XCross *q = &xc->c[i];
        if (q->x < x0 - 60 || q->x > x0 + CHUNK + 60 || q->z < z0 - 60 || q->z > z0 + CHUNK + 60) continue;
        for (int e = 0; e < 4; e++) {
            bool other = e >> 1; int sd = e & 1 ? 1 : -1, ax = other ? q->oaxis : xr_axis(q->w), id = other ? q->oidx : xr_idx(xc->ix, xc->iz, q->w);
            if (!xc_stop(xc, q, other)) continue;
            if (q->end && !other && (sd > 0) != (q->s < (xc->z0 + xc->z1) * 0.5f)) continue;   // only the side the diagonal is on
            float hw = road_hw(ax, id), ow = other ? road_hw(xr_axis(q->w), 4 + (q->w < 4 ? -4 : 0)) : road_hw(q->oaxis, q->oidx), go = (ow + hw * q->cs) / q->sn + 3.8f, tx, tz, px = 0, pz = 0; v3 p;
            for (int t = 0; t < 8; t++, go += 2.5f) {   // far enough back to stand clear of both roads
                float sl, x, z, s = other ? q->so : q->s; road_xz(ax, id, s, &x, &z, &sl);
                road_point(ax, id, s + sd * go / sqrtf(1 + sl * sl), &p, &tx, &tz);
                float o = -sd * (hw + 1.4f); px = p.x + tz * o; pz = p.z - tx * o;
                if (road_dist(px, pz, NULL) > ROAD_HW + 0.8f) break;
            }
            if (px < x0 || px >= x0 + CHUNK || pz < z0 || pz >= z0 + CHUNK) continue;
            add_free = true; force_var = 2;
            Obj *ob = chunk_add(c, P_TLIGHT, px, pz, atan2f(tx, tz) + (sd > 0 ? PI_F : 0), 1, 0);
            add_free = false; force_var = -1;
            if (ob) ob->y = ground_h(px, pz);
        }
    }
    if (xr_any) for (int a = 0; a < 4; a++) for (int w = 0; w < 5; w++) {   // lamps along them in town
        const XCity *xc = xr_c[a];
        if (!xr_has(xc, w)) continue;
        int ax = xr_axis(w), id = xr_idx(xc->ix, xc->iz, w); float s0 = ax == 4 ? z0 : x0, hw = road_hw(ax, id) + 2.4f;
        for (int n = (int)ceilf((s0 - 12) / 46.0f); n * 46.0f < s0 + CHUNK + 12; n++) {
            float s = n * 46.0f, x, z, sl;
            if (s < xr_lo(xc, w) + 8 || s > xr_hi(xc, w) - 8) continue;
            road_xz(ax, id, s, &x, &z, &sl);
            float l = sqrtf(1 + sl * sl), tx = ax == 4 ? sl / l : 1 / l, tz = ax == 4 ? 1 / l : sl / l, side = n & 1 ? 1.0f : -1.0f, px = x + tz * hw * side, pz = z - tx * hw * side;
            if (px < x0 || px >= x0 + CHUNK || pz < z0 || pz >= z0 + CHUNK) continue;
            BMix m; biome_mix(x, z, &m);
            if (m.w[B_CITY] < 0.3f || ground_h(px, pz) < 0.3f || road_dist(px, pz, NULL) < ROAD_HW + 1.5f) continue;
            add_free = true; chunk_add(c, P_LAMP, px, pz, atan2f(x - px, z - pz), 1, 0); add_free = false;
        }
    }
    {   // street lights in rows along the main roads in towns and near stores, on alternate sides, arms over the road
        int k0 = (int)floorf(x0 / NS_SP + 0.5f) - 1, j0 = (int)floorf(z0 / EW_SP + 0.5f) - 1;
        for (int axis = 0; axis < 2; axis++) for (int r = 0; r < 3; r++) {
            int idx = (axis == 0 ? k0 : j0) + r;
            float s0 = axis == 0 ? z0 : x0, hw = road_hw(axis, idx) + 2.4f;
            int n0 = (int)ceilf(s0 / 46.0f);
            for (int n = n0; n * 46.0f < s0 + CHUNK; n++) {
                float s = n * 46.0f, x = axis == 0 ? ns_x(idx, s) : s, z = axis == 0 ? s : ew_z(idx, s);
                if (x < x0 - 40 || x >= x0 + CHUNK + 40 || z < z0 - 40 || z >= z0 + CHUNK + 40) continue;
                BMix m;
                biome_mix(x, z, &m);
                bool lit = m.w[B_CITY] > 0.3f;
                for (int i = 0; i < ch_ns && !lit; i++) { float dx = ch_st[i].x - x, dz = ch_st[i].z - z; lit = dx * dx + dz * dz < 150 * 150; }
                if (!lit) continue;
                float side = (n & 1) ? 1.0f : -1.0f, tx = axis == 0 ? 0 : 1, tz = axis == 0 ? 1 : 0;
                float px = x + tz * hw * side, pz = z - tx * hw * side;
                if (px < x0 || px >= x0 + CHUNK || pz < z0 || pz >= z0 + CHUNK || deck_h(x, z) > -1e8f || ground_h(px, pz) < 0.3f || road_dist(px, pz, NULL) < ROAD_HW + 1.2f) continue;
                float yaw = atan2f(x - px, z - pz);   // the arm reaches out over the road
                add_free = true;
                chunk_add(c, P_LAMP, px, pz, yaw, 1, 0);
                add_free = false;
            }
        }
        for (int i = 0; i < ch_ns; i++) {   // two lamps lighting each store's lot
            const Site *st = &ch_st[i];
            for (int sd = -1; sd <= 1; sd += 2) {
                float px = st->x + sinf(st->yaw) * 13 + cosf(st->yaw) * 9 * sd, pz = st->z + cosf(st->yaw) * 13 - sinf(st->yaw) * 9 * sd;
                if (px < x0 || px >= x0 + CHUNK || pz < z0 || pz >= z0 + CHUNK) continue;
                if (road_dist(px, pz, NULL) < ROAD_HW + 1) continue;
                add_free = true;
                chunk_add(c, P_LAMP, px, pz, st->yaw + PI_F, 1, 0);
                add_free = false;
            }
        }
    }
    {   // big green signs over the main roads, one on each way into a crossing, naming the road crossed ahead
        int k0 = (int)floorf(x0 / NS_SP + 0.5f) - 1, j0 = (int)floorf(z0 / EW_SP + 0.5f) - 1;
        for (int k = k0; k <= k0 + 2; k++) for (int j = j0; j <= j0 + 2; j++) {
            float xc, zc;
            tl_at(k, j, &xc, &zc);
            if (bridge_on(k, j)) continue;
            for (int q = 0; q < 4; q++) {   // 0 from the south, 1 from the north, 2 from the west, 3 from the east
                float gx, gz, yaw, hw;
                if (q < 2) { gz = zc + (q == 0 ? -90.0f : 90.0f); gx = ns_x(k, gz); yaw = q == 0 ? PI_F : 0; hw = road_hw(0, k); }
                else { gx = xc + (q == 2 ? -90.0f : 90.0f); gz = ew_z(j, gx); yaw = q == 2 ? -PI_F / 2 : PI_F / 2; hw = road_hw(1, j); }
                float span = 2 * (hw + 1.4f), ox = gx + cosf(yaw) * span * 0.5f, oz = gz - sinf(yaw) * span * 0.5f;   // stands on its right hand post, so the road under it is clear
                if (ox < x0 || ox >= x0 + CHUNK || oz < z0 || oz >= z0 + CHUNK || deck_h(gx, gz) > -1e8f || ground_h(gx, gz) < 0.3f) continue;
                add_free = true; force_var = (hw > 6 ? 2 : 0) + (q < 2 ? 0 : 1);
                Obj *o = chunk_add(c, P_GANTRY, ox, oz, yaw, 1, 0);
                add_free = false; force_var = -1;
                if (o) o->y = road_h(gx, gz);
                if (getenv("GR_SGDBG")) SDL_Log("gantry %s at %.0f %.0f", o ? "added" : "refused", ox, oz);
            }
        }
    }
    // now and then something lies on the road: cones and barrels, hay, or rocks that fell
    RoadHit rh;
    float rd = road_dist(x0 + CHUNK * 0.5f, z0 + CHUNK * 0.5f, &rh);
    bool start = abs(cx) <= 2 && abs(cz) <= 2;   // nothing in the way right at the start
    if (rd < 30 && gf() < WOV(WO_RAMPS) && !start) {   // a ramp on the shoulder, off the road, facing along it either way
        float s = !(rh.axis & 1) ? z0 + gf() * CHUNK : x0 + gf() * CHUNK, tx, tz;
        v3 p;
        road_point(rh.axis, rh.idx, s, &p, &tx, &tz);
        if (deck_h(p.x, p.z) < -1e8f && bank_lift(p.x, p.z) <= 0) {
            float dir = gf() < 0.5f ? 1 : -1, side = gf() < 0.5f ? 1 : -1;
            int v = ramp_pick();
            float sc = 0.75f + gf() * 0.4f;   // each one a different size
            float off = (road_hw(rh.axis, rh.idx) + RD[v].w * sc * 0.5f + 0.7f) * side;
            float x = p.x + tz * off, z = p.z - tx * off, half = ramp_len(&RD[v]) * sc * 0.5f;
            float foot = fminf(ground_h(x, z), ground_h(x - tx * dir * half, z - tz * dir * half));
            float clear = ROAD_HW + RD[v].w * sc * 0.5f;   // the middle and both ends stay off every road, a crossing one too
            if (road_dist(x, z, NULL) < clear || road_dist(x + tx * half, z + tz * half, NULL) < clear || road_dist(x - tx * half, z - tz * half, NULL) < clear) goto no_ramp;
            force_var = v;
            Obj *o = chunk_add(c, P_RAMP, x, z, atan2f(tx * dir, tz * dir), sc, 0);
            if (o) o->y = fminf(foot, p.y) - 0.03f;   // the low end sits on the ground
        }
    }
no_ramp:
    if (rd < 60 && gf() < WOV(WO_RAMPS) && !start && dom != B_CITY) {   // ramps and mounds out in the open
        float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK, d = road_dist(x, z, NULL);
        if (d > 12 && d < 50 && ground_h(x, z) > 0.6f) { force_var = ramp_pick(); chunk_add(c, P_RAMP, x, z, gf() * 6.28f, 0.75f + gf() * 0.4f, 0); }
    }
    if (rd < 30 && gf() < WOV(WO_OBST) && !start) {
        float s = !(rh.axis & 1) ? z0 + gf() * CHUNK : x0 + gf() * CHUNK, tx, tz;
        v3 p;
        road_point(rh.axis, rh.idx, s, &p, &tx, &tz);
        if (deck_h(p.x, p.z) > -1e8f) goto no_obst;   // not on a raised road
        int t = dom == B_MOUNT ? P_ROCK : dom == B_PLAINS ? P_HAY : dom == B_DESERT ? P_TUMBLE : gf() < 0.5f ? P_CONE : P_BARREL;
        int n = t == P_ROCK ? 2 : 5;
        float lane = gf() < 0.5f ? -1.8f : 1.8f;
        for (int i = 0; i < n; i++) chunk_add(c, t, p.x + tz * (lane + (gf() - 0.5f) * 2) + tx * i * 2.2f, p.z - tx * (lane + (gf() - 0.5f) * 2) + tz * i * 2.2f, gf() * 6.28f, t == P_ROCK ? 0.6f : 1, 0);
    }
no_obst:;
    life_spawn(c, dom, x0, z0, sp == SP_WOODS, rd);
    int tw = 0;
    for (int i = 0; sp[i].w; i++) tw += sp[i].w;
    int tries = (int)(TRIES[dom] * WOV(WO_SCENERY) + 0.5f);
    for (int a = 0; a < tries && c->n < CHMAX; a++) {
        float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK;
        float d = road_dist(x, z, &rh);
        int pick = (int)(g32() % (uint32_t)tw), i = 0;
        while (pick >= sp[i].w) { pick -= sp[i].w; i++; }
        const Spawn *s = &sp[i];
        bool tree = is_plant(s->type);
        float yaw = gf() * 6.28f, sc = tree ? 0.75f + gf() * 0.6f : 1;
        if (s->band) {
            if (d > 40) continue;
            float tx, tz;
            v3 p;
            road_point(rh.axis, rh.idx, !(rh.axis & 1) ? z : x, &p, &tx, &tz);
            float off = s->dmin + gf() * 0.6f + road_extra(rh.axis, rh.idx);
            x = p.x + tz * off * rh.side; z = p.z - tx * off * rh.side;
            yaw = atan2f(tx, tz) + (s->type == P_PARKED || s->type == P_PARKBOAT ? (rh.side > 0 ? 0 : PI_F) : (rh.side > 0 ? -PI_F / 2 : PI_F / 2));
            if (s->type == P_FENCE) yaw += PI_F / 2;
            if (x < x0 || x >= x0 + CHUNK || z < z0 || z >= z0 + CHUNK) continue;
            if (bank_lift(x, z) > 0.5f || deck_h(x, z) > -1e8f) continue;   // not beside or under a bridge
        } else {
            float rad = lib[s->type][0].rad * sc;
            if (d < s->dmin || d > s->dmax || d - rad < 7.5f) continue;
            if (s->type == P_BLDG || s->type == P_HOUSE || s->type == P_SHACK || s->type == P_CABIN || s->type == P_BARN || s->type == P_GARAGE) {   // face the road
                float tx, tz;
                v3 p;
                road_point(rh.axis, rh.idx, !(rh.axis & 1) ? z : x, &p, &tx, &tz);
                yaw = atan2f(tx, tz) + (rh.side > 0 ? -PI_F / 2 : PI_F / 2);
            }
        }
        float gh = ground_h(x, z);
        if (gh < 0.4f) continue;
        if (s->type == P_UMBR && gh > 5) continue;
        if (s->type == P_BLDG && lib_nv[P_BLDG] >= NVAR * 2 && fabsf(tone) > 0.25f && gf() < 0.7f) force_var = NVAR + (tone > 0 ? 0 : NVAR / 2) + (int)(g32() % (NVAR / 2));   // mostly this district's own buildings
        chunk_add(c, s->type, x, z, yaw, sc, 0);
    }
    prize_spawn(c);
    family_spawn(c);
    if (dom != B_CITY && gf() < WOV(WO_SAUCERS)) {   // a saucer, hovering
        float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK;
        chunk_add(c, P_SAUCER, x, z, 0, 1, 14 + gf() * 22);
    }
    if (gf() < 0.035f) {   // a small chest of coins, away from the road
        float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK;
        if (road_dist(x, z, NULL) > 25 && ground_h(x, z) > 0.5f) chunk_add(c, P_LOOT, x, z, gf() * 6.28f, 1, 0);
    }
    prize_ground(c, x0, z0, rd);
    ch_ns = 0;
}

// Makes sure the chunks around a point are ready. At most budget new ones are made in one call.
static void chunks_update(float x, float z, int budget) {
    int ccx = (int)floorf(x / CHUNK), ccz = (int)floorf(z / CHUNK);
    for (int r = 0; r <= CH_RAD && budget > 0; r++)
        for (int dz = -r; dz <= r && budget > 0; dz++)
            for (int dx = -r; dx <= r && budget > 0; dx++) {
                if (abs(dx) != r && abs(dz) != r) continue;
                Chunk *c = chunk_slot(ccx + dx, ccz + dz);
                if (c->ok && c->cx == ccx + dx && c->cz == ccz + dz) continue;
                gen_chunk(c, ccx + dx, ccz + dz);
                budget--;
            }
}
static inline Chunk *chunk_get(int cx, int cz) { Chunk *c = chunk_slot(cx, cz); return (c->ok && c->cx == cx && c->cz == cz) ? c : NULL; }
