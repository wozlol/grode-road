// Sky drawing. The sun goes round once per day length, the colors of the sky, the haze and the light on every face
// follow it, and the weather blends in over it. At night lamps light pools on the ground, windows glow, and with
// Night Look on Neon the sky turns magenta and purple with a striped sun on the horizon.
// Everything here is cheap: colors, a few hundred pixels of stars and clouds, and light added only where pools are.
// Included by groderoad.c after gr_ui.inc.

static rgb_t sky_mid;

// ---------- colors for this moment
typedef struct { rgb_t hz, mid, top, lt; } SkyKey;
static inline rgb_t c_gray(rgb_t c) { int l = (CR(c) * 3 + CG(c) * 6 + CB(c)) / 10; return C3(l * 86 / 100, l * 88 / 100, l * 95 / 100 > 255 ? 255 : l * 95 / 100); }
static SkyKey key_mix(SkyKey a, SkyKey b, float t) { SkyKey r = {cmix(a.hz, b.hz, t), cmix(a.mid, b.mid, t), cmix(a.top, b.top, t), cmix(a.lt, b.lt, t)}; return r; }
static void sky_palette(int dom) {
    // the biome sets the daytime blue, eased so a new land fades in
    static const rgb_t HZ[NB] = {C3(196, 214, 226), C3(178, 212, 238), C3(190, 232, 248), C3(200, 228, 240), C3(240, 222, 190), C3(176, 206, 196)};
    static const rgb_t TOP[NB] = {C3(70, 132, 204), C3(40, 112, 210), C3(24, 146, 232), C3(52, 140, 222), C3(80, 150, 222), C3(56, 124, 176)};
    static rgb_t h = 0, t = 0;
    if (!h) { h = HZ[dom]; t = TOP[dom]; }
    h = cmix(h, HZ[dom], 0.02f); t = cmix(t, TOP[dom], 0.02f);
    bool neon = sk[SK_NIGHT] != NL_NATURAL, morning = tod < 0.5f;
    float a = 2 * PI_F * (tod - 0.25f);
    sunDir = vnorm(V3(cosf(a) * 0.9f, sinf(a), 0.42f));
    sun_e = sunDir.y;
    float w = DUSK_W[sk[SK_DUSK]];
    SkyKey DAY = {h, cmix(h, t, 0.42f), t, C3(255, 255, 255)};
    SkyKey KGOLD = morning ? (SkyKey){C3(255, 192, 164), C3(232, 162, 182), C3(108, 140, 212), C3(255, 222, 192)}
                          : (SkyKey){C3(255, 156, 84), C3(238, 118, 124), C3(84, 92, 178), C3(255, 202, 150)};
    SkyKey TWI = morning ? (SkyKey){C3(192, 142, 182), C3(112, 100, 172), C3(40, 52, 112), C3(150, 140, 182)}
                         : (SkyKey){C3(238, 92, 126), C3(132, 56, 142), C3(36, 28, 96), C3(160, 120, 176)};
    SkyKey NIGHT = neon ? (SkyKey){C3(176, 36, 152), C3(72, 16, 104), C3(12, 4, 40), C3(118, 82, 160)}
                        : (SkyKey){C3(36, 46, 78), C3(20, 28, 58), C3(6, 10, 26), C3(96, 108, 146)};
    SkyKey k;
    float e = sun_e;
    if (e >= w) k = DAY;
    else if (e >= 0.2f * w) k = key_mix(KGOLD, DAY, (e - 0.2f * w) / (0.8f * w));
    else if (e >= -0.35f * w) k = key_mix(TWI, KGOLD, (e + 0.35f * w) / (0.55f * w));
    else if (e >= -w) k = key_mix(NIGHT, TWI, (e + w) / (0.65f * w));
    else k = NIGHT;
    night_f = clampf((0.1f * w - e) / (0.7f * w), 0, 1);
    neon_f = neon ? night_f : 0;
    lamp_f = clampf((0.35f * w - e) / (0.45f * w), 0, 1);
    // weather over it: gray skies, white fog, less light
    if (wx.gray > 0) { k.hz = cmix(k.hz, c_gray(k.hz), wx.gray); k.mid = cmix(k.mid, c_gray(k.mid), wx.gray); k.top = cmix(k.top, c_gray(k.top), wx.gray); }
    if (wx.fogwhite > 0) {
        float lum = (CR(k.lt) * 3 + CG(k.lt) * 6 + CB(k.lt)) / 2550.0f;
        rgb_t fw = cscale(C3(214, 218, 224), lum);
        k.hz = cmix(k.hz, fw, wx.fogwhite); k.mid = cmix(k.mid, fw, wx.fogwhite * 0.8f); k.top = cmix(k.top, fw, wx.fogwhite * 0.6f);
        lamp_f = fmaxf(lamp_f, wx.fogwhite * 0.5f);
    }
    if (wx.light < 0.7f) lamp_f = fmaxf(lamp_f, (0.7f - wx.light) * 3);
    if (bolt_f > 0) { rgb_t bw = C3(226, 226, 255); float f = bolt_f * 0.7f; k.hz = cmix(k.hz, bw, f); k.mid = cmix(k.mid, bw, f); k.top = cmix(k.top, bw, f); }
    fog_c = k.hz; sky_mid = k.mid; sky_top = k.top;
    float L = wx.light + bolt_f * 0.8f;
    lt_r = CR(k.lt) / 255.0f * L; lt_g = CG(k.lt) / 255.0f * L; lt_b = CB(k.lt) / 255.0f * L;
    fog1 = wx.fog1 * dist_mul(); fog0 = fog1 * 0.3f;
    // shading comes from the sun by day and the moon by night, crossing over while the light is dim
    v3 moon = V3(-sunDir.x, -sunDir.y, sunDir.z);
    float s = clampf((e + 0.08f) / 0.16f, 0, 1);
    sunW = vnorm(vadd(vmul(moon, 1 - s), vmul(sunDir, s)));
}

