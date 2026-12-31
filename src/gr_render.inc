#include "gr_photos.h"
// Drawing. Every visible face becomes one entry in a list with its depth, the list is sorted, and the faces are filled
// from the farthest to the nearest. The fill is flat, one color per face, shaded by the sun and faded into the haze far away.
// Edges where two faces meet at an angle get a darker line when Outlines is on. Included by groderoad.c.

#define NEAR_Z 0.12f
static float fog0 = 140, fog1 = 470;   // the haze starts and is complete, nearer in rain and fog
// ---------- the Graphics page: how far and how detailed the view is
enum { GX_DIST, GX_DETAIL, GX_AUTO, GX_SMOOTH, GX_HUD, GX_METER, GX_NEON, GX_GLASS, GX_ART, GX_REAL, GX_SHAKE, GX_BLOOM, GX_N };
static const char *const GX_NAME[GX_N] = {"Draw Distance", "Detail", "Auto Quality", "Smooth Edges", "HUD", "Frame Meter", "Neon Text", "Glass HUD", "Art Texture", "Realism", "Screen Shake", "Light Bloom"};
static const char *const GX_VAL[GX_N][6] = {{"Near", "Medium", "Far", "Very Far", "Ultra", "Max"}, {"Low", "Medium", "High", "Very High", "Max"}, {"Off", "On"}, {"Off", "On"}, {"Off", "On"}, {"Off", "FPS", "MS", "FPS and MS"}, {"Off", "On"}, {"Off", "On"}, {"Fabric", "Realistic", "None"}, {"Off 0/3", "Soft 1/3", "Rich 2/3", "Max 3/3"}, {"Off", "Low", "Medium", "Max"}, {"Off", "Soft", "Normal", "Strong"}};
static const int GX_COUNT[GX_N] = {6, 5, 2, 2, 2, 4, 2, 2, 3, 4, 4, 4};
#ifdef SDLGL
#if defined(__EMSCRIPTEN__) || defined(__APPLE__)
static int gx[GX_N] = {5, 4, 1, 1, 1, 3, 1, 1, 0, 3, 1, 2};   // a browser or a Mac: Draw Distance, Detail and Realism Max, Auto Quality pulls back when frames run late
#define GX_HIGH 1
#else
static int gx[GX_N] = {2, 2, 1, 1, 1, 3, 0, 1, 0, 1, 1, 2};   // a handheld: Realism Soft, Neon Text off for speed
#endif
#else
static int gx[GX_N] = {1, 1, 0, 0, 1, 0, 0, 0, 2, 0, 1, 0};   // the cyberdeck: Medium, as it always was
#endif
static inline float bloom_k(void) { static const float K[4] = {0, 0.33f, 0.67f, 1}; return K[gx[GX_BLOOM]]; }   // Light Bloom: Off, Soft, Normal, Strong
static int detail_level(void) { return gx[GX_DETAIL]; }
static bool neon_text(void) { return gx[GX_NEON] != 0; }
static int gx_smooth_start;   // Smooth Edges as it was at start, it changes on the next start
static float auto_k = 1;      // Auto Quality pulls the distance and detail in below 1 when frames run late
static const float DIST_M[6] = {0.7f, 1.0f, 1.6f, 2.4f, 3.4f, 4.4f}, DET_M[5] = {0.7f, 1.0f, 1.5f, 2.2f, 3.0f};
static inline float dist_mul(void) { return DIST_M[gx[GX_DIST]] * (gx[GX_AUTO] ? auto_k : 1); }
static inline float det_mul(void) { return DET_M[gx[GX_DETAIL]] * (gx[GX_AUTO] ? fmaxf(0.6f, auto_k) : 1); }
static void gx_save(void) { for (int i = 0; i < GX_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_g%d", i); settings_set(k, gx[i]); } }
static void gx_load(void) {
    for (int i = 0; i < GX_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_g%d", i); int v = settings_get(k, gx[i]); if (v >= 0 && v < GX_COUNT[i]) gx[i] = v; }
#ifdef GX_HIGH
    if (settings_get("gr_gxv", 0) < 1) {   // once: a browser or Mac still on the old defaults moves up to the new top settings
        if (gx[GX_DIST] == 2) gx[GX_DIST] = 5;
        if (gx[GX_DETAIL] == 2) gx[GX_DETAIL] = 4;
        settings_set("gr_gxv", 1); gx_save();
    }
#endif
    gx_smooth_start = gx[GX_SMOOTH];
}
static uint16_t *fb;   // the frame being drawn, 240 by 160
static float foc, midx, midy;
static v3 cam_p;
static float camR[9];   // rows: right, up, forward
static v3 sunW, sunC;

// ---------- Art Texture: Fabric, Realistic or None. A textured face carries a pattern kind, a scale, an accent color,
// a strength and a shine at each corner. The graphics chip draws the pattern, so None costs nothing.
enum { TX_FABRIC, TX_REAL, TX_NONE };
enum { TC_THING, TC_VEH, TC_BLDG, TC_PLANT, TC_ROCK, TC_HOUSE };
static bool tx_on;   // the next put_tri carries a texture
static float tx_u[3], tx_v[3], tx_s[3];   // the pattern position in meters and the shine at each corner
static uint8_t tx_kind, tx_str = 200;
static float tx_scale = 1, tx_gl, tx_ex = 8, tx_day;
static uint16_t tx_acc;
static rgb_t tx_acc_c;
static uint32_t tx_id;
static uint8_t tx_cls, tx_role;
static uint8_t tx_anim;   // 0 still, 1 breathe, 2 ripple, 3 pulse, set by the Fabric pick for each face
static bool tx_skip;   // animals and prizes keep their own plain colors, no pattern
static uint8_t tx_force;   // the confetti: one pattern on every face of every piece, in one accent color
static rgb_t tx_force_c;
#ifdef SDLGL
static inline bool tx_live(void) { return gx[GX_ART] != TX_NONE; }
#else
static inline bool tx_live(void) { return false; }
#endif
static inline float tx_spec(v3 p, v3 n) {   // the sun's shine at one corner, n is the face's unit normal in camera space
    if (tx_gl <= 0 || tx_day <= 0) return 0;
    float il = 1.0f / fmaxf(vlen(p), 1e-3f);
    v3 h = vnorm(V3(sunC.x - p.x * il, sunC.y - p.y * il, sunC.z - p.z * il));
    float d = vdot(n, h);
    return d <= 0 ? 0 : powf(d, tx_ex) * tx_gl * tx_day;
}
// Fabric: most things get a soft weave in tones of their own color, one in nine goes wild with an accent from a set of
// chosen colors. Each thing picks two patterns and its parts take one or the other, so it reads as one piece.
// 36 herringbone, 37 honeycomb, 38 scales, 39 tartan, 40 harlequin, 41 waves, 42 spots, 43 rings, 44 waffle, 45 stars, 46 hearts, 47 rainbow, 48 tie-dye
// 49 leopard rosettes, 50 giraffe patches, 51 cow patches, 52 tiger stripes, 53 fins, 54 leaves, 55 snake scales, 56 winding maze like coral, 57 feathers
#define NFAB_SOFT 32
#define NFAB_WILD 25
static const uint8_t FAB_SOFT[NFAB_SOFT] = {1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 17, 18, 19, 36, 37, 38, 39, 41, 43, 44, 42, 49, 51, 52, 53, 54, 56, 57};
static const uint8_t FAB_WILD[NFAB_WILD] = {8, 13, 16, 1, 4, 3, 10, 19, 6, 14, 17, 40, 42, 45, 46, 47, 48, 38, 39, 37, 49, 50, 55, 56, 51};
static const rgb_t TX_PAL[16] = {C3(232, 178, 40), C3(20, 140, 140), C3(250, 110, 90), C3(30, 44, 96), C3(150, 230, 190), C3(110, 40, 100),
    C3(255, 140, 30), C3(40, 80, 220), C3(250, 190, 200), C3(110, 120, 40), C3(250, 240, 214), C3(190, 20, 50), C3(190, 160, 240), C3(0, 160, 110), C3(255, 200, 60), C3(24, 20, 36)};
static inline uint32_t tx_hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
static void tx_pick_fabric(rgb_t cc, int slot, int part) {
    uint32_t ho = tx_hash(tx_id * 2654435761u + 77), hp = tx_hash(ho ^ ((uint32_t)(part + 1) * 0x9E3779B9u));
    bool wild = ho % 9 == 0;
    uint32_t pick = (hp >> 3) & 1 ? (ho >> 4) : (ho >> 10);
    tx_kind = wild ? FAB_WILD[pick % NFAB_WILD] : FAB_SOFT[pick % NFAB_SOFT];
    rgb_t sch = TX_PAL[(ho >> 20) & 15];
    tx_acc_c = wild ? sch : cmix(cc, ((ho >> 24) & 1) ? sch : cscale(cc, 0.6f), 0.4f);
    tx_str = wild ? 255 : (uint8_t)(160 + (hp >> 8) % 70);
    static const float SC[4] = {0.5f, 1, 1, 2};
    tx_scale = SC[(hp >> 12) & 3] * (tx_cls == TC_BLDG ? 0.5f : tx_cls == TC_VEH ? 1.5f : 1);
    bool sh = tx_kind == 9 || tx_kind == 10 || tx_kind == 17 || tx_kind == 18 || tx_kind == 38 || tx_kind == 53 || tx_kind == 55;
    {   // a rare few move: rings and spots more often, 1 breathe, 2 ripple, 3 pulse
        bool round = tx_kind == 43 || tx_kind == 42 || tx_kind == 38 || tx_kind == 49 || tx_kind == 8 || tx_kind == 13;
        uint32_t ha = tx_hash(ho ^ 0x5bd1e995u);
        tx_anim = (uint8_t)((ha % (round ? 4 : 13)) == 0 ? 1 + (ha >> 8) % 3 : 0);
    }
    tx_gl = sh ? 0.85f : tx_cls == TC_VEH ? 0.55f : 0.22f;
    tx_ex = sh ? 22 : tx_cls == TC_VEH ? 28 : 8;
    static int force = -2;
    if (force == -2) force = getenv("GR_TXK") ? atoi(getenv("GR_TXK")) : -1;   // test: one pattern on everything
    if (force > 0) { tx_kind = (uint8_t)force; tx_str = 255; tx_acc_c = TX_PAL[(ho >> 20) & 15]; return; }
    if (tx_id == pl_txid && pl_pat && slot == 0 && (cc == pl_c1 || cc == pl_c2)) { tx_kind = pl_pat; tx_str = 255; tx_acc_c = pl_patc; tx_scale = 1.2f; tx_anim = 0; return; }   // the pattern picked for the player's car
    if (tx_cls == TC_VEH) {
        if (slot == 1) { tx_kind = 18; tx_gl = 1; tx_ex = 40; }        // windows: patent
        else if (slot == 2) { tx_kind = 5; tx_gl = 0.1f; }              // tires: corduroy
        else if (slot == 6) { tx_kind = 17; tx_gl = 1; tx_ex = 20; }    // chrome: lame
    }
}
static void tx_pick_real(rgb_t cc, int slot, uint8_t f) {
    int r = CR(cc), g = CG(cc), b = CB(cc), mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    bool green = g > r + 8 && g >= b, brown = r > g && g > b && mx < 190 && mx - mn > 25, gray = mx - mn < 22;
    tx_str = 220; tx_scale = 1; tx_gl = 0.08f; tx_ex = 8; tx_acc_c = cscale(cc, 0.8f);
    if (f & PF_WIN) { tx_kind = 29; tx_gl = 0.9f; tx_ex = 40; return; }
    if (tx_id == pl_txid && pl_pat && slot == 0 && (cc == pl_c1 || cc == pl_c2)) { tx_kind = pl_pat; tx_str = 255; tx_acc_c = pl_patc; tx_scale = 1.2f; tx_gl = 0.9f; tx_ex = 32; return; }
    if (tx_cls == TC_VEH) {
        if (slot == 1) { tx_kind = 29; tx_gl = 1; tx_ex = 40; }
        else if (slot == 2) tx_kind = 35;
        else if (slot == 6) { tx_kind = 30; tx_gl = 1; tx_ex = 24; }
        else { tx_kind = 26; tx_gl = 0.9f; tx_ex = 32; }
        return;
    }
    if (tx_cls == TC_PLANT) { if (green) { tx_kind = 27; tx_acc_c = cmix(cc, C3(200, 190, 60), 0.5f); } else tx_kind = 25; return; }
    if (tx_cls == TC_ROCK) { tx_kind = 32; tx_scale = 0.5f; return; }
    if (tx_cls == TC_BLDG || tx_cls == TC_HOUSE) {
        if (tx_role & RL_DARK) { tx_kind = 28; tx_scale = 0.75f; }
        else if (tx_cls == TC_HOUSE) tx_kind = 34;
        else if (tx_id % 3 == 0) { tx_kind = 23; tx_scale = 0.75f; tx_acc_c = C3(200, 196, 186); }
        else { tx_kind = 24; tx_scale = 0.5f; }
        return;
    }
    if (green) { tx_kind = 27; tx_acc_c = cmix(cc, C3(200, 190, 60), 0.5f); }
    else if (brown) tx_kind = 34;
    else if (gray) { tx_kind = 30; tx_gl = 0.5f; tx_ex = 20; }
    else { tx_kind = 26; tx_gl = 0.5f; tx_ex = 20; }
}
static rgb_t fog_c, sky_top;
static bool add_soft;   // the pool fades by the shine numbers at its corners, for Realism
static int add_r, add_g, add_b;   // light added by a pool, in the picture's own color steps
static bool add_mode;
static float lt_r = 1, lt_g = 1, lt_b = 1, neon_f, lamp_f;   // the light on everything, 1 is full daylight
#define MAX_LAMPS 40
static v3 lamp_at[MAX_LAMPS];
static uint8_t lamp_hue[MAX_LAMPS];
static int n_lamps;
static void sky_palette(int dom);
static void draw_sky(float pitch);
static void draw_pools(int own_car);
static int nitem, ndrop;

static bool cam_sky;   // test: the camera high in the sky
static int pview_first = -1, pview_type = P_PRIZE, pview_hi;   // GR_ZOO=type,hi shows the looks of any kind, hi 1 the free models   // test GR_PVIEW=n: prizes n to n+15 in a 4 by 4 grid in front of a camera high in the sky
static void cam_set(v3 p, float yaw, float pitch, float roll) {
    if (pview_first >= 0 || cam_sky) { p.y += 400; pitch = 0; roll = 0; }
    { static int top = -1; if (top < 0) top = getenv("GR_TOPCAM") ? atoi(getenv("GR_TOPCAM")) : 0; if (top > 0) { p.y += top; pitch = -1.1f; roll = 0; } }   // test: high up looking down
    float W[9];
    rot_ypr(yaw, pitch, roll, W);
    for (int i = 0; i < 3; i++) { camR[i] = W[i * 3]; camR[3 + i] = W[i * 3 + 1]; camR[6 + i] = W[i * 3 + 2]; }
    cam_p = p;
    sunC = mat_v(camR, sunW);
}
static inline v3 to_cam(v3 w) { return mat_v(camR, vsub(w, cam_p)); }

// ---------- depth: each pixel keeps how near its face is, so the nearest face wins whatever the order of drawing.
// The depth kept is 1 over the distance, cut to 16 bits from the float's own bits: 11 bits of fraction at every distance,
// about 5 cm at 100 m and 5 mm at 10 m.
static uint16_t *zb;
#define ZBASE (115 << 11)
static inline int wq(float w) { union { float f; uint32_t u; } c; c.f = w; return (int)(c.u >> 12) - ZBASE; }

static void fill_tri(float x0, float y0, float w0, float x1, float y1, float w1, float x2, float y2, float w2, uint16_t col, int bias) {
    float den = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    if (fabsf(den) < 1e-6f) return;
    float idn = 1.0f / den;
    float dwx = ((w1 - w0) * (y2 - y0) - (w2 - w0) * (y1 - y0)) * idn;
    float dwy = ((w2 - w0) * (x1 - x0) - (w1 - w0) * (x2 - x0)) * idn;
    float ox = x0, oy = y0, ow = w0, t;
    if (y1 < y0) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y2 < y0) { t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y2 < y1) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y2 - y0 < 1e-4f) return;
    int ys = (int)ceilf(y0 - 0.5f), ye = (int)ceilf(y2 - 0.5f) - 1;
    if (ys < 0) ys = 0;
    if (ye > RH - 1) ye = RH - 1;
    float dl = (x2 - x0) / (y2 - y0);
    float d1 = y1 - y0 > 1e-5f ? (x1 - x0) / (y1 - y0) : 0, d2 = y2 - y1 > 1e-5f ? (x2 - x1) / (y2 - y1) : 0;
    for (int y = ys; y <= ye; y++) {
        float py = y + 0.5f;
        float xa = x0 + dl * (py - y0);
        float xb = py < y1 ? x0 + d1 * (py - y0) : x1 + d2 * (py - y1);
        if (xa > xb) { t = xa; xa = xb; xb = t; }
        int xs = (int)ceilf(xa - 0.5f), xe = (int)ceilf(xb - 0.5f) - 1;
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        if (xs > xe) continue;
        uint16_t *row = fb + y * RW, *zr = zb + y * RW;
        float w = ow + dwx * (xs + 0.5f - ox) + dwy * (py - oy);
        for (int x = xs; x <= xe; x++, w += dwx) {
            int q = wq(w) + bias;
            if (q > zr[x]) { zr[x] = (uint16_t)q; row[x] = col; }
        }
    }
}
// Light added: every pixel the face covers that is not nearer than the face gets brighter. The depth is left alone.
static void fill_tri_add(float x0, float y0, float w0, float x1, float y1, float w1, float x2, float y2, float w2) {
    float den = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    if (fabsf(den) < 1e-6f) return;
    float idn = 1.0f / den;
    float dwx = ((w1 - w0) * (y2 - y0) - (w2 - w0) * (y1 - y0)) * idn;
    float dwy = ((w2 - w0) * (x1 - x0) - (w1 - w0) * (x2 - x0)) * idn;
    float ox = x0, oy = y0, ow = w0, t;
    if (y1 < y0) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y2 < y0) { t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y2 < y1) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y2 - y0 < 1e-4f) return;
    int ys = (int)ceilf(y0 - 0.5f), ye = (int)ceilf(y2 - 0.5f) - 1;
    if (ys < 0) ys = 0;
    if (ye > RH - 1) ye = RH - 1;
    float dl = (x2 - x0) / (y2 - y0);
    float d1 = y1 - y0 > 1e-5f ? (x1 - x0) / (y1 - y0) : 0, d2 = y2 - y1 > 1e-5f ? (x2 - x1) / (y2 - y1) : 0;
    int ar = add_r, ag = add_g, ab = add_b;
    for (int y = ys; y <= ye; y++) {
        float py = y + 0.5f;
        float xa = x0 + dl * (py - y0);
        float xb = py < y1 ? x0 + d1 * (py - y0) : x1 + d2 * (py - y1);
        if (xa > xb) { t = xa; xa = xb; xb = t; }
        int xs = (int)ceilf(xa - 0.5f), xe = (int)ceilf(xb - 0.5f) - 1;
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        if (xs > xe) continue;
        uint16_t *row = fb + y * RW, *zr = zb + y * RW;
        float w = ow + dwx * (xs + 0.5f - ox) + dwy * (py - oy);
        for (int x = xs; x <= xe; x++, w += dwx) {
            if (!zr[x] || wq(w) < zr[x]) continue;   // never the open sky
            uint16_t p = row[x];
            int pr = (p >> 11) + ar, pg = ((p >> 5) & 63) + ag, pb = (p & 31) + ab;
            row[x] = (uint16_t)((pr > 31 ? 31 : pr) << 11 | (pg > 63 ? 63 : pg) << 5 | (pb > 31 ? 31 : pb));
        }
    }
}
// An edge line, drawn where its face is the nearest thing, never written into the depth.
static void draw_line_z(float x0, float y0, float w0, float x1, float y1, float w1, uint16_t col, int bias) {
    float t0 = 0, t1 = 1, dx = x1 - x0, dy = y1 - y0;
    float pp[4] = {-dx, dx, -dy, dy}, qq[4] = {x0, RW - 1 - x0, y0, RH - 1 - y0};
    for (int i = 0; i < 4; i++) {
        if (fabsf(pp[i]) < 1e-6f) { if (qq[i] < 0) return; continue; }
        float r = qq[i] / pp[i];
        if (pp[i] < 0) { if (r > t1) return; if (r > t0) t0 = r; }
        else { if (r < t0) return; if (r < t1) t1 = r; }
    }
    float ax = x0 + dx * t0, ay = y0 + dy * t0, bx = x0 + dx * t1, by = y0 + dy * t1, aw = w0 + (w1 - w0) * t0, bw = w0 + (w1 - w0) * t1;
    float n = fmaxf(fabsf(bx - ax), fabsf(by - ay));
    int steps = (int)n;
    if (steps > 600) steps = 600;
    float sx = steps ? (bx - ax) / steps : 0, sy = steps ? (by - ay) / steps : 0, sw = steps ? (bw - aw) / steps : 0;
    for (int i = 0; i <= steps; i++) {
        int x = (int)(ax + 0.5f), y = (int)(ay + 0.5f);
        if ((unsigned)x < RW && (unsigned)y < RH && wq(aw) + bias >= zb[y * RW + x]) fb[y * RW + x] = col;
        ax += sx; ay += sy; aw += sw;
    }
}
static void draw_line(float x0, float y0, float x1, float y1, uint16_t col) {   // flat, for the map and the dashboard
    float n = fmaxf(fabsf(x1 - x0), fabsf(y1 - y0));
    int steps = (int)n;
    if (steps > 800) steps = 800;
    float sx = steps ? (x1 - x0) / steps : 0, sy = steps ? (y1 - y0) / steps : 0;
    for (int i = 0; i <= steps; i++) {
        int x = (int)(x0 + 0.5f), y = (int)(y0 + 0.5f);
        if ((unsigned)x < RW && (unsigned)y < RH) fb[y * RW + x] = col;
        x0 += sx; y0 += sy;
    }
}
static void fill_rect(int x0, int y0, int x1, int y1, uint16_t col) {   // x1 and y1 not included
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > RW) x1 = RW;
    if (y1 > RH) y1 = RH;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) fb[y * RW + x] = col;
}
static void fill_tri_flat(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t col) {   // for the dashboard, over everything
    float t;
    if (y1 < y0) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y2 < y0) { t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y2 < y1) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y2 - y0 < 1e-4f) return;
    int ys = (int)ceilf(y0 - 0.5f), ye = (int)ceilf(y2 - 0.5f) - 1;
    if (ys < 0) ys = 0;
    if (ye > RH - 1) ye = RH - 1;
    float dl = (x2 - x0) / (y2 - y0), d1 = y1 - y0 > 1e-5f ? (x1 - x0) / (y1 - y0) : 0, d2 = y2 - y1 > 1e-5f ? (x2 - x1) / (y2 - y1) : 0;
    for (int y = ys; y <= ye; y++) {
        float py = y + 0.5f, xa = x0 + dl * (py - y0), xb = py < y1 ? x0 + d1 * (py - y0) : x1 + d2 * (py - y1);
        if (xa > xb) { t = xa; xa = xb; xb = t; }
        int xs = (int)ceilf(xa - 0.5f), xe = (int)ceilf(xb - 0.5f) - 1;
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        for (int x = xs; x <= xe; x++) fb[y * RW + x] = col;
    }
}

