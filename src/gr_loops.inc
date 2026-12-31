// Beltways and diagonal roads. Included by gr_world.inc after ns_x and ew_z.
// A city can have a beltway, a highway all the way round it, and some cities and a few country areas have one diagonal road.
// A beltway is a rounded square made of four sides: which 0 east and 1 west run as x from z (road kind 4), 2 north and 3 south as z from x
// (road kind 5). They meet at the corners where both slope 45 degrees. Which 4 is the diagonal, kind 4. Each end is on a main road, ea its kind and ei its number.
// The road number holds the area and which one. A layout is only used when it is clean: it crosses the main roads at a good angle, and keeps
// away from their crossings, from bridges, and from every spot a store can stand, so no store is lost.
#define XJ 0.8409f    // the corners, this far along a side
#define XC_MAX 90
typedef struct { uint8_t w, oaxis; bool end; int oidx; float s, so, x, z, sn, cs, tx, tz, ox, oz; } XCross;   // where road w meets another: how far along each, and the angle between them
typedef struct { bool made, belt, diag; int ix, iz; float cx, cz, A, B, x0, x1, z0, z1, bow; int8_t ea[2]; int ei[2]; int nc; XCross c[XC_MAX]; } XCity;
static XCity xcity[64];
static int xr_i0 = 1 << 30, xr_j0;
static XCity *xr_c[4]; static bool xr_any;   // the four areas nearest to the last point asked about
static bool bridge_on(int k, int j);
static void xing_pos(int k, int j, float *xc, float *zc);
static inline int xr_idx(int ix, int iz, int w) { return ((ix & 4095) << 15) | ((iz & 4095) << 3) | w; }
static inline int xr_axis(int w) { return w == 2 || w == 3 ? 5 : 4; }
static inline float xr_lo(const XCity *c, int w) { return w < 2 ? c->cz - XJ * c->B : w < 4 ? c->cx - XJ * c->A : c->z0; }
static inline float xr_hi(const XCity *c, int w) { return w < 2 ? c->cz + XJ * c->B : w < 4 ? c->cx + XJ * c->A : c->z1; }
static inline bool xr_has(const XCity *c, int w) { return w < 4 ? c->belt : c->diag; }
static float xr_eval(const XCity *c, int w, float s, float *slope) {   // where the road is at s, straight on past its ends
    if (w < 4) {
        float mid = w < 2 ? c->cz : c->cx, L = w < 2 ? c->B : c->A, H = w < 2 ? c->A : c->B, base = w < 2 ? c->cx : c->cz, sg = w & 1 ? -1.0f : 1.0f;
        float t = clampf((s - mid) / L, -0.92f, 0.92f), t2 = t * t, r = sqrtf(sqrtf(1 - t2 * t2)), df = -H / L * t2 * t / (r * r * r);
        *slope = sg * df;
        return base + sg * (H * r + df * (s - mid - t * L));
    }
    float l = c->z1 - c->z0, t = clampf((s - c->z0) / l, 0, 1), dx = c->x1 - c->x0;
    *slope = (dx + c->bow * 2 * PI_F * cosf(2 * PI_F * t)) / l;
    return c->x0 + dx * t + c->bow * sinf(2 * PI_F * t) + *slope * (s - c->z0 - t * l);
}
static inline float xr_box(const XCity *c, int w, float o) {   // no nearer than this across the road, a quick first look
    float a, b;
    if (w < 4) { float mid = w < 2 ? c->cx : c->cz, H = w < 2 ? c->A : c->B; a = w & 1 ? mid - H : mid + H * 0.72f; b = w & 1 ? mid - H * 0.72f : mid + H; }
    else { a = fminf(c->x0, c->x1) - 22; b = fmaxf(c->x0, c->x1) + 22; }
    return o < a ? a - o : o > b ? o - b : 0;
}
static bool xr_store_spot(float x, float z, int axis, int idx, float s) {   // near a spot a store of this main road can stand on, worked out as store_site does
    int m = (int)floorf(s / 1300.0f);
    for (int q = m - 1; q <= m + 1; q++) {
        uint32_t h = hash3((uint32_t)axis * 131u + (uint32_t)idx, (uint32_t)q, wseed * 17u + 99u);
        float u = (h & 0xFFFF) / 65536.0f, side = (h >> 16) & 1 ? 1.0f : -1.0f, off = (axis ? 4.4f : ((idx % 3) + 3) % 3 == 1 ? 8.2f : 4.4f) + 17, t = q * 1300.0f + 250 + u * 800;
        float px, pz, tx, tz;
        if (axis == 0) { float d = (ns_x(idx, t + 1) - ns_x(idx, t - 1)) * 0.5f, l = sqrtf(1 + d * d); px = ns_x(idx, t); pz = t; tx = d / l; tz = 1 / l; }
        else { float d = (ew_z(idx, t + 1) - ew_z(idx, t - 1)) * 0.5f, l = sqrtf(1 + d * d); px = t; pz = ew_z(idx, t); tx = 1 / l; tz = d / l; }
        px += tz * off * side; pz -= tx * off * side;
        if ((px - x) * (px - x) + (pz - z) * (pz - z) < 52 * 52) return true;
    }
    return false;
}
static bool xr_clean(const XCity *c, int w) {
    float lo = xr_lo(c, w), hi = xr_hi(c, w);
    int n = (int)((hi - lo) / 20) + 1;
    for (int i = 0; i <= n; i++) {
        float s = lo + (hi - lo) * i / n, sl, v = xr_eval(c, w, s, &sl);
        bool ns = xr_axis(w) == 4;
        float x = ns ? v : s, z = ns ? s : v, l = sqrtf(1 + sl * sl), tx = ns ? sl / l : 1 / l, tz = ns ? 1 / l : sl / l;
        int k = (int)floorf(x / NS_SP + 0.5f), j = (int)floorf(z / EW_SP + 0.5f);
        float xk = ns_x(k, z), zj = ew_z(j, x);
        if (fabsf(x - xk) < 48) { float d = (ns_x(k, z + 4) - ns_x(k, z - 4)) / 8, m = sqrtf(1 + d * d); if (fabsf(tx / m - tz * d / m) < 0.45f) return false; }
        if (fabsf(z - zj) < 48) { float d = (ew_z(j, x + 4) - ew_z(j, x - 4)) / 8, m = sqrtf(1 + d * d); if (fabsf(tx * d / m - tz / m) < 0.45f) return false; }
        float xc, zc; xing_pos(k, j, &xc, &zc);
        if ((x - xc) * (x - xc) + (z - zc) * (z - zc) < 78 * 78) return false;
        if (bridge_on(k, j) && fabsf(x - xc) < 185 && fabsf(z - zj) < 50) return false;
        if (fabsf(x - xk) < 90 && xr_store_spot(x, z, 0, k, z)) return false;
        if (fabsf(z - zj) < 90 && xr_store_spot(x, z, 1, j, x)) return false;
        if (w == 4 && c->belt) for (int q = 0; q < 4; q++) {   // the diagonal and the beltway
            float sb, a = q < 2 ? z : x, b = q < 2 ? x : z, g, bt, bx;
            if (a < xr_lo(c, q) - 40 || a > xr_hi(c, q) + 40) continue;
            g = b - xr_eval(c, q, a, &sb); bt = sqrtf(1 + sb * sb); bx = q < 2 ? sb / bt : 1 / bt;
            if (fabsf(g) < 80 && (i < 5 || i > n - 5 || fabsf(tx * (q < 2 ? 1 / bt : sb / bt) - tz * bx) < 0.45f)) return false;
        }
    }
    return true;
}
static void xc_add(XCity *c, int w, float s, int oaxis, int oidx, float osl, bool end) {
    if (c->nc >= XC_MAX) return;
    float sl, v = xr_eval(c, w, s, &sl);
    bool ns = xr_axis(w) == 4;
    float l = sqrtf(1 + sl * sl), tx = ns ? sl / l : 1 / l, tz = ns ? 1 / l : sl / l, m = sqrtf(1 + osl * osl), ox = oaxis & 1 ? 1 / m : osl / m, oz = oaxis & 1 ? osl / m : 1 / m;
    XCross *q = &c->c[c->nc++];
    q->w = (uint8_t)w; q->oaxis = (uint8_t)oaxis; q->oidx = oidx; q->end = end; q->s = s; q->x = ns ? v : s; q->z = ns ? s : v; q->so = oaxis & 1 ? q->x : q->z;
    q->tx = tx; q->tz = tz; q->ox = ox; q->oz = oz;
    q->sn = fmaxf(0.3f, fabsf(tx * oz - tz * ox)); q->cs = fabsf(tx * ox + tz * oz);
}
static void xr_crossings(XCity *c) {
    c->nc = 0;
    for (int w = 0; w < 5; w++) {
        if (!xr_has(c, w)) continue;
        float lo = xr_lo(c, w), hi = xr_hi(c, w), px = 0, pz = 0, sl; bool ns = xr_axis(w) == 4;
        int n = (int)((hi - lo) / 10) + 1;
        if (w == 4) for (int e = 0; e < 2; e++) { float x = e ? c->x1 : c->x0, z = e ? c->z1 : c->z0; int id = c->ei[e]; xc_add(c, 4, z, c->ea[e], id, c->ea[e] ? (ew_z(id, x + 2) - ew_z(id, x - 2)) / 4 : (ns_x(id, z + 2) - ns_x(id, z - 2)) / 4, true); }
        for (int i = 0; i <= n; i++) {
            float s = lo + (hi - lo) * i / n, v = xr_eval(c, w, s, &sl), x = ns ? v : s, z = ns ? s : v;
            if (i) {
                float ds = (hi - lo) / n, s0 = s - ds;
                int k = (int)floorf(x / NS_SP + 0.5f), j = (int)floorf(z / EW_SP + 0.5f), m = (int)floorf(x / ST_NS + 0.5f), q = (int)floorf(z / ST_EW + 0.5f);
                float a, b;
                a = px - ns_x(k, pz); b = x - ns_x(k, z); if ((a < 0) != (b < 0) && !(w == 4 && ((!c->ea[0] && i < 4) || (!c->ea[1] && i > n - 3)))) xc_add(c, w, s0 + ds * a / (a - b), 0, k, (ns_x(k, z + 2) - ns_x(k, z - 2)) / 4, false);
                a = pz - ew_z(j, px); b = z - ew_z(j, x); if ((a < 0) != (b < 0) && !(w == 4 && ((c->ea[0] && i < 4) || (c->ea[1] && i > n - 3)))) xc_add(c, w, s0 + ds * a / (a - b), 1, j, (ew_z(j, x + 2) - ew_z(j, x - 2)) / 4, false);
                if (street_num_ns(m) && street_on(m * ST_NS, z)) { a = px - m * ST_NS; b = x - m * ST_NS; if ((a < 0) != (b < 0)) xc_add(c, w, s0 + ds * a / (a - b), 2, m, 0, false); }
                if (street_num_ew(q) && street_on(x, q * ST_EW)) { a = pz - q * ST_EW; b = z - q * ST_EW; if ((a < 0) != (b < 0)) xc_add(c, w, s0 + ds * a / (a - b), 3, q, 0, false); }
                if (w == 4 && c->belt) for (int g = 0; g < 4; g++) {
                    float t0 = g < 2 ? pz : px, t1 = g < 2 ? z : x, sb;
                    if (t1 < xr_lo(c, g) || t1 > xr_hi(c, g)) continue;
                    a = (g < 2 ? px : pz) - xr_eval(c, g, t0, &sb); b = (g < 2 ? x : z) - xr_eval(c, g, t1, &sb);
                    if ((a < 0) != (b < 0)) xc_add(c, w, s0 + ds * a / (a - b), xr_axis(g), xr_idx(c->ix, c->iz, g), sb, false);
                }
            }
            px = x; pz = z;
        }
    }
}
static void xr_sync(void) {   // another world: everything is worked out again
    static uint32_t sd; static float cu, ar, br; static int st = -1;
    if (sd != wseed || cu != WOV(WO_CURVES) || ar != BCELL || br != WOV(WO_BRIDGES) || st != wo_any_start) {   // another world
        sd = wseed; cu = WOV(WO_CURVES); ar = BCELL; br = WOV(WO_BRIDGES); st = wo_any_start; xr_i0 = 1 << 30;
        for (int i = 0; i < 64; i++) xcity[i].made = false;
    }
}
static XCity *xcity_at(int ix, int iz) {
    xr_sync();
    XCity *c = &xcity[(ix & 7) * 8 + (iz & 7)];
    if (c->made && c->ix == ix && c->iz == iz) return c;
    if (c->made) xr_i0 = 1 << 30;   // one of the areas kept by xr_near may have been here
    c->made = true; c->ix = ix; c->iz = iz; c->belt = c->diag = false; c->nc = 0;
    c->cx = c->cz = c->A = c->B = 0;
    uint32_t h = hash3((uint32_t)ix, (uint32_t)iz, wseed * 23u + 0xBE17u);
    bool city = biome_cell(ix, iz) == B_CITY;
    { static int no = -1; if (no < 0) no = getenv("GR_NOLOOPS") != NULL; if (no) return c; }   // test: without them
#define XR_F(n) ((hash3(h, (uint32_t)(n), 0x51DEu) & 0xFFFF) / 65536.0f)
    if (city && h % 100 < 55) for (int t = 0; t < 60 && !c->belt; t++) {   // the first clean one of many sizes
        c->A = BCELL * (0.36f + 0.12f * XR_F(t * 4)); c->B = BCELL * (0.36f + 0.12f * XR_F(t * 4 + 1));
        c->cx = ix * BCELL + (XR_F(t * 4 + 2) * 2 - 1) * (0.49f * BCELL - c->A); c->cz = iz * BCELL + (XR_F(t * 4 + 3) * 2 - 1) * (0.49f * BCELL - c->B);
        c->belt = true;
        for (int w = 0; w < 4 && c->belt; w++) if (!xr_clean(c, w)) c->belt = false;
    }
    if (c->belt) {   // it has to join up with at least two main roads
        int n = 0; xr_crossings(c);
        for (int i = 0; i < c->nc; i++) n += c->c[i].oaxis < 2;
        if (n < 2) c->belt = false;
        c->nc = 0;
    }
    if ((h >> 8) % 100 < (city ? 60u : 14u)) for (int t = 0; t < 60 && !c->diag; t++) {
        for (int e = 0; e < 2; e++) {   // each end a spot on a main road in the area
            float x = (ix + (XR_F(900 + t * 6 + e) - 0.5f) * 0.96f) * BCELL, z = (iz + (XR_F(902 + t * 6 + e) - 0.5f) * 0.96f) * BCELL;
            int ax = (hash3(h, (uint32_t)(t * 2 + e), 0xE2Du) & 1) != 0, id = ax ? (int)floorf(z / EW_SP + 0.5f) : (int)floorf(x / NS_SP + 0.5f);
            if (ax) z = ew_z(id, x); else x = ns_x(id, z);
            c->ea[e] = (int8_t)ax; c->ei[e] = id;
            if (e) { c->x1 = x; c->z1 = z; } else { c->x0 = x; c->z0 = z; }
        }
        if (c->z1 < c->z0) { float x = c->x0, z = c->z0; int8_t a = c->ea[0]; int i = c->ei[0]; c->x0 = c->x1; c->z0 = c->z1; c->x1 = x; c->z1 = z; c->ea[0] = c->ea[1]; c->ei[0] = c->ei[1]; c->ea[1] = a; c->ei[1] = i; }
        c->bow = (XR_F(904 + t * 6) - 0.5f) * 40;
        float sl = fabsf((c->x1 - c->x0) / fmaxf(1, c->z1 - c->z0));
        if (c->z1 - c->z0 < 330 || sl < 0.6f || sl > 1.4f || fabsf(c->x0 - ix * BCELL) > 0.49f * BCELL || fabsf(c->x1 - ix * BCELL) > 0.49f * BCELL || fabsf(c->z0 - iz * BCELL) > 0.49f * BCELL || fabsf(c->z1 - iz * BCELL) > 0.49f * BCELL) continue;
        c->diag = xr_clean(c, 4);
    }
#undef XR_F
    if (c->belt || c->diag) xr_crossings(c);
    return c;
}
static void xr_near(float x, float z) {   // fills xr_c with the areas round a point. Called all the time, so the last answer is kept
    xr_sync();
    int i = (int)floorf(x / BCELL), j = (int)floorf(z / BCELL);
    if (i == xr_i0 && j == xr_j0) return;
    xr_i0 = i; xr_j0 = j; xr_any = false;
    for (int q = 0; q < 4; q++) { xr_c[q] = xcity_at(i + (q & 1), j + (q >> 1)); xr_any |= xr_c[q]->belt || xr_c[q]->diag; }
}
static const XCity *xr_city(int idx) { int ix = (idx >> 15) & 4095, iz = (idx >> 3) & 4095; return xcity_at(ix > 2047 ? ix - 4096 : ix, iz > 2047 ? iz - 4096 : iz); }
static inline float xr_at(int idx, float s, float *slope) { return xr_eval(xr_city(idx), idx & 7, s, slope); }
// Who goes first where two roads meet: a beltway, then a highway, then plain roads. City streets and the end of a diagonal wait for the rest.
static inline int road_rank(int axis, int idx) { return axis >= 4 ? ((idx & 7) < 4 ? 3 : 1) : axis >= 2 ? 0 : axis == 0 && ((idx % 3) + 3) % 3 == 1 ? 2 : 1; }
static inline bool xc_stop(const XCity *c, const XCross *q, bool other) {   // does the beltway or diagonal stop here, or with other, the road it meets
    int a = q->end ? 0 : road_rank(xr_axis(q->w), xr_idx(c->ix, c->iz, q->w)), b = road_rank(q->oaxis, q->oidx);
    return q->oaxis != 2 && q->oaxis != 3 && (other ? b <= a : a <= b);
}
// The next place ahead on a road where it has to stop for a beltway or diagonal, within far. Returns how far, or a big number.
static float xr_stop_ahead(int axis, int idx, float x, float z, float s, int dir, float far, float *reach) {
    float best = 1e9f;
    xr_near(x, z);
    if (!xr_any) return best;
    for (int k = 0; k < 4; k++) for (int i = 0; i < xr_c[k]->nc; i++) {
        const XCity *c = xr_c[k]; const XCross *q = &c->c[i];
        bool self = axis == xr_axis(q->w) && idx == xr_idx(c->ix, c->iz, q->w), other = axis == q->oaxis && idx == q->oidx;
        if (!(self || other) || !xc_stop(c, q, other)) continue;
        float a = ((self ? q->s : q->so) - s) * dir;
        if (a > 0 && a < far && a < best) { best = a; int ax = self ? q->oaxis : xr_axis(q->w), ii = self ? q->oidx : xr_idx(c->ix, c->iz, q->w); *reach = ((road_rank(ax, ii) >= 2 ? 8.2f : 4.4f) + 4.4f * q->cs) / q->sn; }
    }
    return best;
}