// ---------- drawing behind the world: gradient, stars, sun or moon, clouds
static void fill_disc_add(float cx, float cy, float r, int ar, int ag, int ab) {   // light added, for glare bubbles
    int y0 = (int)(cy - r), y1 = (int)(cy + r);
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < RH; y++) {
        float dy = y + 0.5f - cy, hw = r * r - dy * dy;
        if (hw <= 0) continue;
        hw = sqrtf(hw);
        int xs = (int)(cx - hw), xe = (int)(cx + hw);
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        uint16_t *row = fb + y * RW;
        for (int x = xs; x <= xe; x++) {
            uint16_t p = row[x];
            int pr = (p >> 11) + ar, pg = ((p >> 5) & 63) + ag, pb = (p & 31) + ab;
            row[x] = (uint16_t)((pr > 31 ? 31 : pr) << 11 | (pg > 63 ? 63 : pg) << 5 | (pb > 31 ? 31 : pb));
        }
    }
}
static void fill_ellipse2(float cx, float cy, float rx, float ry, uint16_t top, uint16_t bot) {   // the upper part light, the lower part shaded
    int y0 = (int)(cy - ry), y1 = (int)(cy + ry);
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < RH; y++) {
        float dy = (y + 0.5f - cy) / ry, hw = 1 - dy * dy;
        if (hw <= 0) continue;
        hw = rx * sqrtf(hw);
        int xs = (int)(cx - hw), xe = (int)(cx + hw);
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        uint16_t c = dy < 0.25f ? top : bot, *row = fb + y * RW;
        for (int x = xs; x <= xe; x++) row[x] = c;
    }
}
static bool sky_dir_px(v3 d, float *sx, float *sy) {   // a direction in the sky onto the screen
    v3 c = mat_v(camR, d);
    if (c.z < 0.05f) return false;
    *sx = midx + c.x / c.z * foc; *sy = midy - c.y / c.z * foc;
    return true;
}
static inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static inline float hashf(uint32_t x) { return (hash32(x) & 0xFFFF) / 65536.0f; }