static inline float fog_of(float z) { return clampf((z - fog0) / (fog1 - fog0), 0, 1); }
static inline uint16_t shade_col(rgb_t c, float k, float fg) {
    int r = (int)(CR(c) * k * lt_r), g = (int)(CG(c) * k * lt_g), b = (int)(CB(c) * k * lt_b);
    if (fg > 0) { r = (int)lerpf(r, CR(fog_c), fg); g = (int)lerpf(g, CG(fog_c), fg); b = (int)lerpf(b, CB(fog_c), fg); }
    return rgb565(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
static inline uint16_t shade_glow(rgb_t c, float fg) {   // lamps and fire: their own light, not the sun's
    int r = CR(c), g = CG(c), b = CB(c);
    if (fg > 0) { r = (int)lerpf(r, CR(fog_c), fg); g = (int)lerpf(g, CG(fog_c), fg); b = (int)lerpf(b, CB(fog_c), fg); }
    return rgb565(r, g, b);
}

// A face in camera space, cut at the near plane, then filled. bias moves it nearer in depth steps, for road paint and stripes.
static int bias_add;   // added to every face's depth bias, the store preview uses it to stay in front of the world
static void put_tri(v3 a, v3 b, v3 c, uint16_t col, uint16_t ecol, uint8_t ef, int bias) {
    bias += bias_add;
    v3 P[4];
    float U[4], Vt[4], S[4];
    int n = 0;
    if (a.z >= NEAR_Z && b.z >= NEAR_Z && c.z >= NEAR_Z) { P[0] = a; P[1] = b; P[2] = c; n = 3; for (int i = 0; i < 3; i++) { U[i] = tx_u[i]; Vt[i] = tx_v[i]; S[i] = tx_s[i]; } }
    else {
        v3 in[3] = {a, b, c};
        for (int i = 0; i < 3; i++) {
            int j = (i + 1) % 3;
            v3 p = in[i], q = in[j];
            bool pi = p.z >= NEAR_Z, qi = q.z >= NEAR_Z;
            if (pi) { P[n] = p; U[n] = tx_u[i]; Vt[n] = tx_v[i]; S[n] = tx_s[i]; n++; }
            if (pi != qi) {
                float t = (NEAR_Z - p.z) / (q.z - p.z);
                P[n] = V3(p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, NEAR_Z);
                U[n] = tx_u[i] + (tx_u[j] - tx_u[i]) * t; Vt[n] = tx_v[i] + (tx_v[j] - tx_v[i]) * t; S[n] = tx_s[i] + (tx_s[j] - tx_s[i]) * t;
                n++;
            }
        }
        ef = 0;
        if (n < 3) return;
    }
    float sx[4], sy[4], sw[4];
    for (int i = 0; i < n; i++) { float iz = 1.0f / P[i].z; sx[i] = midx + P[i].x * iz * foc; sy[i] = midy - P[i].y * iz * foc; sw[i] = iz; }
    float mnx = sx[0], mxx = sx[0], mny = sy[0], mxy = sy[0];
    for (int i = 1; i < n; i++) { mnx = fminf(mnx, sx[i]); mxx = fmaxf(mxx, sx[i]); mny = fminf(mny, sy[i]); mxy = fmaxf(mxy, sy[i]); }
    if (mxx < 0 || mnx > RW || mxy < 0 || mny > RH) return;
#ifdef SDLGL
    if (add_mode) { gl_poly_add(sx, sy, sw, n, add_soft ? S : NULL); return; }
    if (tx_on) {
        float A[4];
        for (int i = 0; i < n; i++) { float k = 1 - fog_of(P[i].z); A[i] = tx_str * (1.0f / 255) * k; S[i] *= k; }
        gl_poly_tex(sx, sy, sw, U, Vt, S, A, n, col, bias);
    } else gl_poly(sx, sy, sw, n, col, bias);
    nitem++;
    if (ef) for (int e = 0; e < 3; e++) if (ef & (1 << e)) { int j = (e + 1) % 3; gl_line(sx[e], sy[e], sw[e], sx[j], sy[j], sw[j], ecol, bias + 6); }
    return;
#endif
    (void)U; (void)Vt; (void)S;
    if (add_mode) { for (int t = 0; t < n - 2; t++) fill_tri_add(sx[0], sy[0], sw[0], sx[t + 1], sy[t + 1], sw[t + 1], sx[t + 2], sy[t + 2], sw[t + 2]); return; }
    for (int t = 0; t < n - 2; t++) fill_tri(sx[0], sy[0], sw[0], sx[t + 1], sy[t + 1], sw[t + 1], sx[t + 2], sy[t + 2], sw[t + 2], col, bias);
    nitem++;
}
static void put_square(v3 c, float size, uint16_t col, bool see_through) {   // see_through draws every other pixel, for smoke and dust
    if (c.z < NEAR_Z + 0.2f) return;
    float iz = 1.0f / c.z, sx = midx + c.x * iz * foc, sy = midy - c.y * iz * foc, h = size * iz * foc * 0.5f;
    if (h < 0.5f) h = 0.5f;
    if (h > 12) h = 12;
#ifdef SDLGL
    gl_square(sx, sy, h, iz, col, see_through);
    nitem++;
    return;
#endif
    int x0 = (int)(sx - h + 0.5f), y0 = (int)(sy - h + 0.5f), x1 = (int)(sx + h + 0.5f), y1 = (int)(sy + h + 0.5f);
    if (x1 <= x0) x1 = x0 + 1;
    if (y1 <= y0) y1 = y0 + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > RW) x1 = RW;
    if (y1 > RH) y1 = RH;
    int q = wq(iz);
    for (int y = y0; y < y1; y++) for (int x = x0 + (see_through ? ((x0 + y) & 1) : 0); x < x1; x += see_through ? 2 : 1) { int k = y * RW + x; if (q > zb[k]) { fb[k] = col; if (!see_through) zb[k] = (uint16_t)q; } }
    nitem++;
}
// ---------- sky, haze and far hills
// Three rings of far scenery behind the drawn world. Each ring is shaped by the kind of land out that way: towers toward a
// city, peaks toward mountains, flat topped mesas toward desert, saw toothed tree tops toward pine forest. The shapes come from
// fixed spots on the map, so the nearer rings slide past faster than the far one as the car moves, and they ease from one
// kind to the next while you drive. 3 rings of 48 columns, worked out again only after the car moves, one ring a frame.
#define HZ_N 48
static float hz_h[3][HZ_N], hz_ht[3][HZ_N];
static rgb_t hz_c[3][HZ_N], hz_ct[3][HZ_N];
static bool hz_flat[3][HZ_N];
static float hz_px[3] = {1e9f, 1e9f, 1e9f}, hz_pz[3];
static float hz_rad(int L) { float f = fmaxf(fog1, 300); return L == 0 ? f * 1.08f : L == 1 ? f * 1.6f : fmaxf(f * 2.4f, 2400); }
static void hz_shape(int L, int i, float R) {
    float a = 2 * PI_F * (i + 0.5f) / HZ_N, x = cam_p.x + sinf(a) * R, z = cam_p.z + cosf(a) * R;
    int zn = zone_at(x, z);
    float sc = R * (2 * PI_F / HZ_N), n1 = 0.5f + 0.5f * vnoise2(x / (sc * 3), z / (sc * 3), wseed + 91 + L), n2 = 0.5f + 0.5f * vnoise2(x / sc, z / sc, wseed + 93 + L);
    uint32_t hs = hash3((uint32_t)(int)floorf(x / 60), (uint32_t)(int)floorf(z / 60), wseed + L);
    float k = R / 1000;   // farther rings stand taller so they read the same size
    float h; rgb_t c; bool flat = false;
    switch (zn) {
    case ZN_CITY: h = (18 + (hs % 100) * 0.9f) * (0.6f + n1); c = C3(96, 104, 120); flat = true; break;   // towers, flat roofed
    case ZN_MOUNT: h = 90 + 260 * n1 * n1 + 70 * n2; c = C3(104, 112, 128); break;
    case ZN_DESERT: h = n1 > 0.55f ? 70 + 30 * n2 : 12 + 10 * n2; c = C3(196, 140, 104); flat = true; break;   // mesas
    case ZN_SAVANNA: h = 14 + 22 * n1 + ((hs & 7) == 0 ? 16 : 0); c = C3(170, 150, 96); break;
    case ZN_BEACH: h = n1 > 0.7f ? 20 * (n1 - 0.7f) * 6 : 2; c = C3(90, 130, 140); break;   // open sea, now and then an island
    case ZN_FARM: h = 10 + 30 * n1; c = C3(120, 150, 96); break;
    case ZN_PINE: h = 40 + 60 * n1 + ((i & 1) ? 18 : 0); c = C3(52, 88, 70); break;   // saw toothed tree tops
    default: h = 34 + 50 * n1 + 10 * n2; c = C3(150, 104, 66); break;   // autumn woods, round tops
    }
    hz_ht[L][i] = h * k; hz_ct[L][i] = c; hz_flat[L][i] = flat;
}
static void draw_far_hills(void) {
    static int turn;
    int L = turn++ % 3;
    float dx = cam_p.x - hz_px[L], dz = cam_p.z - hz_pz[L];
    if (dx * dx + dz * dz > 6 * 6) {
        bool first = hz_px[L] > 1e8f;
        for (int i = 0; i < HZ_N; i++) { hz_shape(L, i, hz_rad(L)); if (first) { hz_h[L][i] = hz_ht[L][i]; hz_c[L][i] = hz_ct[L][i]; } }
        hz_px[L] = cam_p.x; hz_pz[L] = cam_p.z;
    }
    float L3 = (lt_r + lt_g + lt_b) / 3;
    for (int l = 2; l >= 0; l--) {
        float R = hz_rad(l), haze = l == 0 ? 0.3f : l == 1 ? 0.5f : 0.68f;
        // the rings are drawn round the camera, so they slide by turning: a nearer ring turns more for the same move
        for (int i = 0; i < HZ_N; i++) { hz_h[l][i] += (hz_ht[l][i] - hz_h[l][i]) * 0.12f; hz_c[l][i] = cmix(hz_c[l][i], hz_ct[l][i], 0.06f); }
        for (int i = 0; i < HZ_N; i++) {
            float a0 = 2 * PI_F * i / HZ_N, a1 = 2 * PI_F * (i + 1) / HZ_N;
            int i1 = (i + 1) % HZ_N;
            float h0 = hz_h[l][i], h1 = hz_flat[l][i] ? h0 : 0.5f * (hz_h[l][i] + hz_h[l][i1]);
            float hp = hz_flat[l][i] ? h0 : 0.5f * (hz_h[l][i] + hz_h[l][(i + HZ_N - 1) % HZ_N]);
            rgb_t c = cmix(cscale(hz_c[l][i], 0.25f + 0.75f * L3), fog_c, haze + (1 - haze) * 0.35f * wx.fogwhite);
            c = cmix(c, cscale(fog_c, 0.5f), night_f * (0.75f - 0.15f * l));   // dark shapes against the night sky
            uint16_t col = c565(c);
            v3 b0 = to_cam(vadd(cam_p, V3(sinf(a0) * R, -cam_p.y - 10, cosf(a0) * R))), b1 = to_cam(vadd(cam_p, V3(sinf(a1) * R, -cam_p.y - 10, cosf(a1) * R)));
            if (b0.z < 1 && b1.z < 1) continue;
            v3 t0 = to_cam(vadd(cam_p, V3(sinf(a0) * R, hp - cam_p.y, cosf(a0) * R))), t1 = to_cam(vadd(cam_p, V3(sinf(a1) * R, h1 - cam_p.y, cosf(a1) * R)));
            if (!hz_flat[l][i]) { v3 tm = to_cam(vadd(cam_p, V3(sinf((a0 + a1) * 0.5f) * R, h0 - cam_p.y, cosf((a0 + a1) * 0.5f) * R))); put_tri(b0, t0, tm, col, 0, 0, 0); put_tri(b0, tm, t1, col, 0, 0, 0); }
            else { put_tri(b0, t0, t1, col, 0, 0, 0); }
            put_tri(b0, t1, b1, col, 0, 0, 0);
        }
    }
}

// ---------- the ground: a 6 m grid near and a 24 m grid farther out, only the squares in view
static int tri_count;
static inline bool cell_visible(float cx, float cz, float y, float r) {
    v3 c = to_cam(V3(cx, y, cz));
    if (c.z < -r) return false;
    if (c.z > fog1 + r) return false;
    float lim = (c.z + r) * (midx / foc) + r * 1.5f;
    return fabsf(c.x) <= lim;
}
static void ground_tri(v3 a, v3 b, v3 c, rgb_t base, int lod) {
    v3 n = vcross(vsub(b, a), vsub(c, a));
    v3 ca = to_cam(a), cb = to_cam(b), cc = to_cam(c);
    v3 nc = mat_v(camR, n);
    if (vdot(nc, ca) >= 0) return;   // faces away
    n = vnorm(n);
    rgb_t col = base;
    float hy = (a.y + b.y + c.y) * (1.0f / 3);
    if (a.y <= 0.02f && b.y <= 0.02f && c.y <= 0.02f) col = C3(46, 112, 168);   // water
    else if (hy < 1.2f && cur_biome != B_CITY) col = C3(222, 206, 154);   // sand at the shore
    else if (n.y < 0.72f) col = cmix(col, C3(128, 118, 108), 0.75f);   // rock on steep slopes
    if (hy > 78 && n.y > 0.6f) col = C3(236, 240, 246);   // snow up high
    else if (snow_cover > 0.02f && a.y > 0.02f && n.y > 0.5f) col = cmix(col, C3(232, 236, 244), snow_cover * 0.75f);
    float k = 0.58f + 0.42f * fmaxf(0, vdot(n, sunW));
    float zmax = fmaxf(ca.z, fmaxf(cb.z, cc.z));
    float zm = (ca.z + cb.z + cc.z) * (1.0f / 3);
    if (tx_live()) {   // water, sand, rock, snow and grass each get their own cloth or their own real surface
        bool fab = gx[GX_ART] == TX_FABRIC;
        bool water = a.y <= 0.02f && b.y <= 0.02f && c.y <= 0.02f, sand = !water && hy < 1.2f && cur_biome != B_CITY, rock = n.y < 0.72f, snow = hy > 78 && n.y > 0.6f;
        tx_str = 190; tx_gl = 0.05f; tx_ex = 8; tx_scale = 0.5f; tx_acc_c = cscale(col, 0.72f);
        if (water) { tx_kind = fab ? 9 : 31; tx_gl = 0.9f; tx_ex = 40; }
        else if (snow) { tx_kind = fab ? 11 : 33; tx_gl = 0.3f; tx_ex = 10; }
        else if (sand) tx_kind = fab ? 5 : 22;
        else if (rock) tx_kind = fab ? 2 : 32;
        else if (fab) { tx_kind = cur_biome == B_CITY ? 12 : cur_biome == B_FOREST ? 15 : 7; tx_scale = tx_kind == 7 ? 0.25f : 0.5f; tx_gl = 0.25f; tx_ex = 6; if (tx_kind == 12) tx_str = 130; }
        else { tx_kind = 21; tx_acc_c = cmix(col, C3(190, 180, 90), 0.6f); }
        tx_acc = shade_col(tx_acc_c, k, fog_of(zm));
        v3 nc = mat_v(camR, n);
        tx_u[0] = a.x; tx_v[0] = a.z; tx_u[1] = b.x; tx_v[1] = b.z; tx_u[2] = c.x; tx_v[2] = c.z;
        tx_s[0] = tx_spec(ca, nc); tx_s[1] = tx_spec(cb, nc); tx_s[2] = tx_spec(cc, nc);
        tx_on = true;
    }
    put_tri(ca, cb, cc, shade_col(col, k, fog_of(zm)), 0, 0, lod ? -40 : 0);
    tx_on = false;
    (void)zmax;
    tri_count++;
}
static uint16_t grid_col;   // the Neon Grid line color, 0 when off
static void line3(v3 a, v3 b, uint16_t col) {   // a line in the world, cut at the near plane, behind anything nearer
    v3 ca = to_cam(a), cb = to_cam(b);
    if (ca.z < NEAR_Z && cb.z < NEAR_Z) return;
    if (ca.z < NEAR_Z) { float t = (NEAR_Z - ca.z) / (cb.z - ca.z); ca = V3(ca.x + (cb.x - ca.x) * t, ca.y + (cb.y - ca.y) * t, NEAR_Z); }
    else if (cb.z < NEAR_Z) { float t = (NEAR_Z - cb.z) / (ca.z - cb.z); cb = V3(cb.x + (ca.x - cb.x) * t, cb.y + (ca.y - cb.y) * t, NEAR_Z); }
    if (ca.z > 110 && cb.z > 110) return;
    float ia = 1 / ca.z, ib = 1 / cb.z;
#ifdef SDLGL
    gl_line(midx + ca.x * ia * foc, midy - ca.y * ia * foc, ia, midx + cb.x * ib * foc, midy - cb.y * ib * foc, ib, col, 4);
    return;
#endif
    draw_line_z(midx + ca.x * ia * foc, midy - ca.y * ia * foc, ia, midx + cb.x * ib * foc, midy - cb.y * ib * foc, ib, col, 4);
}
static void draw_ground_lod(int lod, int rad, int hole) {
    float s = TC_SZ[lod];
    int cx = (int)floorf(cam_p.x / s), cz = (int)floorf(cam_p.z / s);
    int hx0 = 0, hx1 = -1, hz0 = 0, hz1 = -1;
    if (hole > 0) {   // squares the near grid covers are left out, keeping one ring of overlap
        int nx = (int)floorf(cam_p.x / 24), nz = (int)floorf(cam_p.z / 24);
        hx0 = nx - hole + 1; hx1 = nx + hole - 1; hz0 = nz - hole + 1; hz1 = nz + hole - 1;
    }
    for (int iz = cz - rad; iz < cz + rad; iz++) for (int ix = cx - rad; ix < cx + rad; ix++) {
        if (ix >= hx0 && ix <= hx1 && iz >= hz0 && iz <= hz1) continue;
        TCell *c00 = tcell(lod, ix, iz);
        if (!cell_visible((ix + 0.5f) * s, (iz + 0.5f) * s, c00->h, s * 0.8f + 4)) continue;
        TCell *c10 = tcell(lod, ix + 1, iz), *c01 = tcell(lod, ix, iz + 1), *c11 = tcell(lod, ix + 1, iz + 1);
        v3 p00 = V3(ix * s, fmaxf(c00->h, 0), iz * s), p10 = V3((ix + 1) * s, fmaxf(c10->h, 0), iz * s);
        v3 p01 = V3(ix * s, fmaxf(c01->h, 0), (iz + 1) * s), p11 = V3((ix + 1) * s, fmaxf(c11->h, 0), (iz + 1) * s);
        ground_tri(p00, p01, p11, c00->col, lod);
        ground_tri(p00, p11, p10, c00->col, lod);
    }
}
static void draw_ground(void) {
    int near_cells = (int)(12 * det_mul());   // 96 m each way at Medium
    if (near_cells > TC_N / 2 - 2) near_cells = TC_N / 2 - 2;
    grid_col = 0;
    if (outlines && sk[SK_NIGHT] == NL_GRID && neon_f > 0.35f) grid_col = c565(cmix(fog_c, C3(255, 60, 200), neon_f));
    draw_ground_lod(0, near_cells, 0);
    if (grid_col) {   // after the ground, so no square drawn later covers the lines
        float sz = TC_SZ[0];
        int cx = (int)floorf(cam_p.x / sz), cz = (int)floorf(cam_p.z / sz);
        for (int iz = cz - near_cells; iz < cz + near_cells; iz++) for (int ix = cx - near_cells; ix < cx + near_cells; ix++) {
            TCell *c00 = tcell(0, ix, iz);
            if (!cell_visible((ix + 0.5f) * sz, (iz + 0.5f) * sz, c00->h, sz * 0.8f + 4)) continue;
            if (c00->h <= 0.02f) continue;   // none on water
            TCell *c10 = tcell(0, ix + 1, iz), *c01 = tcell(0, ix, iz + 1);
            v3 p00 = V3(ix * sz, c00->h + 0.03f, iz * sz);
            line3(p00, V3((ix + 1) * sz, fmaxf(c10->h, 0) + 0.03f, iz * sz), grid_col);
            line3(p00, V3(ix * sz, fmaxf(c01->h, 0) + 0.03f, (iz + 1) * sz), grid_col);
        }
    }
    grid_col = 0;
    int far_cells = (int)(fog1 / 24) + 2;   // the coarse ground reaches the haze
    if (far_cells < 21) far_cells = 21;
    if (far_cells > TC_N / 2 - 2) far_cells = TC_N / 2 - 2;
    draw_ground_lod(1, far_cells, (int)(near_cells * TC_SZ[0] / 24));
}

// ---------- roads, as strips laid over the ground
static float strip_lo = -1e9f, strip_hi = 1e9f;   // a city street is drawn only along its city
// Road paint: a piece of one segment of road between a0 and a1 along it, from o0 to o1 across it.
typedef struct { v3 pp, p; float ptx, ptz, tx, tz, ps, s; int key; } MarkSeg;
static void mark_piece(const MarkSeg *m, float a0, float a1, float o0, float o1, uint16_t col) {
    a0 = fmaxf(a0, m->ps); a1 = fminf(a1, m->s);
    if (a1 <= a0) return;
    float t0 = (a0 - m->ps) / (m->s - m->ps), t1 = (a1 - m->ps) / (m->s - m->ps);
    v3 m0 = vadd(m->pp, vmul(vsub(m->p, m->pp), t0)), m1 = vadd(m->pp, vmul(vsub(m->p, m->pp), t1));
    float nx = m->ptz + (m->tz - m->ptz) * (t0 + t1) * 0.5f, nz = m->ptx + (m->tx - m->ptx) * (t0 + t1) * 0.5f;
    v3 q0 = to_cam(V3(m0.x + nx * o0, m0.y + 0.01f, m0.z - nz * o0)), q1 = to_cam(V3(m1.x + nx * o0, m1.y + 0.01f, m1.z - nz * o0));
    v3 q2 = to_cam(V3(m1.x + nx * o1, m1.y + 0.01f, m1.z - nz * o1)), q3 = to_cam(V3(m0.x + nx * o1, m0.y + 0.01f, m0.z - nz * o1));
    put_tri(q0, q1, q2, col, 0, 0, m->key);
    put_tri(q0, q2, q3, col, 0, 0, m->key);
}
static void mark_gap(const MarkSeg *m, float a0, float a1, bool gap, float g0, float g1, float o0, float o1, uint16_t col) {   // a line that leaves out g0 to g1
    if (!gap || a1 <= g0 || a0 >= g1) { mark_piece(m, a0, a1, o0, o1, col); return; }
    mark_piece(m, a0, g0, o0, o1, col);
    mark_piece(m, g1, a1, o0, o1, col);
}
static void road_strip(int axis, int idx) {
    const float hw = road_hw(axis, idx);
    const bool hwy = road_is_hwy(axis, idx);
    rgb_t asphalt = cmix(C3(66, 68, 72), C3(44, 48, 58), fminf(1, wx.rain));   // darker when wet
    rgb_t gravel = C3(120, 112, 100);
    float s0 = !(axis & 1) ? cam_p.z : cam_p.x;
    v3 pp = V3(0, 0, 0), pl = pp, pr = pp, pol = pp, por = pp;
    float ptx = 0, ptz = 0, ps = 0;
    bool have = false, pland = false;
    float reach = fmaxf(440, fog1 + 60), dm = det_mul();
    float s = axis < 4 ? floorf(fmaxf(s0 - reach, strip_lo) / 64) * 64 : fmaxf(floorf((s0 - reach) / 64) * 64, strip_lo);   // points sit on a fixed grid along the road, so nothing slides as the camera moves
    while (s < fminf(s0 + reach, axis < 4 ? strip_hi + 64 : strip_hi + 0.01f)) {
        float d = fabsf(s - s0);
        float step = d < 100 * dm ? 8 : d < 220 * dm ? 16 : d < 500 ? 32 : 64;
        v3 p;
        float tx, tz;
        road_point(axis, idx, s, &p, &tx, &tz);
        p.y += ROAD_LIFT + fmaxf(0, d - 160) * 0.004f;   // far away the land is coarse, so the road rides a little higher there
        v3 l = V3(p.x - tz * hw, p.y, p.z + tx * hw), r = V3(p.x + tz * hw, p.y, p.z - tx * hw);
        float so = hw + 2.4f;
        v3 ol = V3(p.x - tz * so, 0, p.z + tx * so), orr = V3(p.x + tz * so, 0, p.z - tx * so);
        ol.y = fminf(p.y - 0.5f, ground_h(ol.x, ol.z) - 0.05f); orr.y = fminf(p.y - 0.5f, ground_h(orr.x, orr.z) - 0.05f);
        bool land = p.y - ground_h(p.x, p.z) < 1.2f;   // on a bridge deck there are no shoulders, so the road below passes under
        if (have) {
            v3 mid = vmul(vadd(p, pp), 0.5f);
            v3 mc = to_cam(mid);
            float seg = step + 2;
            if (mc.z > -seg && mc.z < fog1 + seg && fabsf(mc.x) < (mc.z + seg) * (midx / foc) + seg + hw + 3) {
                v3 a = to_cam(pl), b = to_cam(l), c = to_cam(r), e = to_cam(pr);
                float fg = fog_of(mc.z);
                v3 n = vnorm(vcross(vsub(l, pl), vsub(r, pl)));
                float k = 0.6f + 0.4f * fmaxf(0, vdot(n, sunW));
                uint16_t col = shade_col(asphalt, k, fg);
                int key = 8;
                if (tx_live()) {   // denim in Fabric, asphalt that shines when wet in Realistic
                    bool fab = gx[GX_ART] == TX_FABRIC;
                    tx_kind = fab ? 2 : 20; tx_scale = fab ? 0.5f : 1; tx_str = fab ? 200 : 200;
                    tx_acc = shade_col(fab ? cmix(asphalt, C3(70, 96, 150), 0.6f) : cscale(asphalt, 0.8f), k, fg);
                    tx_gl = fab ? 0.2f : 0.08f + fminf(1, wx.rain) * 0.8f; tx_ex = fab ? 10 : 30;
                    v3 nc = mat_v(camR, n);
                    tx_s[0] = tx_spec(a, nc); tx_s[1] = tx_spec(b, nc); tx_s[2] = tx_spec(c, nc);
                    tx_u[0] = pl.x; tx_v[0] = pl.z; tx_u[1] = l.x; tx_v[1] = l.z; tx_u[2] = r.x; tx_v[2] = r.z;
                    tx_on = true; put_tri(a, b, c, col, 0, 0, key);
                    float s3 = tx_spec(e, nc);
                    tx_s[1] = tx_s[2]; tx_u[1] = r.x; tx_v[1] = r.z; tx_s[2] = s3; tx_u[2] = pr.x; tx_v[2] = pr.z;
                    put_tri(a, c, e, col, 0, 0, key);
                    tx_on = false;
                } else {
                    put_tri(a, b, c, col, 0, 0, key);
                    put_tri(a, c, e, col, 0, 0, key);
                }
                float gs = 0, gw = 0; int gh = 0;
                if (mc.z < 260 && land && pland && !(xing_find(axis, idx, (ps + s) * 0.5f, &gs, &gw, &gh) && fabsf((ps + s) * 0.5f - gs) < gw + step * 0.5f)) {   // gravel shoulders sloping down to the land on both sides, not across another road
                    uint16_t gc = shade_col(gravel, k * 0.92f, fg);
                    v3 A = to_cam(pol), B = to_cam(ol);
                    put_tri(A, B, b, gc, 0, 0, 2); put_tri(A, b, a, gc, 0, 0, 2);
                    v3 C = to_cam(por), D = to_cam(orr);
                    put_tri(e, c, D, gc, 0, 0, 2); put_tri(e, D, C, gc, 0, 0, 2);
                }
                if (mc.z < 130 * dm) {   // the yellow middle dashes and the white edge lines, glowing cyan and pink with Neon at night
                    uint16_t yc = shade_col(C3(236, 200, 60), k, fg), wc = shade_col(C3(230, 230, 226), k, fg);
                    if (neon_f > 0.4f) { yc = shade_glow(cmix(C3(236, 200, 60), C3(255, 70, 200), neon_f), fg); wc = shade_glow(cmix(C3(230, 230, 226), C3(60, 230, 255), neon_f), fg); }
                    float lw = 0.13f;
                    MarkSeg ms = {pp, p, ptx, ptz, tx, tz, ps, s, key + 10};
                    float xs = 0, xw = 0; int xh = 0;
                    bool xg = xing_find(axis, idx, (ps + s) * 0.5f, &xs, &xw, &xh);
                    float lg = xg ? xw + (xh ? 4.0f : 0.8f) : 0, eg = xg ? xw + 0.2f : 0;   // lane lines stop before the crosswalk and stop line, edge lines at the other road
                    if (hwy) for (int sd = -1; sd <= 1; sd += 2) mark_gap(&ms, ps, s, xg, xs - lg, xs + lg, sd * 0.12f, sd * 0.3f, yc);   // a highway: a solid double yellow line in the middle
                    for (int ln = hwy ? -1 : 0; ln <= (hwy ? 1 : 0); ln += 2) for (int dk = (int)floorf(ps / 9); dk * 9.0f < s; dk++) {   // dashes 3 m long every 9 m, fixed along the road: yellow in the middle, white between a highway's lanes
                        float lo = ln * hw * 0.5f;
                        mark_gap(&ms, dk * 9.0f, dk * 9.0f + 3, xg, xs - lg, xs + lg, lo - lw, lo + lw, hwy ? wc : yc);
                    }
                    if (mc.z < (neon_f > 0.4f ? 130 : 90) * dm) for (int sd = -1; sd <= 1; sd += 2) mark_gap(&ms, ps, s, xg, xs - eg, xs + eg, sd * (hw - 0.35f), sd * (hw - 0.2f), wc);
                    if (xg) for (int sd = -1; sd <= 1; sd += 2) {   // each way in: a crosswalk of white bars, then the stop line across the lanes coming in
                        if (xh & XG_WALK) {
                            float a0 = xs + sd * (xw + 0.9f), a1 = xs + sd * (xw + 3.3f);
                            for (float o = -hw + 0.5f; o + 0.55f < hw - 0.3f; o += 1.15f) mark_piece(&ms, fminf(a0, a1), fmaxf(a0, a1), o, o + 0.55f, wc);
                        }
                        if (xh & XG_STOP) {
                            float a0 = xs + sd * (xw + 3.55f), a1 = xs + sd * (xw + 4.0f);
                            mark_piece(&ms, fminf(a0, a1), fmaxf(a0, a1), sd < 0 ? 0.15f : -(hw - 0.3f), sd < 0 ? hw - 0.3f : -0.15f, wc);
                        }
                    }
                }
            }
        }
        pp = p; pl = l; pr = r; pol = ol; por = orr; pland = land; ptx = tx; ptz = tz; ps = s; have = axis < 2 || axis >= 4 || street_on(p.x, p.z);   // a city street stops where the city does
        float ns = s + step;
        float d2 = fabsf(ns - s0), st2 = d2 < 100 * dm ? 8 : d2 < 220 * dm ? 16 : d2 < 500 ? 32 : 64;
        s = ceilf(ns / st2 - 0.001f) * st2;   // stay on the grid of the next step size
        if (s <= ps) s = ps + st2;
        if (axis >= 4 && ps < strip_hi - 0.02f && s > strip_hi) s = strip_hi;   // ends right on its end
    }
}
static void draw_roads(void) {
    float near = fmaxf(520, fog1 + 80), wide = near + 300;
    int k0 = (int)floorf((cam_p.x - wide) / NS_SP + 0.5f), k1 = (int)floorf((cam_p.x + wide) / NS_SP + 0.5f);
    for (int k = k0; k <= k1; k++) if (fabsf(ns_x(k, cam_p.z) - cam_p.x) < near) road_strip(0, k);
    int j0 = (int)floorf((cam_p.z - wide) / EW_SP + 0.5f), j1 = (int)floorf((cam_p.z + wide) / EW_SP + 0.5f);
    for (int j = j0; j <= j1; j++) if (fabsf(ew_z(j, cam_p.x) - cam_p.z) < near) road_strip(1, j);
    float sn = fminf(near, 700);   // city streets, nearer only, inside each city square close by
    int ic = (int)floorf(cam_p.x / BCELL + 0.5f), jc = (int)floorf(cam_p.z / BCELL + 0.5f);
    for (int ix = ic - 1; ix <= ic + 1; ix++) for (int iz = jc - 1; iz <= jc + 1; iz++) {
        if (biome_cell(ix, iz) != B_CITY) continue;
        float x0 = (ix - ST_EXT) * BCELL, x1 = (ix + ST_EXT) * BCELL, z0 = (iz - ST_EXT) * BCELL, z1 = (iz + ST_EXT) * BCELL;
        float lx0 = fmaxf(x0, cam_p.x - sn), lx1 = fminf(x1, cam_p.x + sn), lz0 = fmaxf(z0, cam_p.z - sn), lz1 = fminf(z1, cam_p.z + sn);
        if (lx0 >= lx1 || lz0 >= lz1) continue;
        strip_lo = z0; strip_hi = z1;
        for (int m = (int)ceilf(lx0 / ST_NS); m * ST_NS <= lx1; m++) if (street_num_ns(m)) road_strip(2, m);
        strip_lo = x0; strip_hi = x1;
        for (int n = (int)ceilf(lz0 / ST_EW); n * ST_EW <= lz1; n++) if (street_num_ew(n)) road_strip(3, n);
    }
    for (int ix = ic - 1; ix <= ic + 1; ix++) for (int iz = jc - 1; iz <= jc + 1; iz++) {   // beltways and diagonals
        const XCity *c = xcity_at(ix, iz);
        for (int w = 0; w < 5; w++) {
            if (!xr_has(c, w)) continue;
            bool ns = xr_axis(w) == 4; float s0 = ns ? cam_p.z : cam_p.x, o = ns ? cam_p.x : cam_p.z, lo = xr_lo(c, w), hi = xr_hi(c, w), sl;
            if (s0 < lo - near || s0 > hi + near) continue;
            float f = xr_eval(c, w, clampf(s0, lo, hi), &sl);
            if (fabsf(f - o) > near * 2.2f) continue;
            strip_lo = lo; strip_hi = hi; road_strip(xr_axis(w), xr_idx(ix, iz, w));
        }
    }
    strip_lo = -1e9f; strip_hi = 1e9f;
}

// ---------- models
static const rgb_t SLOT_C[8] = {0, C3(44, 60, 82), C3(28, 28, 30), C3(250, 245, 210), C3(220, 36, 30), 0, C3(196, 200, 206), 0};
static float TV[4096 * 3];   // corners of one part, up to 4096
static rgb_t win_col = C3(255, 214, 130);   // set per model at night
static inline rgb_t edge_neon(rgb_t c) { return ((c >> 3) ^ (c >> 13)) & 1 ? C3(60, 230, 255) : C3(255, 70, 200); }
// Draws one shape. M is the full turn and size into camera space, t is where its middle is in camera space.
static int tx_part;   // which part of the thing, so its parts can wear different patterns
static void draw_mesh(const Mesh *m, const float *M, v3 t, rgb_t col, rgb_t col2, uint8_t f, int bias, bool hot) {
    bool tex = tx_live() && !tx_skip;
    float ls0 = 1, ls1 = 1, ls2 = 1;
    if (tex) { ls0 = sqrtf(M[0] * M[0] + M[3] * M[3] + M[6] * M[6]); ls1 = sqrtf(M[1] * M[1] + M[4] * M[4] + M[7] * M[7]); ls2 = sqrtf(M[2] * M[2] + M[5] * M[5] + M[8] * M[8]); }
    for (int i = 0; i < m->nv; i++) {
        const float *v = &m->v[i * 3];
        TV[i * 3] = M[0] * v[0] + M[1] * v[1] + M[2] * v[2] + t.x;
        TV[i * 3 + 1] = M[3] * v[0] + M[4] * v[1] + M[5] * v[2] + t.y;
        TV[i * 3 + 2] = M[6] * v[0] + M[7] * v[1] + M[8] * v[2] + t.z;
    }
    for (int i = 0; i < m->nt; i++) {
        const uint16_t *tr = &m->t[i * 3];
        v3 a = V3(TV[tr[0] * 3], TV[tr[0] * 3 + 1], TV[tr[0] * 3 + 2]), b = V3(TV[tr[1] * 3], TV[tr[1] * 3 + 1], TV[tr[1] * 3 + 2]), c = V3(TV[tr[2] * 3], TV[tr[2] * 3 + 1], TV[tr[2] * 3 + 2]);
        if (a.z < NEAR_Z && b.z < NEAR_Z && c.z < NEAR_Z) continue;
        v3 n = vcross(vsub(b, a), vsub(c, a));
        if (vdot(n, a) >= 0) continue;
        int slot = m->tf[i] >> 4;
        rgb_t cc = slot == 0 ? col : slot == 5 ? col2 : slot == 7 ? cscale(col, 0.6f) : slot == 8 ? cscale(col2, 0.6f) : slot == 9 ? C3(34, 30, 28) : slot == 10 ? C3(238, 234, 226) : SLOT_C[slot & 7];   // 8 the second color dark, 9 and 10 black and white fur
        float k;
        bool glow = (f & PF_GLOW) || slot == 3 || slot == 4 || ((f & (PF_WIN | PF_LIT)) && lamp_f > 0.5f);
        if (glow) k = 1.0f;
        else { float l = vlen(n); k = 0.5f + 0.5f * fmaxf(0, vdot(n, sunC) / (l > 1e-9f ? l : 1)); if (slot == 1) k = 0.7f + 0.6f * (k - 0.5f); }
        if ((f & PF_WIN) && lamp_f > 0.5f) cc = win_col;   // lit windows at night
        if (hot) cc = cmix(cc, C3(255, 255, 255), 0.6f);
        float zm = (a.z + b.z + c.z) * (1.0f / 3);
        float fg = fog_of(zm);
        uint16_t c16 = glow ? shade_glow(cc, fg) : shade_col(cc, k, fg);
        uint16_t e16 = neon_f > 0.4f ? shade_glow(edge_neon(cc), fg) : shade_col(cc, k * 0.45f, fg);
        if (tex && !(glow && !(f & PF_WIN && lamp_f <= 0.5f))) {   // its pattern laid flat on the side the face looks most toward, in the thing's own meters
            if (tx_force) { tx_kind = tx_force; tx_str = 255; tx_acc_c = tx_force_c; tx_scale = 0.6f; tx_anim = 0; tx_gl = 0.5f; tx_ex = 16; }
            else if (gx[GX_ART] == TX_FABRIC) tx_pick_fabric(cc, slot, tx_part); else tx_pick_real(cc, slot, f);
            const float *va = &m->v[tr[0] * 3], *vb = &m->v[tr[1] * 3], *vc = &m->v[tr[2] * 3];
            v3 la = V3(va[0] * ls0, va[1] * ls1, va[2] * ls2), lb = V3(vb[0] * ls0, vb[1] * ls1, vb[2] * ls2), lc = V3(vc[0] * ls0, vc[1] * ls1, vc[2] * ls2);
            v3 ln = vcross(vsub(lb, la), vsub(lc, la));
            float ax = fabsf(ln.x), ay = fabsf(ln.y), az = fabsf(ln.z);
            if (ax >= ay && ax >= az) { tx_u[0] = la.z; tx_v[0] = la.y; tx_u[1] = lb.z; tx_v[1] = lb.y; tx_u[2] = lc.z; tx_v[2] = lc.y; }
            else if (ay >= az) { tx_u[0] = la.x; tx_v[0] = la.z; tx_u[1] = lb.x; tx_v[1] = lb.z; tx_u[2] = lc.x; tx_v[2] = lc.z; }
            else { tx_u[0] = la.x; tx_v[0] = la.y; tx_u[1] = lb.x; tx_v[1] = lb.y; tx_u[2] = lc.x; tx_v[2] = lc.y; }
            float l = vlen(n);
            v3 nu = l > 1e-9f ? vmul(n, 1 / l) : V3(0, 1, 0);
            tx_s[0] = tx_spec(a, nu); tx_s[1] = tx_spec(b, nu); tx_s[2] = tx_spec(c, nu);
            tx_acc = glow ? c16 : shade_col(tx_acc_c, k, fg);
            tx_on = true;
        }
        put_tri(a, b, c, c16, e16, outlines ? (m->tf[i] & 7) : 0, bias);
        tx_on = false; tx_anim = 0;
        tri_count++;
    }
}
// A whole model: W is its turn in the world (any size folded in by sc), pos its place.
// Far away a part is left out only when it is too small to see, under about a pixel and a half, so nothing ever stands without what holds it up.
// Each placed plant or building gets its own color shift from its number, so no two of the same shape match.
static float vary_k = 1, vary_w = 0;   // brightness, and a shift toward warm (plus) or cool (minus)
static rgb_t vary(rgb_t c) {
    if (vary_k == 1 && vary_w == 0) return c;
    int r = (int)(CR(c) * vary_k * (1 + vary_w)), g = (int)(CG(c) * vary_k), b = (int)(CB(c) * vary_k * (1 - vary_w));
    return C3(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
static void draw_model(const MPart *p, int n, const float *W, v3 pos, float sc, float dist, uint8_t need, bool hot) {
    float CW[9];
    mat_mul(camR, W, CW);
    v3 tc = to_cam(pos);
    float dm = det_mul();
    float small = dist > 90 * dm ? 1.6f * dist / (foc * sc) : 0;   // this size in the model's own meters is a pixel and a half
    for (int i = 0; i < n; i++) {
        const MPart *q = &p[i];
        if (small > 0 && q->m->nv < 60 && (q->s[0] != 1 || q->s[1] != 1 || q->s[2] != 1) && fmaxf(q->s[0], fmaxf(q->s[1], q->s[2])) < small * (q->f & PF_DETAIL ? 2 : 1)) continue;
        if (need && !(q->f & need)) continue;
        float M[9], RS[9];
        for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) RS[r * 3 + c] = q->R[r * 3 + c] * q->s[c] * sc;
        mat_mul(CW, RS, M);
        v3 o = V3(q->o[0] * sc, q->o[1] * sc, q->o[2] * sc);
        v3 t = vadd(tc, V3(CW[0] * o.x + CW[1] * o.y + CW[2] * o.z, CW[3] * o.x + CW[4] * o.y + CW[5] * o.z, CW[6] * o.x + CW[7] * o.y + CW[8] * o.z));
        if (q->f & PF_SPIN) { float a = game_t * 2.5f; float ca = cosf(a), sa = sinf(a); v3 lo = V3(q->o[0] * ca - q->o[2] * sa, q->o[1], q->o[0] * sa + q->o[2] * ca); lo = vmul(lo, sc); t = vadd(tc, V3(CW[0] * lo.x + CW[1] * lo.y + CW[2] * lo.z, CW[3] * lo.x + CW[4] * lo.y + CW[5] * lo.z, CW[6] * lo.x + CW[7] * lo.y + CW[8] * lo.z)); }
        bool own = q->f & (PF_WIN | PF_GLOW);
        tx_part = i; tx_role = q->role;
        draw_mesh(q->m, M, t, own ? part_col(q) : vary(part_col(q)), own ? part_col2(q) : vary(part_col2(q)), q->f, (q->f & PF_DECAL) ? 3 : 0, hot);
    }
}
static bool sphere_visible(v3 c, float r, float *z) {
    v3 k = to_cam(c);
    *z = k.z;
    if (k.z < -r || k.z > fog1 + r) return false;
    float lim = (k.z + r) * (midx / foc) + r * 1.2f;
    if (fabsf(k.x) > lim) return false;
    float limy = (k.z + r) * (midy / foc) + r * 1.2f;
    return fabsf(k.y) <= limy + r;
}
// The photos on billboards, bus stops and walls: each object shows its own, picked from its number.
// The road crossed just past a big green sign: the sign faces the drivers coming to it, the crossing is behind it.
static const char *gantry_name(const Obj *o) {
    float fx = sinf(o->yaw), fz = cosf(o->yaw), rx = cosf(o->yaw), rz = -sinf(o->yaw);
    float hw = (o->var >= 2 ? 8.2f : 4.4f) + 1.4f, cx = o->x - rx * hw - fx * 90, cz = o->z - rz * hw - fz * 90;
    if (o->var & 1) {   // on an east to west road: the crossing road runs north to south
        int k0 = (int)floorf(cx / NS_SP + 0.5f), bk = k0; float bd = 1e9f;
        for (int k = k0 - 1; k <= k0 + 1; k++) { float d = fabsf(ns_x(k, cz) - cx); if (d < bd) { bd = d; bk = k; } }
        return road_name(0, bk);
    }
    int j0 = (int)floorf(cz / EW_SP + 0.5f), bj = j0; float bd = 1e9f;
    for (int j = j0 - 1; j <= j0 + 1; j++) { float d = fabsf(ew_z(j, cx) - cz); if (d < bd) { bd = d; bj = j; } }
    return road_name(1, bj);
}
static void draw_photos(const Obj *o, const Model *md, const float *W, v3 p) {
    for (int k = 0; k < md->nph; k++) {
        const float *q = md->ph[k];
        float a = q[5], sc = o->sc;
        v3 nl = V3(sinf(a), 0, cosf(a)), rl = V3(-cosf(a), 0, sinf(a));
        v3 nw = V3(W[0] * nl.x + W[1] * nl.y + W[2] * nl.z, W[3] * nl.x + W[4] * nl.y + W[5] * nl.z, W[6] * nl.x + W[7] * nl.y + W[8] * nl.z);
        v3 cw = vadd(p, V3((W[0] * q[0] + W[1] * q[1] + W[2] * q[2]) * sc, (W[3] * q[0] + W[4] * q[1] + W[5] * q[2]) * sc, (W[6] * q[0] + W[7] * q[1] + W[8] * q[2]) * sc));
        if (vdot(nw, vsub(cam_p, cw)) <= 0) continue;   // only the face toward the camera
        v3 cc[4];
        for (int i = 0; i < 4; i++) {   // top left, top right, bottom right, bottom left, as seen from the front
            float u = (i == 1 || i == 2) ? 1 : -1, v = i < 2 ? 1 : -1;
            v3 l = V3(q[0] + rl.x * q[3] * u, q[1] + q[4] * v, q[2] + rl.z * q[3] * u);
            cc[i] = to_cam(vadd(p, V3((W[0] * l.x + W[1] * l.y + W[2] * l.z) * sc, (W[3] * l.x + W[4] * l.y + W[5] * l.z) * sc, (W[6] * l.x + W[7] * l.y + W[8] * l.z) * sc)));
            if (cc[i].z < NEAR_Z) goto next;
        }
        {
            int idx = (int)(((o->id * 2654435761u) >> 8) + (uint32_t)k * 29u) % PH_N, slot = -1;
            bool neon = false;
#ifdef SDLGL
            if (o->type == P_STORE) { rgb_t zc = ZONE_COL[zone_at(o->x, o->z) % ZN_N]; slot = sign_slot(store_name(o->x, o->z), rgb565(18, 18, 24), rgb565(CR(zc), CG(zc), CB(zc)), rgb565(18, 18, 24), q[3] / q[4]); neon = true; }
            else if (o->type == P_GANTRY) slot = sign_slot(gantry_name(o), rgb565(0, 104, 62), 0xFFFF, 0xFFFF, q[3] / q[4]);
#endif
            float zc = (cc[0].z + cc[2].z) * 0.5f, fg = fog_of(zc);
            float lit = 0.62f + 0.38f * fmaxf(0, vdot(nw, sunW));
            uint16_t t = shade_col(C3(255, 255, 255), lit, 0);
            int r = ((t >> 11) & 31) * 255 / 31, g = ((t >> 5) & 63) * 255 / 63, b = (t & 31) * 255 / 31;
            if (lamp_f > 0.3f) { int m = (int)(lamp_f * 235); if (r < m) r = m; if (g < m) g = m; if (b < m) b = m; }   // lit up at night
            float sx[4], sy[4], sw[4];
            for (int i = 0; i < 4; i++) { float iz = 1.0f / cc[i].z; sx[i] = midx + cc[i].x * iz * foc; sy[i] = midy - cc[i].y * iz * foc; sw[i] = iz; }
#ifdef SDLGL
            if (neon) { r = g = b = 255; }   // the store's name glows, day and night
            if (getenv("GR_SGDBG")) SDL_Log("sign draw type %d slot %d", o->type, slot);
            if (slot >= 0) gl_sign(sx, sy, sw, slot, r, g, b, fg, 2);
            else gl_photo(sx, sy, sw, idx, r, g, b, fg, 2);
#else
            uint16_t col = shade_col(C3(PHOTO_AVG[idx][0], PHOTO_AVG[idx][1], PHOTO_AVG[idx][2]), lit, fg);
            put_tri(cc[0], cc[1], cc[2], col, 0, 0, 2); put_tri(cc[0], cc[2], cc[3], col, 0, 0, 2);
#endif
        }
    next:;
    }
}
// The look to draw: the free model up close at Detail Medium and up, the built one far off and at Low.
static float gait_of(const Obj *o, float *phase);
static const Model *anim_pose(const Obj *o, const Model *dm, int type, int v, float z) {
    if (!lib_hi_an[type]) return dm;
    static int t_run = -1; static float t_ph = -1;
    if (t_run < 0) { t_run = getenv("GR_RUN") != NULL; if (getenv("GR_PHASE")) t_ph = (float)atof(getenv("GR_PHASE")); }   // test: every animal runs, or is held at this point of its stride
    float ph = (float)(o->id & 1023) * 0.37f, phase = 0;
    an_x.look = an_x.alert = an_x.tilt = an_x.dip = 0; an_x.walk = false; an_x.kid = o->sc < (type == P_CAT ? 1.0f : 0.72f) ? 1 : 0;
    float run = gait_of(o, &phase);
    if (t_run) { run = 1; phase = t_ph >= 0 ? t_ph + (o->id % 97) / 16.0f : game_t * 2 + ph; an_x.walk = getenv("GR_WALK") != NULL; }
    if (z > (run > 0 ? an_x.walk ? 70 : 150 : 45) * fmaxf(1, o->sc * 0.6f)) return dm;
    return rig_pose(dm, &lib_hi_an[type][v], run, phase, ph, game_t);
}
static const float HI_DIST[5] = {0, 90, 200, 400, 700};   // the free models up to this far, by Detail
static inline const Model *model_near(const Obj *o, float dist) {
    static float hd = -1; if (hd < 0) hd = getenv("GR_HIDIST") ? (float)atof(getenv("GR_HIDIST")) : 0;   // test: a set distance
    float lim = hd > 0 ? hd : HI_DIST[gx[GX_DETAIL]];
    if (gx[GX_DETAIL] == 0 || !lib_hi_nv[o->type] || dist > lim * (o->sc > 2 ? o->sc * 0.6f : 1)) { if (gx[GX_DETAIL] > 0 && lib_hi_nv[o->type]) { const Model *h = &lib_hi[o->type][o->var % lib_hi_nv[o->type]]; if (h->fp) return h; } return &lib[o->type][o->var]; }   // one with a light version of its own keeps its look at any distance
    return &lib_hi[o->type][o->var % lib_hi_nv[o->type]];
}
static float lod_mul = 1;
static bool face_log; static int face_by[P_COUNT];   // test GR_FACELOG: faces drawn by kind of thing
static inline bool far_look(const Model *m, float sc, float z) { return m->fp && z > (45 + 4.5f * m->rad * sc) * det_mul(); }   // the light version, from where its lost detail is not seen
static void draw_objects(void) {
    lod_mul = fmaxf(1, dist_mul());
    int ccx = (int)floorf(cam_p.x / CHUNK), ccz = (int)floorf(cam_p.z / CHUNK);
    for (int ring = 0; ring <= CH_RAD; ring++) for (int dz = -ring; dz <= ring; dz++) for (int dx = -ring; dx <= ring; dx++) {   // near rings first, so a full list loses the far things
        if (abs(dx) != ring && abs(dz) != ring) continue;
        Chunk *c = chunk_get(ccx + dx, ccz + dz);
        if (!c) continue;
        for (int i = 0; i < c->n; i++) {
            Obj *o = &c->o[i];
            if (!o->alive) continue;
#ifdef SDLGL
            if (o->type == P_PRIZE && prize_light()) {   // Prize Glow: a pale glow around it, and with the beam a column of light above it seen from far off
                v3 pp = V3(o->x, o->y, o->z);
                float f = 0.75f + 0.25f * sinf(game_t * 2.7f + (o->id & 15));
                v3 gc = to_cam(vadd(pp, V3(0, 0.9f, 0)));
                if (gc.z > NEAR_Z + 0.5f && gc.z < 600) { float iz = 1 / gc.z; gl_glow(midx + gc.x * iz * foc, midy - gc.y * iz * foc, fminf(60, fmaxf(7, 3.2f * iz * foc)), iz, (int)(255 * f), (int)(236 * f), (int)(150 * f), 0.35f); }
                if (prize_light() == 2) for (int k = 1; k <= 26; k++) {
                    v3 bc = to_cam(vadd(pp, V3(0, 1.2f + k * 2.2f, 0)));
                    if (bc.z < NEAR_Z + 0.5f || bc.z > 1600) continue;
                    float iz = 1 / bc.z, br = fminf(18, fmaxf(0.9f, 0.8f * iz * foc));
                    float pf = f * (0.7f + 0.3f * lamp_f) * (1 - k * 0.03f) * fminf(1, 1.6f * iz * foc / br);   // far off the lights crowd together, so each is dimmer and the beam stays a thin line
                    gl_glow(midx + bc.x * iz * foc, midy - bc.y * iz * foc, br, iz, (int)(170 * pf), (int)(225 * pf), (int)(255 * pf), 0.3f);
                }
            }
#endif
            const Model *md = &lib[o->type][o->var];
            float W[9];
            v3 p;
            obj_world(o, W, &p);
            float r = md->rad * o->sc + md->hgt * o->sc * 0.5f, z;
            v3 mid = vadd(p, V3(0, md->hgt * o->sc * 0.5f, 0));
            if (!sphere_visible(mid, r, &z)) continue;
            if (z > PT[o->type].lod * lod_mul * (o->sc > 2 ? o->sc * 0.6f : 1)) continue;   // a giant animal is seen from far off
            if (o->flash > 0) o->flash -= 0.03f;
            if (o->type == P_LAMP && z < 170 && n_lamps < MAX_LAMPS) { v3 lp = vadd(p, mat_v(W, V3(0, 0, 1.6f * o->sc))); lp.y += 0.3f; lamp_hue[n_lamps] = (uint8_t)(o->id & 1); lamp_at[n_lamps++] = lp; }
            if (lamp_f > 0.5f) {
                static const rgb_t WN[4] = {C3(255, 80, 210), C3(70, 230, 255), C3(170, 90, 255), C3(255, 214, 130)};
                win_col = neon_f > 0.5f ? WN[(o->id >> 1) & 3] : ((o->id & 3) ? C3(255, 214, 130) : C3(210, 226, 255));
            }
            paint_id = o->id;
            bool pl = is_plant(o->type), bl = o->type == P_BLDG || o->type == P_HOUSE || o->type == P_BARN || o->type == P_ROCK || o->type == P_BOULDER;
            if (pl || bl) {   // its own height, width and color shift, from its number
                uint32_t hh = o->id * 2654435761u;
                float sx, sy;
                obj_stretch(o, &sx, &sy);
                for (int r = 0; r < 3; r++) { W[r * 3] *= sx; W[r * 3 + 1] *= sy; W[r * 3 + 2] *= sx; }
                vary_k = 0.88f + ((hh >> 16) & 255) / 255.0f * 0.24f;
                vary_w = pl ? (((hh >> 24) & 255) / 255.0f - 0.5f) * 0.22f : 0;
            }
            tx_id = o->id;
            tx_cls = pl ? TC_PLANT : (o->type == P_BLDG || o->type == P_GARAGE) ? TC_BLDG : (o->type == P_HOUSE || o->type == P_BARN) ? TC_HOUSE : (o->type == P_ROCK || o->type == P_BOULDER) ? TC_ROCK : TC_THING;
            tx_skip = is_animal(o->type) || o->type == P_PRIZE;
            int tc0 = tri_count;
            if (o->type == P_TLIGHT) {   // the lamp for the light's state is lit, the others dark
                static MPart tl[16];
                int n = md->n < 16 ? md->n : 16;
                memcpy(tl, md->p, sizeof tl[0] * (size_t)n);
                int st = tl_state((int)floorf(o->x / NS_SP + 0.5f), (int)floorf(o->z / EW_SP + 0.5f), o->var & 1);
                rgb_t on = st == 0 ? TL_G : st == 1 ? TL_Y : TL_R;
                for (int q = 0; q < n; q++) if ((tl[q].col == TL_R || tl[q].col == TL_Y || tl[q].col == TL_G) && tl[q].col != on) { tl[q].col = TL_OFF; tl[q].f &= (uint8_t)~PF_GLOW; }
                draw_model(tl, n, W, p, o->sc, z, 0, o->flash > 0);
            } else
            { const Model *dm = model_near(o, z); if (dm != md && is_animal(o->type)) dm = anim_pose(o, dm, o->type, o->var % lib_hi_nv[o->type], z); bool lf = far_look(dm, o->sc, z); draw_model(lf ? dm->fp : dm->p, lf ? dm->fn : dm->n, W, p, o->sc, z, 0, o->flash > 0); }
            tx_skip = false;
            if (face_log) face_by[o->type] += tri_count - tc0;
            if (md->nph && z < 260 && model_near(o, z)->p == md->p) draw_photos(o, md, W, p);
            paint_id = 0; vary_k = 1; vary_w = 0; tx_cls = TC_THING;
        }
    }
}
static void draw_vehicles(void) {
    for (int i = 0; i < MAXVEH; i++) {
        Veh *v = &veh[i];
        if (!v->on) continue;
        float z;
        if (sphere_visible(vadd(v->p, V3(0, v->d.hh * 0.5f, 0)), v->d.hl + 1 + (v->trailer ? v->td.hl * 2 : 0), &z)) {
            float W[9];
            veh_W(v, W);
            tx_id = veh_tex(v->uid); tx_cls = TC_VEH;   // the same textures it shows for sale in a store
            {
                const CarFree *cf = v->look && car_free_n[v->kind] ? &car_free[v->kind][(v->look - 1) % car_free_n[v->kind]] : NULL;
                static MPart fc[24];
                if (cf && cf->fp && cf->fn <= 16 && z > 70 * det_mul() && v->np >= cf->n) {   // the light version in this car's paint, then its light bar
                    int n = 0;
                    rgb_t bc = 0; bool own = false;
                    for (int q = 0; q < cf->n; q++) if (cf->p[q].role == 1) { bc = v->parts[q].col; own = bc != cf->p[q].col; break; }
                    for (int q = 0; q < cf->fn; q++) { fc[n] = cf->fp[q]; if (own && fc[n].role == 1) fc[n].col = fc[n].col2 = bc; n++; }
                    for (int q = cf->n; q < v->np && n < 24; q++) fc[n++] = v->parts[q];
                    draw_model(fc, n, W, vadd(v->p, V3(0, v->bz, 0)), 1, z, 0, false);
                } else draw_model(v->parts, v->np, W, vadd(v->p, V3(0, v->bz, 0)), 1, z, 0, false);
            }
            if (v->trailer) {   // tipped so its wheels meet the ground under the axle, on hills and dips too
                v3 hp = veh_hitch(v);
                float gy = floor_at(v->tax.x, v->tax.z, hp.y + 2), k = (hp.y - gy) / fmaxf(v->taxle, 0.5f);
                float TW[9]; rot_ypr(v->tyaw, asinf(fmaxf(-0.6f, fminf(0.6f, k))), 0, TW); draw_model(v->tparts, v->ntp, TW, hp, 1, z, 0, false);
            }
            tx_cls = TC_THING;
        }
    }
}
static void draw_debris(void) {
    for (int i = 0; i < MAXDEB; i++) {
        Debris *d = &deb[i];
        if (!d->on) continue;
        float r = fmaxf(d->s[0], fmaxf(d->s[1], d->s[2])), z;
        if (!sphere_visible(d->p, r, &z) || z > 300) continue;
        float RS[9], M[9];
        for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) RS[a * 3 + b] = d->R[a * 3 + b] * d->s[b];
        mat_mul(camR, RS, M);
        tx_id = 0x9000u + (uint32_t)i; tx_part = 0;
        draw_mesh(d->m, M, to_cam(d->p), d->col, d->col2, d->f, 0, false);
    }
}
static void draw_particles(void) {
    for (int i = 0; i < MAXPRT; i++) {
        Prt *q = &prt[i];
        if (!q->on) continue;
        v3 c = to_cam(q->p);
        if (c.z < 0.5f || c.z > 320) continue;
        float t = q->life / q->max;
        rgb_t col;
        switch (q->type) {
        case PK_FIRE: col = t < 0.12f ? C3(255, 246, 190) : t < 0.4f ? C3(255, 196, 50) : t < 0.7f ? C3(244, 110, 30) : C3(150, 60, 36); break;
        case PK_SMOKE: col = cmix(C3(50, 48, 46), C3(120, 118, 116), t); break;
        case PK_TRAIL: col = cmix(C3(230, 220, 200), C3(170, 170, 170), t); break;
        case PK_SPARK: col = t < 0.5f ? C3(255, 240, 150) : C3(255, 150, 40); break;
        case PK_DUST: col = cmix(C3(170, 150, 120), C3(196, 186, 170), t); break;
        case PK_SPLASH: col = C3(220, 236, 250); break;
        default: col = (i + (int)(game_t * 12)) & 1 ? C3(255, 230, 90) : C3(255, 255, 220); break;
        }
#ifdef SDLGL
        float iz0 = 1.0f / c.z, psx = midx + c.x * iz0 * foc, psy = midy - c.y * iz0 * foc, ppr = q->size * iz0 * foc, fo = 1 - fog_of(c.z);
        if (q->type == PK_HAZE) {   // the saucer beam: pale glowing mist
            float f = fo * (1 - t) * (t < 0.2f ? t / 0.2f : 1) * 0.11f * fminf(1, c.z / 6);
            if (c.z > NEAR_Z + 0.3f) gl_glow(psx, psy, fminf(80, ppr), iz0, (int)(190 * f), (int)(235 * f), (int)(255 * f), 0.25f);
            continue;
        }
        if (gx[GX_REAL] && c.z > NEAR_Z + 0.3f && q->type != PK_MIST && q->type != PK_EMBER) {   // Realism: soft puffs and glows in place of squares
            float in = t < 0.12f ? t / 0.12f : 1;
            if (q->type == PK_SMOKE || q->type == PK_DUST || q->type == PK_TRAIL || q->type == PK_SPLASH) {
                float a = (q->type == PK_SMOKE ? 0.5f : q->type == PK_SPLASH ? 0.45f : 0.32f) * (1 - t) * in * fo;
                gl_soft(psx, psy, fminf(160, ppr * 1.5f), iz0, (int)(CR(col) * lt_r * 1.15f), (int)(CG(col) * lt_g * 1.15f), (int)(CB(col) * lt_b * 1.15f), a);
            } else {   // fire, sparks and glints give their own light
                float f = fo * (q->type == PK_FIRE ? 0.85f * (1 - t * 0.6f) : 1), rr = q->type == PK_FIRE ? fminf(120, ppr * 1.6f) : fmaxf(2.5f, fminf(14, ppr * 3));
                gl_glow(psx, psy, rr, iz0, (int)(CR(col) * f), (int)(CG(col) * f), (int)(CB(col) * f), q->type == PK_FIRE ? 0.3f : 0.45f);
            }
            continue;
        }
        if (q->type == PK_MIST || q->type == PK_EMBER) {   // soft glowing discs, light added to what is behind
            float f = (1 - fog_of(c.z)) * (1 - t) * (t < 0.15f ? t / 0.15f : 1);
            int r, g, b;
            if (q->type == PK_EMBER) { r = 255; g = (int)(150 + 90 * (1 - t)); b = (int)(60 + 120 * (1 - t) * (1 - t)); f *= 0.22f * fminf(1, c.z / 12); }
            else {   // white haze by day, at night a cool glow that turns cyan and violet with Neon
                rgb_t m = cmix(C3(200, 205, 215), cmix(C3(130, 170, 255), (i & 1) ? C3(60, 230, 255) : C3(200, 90, 255), neon_f), lamp_f);
                r = CR(m); g = CG(m); b = CB(m); f *= (0.03f + 0.06f * lamp_f) * fminf(1, c.z / 8);
            }
            float iz = 1.0f / c.z;
            if (c.z > NEAR_Z + 0.3f) gl_glow(midx + c.x * iz * foc, midy - c.y * iz * foc, fminf(90, q->size * iz * foc), iz, (int)(r * f), (int)(g * f), (int)(b * f), 0.35f);
            continue;
        }
#endif
        bool thin = q->type == PK_SMOKE || q->type == PK_DUST || q->type == PK_TRAIL;
        bool own = q->type == PK_FIRE || q->type == PK_SPARK || q->type == PK_GLINT;   // fire gives its own light
        put_square(c, q->size, own ? shade_glow(col, fog_of(c.z) * 0.8f) : shade_col(col, 1.25f, fog_of(c.z) * 0.8f), thin);
    }
    for (int i = 0; i < MAXRKT; i++) if (rkt[i].on) {
        v3 c = to_cam(rkt[i].p);
        put_square(c, 0.6f, rgb565(255, 255, 230), false);
#ifdef SDLGL
        if (c.z > NEAR_Z + 0.3f) {   // a blinding core, a wide halo and a long flickering flare across it
            float iz = 1.0f / c.z, sx = midx + c.x * iz * foc, sy = midy - c.y * iz * foc;
            float fl = 0.8f + 0.2f * sinf(game_t * 53 + i * 7) + 0.15f * sinf(game_t * 31 + i);
            float big = fmaxf(14, 7 * iz * foc), core = fmaxf(5, 1.6f * iz * foc), nf = fminf(1, c.z / 10);   // right after launch it is near the eye, so it grows in
            fl *= 0.35f + 0.65f * nf;
            gl_glow(sx, sy, fminf(70, big), iz, (int)(230 * fl), (int)(120 * fl), (int)(40 * fl), 0.2f);
            gl_glow(sx, sy, fminf(50, core * 2.2f), iz, (int)(255 * fl), (int)(220 * fl), (int)(150 * fl), 0.5f);
            gl_glow(sx, sy, fminf(20, core), iz, 255, 255, 255, 0.8f);
            gl_flare(sx, sy, fminf(RW * 0.6f, fmaxf(60, 26 * iz * foc)) * fl, 1.4f, iz, (int)(255 * fl), (int)(170 * fl), (int)(90 * fl));
            gl_flare(sx, sy, fminf(RW * 0.25f, fmaxf(24, 9 * iz * foc)) * fl, 3.0f, iz, 255, 235, 200);
        }
#endif
    }
}
static void draw_preview(void);
static Model chest_model;
static MPart star_parts[6];
static int star_n;
static void draw_chest(void) {
    if (!chest.on) return;
    float z;
#ifdef SDLGL
    {   // a soft gold glow around the treasure, a faint pillar of light above it and a twinkling star high in the sky, seen from far off
        float f = 0.75f + 0.25f * sinf(game_t * 2.3f);
        for (int k = 0; k <= 20; k++) {
            v3 c = to_cam(vadd(chest.p, V3(0, 1.0f + k * 1.7f, 0)));
            if (c.z < NEAR_Z + 0.5f || c.z > 1400) continue;
            float iz = 1.0f / c.z, sx = midx + c.x * iz * foc, sy = midy - c.y * iz * foc;
            if (k == 0) { gl_glow(sx, sy, fminf(80, fmaxf(10, 4.5f * iz * foc)), iz, (int)(255 * f), (int)(200 * f), 60, 0.35f); continue; }
            if (k < 20) { float pf = f * (0.25f + 0.75f * lamp_f) * (1 - k * 0.035f) * 0.7f; gl_glow(sx, sy, fminf(16, fmaxf(2, 0.7f * iz * foc)), iz, (int)(150 * pf), (int)(110 * pf), (int)(30 * pf), 0.3f); continue; }   // the pillar, faint by day, brighter at night
            float tw = 0.7f + 0.3f * sinf(game_t * 7.1f) * sinf(game_t * 3.3f);
            gl_glow(sx, sy, fminf(60, fmaxf(10, 6 * iz * foc)), iz, (int)(255 * tw), (int)(220 * tw), (int)(90 * tw), 0.3f);
            gl_glow(sx, sy, fminf(20, fmaxf(3, 1.8f * iz * foc)), iz, 255, 255, 230, 0.8f);
            gl_flare(sx, sy, fminf(RW * 0.3f, fmaxf(16, 9 * iz * foc)) * tw, 1.6f, iz, (int)(255 * tw), (int)(230 * tw), (int)(140 * tw));
        }
    }
#endif
    {   // the gold star in the sky, solid so it shows by day, kept big enough to see from far
        v3 sp = vadd(chest.p, V3(0, 35 + 1.2f * sinf(game_t * 1.3f), 0));
        float d = vlen(vsub(sp, cam_p)), sz;
        if (d < 1400 && sphere_visible(sp, 4, &sz)) {
            float S[9];
            rot_ypr(game_t * 1.1f, 0.3f * sinf(game_t * 0.7f), 0, S);
            draw_model(star_parts, star_n, S, sp, fmaxf(1.0f, d * 0.006f), sz, 0, false);
        }
    }
    if (!sphere_visible(chest.p, 2, &z)) return;
    float W[9];
    rot_ypr(game_t * 0.8f, 0, 0, W);
    draw_model(chest_model.p, chest_model.n, W, V3(chest.p.x, chest.p.y + 0.3f + 0.25f * sinf(game_t * 3), chest.p.z), 1.4f, z, 0, false);
}

// ---------- one frame of the world, seen from where the camera is
static int last_items, last_tris, cnt_ground, cnt_road, cnt_obj, cnt_veh;
static void birds_draw(void);
static void render_world(int own_car) {   // own_car: 0 not drawn, 1 the parts seen from the seat, 2 all of it
    nitem = 0; ndrop = 0; tri_count = 0;
    ch_rad = (int)(fog1 * fmaxf(1, dist_mul()) / CHUNK) + 1;   // things are made and drawn out to the haze
    if (ch_rad < 6) ch_rad = 6;
    if (ch_rad > CHN / 2 - 1) ch_rad = CHN / 2 - 1;
#ifndef SDLGL
    memset(zb, 0, (size_t)RW * RH * 2);
#endif
    BMix bm;
    biome_mix(cam_p.x, cam_p.z, &bm);
    sky_palette(bm.dom);
    sunC = mat_v(camR, sunW);
    n_lamps = 0;
    float pitch = asinf(clampf(camR[7], -1, 1));
    draw_sky(pitch);
#ifdef SDLGL
    gl_bg_take();   // the sky goes behind the 3D view, the canvas is cleared for the text drawn over it
#endif
    // the nearest things go in the list first, so when it is full the far ones are what is left out
    tx_day = clampf(sunW.y * 4, 0, 1) * (1 - neon_f) * (1 - lamp_f * 0.8f);
    tx_id = pl_txid; tx_cls = TC_VEH;
    if (own_car && !pc.dead) draw_model(pcar, pcn, pc.W, pc.p, 1, own_car == 1 ? 0 : vlen(vsub(pc.p, cam_p)), own_car == 1 ? PF_FP : 0, false);
    tx_cls = TC_THING; tx_id = 3;
    birds_draw();
    draw_particles();
    draw_chest();
    draw_preview();
    int n0 = nitem;
    draw_debris();
    draw_vehicles();
    if (ufo.st != UF_OFF) {   // the saucer that woke up
        float z, W[9];
        const Model *md = &lib[P_SAUCER][ufo.var];
        if (sphere_visible(ufo.p, md->rad + 2, &z)) { rot_ypr(game_t * 0.7f, 0, 0, W); draw_model(md->p, md->n, W, ufo.p, 1, z, 0, false); }
    }
    int n1 = nitem;
    draw_objects();
    int n2 = nitem;
    draw_roads();
    int n3 = nitem;
    draw_ground();
    int n4 = nitem;
    draw_far_hills();
    draw_pools(own_car);
    cnt_veh = n1 - n0; cnt_obj = n2 - n1; cnt_road = n3 - n2; cnt_ground = n4 - n3;

    last_items = nitem; last_tris = tri_count;
}
