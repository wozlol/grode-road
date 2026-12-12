// Drawing. Every visible face becomes one entry in a list with its depth, the list is sorted, and the faces are filled
// from the farthest to the nearest. The fill is flat, one color per face, shaded by the sun and faded into the haze far away.
// Edges where two faces meet at an angle get a darker line when Outlines is on. Included by groderoad.c.

#define NEAR_Z 0.12f
static float fog0 = 140, fog1 = 470;   // the haze starts and is complete, nearer in rain and fog
// ---------- the Graphics page: how far and how detailed the view is
enum { GX_DIST, GX_DETAIL, GX_AUTO, GX_SMOOTH, GX_HUD, GX_METER, GX_NEON, GX_GLASS, GX_N };
static const char *const GX_NAME[GX_N] = {"Draw Distance", "Detail", "Auto Quality", "Smooth Edges", "HUD", "Frame Meter", "Neon Text", "Glass HUD"};
static const char *const GX_VAL[GX_N][4] = {{"Near", "Medium", "Far", "Max"}, {"Low", "Medium", "High", "Max"}, {"Off", "On"}, {"Off", "On"}, {"Off", "On"}, {"Off", "FPS", "MS", "FPS and MS"}, {"Off", "On"}, {"Off", "On"}};
static const int GX_COUNT[GX_N] = {4, 4, 2, 2, 2, 4, 2, 2};
#ifdef SDLGL
static int gx[GX_N] = {2, 2, 1, 1, 1, 3, 1, 1};
#else
static int gx[GX_N] = {1, 1, 0, 0, 1, 0, 0, 0};   // the cyberdeck: Medium, as it always was
#endif
static bool neon_text(void) { return gx[GX_NEON] != 0; }
static int gx_smooth_start;   // Smooth Edges as it was at start, it changes on the next start
static float auto_k = 1;      // Auto Quality pulls the distance in below 1 when frames run late
static const float DIST_M[4] = {0.7f, 1.0f, 1.6f, 2.4f}, DET_M[4] = {0.7f, 1.0f, 1.5f, 2.2f};
static inline float dist_mul(void) { return DIST_M[gx[GX_DIST]] * (gx[GX_AUTO] ? auto_k : 1); }
static inline float det_mul(void) { return DET_M[gx[GX_DETAIL]]; }
static void gx_save(void) { for (int i = 0; i < GX_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_g%d", i); settings_set(k, gx[i]); } }
static void gx_load(void) {
    for (int i = 0; i < GX_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_g%d", i); int v = settings_get(k, gx[i]); if (v >= 0 && v < GX_COUNT[i]) gx[i] = v; }
    gx_smooth_start = gx[GX_SMOOTH];
}
static uint16_t *fb;   // the frame being drawn, 240 by 160
static float foc, midx, midy;
static v3 cam_p;
static float camR[9];   // rows: right, up, forward
static v3 sunW, sunC;
static rgb_t fog_c, sky_top;
static int add_r, add_g, add_b;   // light added by a pool, in the picture's own color steps
static bool add_mode;
static float lt_r = 1, lt_g = 1, lt_b = 1, neon_f, lamp_f;   // the light on everything, 1 is full daylight
static v3 lamp_at[24];
static uint8_t lamp_hue[24];
static int n_lamps;
static void sky_palette(int dom);
static void draw_sky(float pitch);
static void draw_pools(int own_car);
static int nitem, ndrop;

static void cam_set(v3 p, float yaw, float pitch, float roll) {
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
static void put_tri(v3 a, v3 b, v3 c, uint16_t col, uint16_t ecol, uint8_t ef, int bias) {
    v3 P[4];
    int n = 0;
    if (a.z >= NEAR_Z && b.z >= NEAR_Z && c.z >= NEAR_Z) { P[0] = a; P[1] = b; P[2] = c; n = 3; }
    else {
        v3 in[3] = {a, b, c};
        for (int i = 0; i < 3; i++) {
            v3 p = in[i], q = in[(i + 1) % 3];
            bool pi = p.z >= NEAR_Z, qi = q.z >= NEAR_Z;
            if (pi) P[n++] = p;
            if (pi != qi) { float t = (NEAR_Z - p.z) / (q.z - p.z); P[n++] = V3(p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, NEAR_Z); }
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
    if (add_mode) { gl_poly_add(sx, sy, sw, n); return; }
    gl_poly(sx, sy, sw, n, col, bias);
    nitem++;
    if (ef) for (int e = 0; e < 3; e++) if (ef & (1 << e)) { int j = (e + 1) % 3; gl_line(sx[e], sy[e], sw[e], sx[j], sy[j], sw[j], ecol, bias + 6); }
    return;
#endif
    if (add_mode) { for (int t = 0; t < n - 2; t++) fill_tri_add(sx[0], sy[0], sw[0], sx[t + 1], sy[t + 1], sw[t + 1], sx[t + 2], sy[t + 2], sw[t + 2]); return; }
    for (int t = 0; t < n - 2; t++) fill_tri(sx[0], sy[0], sw[0], sx[t + 1], sy[t + 1], sw[t + 1], sx[t + 2], sy[t + 2], sw[t + 2], col, bias);
    nitem++;
    if (ef) for (int e = 0; e < 3; e++) if (ef & (1 << e)) { int j = (e + 1) % 3; draw_line_z(sx[e], sy[e], sw[e], sx[j], sy[j], sw[j], ecol, bias + 6); }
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
static void draw_far_hills(void) {   // a ring of soft peaks that turns with the view but never comes nearer
    const int N = 40;
    float R = 2200;
    rgb_t hc = cmix(fog_c, C3(90, 110, 130), 0.35f);
    uint16_t col = c565(hc), col2 = c565(cmix(fog_c, C3(110, 125, 140), 0.22f));
    for (int i = 0; i < N; i++) {
        float a0 = 2 * PI_F * i / N, a1 = 2 * PI_F * (i + 1) / N;
        float h0 = 60 + 140 * (0.5f + 0.5f * vnoise(i * 0.9f, wseed + 71)), h1 = 60 + 140 * (0.5f + 0.5f * vnoise((i + 1) % N * 0.9f, wseed + 71));
        v3 b0 = to_cam(vadd(cam_p, V3(sinf(a0) * R, -cam_p.y - 10, cosf(a0) * R))), b1 = to_cam(vadd(cam_p, V3(sinf(a1) * R, -cam_p.y - 10, cosf(a1) * R)));
        v3 t0 = to_cam(vadd(cam_p, V3(sinf(a0) * R, h0 - cam_p.y, cosf(a0) * R))), t1 = to_cam(vadd(cam_p, V3(sinf(a1) * R, h1 - cam_p.y, cosf(a1) * R)));
        if (b0.z < 1 && b1.z < 1) continue;
        put_tri(b0, t0, t1, (i & 1) ? col : col2, 0, 0, 0);
        put_tri(b0, t1, b1, (i & 1) ? col : col2, 0, 0, 0);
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
    put_tri(ca, cb, cc, shade_col(col, k, fog_of(zm)), 0, 0, lod ? -40 : 0);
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
static void road_strip(int axis, int idx) {
    rgb_t asphalt = cmix(C3(66, 68, 72), C3(44, 48, 58), fminf(1, wx.rain));   // darker when wet
    float s0 = axis == 0 ? cam_p.z : cam_p.x;
    v3 pp = V3(0, 0, 0), pl = pp, pr = pp;
    float ptx = 0, ptz = 0, ps = 0;
    bool have = false;
    float reach = fmaxf(440, fog1 + 60), dm = det_mul();
    float s = s0 - reach;
    while (s < s0 + reach) {
        float d = fabsf(s - s0);
        float step = d < 100 * dm ? 8 : d < 220 * dm ? 16 : d < 500 ? 32 : 64;
        v3 p;
        float tx, tz;
        road_point(axis, idx, s, &p, &tx, &tz);
        p.y += 0.04f;
        v3 l = V3(p.x - tz * ROAD_HW, p.y, p.z + tx * ROAD_HW), r = V3(p.x + tz * ROAD_HW, p.y, p.z - tx * ROAD_HW);
        if (have) {
            v3 mid = vmul(vadd(p, pp), 0.5f);
            v3 mc = to_cam(mid);
            float seg = step + 2;
            if (mc.z > -seg && mc.z < fog1 + seg && fabsf(mc.x) < (mc.z + seg) * (midx / foc) + seg + ROAD_HW) {
                v3 a = to_cam(pl), b = to_cam(l), c = to_cam(r), e = to_cam(pr);
                float zmin = fminf(fminf(a.z, b.z), fminf(c.z, e.z));
                float fg = fog_of(mc.z);
                v3 n = vnorm(vcross(vsub(l, pl), vsub(r, pl)));
                float k = 0.6f + 0.4f * fmaxf(0, vdot(n, sunW));
                uint16_t col = shade_col(asphalt, k, fg);
                int key = 8;
                (void)zmin;
                put_tri(a, b, c, col, 0, 0, key);
                put_tri(a, c, e, col, 0, 0, key);
                if (mc.z < 130 * dm) {   // the yellow middle dashes and the white edge lines, glowing cyan and pink with Neon at night
                    uint16_t yc = shade_col(C3(236, 200, 60), k, fg), wc = shade_col(C3(230, 230, 226), k, fg);
                    if (neon_f > 0.4f) { yc = shade_glow(cmix(C3(236, 200, 60), C3(255, 70, 200), neon_f), fg); wc = shade_glow(cmix(C3(230, 230, 226), C3(60, 230, 255), neon_f), fg); }
                    float lw = 0.13f;
                    int dash = (int)floorf(s / 8.0f);
                    if (dash & 1) {
                        v3 q0 = to_cam(V3(pp.x - ptz * lw, pp.y + 0.01f, pp.z + ptx * lw)), q1 = to_cam(V3(p.x - tz * lw, p.y + 0.01f, p.z + tx * lw));
                        v3 q2 = to_cam(V3(p.x + tz * lw, p.y + 0.01f, p.z - tx * lw)), q3 = to_cam(V3(pp.x + ptz * lw, pp.y + 0.01f, pp.z - ptx * lw));
                        put_tri(q0, q1, q2, yc, 0, 0, key + 10);
                        put_tri(q0, q2, q3, yc, 0, 0, key + 10);
                    }
                    for (int sd = -1; sd <= 1 && mc.z < (neon_f > 0.4f ? 130 : 70) * dm; sd += 2) {
                        float o0 = ROAD_HW - 0.35f, o1 = ROAD_HW - 0.2f;
                        v3 q0 = to_cam(V3(pp.x + sd * ptz * o0, pp.y + 0.01f, pp.z - sd * ptx * o0)), q1 = to_cam(V3(p.x + sd * tz * o0, p.y + 0.01f, p.z - sd * tx * o0));
                        v3 q2 = to_cam(V3(p.x + sd * tz * o1, p.y + 0.01f, p.z - sd * tx * o1)), q3 = to_cam(V3(pp.x + sd * ptz * o1, pp.y + 0.01f, pp.z - sd * ptx * o1));
                        put_tri(q0, q1, q2, wc, 0, 0, key + 10);
                        put_tri(q0, q2, q3, wc, 0, 0, key + 10);
                    }
                }
            }
        }
        pp = p; pl = l; pr = r; ptx = tx; ptz = tz; ps = s; have = true;
        s += step;
    }
    (void)ps;
}
static void draw_roads(void) {
    float near = fmaxf(520, fog1 + 80), wide = near + 300;
    int k0 = (int)floorf((cam_p.x - wide) / NS_SP + 0.5f), k1 = (int)floorf((cam_p.x + wide) / NS_SP + 0.5f);
    for (int k = k0; k <= k1; k++) if (fabsf(ns_x(k, cam_p.z) - cam_p.x) < near) road_strip(0, k);
    int j0 = (int)floorf((cam_p.z - wide) / EW_SP + 0.5f), j1 = (int)floorf((cam_p.z + wide) / EW_SP + 0.5f);
    for (int j = j0; j <= j1; j++) if (fabsf(ew_z(j, cam_p.x) - cam_p.z) < near) road_strip(1, j);
}

// ---------- models
static const rgb_t SLOT_C[8] = {0, C3(44, 60, 82), C3(28, 28, 30), C3(250, 245, 210), C3(220, 36, 30), 0, C3(196, 200, 206), 0};
static float TV[64 * 3];
static rgb_t win_col = C3(255, 214, 130);   // set per model at night
static inline rgb_t edge_neon(rgb_t c) { return ((c >> 3) ^ (c >> 13)) & 1 ? C3(60, 230, 255) : C3(255, 70, 200); }
// Draws one shape. M is the full turn and size into camera space, t is where its middle is in camera space.
static void draw_mesh(const Mesh *m, const float *M, v3 t, rgb_t col, rgb_t col2, uint8_t f, int bias, bool hot) {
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
        rgb_t cc = slot == 0 ? col : slot == 5 ? col2 : slot == 7 ? cscale(col, 0.6f) : SLOT_C[slot];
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
        put_tri(a, b, c, c16, e16, outlines ? (m->tf[i] & 7) : 0, bias);
        tri_count++;
    }
}
// A whole model: W is its turn in the world (any size folded in by sc), pos its place.
// Far away only the first nfar parts are drawn, and from 110 m on no small details.
// Each placed plant or building gets its own color shift from its number, so no two of the same shape match.
static float vary_k = 1, vary_w = 0;   // brightness, and a shift toward warm (plus) or cool (minus)
static rgb_t vary(rgb_t c) {
    if (vary_k == 1 && vary_w == 0) return c;
    int r = (int)(CR(c) * vary_k * (1 + vary_w)), g = (int)(CG(c) * vary_k), b = (int)(CB(c) * vary_k * (1 - vary_w));
    return C3(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
static void draw_model(const MPart *p, int n, const float *W, v3 pos, float sc, float dist, uint8_t need, bool hot, int nfar) {
    float CW[9];
    mat_mul(camR, W, CW);
    v3 tc = to_cam(pos);
    float dm = det_mul();
    bool far = dist > 110 * dm;
    if (dist > 90 * dm && nfar < n) n = nfar;
    for (int i = 0; i < n; i++) {
        const MPart *q = &p[i];
        if (far && (q->f & PF_DETAIL)) continue;
        if (need && !(q->f & need)) continue;
        float M[9], RS[9];
        for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) RS[r * 3 + c] = q->R[r * 3 + c] * q->s[c] * sc;
        mat_mul(CW, RS, M);
        v3 o = V3(q->o[0] * sc, q->o[1] * sc, q->o[2] * sc);
        v3 t = vadd(tc, V3(CW[0] * o.x + CW[1] * o.y + CW[2] * o.z, CW[3] * o.x + CW[4] * o.y + CW[5] * o.z, CW[6] * o.x + CW[7] * o.y + CW[8] * o.z));
        if (q->f & PF_SPIN) { float a = game_t * 2.5f; float ca = cosf(a), sa = sinf(a); v3 lo = V3(q->o[0] * ca - q->o[2] * sa, q->o[1], q->o[0] * sa + q->o[2] * ca); lo = vmul(lo, sc); t = vadd(tc, V3(CW[0] * lo.x + CW[1] * lo.y + CW[2] * lo.z, CW[3] * lo.x + CW[4] * lo.y + CW[5] * lo.z, CW[6] * lo.x + CW[7] * lo.y + CW[8] * lo.z)); }
        bool own = q->f & (PF_WIN | PF_GLOW);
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
static float lod_mul = 1;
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
            const Model *md = &lib[o->type][o->var];
            float W[9];
            v3 p;
            obj_world(o, W, &p);
            float r = md->rad * o->sc + md->hgt * o->sc * 0.5f, z;
            v3 mid = vadd(p, V3(0, md->hgt * o->sc * 0.5f, 0));
            if (!sphere_visible(mid, r, &z)) continue;
            if (z > PT[o->type].lod * lod_mul) continue;
            if (o->flash > 0) o->flash -= 0.03f;
            if (o->type == P_LAMP && z < 150 && n_lamps < 24) { v3 lp = vadd(p, mat_v(W, V3(0, 0, 1.6f * o->sc))); lp.y += 0.3f; lamp_hue[n_lamps] = (uint8_t)(o->id & 1); lamp_at[n_lamps++] = lp; }
            if (lamp_f > 0.5f) {
                static const rgb_t WN[4] = {C3(255, 80, 210), C3(70, 230, 255), C3(170, 90, 255), C3(255, 214, 130)};
                win_col = neon_f > 0.5f ? WN[(o->id >> 1) & 3] : ((o->id & 3) ? C3(255, 214, 130) : C3(210, 226, 255));
            }
            paint_id = o->id;
            bool pl = is_plant(o->type), bl = o->type == P_BLDG || o->type == P_HOUSE || o->type == P_BARN || o->type == P_ROCK || o->type == P_BOULDER;
            if (pl || bl) {   // its own height, width and color shift, from its number
                uint32_t hh = o->id * 2654435761u;
                float sy = pl ? 0.8f + (hh & 255) / 255.0f * 0.45f : o->type == P_BLDG ? 0.85f + (hh & 255) / 255.0f * 0.5f : 0.9f + (hh & 255) / 255.0f * 0.2f;
                float sx = 0.88f + ((hh >> 8) & 255) / 255.0f * 0.26f;
                for (int r = 0; r < 3; r++) { W[r * 3] *= sx; W[r * 3 + 1] *= sy; W[r * 3 + 2] *= sx; }
                vary_k = 0.88f + ((hh >> 16) & 255) / 255.0f * 0.24f;
                vary_w = pl ? (((hh >> 24) & 255) / 255.0f - 0.5f) * 0.22f : 0;
            }
            draw_model(md->p, md->n, W, p, o->sc, z, 0, o->flash > 0, md->rad * o->sc > 6 ? 3 : 1);
            paint_id = 0; vary_k = 1; vary_w = 0;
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
            draw_model(v->parts, v->np, W, v->p, 1, z, 0, false, 3);
            if (v->trailer) {   // tipped so its wheels meet the ground under the axle, on hills and dips too
                v3 hp = veh_hitch(v);
                float gy = floor_at(v->tax.x, v->tax.z, hp.y + 2), k = (hp.y - gy) / fmaxf(v->taxle, 0.5f);
                float TW[9]; rot_ypr(v->tyaw, asinf(fmaxf(-0.6f, fminf(0.6f, k))), 0, TW); draw_model(v->tparts, v->ntp, TW, hp, 1, z, 0, false, 3);
            }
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
        bool thin = q->type == PK_SMOKE || q->type == PK_DUST || q->type == PK_TRAIL;
        bool own = q->type == PK_FIRE || q->type == PK_SPARK || q->type == PK_GLINT;   // fire gives its own light
        put_square(c, q->size, own ? shade_glow(col, fog_of(c.z) * 0.8f) : shade_col(col, 1.25f, fog_of(c.z) * 0.8f), thin);
    }
    for (int i = 0; i < MAXRKT; i++) if (rkt[i].on) { v3 c = to_cam(rkt[i].p); put_square(c, 0.6f, rgb565(255, 255, 200), false); }
}
static Model chest_model;
static void draw_chest(void) {
    if (!chest.on) return;
    float z;
    if (!sphere_visible(chest.p, 2, &z)) return;
    float W[9];
    rot_ypr(game_t * 0.8f, 0, 0, W);
    draw_model(chest_model.p, chest_model.n, W, V3(chest.p.x, chest.p.y + 0.3f + 0.25f * sinf(game_t * 3), chest.p.z), 1.4f, z, 0, false, 3);
}

// ---------- one frame of the world, seen from where the camera is
static int last_items, last_tris, cnt_ground, cnt_road, cnt_obj, cnt_veh;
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
    if (own_car && !pc.dead) draw_model(pcar, pcn, pc.W, pc.p, 1, own_car == 1 ? 0 : vlen(vsub(pc.p, cam_p)), own_car == 1 ? PF_FP : 0, false, 99);
    draw_particles();
    draw_chest();
    int n0 = nitem;
    draw_debris();
    draw_vehicles();
    if (ufo.st != UF_OFF) {   // the saucer that woke up
        float z, W[9];
        const Model *md = &lib[P_SAUCER][ufo.var];
        if (sphere_visible(ufo.p, md->rad + 2, &z)) { rot_ypr(game_t * 0.7f, 0, 0, W); draw_model(md->p, md->n, W, ufo.p, 1, z, 0, false, 3); }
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