// ---------- clouds of different kinds, all flat shapes on the sky, a few hundred to a few thousand pixels each
enum { CK_CUMULUS, CK_CIRRUS, CK_ALTO, CK_STRATUS, CK_NIMBUS, CK_LENS, CK_N };
typedef struct { uint8_t kind, n; } CloudMix;
static const CloudMix CMIX[WX_N][3] = {
    {{CK_CIRRUS, 5}, {CK_CUMULUS, 3}, {CK_ALTO, 1}},     // clear: high wisps and a few fair weather puffs
    {{CK_CUMULUS, 10}, {CK_ALTO, 2}, {CK_CIRRUS, 2}},    // clouds
    {{CK_STRATUS, 5}, {CK_CUMULUS, 6}, {CK_ALTO, 0}},    // rain: a low gray layer
    {{CK_NIMBUS, 3}, {CK_STRATUS, 4}, {CK_CUMULUS, 3}},  // storm: towers with flat tops
    {{CK_CUMULUS, 0}, {CK_CUMULUS, 0}, {CK_CUMULUS, 0}}, // fog: no sky to see
    {{CK_STRATUS, 5}, {CK_ALTO, 3}, {CK_CUMULUS, 2}},    // snow
};
static uint16_t cl_top, cl_bot, cl_dark, cl_wisp;
static void cloud_colors(void) {
    rgb_t day_top = cmix(C3(252, 252, 255), c_gray(C3(240, 240, 244)), wx.gray), day_bot = cmix(C3(208, 222, 240), C3(150, 154, 164), wx.gray);
    day_top = C3((int)fminf(255, CR(day_top) * lt_r), (int)fminf(255, CG(day_top) * lt_g), (int)fminf(255, CB(day_top) * lt_b));
    day_bot = C3((int)fminf(255, CR(day_bot) * lt_r), (int)fminf(255, CG(day_bot) * lt_g), (int)fminf(255, CB(day_bot) * lt_b));
    rgb_t nt = cmix(sky_top, fog_c, 0.4f), nb = cmix(sky_top, fog_c, 0.75f);
    rgb_t top = cmix(day_top, nt, night_f), bot = cmix(day_bot, nb, night_f);
    cl_top = c565(top); cl_bot = c565(bot);
    cl_dark = c565(cmix(bot, C3(40, 42, 50), 0.45f));
    cl_wisp = c565(cmix(sky_top, cmix(top, fog_c, 0.45f), 0.6f));   // high wisps catch the sunset colors
}
static void draw_cloud(int kind, uint32_t id) {
    float h1 = hashf(id * 7 + 11), h2 = hashf(id * 7 + 12), h3 = hashf(id * 7 + 13), h4 = hashf(id * 7 + 14);
    float drift = kind == CK_CIRRUS ? 0.012f : 0.004f;
    float az = h1 * 2 * PI_F + game_t * drift, el, sz;
    switch (kind) {
    case CK_CIRRUS: el = 0.28f + h2 * 0.4f; sz = 0.1f + h3 * 0.1f; break;
    case CK_ALTO: el = 0.2f + h2 * 0.25f; sz = 0.1f + h3 * 0.06f; break;
    case CK_STRATUS: el = 0.03f + h2 * 0.07f; sz = 0.25f + h3 * 0.2f; break;
    case CK_NIMBUS: el = 0.04f + h2 * 0.05f; sz = 0.13f + h3 * 0.06f; break;
    case CK_LENS: el = 0.1f + h2 * 0.12f; sz = 0.1f + h3 * 0.05f; break;
    default: el = 0.07f + h2 * 0.3f; sz = 0.06f + h3 * 0.07f; break;
    }
    v3 d = V3(sinf(az) * cosf(el), sinf(el), cosf(az) * cosf(el));
    float cx, cy;
    if (!sky_dir_px(d, &cx, &cy)) return;
    float r = sz * foc * (0.6f + 0.4f * (1 - fminf(el, 0.6f) / 0.6f));
    if (cx < -2.5f * r || cx > RW + 2.5f * r || cy < -2.5f * r || cy > RH + r) return;
    switch (kind) {
    case CK_CIRRUS: {   // thin slanted streaks
        float sl = (h4 - 0.5f) * 0.5f;
        for (int k = 0; k < 3; k++) {
            float ox = (k - 1) * r * 0.35f, oy = (k - 1) * r * 0.22f;
            fill_ellipse2(cx + ox, cy + oy + ox * sl, r * (0.9f - 0.2f * (k & 1)), 1.3f, cl_wisp, cl_wisp);
        }
        break;
    }
    case CK_ALTO:   // a patch of small puffs in rows
        for (int row = 0; row < 3; row++) for (int k = 0; k < 4; k++) {
            uint32_t q = id * 31 + row * 5 + k;
            float px = cx + (k - 1.5f + (row & 1) * 0.5f) * r * 0.5f + (hashf(q) - 0.5f) * r * 0.15f, py = cy + (row - 1) * r * 0.2f;
            fill_ellipse2(px, py, r * (0.14f + 0.06f * hashf(q + 1)), r * 0.08f, cl_top, cl_bot);
        }
        break;
    case CK_STRATUS:   // a long flat layer low in the sky
        fill_ellipse2(cx, cy, r * 1.6f, r * 0.09f, cl_bot, cl_bot);
        fill_ellipse2(cx + (h4 - 0.5f) * r, cy - r * 0.06f, r * 1.0f, r * 0.07f, cl_bot, cl_dark);
        break;
    case CK_NIMBUS:   // a dark tower rising to a flat spreading top
        fill_ellipse2(cx, cy, r * 1.3f, r * 0.35f, cl_dark, cl_dark);
        fill_ellipse2(cx - r * 0.1f, cy - r * 0.55f, r * 0.75f, r * 0.45f, cl_top, cl_dark);
        fill_ellipse2(cx + r * 0.05f, cy - r * 1.1f, r * 0.6f, r * 0.4f, cl_top, cl_bot);
        fill_ellipse2(cx + r * 0.35f, cy - r * 1.55f, r * 1.5f, r * 0.17f, cl_top, cl_bot);
        break;
    case CK_LENS:   // smooth stacked lenses, made by wind over mountains
        for (int k = 0; k < 3; k++) fill_ellipse2(cx, cy - k * r * 0.16f, r * (1.3f - k * 0.3f), r * 0.09f, cl_top, cl_bot);
        break;
    default: {   // puffy heaps, three to five puffs
        int np = 3 + (int)(h4 * 2.99f);
        fill_ellipse2(cx - r * 0.9f, cy + r * 0.15f, r * 0.8f, r * 0.42f, cl_top, cl_bot);
        fill_ellipse2(cx + r * 0.9f, cy + r * 0.2f, r * 0.7f, r * 0.36f, cl_top, cl_bot);
        if (np > 3) fill_ellipse2(cx + r * 1.6f, cy + r * 0.3f, r * 0.45f, r * 0.25f, cl_top, cl_bot);
        if (np > 4) fill_ellipse2(cx - r * 0.3f, cy - r * 0.45f, r * 0.55f, r * 0.4f, cl_top, cl_bot);
        fill_ellipse2(cx, cy - r * 0.05f, r, r * 0.55f, cl_top, cl_bot);
        break;
    }
    }
}
static void draw_cloud_set(int w, float frac) {
    if (frac <= 0.01f) return;
    cloud_colors();
    for (int g = 0; g < 3; g++) {
        int n = (int)(CMIX[w][g].n * frac + 0.5f);
        for (int i = 0; i < n; i++) draw_cloud(CMIX[w][g].kind, (uint32_t)(w * 64 + g * 16 + i));
    }
    if (cur_biome == B_MOUNT && w != WX_FOG && w != WX_STORM) {   // lens clouds over the mountains
        int n = (int)(2 * frac + 0.5f);
        for (int i = 0; i < n; i++) draw_cloud(CK_LENS, (uint32_t)(900 + i));
    }
}

