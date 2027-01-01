// Turn by turn directions for the Navigator. Included by groderoad.c after gr_game.inc.
// The roads cross in a net: north to south lines (main roads, and city streets near either end of the trip) over east to west
// lines. The way there is the quickest path along that net, with a small cost for each turn. At a bridge the roads do not meet,
// so a turn there costs a lot and is only used when the way round is long. The path is kept as points along the road, and each turn as a step with its road and how far along it is.
#define RL_MAX 260     // roads looked at, main roads first, then beltways, diagonals and streets
#define RN_MAX 3600    // crossings looked at
#define RP_MAX 2600    // points along the way
#define RS_MAX 80      // turns
typedef struct { uint8_t axis; int idx; int cx, cz; } RLine;   // cx cz: the city a street belongs to
typedef struct { float x, z, s[2]; int16_t ln[2]; int32_t nb[4]; bool turn, on; } RNode;   // s: how far along each of its two roads. nb: the next crossing up and down the first road, then the second. on: the two are one road going on, as at a beltway's corners
typedef struct { float x, z, d; } RPt;
enum { NK_LEFT, NK_RIGHT, NK_ARRIVE, NK_BACK, NK_HEAD };
typedef struct { float d; uint8_t kind, axis; int idx; } RStep;
static RLine rl[RL_MAX]; static int rln;
static RNode *rn; static int rnn;
static RPt rt[RP_MAX]; static int rtn, rt_at;
static RStep rst[RS_MAX]; static int rstn;
static uint32_t rt_key, rt_seed;
static v3 rt_from;
static float rt_t, rt_best, rt_v = 22;
// What the directions say right now, for the top of the screen, the dash and the map.
static struct { bool ok; uint8_t kind; float ang, dist, trip; int mins; char road[40]; } nn;