// The moon: the lit part runs from the edge to a curved line that moves across with the phase,
// lit on the right while it grows and on the left while it shrinks. The dark part shows the sky.
static v3 moon_dir(void) { return vnorm(V3(-sunDir.x, -sunDir.y + 0.15f, -sunDir.z * 0.3f + 0.3f)); }
static void draw_moon(float cx, float cy) {
    float k = cosf(2 * PI_F * moon_phase), lit = (1 - k) * 0.5f;   // lit: 0 new, 1 full
    if (lit < 0.03f) return;
    fill_disc_add(cx, cy, 10, (int)(2 * lit + 0.5f), (int)(4 * lit + 0.5f), (int)(5 * lit + 0.5f));
    const float R = 4.5f;
    bool waxing = moon_phase < 0.5f;
    uint16_t c1 = c565(C3(236, 236, 220)), c2 = c565(C3(204, 208, 198));
    for (int y = (int)(cy - R); y <= (int)(cy + R); y++) {
        if ((unsigned)y >= RH) continue;
        float dy = y + 0.5f - cy, hw = R * R - dy * dy;
        if (hw <= 0) continue;
        hw = sqrtf(hw);
        float x0 = waxing ? k * hw : -hw, x1 = waxing ? hw : -k * hw;
        int xs = (int)floorf(cx + x0 + 0.5f), xe = (int)floorf(cx + x1 - 0.5f);
        if (xs < 0) xs = 0;
        if (xe > RW - 1) xe = RW - 1;
        uint16_t *row = fb + y * RW;
        for (int x = xs; x <= xe; x++) {   // two darker patches for the seas
            float dx = x + 0.5f - cx;
            bool sea = (dx - 1) * (dx - 1) + (dy + 1) * (dy + 1) < 2.2f || (dx + 1.6f) * (dx + 1.6f) + (dy - 1.2f) * (dy - 1.2f) < 1.4f;
            row[x] = sea ? c2 : c1;
        }
    }
}

static void draw_sky(float pitch) {
    float hor = midy - tanf(pitch) * foc;   // the row of the horizon
    for (int y = 0; y < RH; y++) {
        float a = clampf((hor - y) / (RH * 0.9f), 0, 1);
        rgb_t c3 = a < 0.3f ? cmix(fog_c, sky_mid, a / 0.3f) : cmix(sky_mid, sky_top, (a - 0.3f) / 0.7f);
        uint16_t c = c565(c3);
        uint16_t *row = fb + y * RW;
        for (int x = 0; x < RW; x++) row[x] = c;
    }
    float clear = 1 - wx.cloud * 0.85f - wx.fogwhite;
    // stars
    if (night_f > 0.2f && clear > 0.1f) {
        int n = (int)(70 * night_f * clear);
        for (int i = 0; i < n; i++) {
            float az = hashf(i * 3 + 1) * 2 * PI_F, el = 0.08f + hashf(i * 3 + 2) * 1.3f;
            v3 d = V3(sinf(az) * cosf(el), sinf(el), cosf(az) * cosf(el));
            float sx, sy;
            if (!sky_dir_px(d, &sx, &sy)) continue;
            int x = (int)sx, y = (int)sy;
            if ((unsigned)x >= RW || (unsigned)y >= RH) continue;
            float tw = 0.6f + 0.4f * sinf(game_t * (2 + hashf(i) * 3) + i);
            int b = (int)(255 * tw * night_f);
            uint32_t hk = hash32(i) & 7;
            fb[y * RW + x] = neon_f > 0.5f && hk < 2 ? (hk ? rgb565(b * 4 / 10, b, b) : rgb565(b, b * 4 / 10, b)) : rgb565(b, b, b * 9 / 10 + 25 > 255 ? 255 : b * 9 / 10 + 25);
        }
    }
    // the sun, or at night a moon, or with Neon a striped sun on the horizon
    float sx, sy;
    float show = clampf(1 - wx.cloud * 0.6f - wx.fogwhite, 0, 1);
    if (neon_f > 0.02f && show > 0.1f) {
        v3 d = sun_e > 0.02f ? sunDir : vnorm(V3(-0.9f, 0.035f, 0.42f));
        if (sky_dir_px(d, &sx, &sy)) {
            float R = 24;
            for (int y = (int)(sy - R); y <= (int)(sy + R); y++) {
                if ((unsigned)y >= RH) continue;
                float dy = y + 0.5f - sy, t = (dy + R) / (2 * R);
                if (t > 0.45f) { int per = 5, gap = 1 + (int)((t - 0.45f) * 6); if (((int)(dy + 100)) % per < gap) continue; }
                float hw = R * R - dy * dy;
                if (hw <= 0) continue;
                hw = sqrtf(hw);
                rgb_t c = cmix(cmix(C3(255, 236, 110), C3(255, 54, 156), t), sky_mid, 1 - show);
                c = cmix(cmix(C3(255, 250, 220), C3(255, 210, 120), t), c, neon_f);
                uint16_t c16 = c565(c), *row = fb + y * RW;
                int xs = (int)(sx - hw), xe = (int)(sx + hw);
                if (xs < 0) xs = 0;
                if (xe > RW - 1) xe = RW - 1;
                for (int x = xs; x <= xe; x++) row[x] = c16;
            }
        }
    } else if (sun_e > -0.06f && show > 0.05f && sky_dir_px(sunDir, &sx, &sy)) {
        float low = clampf(1 - sun_e / 0.3f, 0, 1);
        rgb_t core = cmix(C3(255, 252, 236), C3(255, 170, 90), low);
        fill_disc_add(sx, sy, 11 + 6 * low, (int)(3 * show), (int)(5 * show), (int)(2 * show));
        fill_ellipse2(sx, sy, 4.5f + 2 * low, 4.5f + 2 * low, c565(core), c565(core));
        // glossy bubbles along the line from the sun through the middle of the view, while the sky is clear
        if (sun_e > 0.1f && clear > 0.4f && sx > -20 && sx < RW + 20 && sy > -20 && sy < RH) {
            static const float T[4] = {0.55f, 0.8f, 1.25f, 1.55f}, R2[4] = {7, 4, 11, 5};
            for (int i = 0; i < 4; i++) {
                float bx = sx + (midx - sx) * T[i], by = sy + (midy - sy) * T[i];
                fill_disc_add(bx, by, R2[i], 1, 3, 3);
                fill_disc_add(bx - R2[i] * 0.35f, by - R2[i] * 0.35f, R2[i] * 0.3f, 2, 4, 2);
            }
        }
    }
    if (night_f > 0.3f && show > 0.1f && sky_dir_px(moon_dir(), &sx, &sy)) draw_moon(sx, sy);   // with every Night Look
    // clouds: each weather has its own kinds, and while the weather changes the old set thins out as the new one fills in
    if (wx_k < 1) draw_cloud_set(wx_from, 1 - wx_k);
    draw_cloud_set(wx_to, wx_k);
}