static void rl_point(const RLine *l, float s, float *x, float *z) {
    if (l->axis == 0) { *x = ns_x(l->idx, s); *z = s; }
    else if (l->axis == 1) { *x = s; *z = ew_z(l->idx, s); }
    else if (l->axis == 2) { *x = l->idx * ST_NS; *z = s; }
    else if (l->axis == 3) { *x = s; *z = l->idx * ST_EW; }
    else { float sl; road_xz(l->axis, l->idx, s, x, z, &sl); }
}
static void rl_add(int axis, int idx, int cx, int cz) {
    for (int i = 0; i < rln; i++) if (rl[i].axis == axis && rl[i].idx == idx && (axis < 2 || (rl[i].cx == cx && rl[i].cz == cz))) return;
    if (rln < RL_MAX) rl[rln++] = (RLine){(uint8_t)axis, idx, cx, cz};
}
static void rl_city(float x, float z) {   // the streets of the city a point is in
    if (!street_on(x, z)) return;
    int cx = (int)floorf(x / BCELL + 0.5f), cz = (int)floorf(z / BCELL + 0.5f);
    float r = ST_EXT * BCELL;
    for (int m = (int)ceilf((cx * BCELL - r) / ST_NS); m * ST_NS < cx * BCELL + r; m++) if (street_num_ns(m)) rl_add(2, m, cx, cz);
    for (int n = (int)ceilf((cz * BCELL - r) / ST_EW); n * ST_EW < cz * BCELL + r; n++) if (street_num_ew(n)) rl_add(3, n, cx, cz);
}
static bool rl_in(const RLine *l, float x, float z) {   // a street only runs inside its own city
    return l->axis < 2 || l->axis >= 4 || (street_on(x, z) && (int)floorf(x / BCELL + 0.5f) == l->cx && (int)floorf(z / BCELL + 0.5f) == l->cz);
}
static float rl_len(const RLine *l, float a, float b) {
    if (l->axis == 2 || l->axis == 3) return fabsf(b - a);
    int n = (int)(fabsf(b - a) / 90) + 1; float px, pz, L = 0;
    rl_point(l, a, &px, &pz);
    for (int i = 1; i <= n; i++) { float x, z; rl_point(l, a + (b - a) * i / n, &x, &z); L += sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)); px = x; pz = z; }
    return L;
}
static int rn_line;
static inline int rn_slot(const RNode *n, int line) { return n->ln[0] == line ? 0 : 1; }
static int rn_cmp(const void *a, const void *b) { const RNode *m = &rn[*(const int *)a], *n = &rn[*(const int *)b]; float p = m->s[rn_slot(m, rn_line)], q = n->s[rn_slot(n, rn_line)]; return p < q ? -1 : p > q; }
static void rn_add(float x, float z, int a, float sa, int b, float sb, bool turn, bool on) { if (rnn < RN_MAX - 2) rn[rnn++] = (RNode){x, z, {sa, sb}, {(int16_t)a, (int16_t)b}, {-1, -1, -1, -1}, turn, on}; }
static int rn_end(float x, float z) {   // one end of the trip: the nearest spot on a road
    RoadHit h; road_dist(x, z, &h);
    int w = h.axis & 1, li = -1;
    for (int i = 0; i < rln; i++) if (rl[i].axis == h.axis && rl[i].idx == h.idx && rl_in(&rl[i], x, z)) li = i;
    if (li < 0 || rnn >= RN_MAX) return -1;
    float s = w ? x : z, bs = s, bd = 1e18f;   // the road bends, so look a little each way for the closest point
    for (int k = -12; k <= 12; k++) { float px, pz, t = s + k * 8; if (h.axis >= 4) t = clampf(t, xr_lo(xr_city(h.idx), h.idx & 7), xr_hi(xr_city(h.idx), h.idx & 7)); rl_point(&rl[li], t, &px, &pz); float d = (px - x) * (px - x) + (pz - z) * (pz - z); if (d < bd) { bd = d; bs = t; } }
    RNode *n = &rn[rnn];
    memset(n, 0, sizeof *n);
    n->ln[0] = (int16_t)li; n->ln[1] = -1; n->s[0] = bs;
    rl_point(&rl[li], bs, &n->x, &n->z);
    return rnn++;
}
// Works out the way from the car to the store the Navigator is going to. False when there is none.
static bool route_make(void) {
    rtn = rstn = rt_at = 0;
    if (!rn) rn = xalloc(sizeof(RNode) * RN_MAX);
    float fx = nav_st.x + sinf(nav_st.yaw) * 10, fz = nav_st.z + cosf(nav_st.yaw) * 10;
    rt_key = nav_st.key; rt_seed = wseed; rt_from = pc.p; rt_t = 0; rt_best = 0;
    rln = rnn = 0;
    int k0 = (int)floorf(fminf(pc.p.x, fx) / NS_SP) - 1, k1 = (int)ceilf(fmaxf(pc.p.x, fx) / NS_SP) + 1, j0 = (int)floorf(fminf(pc.p.z, fz) / EW_SP) - 1, j1 = (int)ceilf(fmaxf(pc.p.z, fz) / EW_SP) + 1;
    for (int k = k0; k <= k1; k++) rl_add(0, k, 0, 0);
    for (int j = j0; j <= j1; j++) rl_add(1, j, 0, 0);
    int c0 = (int)floorf(fminf(pc.p.x, fx) / BCELL), c1 = (int)ceilf(fmaxf(pc.p.x, fx) / BCELL), e0 = (int)floorf(fminf(pc.p.z, fz) / BCELL), e1 = (int)ceilf(fmaxf(pc.p.z, fz) / BCELL);
    for (int ix = c0; ix <= c1; ix++) for (int iz = e0; iz <= e1; iz++) { const XCity *c = xcity_at(ix, iz); for (int w = 0; w < 5; w++) if (xr_has(c, w)) rl_add(xr_axis(w), xr_idx(ix, iz, w), ix, iz); }
    rl_city(pc.p.x, pc.p.z); rl_city(fx, fz);
    for (int a = 0; a < rln; a++) for (int b = 0; b < rln; b++) {
        const RLine *A = &rl[a], *B = &rl[b];
        if (A->axis >= 4 || B->axis >= 4 || (A->axis & 1) || !(B->axis & 1)) continue;
        if (A->axis == 2 && B->axis == 3 && (A->cx != B->cx || A->cz != B->cz)) continue;
        float x = A->axis == 0 ? A->idx * NS_SP : A->idx * ST_NS, z = B->idx * ST_EW;
        if (B->axis == 1) for (int i = 0; i < 4; i++) { z = ew_z(B->idx, x); if (A->axis == 0) x = ns_x(A->idx, z); else break; }
        else if (A->axis == 0) x = ns_x(A->idx, z);
        if (!rl_in(A, x, z) || !rl_in(B, x, z)) continue;
        rn_add(x, z, a, z, b, x, !(A->axis == 0 && B->axis == 1 && bridge_on(A->idx, B->idx)), false);
    }
    for (int a = 0; a < rln; a++) if (rl[a].axis >= 4) {   // beltways and diagonals: where they meet the others, and a beltway's corners
        const XCity *c = xr_city(rl[a].idx); int w = rl[a].idx & 7;
        for (int i = 0; i < c->nc; i++) if (c->c[i].w == w) {
            const XCross *q = &c->c[i];
            for (int b = 0; b < rln; b++) if (rl[b].axis == q->oaxis && rl[b].idx == q->oidx && rl_in(&rl[b], q->x, q->z)) { rn_add(q->x, q->z, a, q->s, b, q->so, true, false); break; }
        }
        if (w < 2) for (int o = 2; o < 4; o++) for (int b = 0; b < rln; b++) if (rl[b].axis == 5 && rl[b].idx == xr_idx(c->ix, c->iz, o)) {
            float x = c->cx + (w ? -1 : 1) * XJ * c->A, z = c->cz + (o == 3 ? -1 : 1) * XJ * c->B;
            rn_add(x, z, a, z, b, x, true, true);
        }
    }
    int from = rn_end(pc.p.x, pc.p.z), to = rn_end(fx, fz);
    if (from < 0 || to < 0) return false;
    for (int i = 0; i < 4; i++) rn[from].nb[i] = rn[to].nb[i] = -1;
    static int ord[RN_MAX];
    for (int l = 0; l < rln; l++) {   // the crossings along each road, in order
        int n = 0;
        for (int i = 0; i < rnn; i++) if (rn[i].ln[0] == l || rn[i].ln[1] == l) ord[n++] = i;
        rn_line = l;
        qsort(ord, (size_t)n, sizeof ord[0], rn_cmp);
        for (int i = 0; i + 1 < n; i++) { RNode *p = &rn[ord[i]], *q = &rn[ord[i + 1]]; p->nb[rn_slot(p, l) * 2] = ord[i + 1]; q->nb[rn_slot(q, l) * 2 + 1] = ord[i]; }
    }
    // the quickest path. Each crossing counts twice, once for each way of coming in, so a turn can cost extra
    static float cost[RN_MAX * 2]; static int32_t prev[RN_MAX * 2]; static int32_t heap[RN_MAX * 8]; static float hk[RN_MAX * 8];
    int hn = 0;
    for (int i = 0; i < rnn * 2; i++) { cost[i] = 1e18f; prev[i] = -1; }
#define H_PUSH(id, c) do { if (hn < RN_MAX * 8) { int i_ = hn++; float c_ = (c); while (i_ && hk[(i_ - 1) / 2] > c_) { heap[i_] = heap[(i_ - 1) / 2]; hk[i_] = hk[(i_ - 1) / 2]; i_ = (i_ - 1) / 2; } heap[i_] = (id); hk[i_] = c_; } } while (0)
    int goal = -1;
    cost[from * 2] = 0; H_PUSH(from * 2, 0);
    while (hn) {
        int u = heap[0]; float cu = hk[0];
        { int li = heap[--hn]; float lk = hk[hn]; int i = 0; for (;;) { int c = i * 2 + 1; if (c >= hn) break; if (c + 1 < hn && hk[c + 1] < hk[c]) c++; if (hk[c] >= lk) break; heap[i] = heap[c]; hk[i] = hk[c]; i = c; } heap[i] = li; hk[i] = lk; }
        if (cu > cost[u] + 0.01f) continue;
        int ui = u >> 1;
        if (ui == to) { goal = u; break; }
        for (int e = 0; e < 4; e++) {
            int v = rn[ui].nb[e], w = e >> 1;
            if (v < 0) continue;
            if (prev[u] >= 0 && (prev[u] >> 1) == v) continue;   // never straight back
            const RLine *l = &rl[rn[ui].ln[w]]; int vw = rn_slot(&rn[v], rn[ui].ln[w]);
            float c = rl_len(l, rn[ui].s[w], rn[v].s[vw]) * (l->axis == 2 || l->axis == 3 ? 1.2f : road_is_hwy(l->axis, l->idx) ? 0.8f : 1.0f) + (w != (u & 1) && !rn[ui].on ? (rn[ui].turn ? 120 : 1400) : 0);   // changing roads at a bridge means driving down the bank, only when the way round is long
            if (ui == from && (rn[v].x - rn[ui].x) * sinf(pc.yaw) + (rn[v].z - rn[ui].z) * cosf(pc.yaw) < 0) c += 250;   // turning around costs too
            if (cu + c < cost[v * 2 + vw]) { cost[v * 2 + vw] = cu + c; prev[v * 2 + vw] = u; H_PUSH(v * 2 + vw, cu + c); }
        }
    }
#undef H_PUSH
    if (goal < 0) return false;
    int n = 0;
    for (int u = goal; u >= 0 && n < RN_MAX; u = prev[u]) ord[n++] = u;   // from the store back to the car
    float total = 0;
    for (int i = n - 1; i > 0; i--) { int a = ord[i] >> 1, b = ord[i - 1] >> 1, w = ord[i - 1] & 1; total += fabsf(rn[a].s[rn_slot(&rn[a], rn[b].ln[w])] - rn[b].s[w]); }
    float stp = fmaxf(16, total * 1.1f / (RP_MAX - 2 * n - 4));
    rt[rtn++] = (RPt){rn[from].x, rn[from].z, 0};
    int pw = -1; float d = 0;
    for (int i = n - 1; i > 0; i--) {
        int a = ord[i] >> 1, b = ord[i - 1] >> 1, w = ord[i - 1] & 1;
        int li = rn[b].ln[w]; const RLine *l = &rl[li];
        float s0 = rn[a].s[rn_slot(&rn[a], li)], s1 = rn[b].s[w];
        if (pw >= 0 && pw != li && !rn[a].on && rtn > 1 && rstn < RS_MAX - 1) {   // a turn onto another road
            float x, z; rl_point(l, s0 + clampf(s1 - s0, -20, 20), &x, &z);
            float ix = rn[a].x - rt[rtn - 2].x, iz = rn[a].z - rt[rtn - 2].z, ox = x - rn[a].x, oz = z - rn[a].z;
            rst[rstn++] = (RStep){d, ox * iz - oz * ix > 0 ? NK_RIGHT : NK_LEFT, l->axis, l->idx};
        }
        pw = li;
        int m = (int)(fabsf(s1 - s0) / stp) + 1;
        for (int k = 1; k <= m && rtn < RP_MAX; k++) {
            float x, z; rl_point(l, s0 + (s1 - s0) * k / m, &x, &z);
            if (k == m) { x = rn[b].x; z = rn[b].z; }
            const RPt *q = &rt[rtn - 1];
            d += sqrtf((x - q->x) * (x - q->x) + (z - q->z) * (z - q->z));
            rt[rtn++] = (RPt){x, z, d};
        }
    }
    rst[rstn++] = (RStep){d, NK_ARRIVE, 0, 0};
    return rtn > 1;
}
static void nav_dist(char *b, size_t n, float m) {   // 40 m, 350 m, 1.2 km, or 150 ft, 900 ft, 0.8 mi
    if (!metric()) { float f = m * 3.281f; if (f < 975) snprintf(b, n, "%d ft", f < 100 ? (int)(f / 10 + 0.5f) * 10 : (int)(f / 50 + 0.5f) * 50); else snprintf(b, n, "%.1f mi", u_far(m / 1000)); return; }
    if (m < 995) snprintf(b, n, "%d m", m < 100 ? (int)(m / 10 + 0.5f) * 10 : (int)(m / 50 + 0.5f) * 50);
    else snprintf(b, n, "%.1f km", m / 1000);
}
static void nav_next(char *b, size_t n) { if (nn.kind == NK_BACK) snprintf(b, n, "Turn Around"); else nav_dist(b, n, nn.dist); }
// A road name that fits in so many letters: Street becomes St and so on, then it is cut.
static void road_fit(char *b, int max) {
    static const char *const L[] = {" Street", " Avenue", " Road", " Drive", " Boulevard", " Lane", " Highway"}, *const S[] = {" St", " Ave", " Rd", " Dr", " Blvd", " Ln", " Hwy"};
    if (max < 1) { b[0] = 0; return; }
    for (int i = 0; i < 7 && (int)strlen(b) > max; i++) { char *p = strstr(b, L[i]); if (p && !p[strlen(L[i])]) strcpy(p, S[i]); }
    if ((int)strlen(b) > max && !strncmp(b, "The ", 4)) memmove(b, b + 4, strlen(b + 4) + 1);
    if ((int)strlen(b) > max) { bool mid = b[max] != ' '; b[max] = 0; char *p = strrchr(b, ' '); if (mid && p && p - b >= 6) *p = 0; }   // whole words when that leaves enough
}
static void nav_update(float dt) {   // every frame while driving: where the car is along the way, and what comes next
    if (!nav_on || pc.dead) { nn.ok = false; if (!nav_on) rtn = 0; return; }
    float sp = fabsf(pc.spd);
    if (sp > 4) rt_v += (sp - rt_v) * (1 - expf(-0.08f * dt));
    rt_t += dt;
    bool again = !rtn || rt_key != nav_st.key || rt_seed != wseed;
    float off = 0, d = 0;
    for (int pass = 0; pass < 2; pass++) {
        if (again) {
            static float wait; if (pass == 0 && !rtn && rt_key == nav_st.key && (wait += dt) < 3) { nn.ok = false; return; }   // no way found: look again now and then, the arrow still points there
            wait = 0;
            if (!route_make()) { rtn = 0; nn.ok = false; return; }
        }
        float bd = 1e18f; int bi = 0; float bt = 0;
        for (int full = 0; full < 2; full++) {   // near where it was last, then the whole way if that is far off
            int a = full ? 0 : rt_at - 8, b = full ? rtn - 1 : rt_at + 30;
            if (a < 0) a = 0;
            if (b > rtn - 1) b = rtn - 1;
            for (int i = a; i < b; i++) {
                float ex = rt[i + 1].x - rt[i].x, ez = rt[i + 1].z - rt[i].z, px = pc.p.x - rt[i].x, pz = pc.p.z - rt[i].z;
                float t = clampf((px * ex + pz * ez) / fmaxf(ex * ex + ez * ez, 1e-4f), 0, 1), qx = px - ex * t, qz = pz - ez * t, dd = qx * qx + qz * qz;
                if (dd < bd) { bd = dd; bi = i; bt = t; }
            }
            if (bd < 60 * 60) break;
        }
        rt_at = bi; off = sqrtf(bd); d = rt[bi].d + (rt[bi + 1].d - rt[bi].d) * bt;
        if (d > rt_best) rt_best = d;
        if (again) break;
        float mx = pc.p.x - rt_from.x, mz = pc.p.z - rt_from.z;
        if (rt_t > 2 && mx * mx + mz * mz > 150 * 150 && (off > 70 || d < rt_best - 150)) again = true; else break;   // off the way, or going back along it: a new way from here
    }
    int s = 0;
    while (s < rstn - 1 && rst[s].d < d + 6) s++;   // the next turn still ahead
    const RStep *q = &rst[s];
    const RPt *p = &rt[rt_at], *p1 = &rt[rt_at + 1];
    float way = atan2f(p1->x - p->x, p1->z - p->z);
    nn.ok = true; nn.kind = q->kind; nn.dist = fmaxf(0, q->d - d); nn.trip = fmaxf(0, rt[rtn - 1].d - d) + (off > 40 ? off : 0);
    nn.mins = (int)ceilf(nn.trip / clampf(rt_v, 12, 800) / 60);
    nn.ang = q->kind == NK_LEFT ? -1.5708f : q->kind == NK_RIGHT ? 1.5708f : 0;
    if (q->kind == NK_ARRIVE) snprintf(nn.road, sizeof nn.road, "%s", store_name(nav_st.x, nav_st.z));
    else snprintf(nn.road, sizeof nn.road, "%s", road_name(q->axis, q->idx));
    if (off > 40) {   // out on the land: first get to the road
        float qx = p->x + (p1->x - p->x) * 0.5f - pc.p.x, qz = p->z + (p1->z - p->z) * 0.5f - pc.p.z; RoadHit h;
        nn.kind = NK_HEAD; nn.dist = off; nn.ang = wrap_pi(atan2f(qx, qz) - pc.yaw);
        road_dist((p->x + p1->x) * 0.5f, (p->z + p1->z) * 0.5f, &h);
        snprintf(nn.road, sizeof nn.road, "%s", road_name(h.axis, h.idx));
    } else if (fabsf(wrap_pi(way - pc.yaw)) > 2.3f && nn.dist > 40 && pc.spd > -1) {   // pointed the wrong way
        nn.kind = NK_BACK; RoadHit h; road_dist(p->x, p->z, &h); snprintf(nn.road, sizeof nn.road, "%s", road_name(h.axis, h.idx));
    }
}
static const char *nav_verb(void) { return nn.kind == NK_LEFT ? "Left on" : nn.kind == NK_RIGHT ? "Right on" : nn.kind == NK_ARRIVE ? "Arrive at" : nn.kind == NK_BACK ? "Turn Around on" : "Go to"; }
// The road the car is on now, looked up a few times a second. Empty when it is off the road.
static const char *road_now(void) {
    static char b[40]; static float at; static v3 was;
    if (fabsf(game_t - at) > 0.25f || fabsf(was.x - pc.p.x) + fabsf(was.z - pc.p.z) > 30) { at = game_t; was = pc.p; RoadHit h; road_dist(pc.p.x, pc.p.z, &h); if (h.d < 9) snprintf(b, sizeof b, "%s", road_name(h.axis, h.idx)); else b[0] = 0; }
    return b;
}