// ---------- light added over the finished picture: pools under lamps and in front of headlights
// A flat shape a little above the ground adds light to every pixel it covers that is not nearer than it.
static void pool_shape(const v3 *ring, int n, v3 mid, int ar, int ag, int ab, const float *rw, float mw) {   // rw: light at each ring point, mw at the middle, for a soft pool
    add_r = ar; add_g = ag; add_b = ab; add_mode = true;
    float keep[3] = {tx_s[0], tx_s[1], tx_s[2]};
    add_soft = rw != NULL;
    v3 m = to_cam(mid);
    for (int i = 0; i < n; i++) {
        if (rw) { tx_s[0] = mw; tx_s[1] = rw[i]; tx_s[2] = rw[(i + 1) % n]; }
        put_tri(m, to_cam(ring[i]), to_cam(ring[(i + 1) % n]), 0, 0, 0, 0);
    }
    add_mode = false; add_soft = false;
    tx_s[0] = keep[0]; tx_s[1] = keep[1]; tx_s[2] = keep[2];
}
static void lamp_pool(v3 c, float R, int ar, int ag, int ab) {
#ifdef SDLGL
    if (gx[GX_REAL]) {   // one wide pool, brightest under the lamp and fading to nothing at the edge
        v3 rg[12];
        static const float Z[12];
        for (int i = 0; i < 12; i++) rg[i] = V3(c.x + sinf(i * PI_F / 6) * R * 1.25f, c.y, c.z + cosf(i * PI_F / 6) * R * 1.25f);
        pool_shape(rg, 12, c, ar, ag, ab, Z, 2.4f);
        return;
    }
#endif
    v3 ring[8];
    for (int k = 0; k < 2; k++) {   // a wide dim disc and a small bright one, so the light fades out at the edge
        float r = k ? R * 0.5f : R;
        for (int i = 0; i < 8; i++) ring[i] = V3(c.x + sinf(i * PI_F / 4) * r, c.y, c.z + cosf(i * PI_F / 4) * r);
        pool_shape(ring, 8, c, ar, ag, ab, NULL, 1);
    }
}
static void beam_pool(v3 p, float yaw, float yref, float len, float wid, int ar, int ag, int ab) {
    v3 f = V3(sinf(yaw), 0, cosf(yaw)), r = V3(cosf(yaw), 0, -sinf(yaw));
    float hgt = yref - 2 - floor_at(p.x, p.z, yref);   // how high the car is over what is under it
    float up = clampf(1 - (hgt - 1.5f) / 7, 0, 1);       // flying: the beam on the ground fades as the car climbs
    if (up <= 0.02f) return;
    ar = (int)(ar * up + 0.5f); ag = (int)(ag * up + 0.5f); ab = (int)(ab * up + 0.5f);
    bool soft = false;
#ifdef SDLGL
    soft = gx[GX_REAL] != 0;
#endif
    if (soft) {   // one beam shaped like a cone with a round far end, brightest a little ahead of the car and fading to nothing at every edge
        enum { NB = 14 };
        v3 rg[NB];
        static float Z[NB];
        float L = len * 1.1f, W = wid * 1.25f;
        for (int i = 0; i < NB; i++) {
            float u = (float)i / (NB - 1), a = (u - 0.5f) * 2.2f;            // round the far end
            float d = i == 0 || i == NB - 1 ? 1.4f : L * (0.55f + 0.45f * cosf(a * 0.7f)), s = i == 0 ? -1.2f : i == NB - 1 ? 1.2f : sinf(a) * W;
            v3 q = vadd(vadd(p, vmul(f, d)), vmul(r, s));
            q.y = floor_at(q.x, q.z, yref + 4) + 0.3f;
            rg[i] = q;
        }
        v3 mid = vadd(p, vmul(f, L * 0.32f));
        mid.y = floor_at(mid.x, mid.z, yref + 2) + 0.3f;
        pool_shape(rg, NB, mid, ar, ag, ab, Z, 2.2f);
        return;
    }
    for (int k = 0; k < 2; k++) {
        float L = k ? len * 0.55f : len, W = k ? wid * 0.55f : wid;
        v3 n0 = vadd(p, vmul(f, 1.8f)), n1 = vadd(p, vmul(f, L));
        float y0 = floor_at(n0.x, n0.z, yref) + 0.3f, y1 = floor_at(n1.x, n1.z, yref + 4) + 0.3f;
        v3 ring[4] = {V3(n0.x - r.x * 1.1f, y0, n0.z - r.z * 1.1f), V3(n1.x - r.x * W, y1, n1.z - r.z * W), V3(n1.x + r.x * W, y1, n1.z + r.z * W), V3(n0.x + r.x * 1.1f, y0, n0.z + r.z * 1.1f)};
        v3 mid = V3((n0.x + n1.x) * 0.5f, (y0 + y1) * 0.5f, (n0.z + n1.z) * 0.5f);
        pool_shape(ring, 4, mid, ar, ag, ab, NULL, 1);
    }
}
static void draw_pools(int own_car) {
    if (lamp_f < 0.03f) return;
    float f = lamp_f;
    for (int i = 0; i < n_lamps; i++) {
        int ar, ag, ab;
        if (neon_f > 0.5f) { if (lamp_hue[i] & 1) { ar = 1; ag = 9; ab = 7; } else { ar = 7; ag = 2; ab = 6; } }
        else { ar = 7; ag = 9; ab = 2; }
        lamp_pool(lamp_at[i], 6.5f, (int)(ar * f + 0.5f), (int)(ag * f + 0.5f), (int)(ab * f + 0.5f));
    }
    if (own_car >= 0 && !pc.dead && state != ST_TITLE && state != ST_CAR) beam_pool(pc.p, pc.yaw, pc.p.y + 2, 26, 6.5f, (int)(4 * f + 0.5f), (int)(8 * f + 0.5f), (int)(3 * f + 0.5f));
    for (int i = 0; i < MAXVEH; i++) {
        Veh *v = &veh[i];
        if (!v->on || v->burn > 0) continue;
        float z;
        v3 ahead = vadd(v->p, V3(sinf(v->yaw) * 9, 0, cosf(v->yaw) * 9));
        if (!sphere_visible(ahead, 12, &z) || z > 120) continue;
        beam_pool(v->p, v->yaw, v->p.y + 2, 16, 4, (int)(4 * f + 0.5f), (int)(8 * f + 0.5f), (int)(3 * f + 0.5f));
    }
}

// ---------- in front of everything: rain, snow and lightning
#define NDROP 110
static float drop_x[NDROP], drop_y[NDROP], drop_s[NDROP], drop_b[NDROP];
static float last_yaw;
static bool drops_init;
// How hard it rains right now, in waves: mostly light to medium, now and then a short downpour at full strength.
// shw is the amount of drops (0 to 1), gst the speed of the gusts (1 normal).
static float shw = 0.3f, shw_to = 0.3f, shw_t, gst = 1, gst_to = 1, gst_t;
static void shower_step(float dt) {
    shw_t -= dt;
    if (shw_t <= 0) {
        float r = srand01();
        if (shw_to > 0.85f) { shw_to = 0.1f + srand01() * 0.3f; shw_t = 4 + srand01() * 6; }   // a downpour always eases off after its short burst
        else if (r < 0.1f) { shw_to = 0.9f + srand01() * 0.1f; shw_t = 1.5f + srand01() * 3; }
        else if (r < 0.35f) { shw_to = 0.45f + srand01() * 0.3f; shw_t = 3 + srand01() * 6; }
        else if (r < 0.5f) { shw_to = 0.04f + srand01() * 0.1f; shw_t = 3 + srand01() * 8; }   // a lull
        else { shw_to = 0.14f + srand01() * 0.3f; shw_t = 4 + srand01() * 8; }
    }
    shw += (shw_to - shw) * fminf(1, dt * (shw_to > shw ? 0.9f : 0.45f));   // swells faster than it fades
    gst_t -= dt;
    if (gst_t <= 0) {
        if (gst_to > 1.2f || srand01() < 0.7f) { gst_to = 0.8f + srand01() * 0.35f; gst_t = 2 + srand01() * 5; }
        else { gst_to = 1.4f + srand01() * 0.8f; gst_t = 0.5f + srand01() * 1.5f; }   // a gust
    }
    gst += (gst_to - gst) * fminf(1, dt * 2.5f);
}
static void draw_precip(float dt) {
    float fy = atan2f(camR[6], camR[8]);
    float dyaw = wrap_pi(fy - last_yaw);
    last_yaw = fy;
    if (!drops_init) { for (int i = 0; i < NDROP; i++) { drop_x[i] = srand01() * RW; drop_y[i] = srand01() * RH; drop_s[i] = 0.6f + srand01() * 0.8f; drop_b[i] = 0.45f + srand01() * 0.7f; } drops_init = true; }
    float shift = -dyaw * foc;
    float spd = vlen(pc.vel);
    if (wx.rain > 0.05f) {
        shower_step(dt);
        float lvl = shw * (0.88f + 0.12f * sinf(game_t * 2.3f) * sinf(game_t * 0.71f));
        int n = (int)(NDROP * fminf(1, wx.rain * 0.7f) * lvl);
        rgb_t rc = cmix(cmix(fog_c, C3(236, 244, 255), 0.55f), C3(120, 230, 255), neon_f * 0.7f);
        uint16_t cs[4];   // four brightness steps, each drop keeps one
        for (int k = 0; k < 4; k++) cs[k] = c565(cscale(rc, 0.5f + k * 0.22f));
        float len = (5 + spd * 0.12f) * (0.8f + 0.25f * gst), slant = (1.2f + wx.rain) * gst;
        for (int i = 0; i < n; i++) {
            drop_y[i] += dt * 260 * drop_s[i] * gst; drop_x[i] += shift + dt * 30 * slant;
            if (drop_y[i] > RH + len) { drop_y[i] = -srand01() * 20; drop_x[i] = srand01() * (RW + 40) - 20; drop_b[i] = 0.45f + srand01() * 0.7f; }
            if (drop_x[i] < -10) drop_x[i] += RW + 20; else if (drop_x[i] > RW + 10) drop_x[i] -= RW + 20;
            int k = (int)((drop_b[i] - 0.45f) * 5.7f);
            draw_line(drop_x[i], drop_y[i], drop_x[i] - slant * len * 0.25f, drop_y[i] - len * drop_s[i], cs[k < 0 ? 0 : k > 3 ? 3 : k]);
        }
    }
    if (wx.snow > 0.05f) {
        int n = (int)(NDROP * wx.snow);
        float lum = fminf(1, 0.45f + (lt_r + lt_g + lt_b) / 3);
        uint16_t c = c565(cscale(C3(250, 250, 255), lum));
        for (int i = 0; i < n; i++) {
            drop_y[i] += dt * (28 + 22 * drop_s[i]) + spd * dt * 0.6f; drop_x[i] += shift + sinf(game_t * 1.7f + i) * dt * 14;
            if (drop_y[i] > RH) { drop_y[i] = -2; drop_x[i] = srand01() * RW; }
            if (drop_x[i] < 0) drop_x[i] += RW; else if (drop_x[i] >= RW) drop_x[i] -= RW;
            int x = (int)drop_x[i], y = (int)drop_y[i];
            if ((unsigned)y >= RH || (unsigned)x >= RW) continue;
            fb[y * RW + x] = c;
            if (drop_s[i] > 1.1f && x + 1 < RW && y + 1 < RH) { fb[y * RW + x + 1] = c; fb[(y + 1) * RW + x] = c; fb[(y + 1) * RW + x + 1] = c; }
        }
    }
    if (bolt_f > 0.6f) {   // a jagged bolt from the top of the view toward the horizon
        static uint32_t bseed;
        static float last_b;
        if (last_b <= 0.6f || bseed == 0) bseed = hash32((uint32_t)(game_t * 1000)) | 1;
        last_b = bolt_f;
        float x = 30 + hashf(bseed) * (RW - 60), y = 0;
        uint16_t c = rgb565(240, 240, 255);
        for (int k = 0; k < 7; k++) {
            float nx = x + (hashf(bseed + k * 31) - 0.5f) * 26, ny = y + 8 + hashf(bseed + k * 17) * 8;
            draw_line(x, y, nx, ny, c); draw_line(x + 1, y, nx + 1, ny, c);
            x = nx; y = ny;
        }
    }
}

// ---------- the Graphics page
static int x_row;
#define GX_ROWS (GX_N + 1)   // the Graphics settings, then Outlines, kept in its own saved setting
static void draw_gfx_page(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Graphics", RW / 2, 4, GOLD);
    for (int r = 0; r < GX_ROWS; r++) {
        char b[48];
        const char *v = r == GX_N ? (outlines ? "On" : "Off") : GX_VAL[r][gx[r]];
        char nv[32];
        if (r == GX_SMOOTH && gx[r] != gx_smooth_start) { snprintf(nv, sizeof nv, "%s, Next Start", v); v = nv; }
        int y = 28 + r * 14;
        uint16_t col = r == x_row ? GOLD : WHITE;
        text(F0, r == GX_N ? "Outlines" : GX_NAME[r], 10, y, col);
        snprintf(b, sizeof b, r == x_row ? "< %s >" : "  %s", v);
        text(F0, b, 106, y, col);
    }
}
static void gfx_step(int r, int d) { if (r == GX_N) { outlines = !outlines; settings_set("gr_edges", outlines); return; } gx[r] = (gx[r] + d + GX_COUNT[r]) % GX_COUNT[r]; if (r == GX_AUTO || r == GX_DIST) auto_k = 1; gx_save(); }

// ---------- the Sky and Weather page
static int k_row;
static void draw_sky_page(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Sky and Weather", RW / 2, 4, GOLD);
    for (int r = 0; r < SK_N; r++) {
        char v[32], b[40];
        if (r == SK_DAYLEN) snprintf(v, sizeof v, "%s", DAYLEN_NAME[sk[r]]);
        else if (r == SK_TIME) { int m = (int)(tod * 1440) % 1440, h = m / 60; snprintf(v, sizeof v, "%d:%02d %s", h % 12 ? h % 12 : 12, m % 60, h < 12 ? "AM" : "PM"); }
        else if (r == SK_DUSK) snprintf(v, sizeof v, "%s", DUSK_NAME[sk[r]]);
        else if (r == SK_NIGHT) snprintf(v, sizeof v, "%s", NIGHT_NAME[sk[r]]);
        else if (r == SK_WEATHER) {
            if (sk[r] == WX_CHANGING) snprintf(v, sizeof v, "Changing, Now %s", WX_NAME[wx_to]);
            else snprintf(v, sizeof v, "%s", WX_NAME[sk[r]]);
        } else snprintf(v, sizeof v, "%s", WCH_NAME[sk[r]]);
        int y = 28 + r * 14;
        uint16_t col = r == k_row ? GOLD : WHITE;
        text(F0, SK_NAME[r], 10, y, col);
        snprintf(b, sizeof b, r == k_row ? "< %s >" : "  %s", v);
        text(F0, b, 106, y, col);
    }
}
