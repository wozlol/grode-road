// Text, the dashboard numbers, the garage, the menu, the map and How To Play. Included by groderoad.c.

static const a11_font_t *F0, *F1, *F3;
static void draw_glyph(const a11_font_t *f, uint16_t cp, int x, int y, uint16_t col) {
    const uint8_t *g = a11_font_glyph(f, cp);
    if (!g) return;
    for (int r = 0; r < f->h; r++) {
        int yy = y + r;
        if ((unsigned)yy >= RH) continue;
        uint16_t bits = f->row_bytes == 1 ? (uint16_t)(g[r] << 8) : (uint16_t)((g[r * 2] << 8) | g[r * 2 + 1]);
        if (!bits) continue;
        for (int c = 0; c < f->w; c++) if (bits & (0x8000 >> c)) { int xx = x + c; if ((unsigned)xx < RW) fb[yy * RW + xx] = col; }
    }
}
static int text_w(const a11_font_t *f, const char *s) { return (int)strlen(s) * f->w; }
static uint16_t mix565(uint16_t a, uint16_t b, float t) {
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((int)(ar + (br - ar) * t) << 11) | ((int)(ag + (bg - ag) * t) << 5) | (int)(ab + (bb - ab) * t));
}
static bool neon_text(void);
// Neon Text: each letter shines white at the top like glass, keeps its color below, with a thin shadow. The graphics chip adds the bloom.
static void text(const a11_font_t *f, const char *s, int x, int y, uint16_t col) {
    if (!neon_text()) {
        for (int i = 0; s[i]; i++) { draw_glyph(f, (uint8_t)s[i], x + i * f->w + 1, y + 1, 0x0000); }
        for (int i = 0; s[i]; i++) draw_glyph(f, (uint8_t)s[i], x + i * f->w, y, col);
        return;
    }
    for (int i = 0; s[i]; i++) {
        int gx = x + i * f->w;
        draw_glyph(f, (uint8_t)s[i], gx + 1, y + 1, 0x0000);
    }
    const uint16_t white = 0xFFFF;
    for (int i = 0; s[i]; i++) {
        const uint8_t *g = a11_font_glyph(f, (uint8_t)s[i]);
        if (!g) continue;
        int gx = x + i * f->w;
        for (int r = 0; r < f->h; r++) {
            int yy = y + r;
            if ((unsigned)yy >= (unsigned)RH) continue;
            uint16_t bits = f->row_bytes == 1 ? (uint16_t)(g[r] << 8) : (uint16_t)((g[r * 2] << 8) | g[r * 2 + 1]);
            if (!bits) continue;
            float k = (float)r / f->h;
            uint16_t c = k < 0.4f ? mix565(col, white, 0.55f - k) : k > 0.75f ? mix565(col, 0x0000, (k - 0.75f) * 0.8f) : col;   // glass shine on top, deeper at the foot
            for (int cc = 0; cc < f->w; cc++) if (bits & (0x8000 >> cc)) { int xx = gx + cc; if ((unsigned)xx < (unsigned)RW) fb[yy * RW + xx] = c; }
        }
    }
}
// The bar behind the chosen row: deep violet with Neon Text so the gold row stands out, dark gold without.
static uint16_t sel_bar(void) { return neon_text() ? rgb565(54, 16, 70) : rgb565(70, 60, 20); }
// A glossy bar: a bright line on top, light upper half, the color below.
// The chosen row: a glass bar in sky blue, a light rim with soft corners, a white shine on the upper part, deeper blue below,
// and with Neon Text a pink line along its foot.
static void aero_bar(int x0, int y0, int x1, int y1) {
    int h = y1 - y0;
    if (h < 3 || x1 - x0 < 4) { fill_rect(x0, y0, x1, y1, rgb565(40, 100, 180)); return; }
    for (int y = y0; y < y1; y++) {
        float k = (float)(y - y0) / (h - 1);
        int r = (int)(78 - 58 * k), g = (int)(146 - 80 * k), b = (int)(222 - 80 * k);
        if (k < 0.48f) { float w = 0.42f * (1 - k / 0.48f); r += (int)((255 - r) * w); g += (int)((255 - g) * w); b += (int)((255 - b) * w); }
        uint16_t c = rgb565(r, g, b);
        int in = (y == y0 || y == y1 - 1) ? 1 : 0;   // soft corners
        if (y == y0) c = rgb565(214, 240, 255);
        else if (y == y1 - 1) c = neon_text() ? rgb565(255, 90, 205) : rgb565(110, 190, 250);
        fill_rect(x0 + in, y, x1 - in, y + 1, c);
        if (y != y0 && y != y1 - 1) { fill_rect(x0, y, x0 + 1, y + 1, rgb565(150, 205, 250)); fill_rect(x1 - 1, y, x1, y + 1, rgb565(90, 160, 230)); }
    }
}
static void gloss_rect(int x0, int y0, int x1, int y1, uint16_t col) {
    if (col == sel_bar()) { aero_bar(x0, y0, x1, y1); return; }
    if (!neon_text()) { fill_rect(x0, y0, x1, y1, col); return; }
    int h = y1 - y0;
    for (int y = y0; y < y1; y++) {
        float k = h > 1 ? (float)(y - y0) / (h - 1) : 0.5f;
        uint16_t c = y == y0 ? mix565(col, 0xFFFF, 0.3f) : k < 0.5f ? mix565(col, 0xFFFF, 0.14f - k * 0.2f) : mix565(col, 0x0000, (k - 0.5f) * 0.6f);
        fill_rect(x0, y, x1, y + 1, c);
    }
}
static void text_c(const a11_font_t *f, const char *s, int cx, int y, uint16_t col) { text(f, s, cx - text_w(f, s) / 2, y, col); }
#define GUIDE_HW 52   // half the width of the store guide at the top
static int top_hw = GUIDE_HW, top_h = 31;   // the panel at the top this frame: half its width, and its height
static int msg2_y(void) { return RW - 7 - text_w(F0, msg2) < RW / 2 + top_hw + 2 ? top_h + 4 : 16; }   // under the money, or lower when a long message would run under the guide arrow box
static bool dark_top;   // a page darkened the top of the view this frame, so the sharp guide arrow dims with it
static void darken(int x0, int y0, int x1, int y1) {
    if (y0 <= 20 && x0 <= RW / 2 && x1 >= RW / 2) dark_top = true;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > RW) x1 = RW;
    if (y1 > RH) y1 = RH;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        uint16_t p = fb[y * RW + x];
#ifdef SDLGL
        if (p == KEY_CLEAR) { fb[y * RW + x] = KEY_DIM; continue; }   // over the 3D view: the graphics chip darkens it
        if (p == KEY_DIM) continue;
#endif
        fb[y * RW + x] = (uint16_t)(((p >> 1) & 0x7BEF) - ((p >> 3) & 0x18E3));   // about 40 percent as bright
    }
}
#define WHITE 0xFFFF
#define GOLD rgb565(255, 210, 70)
#define DIM rgb565(160, 160, 160)

// ---------- while driving
static void draw_arrow(int cx, int cy, float ang, float len, uint16_t col) {
    float s = sinf(ang), c = cosf(ang);
    float tipx = cx + s * len, tipy = cy - c * len;
    float bx = cx - s * len * 0.6f, by = cy + c * len * 0.6f;
    float lx = bx - c * len * 0.55f, ly = by - s * len * 0.55f, rx = bx + c * len * 0.55f, ry = by + s * len * 0.55f;
#ifdef SDLGL
    // Sharp at the full screen resolution: a dark outline, then a notched arrowhead, light on the tip half so the point reads at a glance.
    (void)lx; (void)ly; (void)rx; (void)ry;
    float L = len * 1.25f, ox = s, oy = -c, px = c, py = s;   // forward and sideways
    float tx = cx + ox * L, ty = cy + oy * L, nx = cx - ox * L * 0.25f, ny = cy - oy * L * 0.25f;
    float wx0 = cx - ox * L * 0.75f - px * L * 0.75f, wy0 = cy - oy * L * 0.75f - py * L * 0.75f, wx1 = cx - ox * L * 0.75f + px * L * 0.75f, wy1 = cy - oy * L * 0.75f + py * L * 0.75f;
    float k = 1.0f + 2.2f / L;   // the dark outline: the same arrow, 2 canvas pixels bigger, behind
    #define OUT(X, Y) cx + ((X) - cx) * k, cy + ((Y) - cy) * k
    gl_hud_tri(OUT(tx, ty), OUT(wx0, wy0), OUT(nx, ny), 0);
    gl_hud_tri(OUT(tx, ty), OUT(nx, ny), OUT(wx1, wy1), 0);
    #undef OUT
    gl_hud_tri(tx, ty, wx0, wy0, nx, ny, col);
    gl_hud_tri(tx, ty, nx, ny, wx1, wy1, mix565(col, 0x0000, 0.25f));
    float mx = cx + ox * L * 0.2f, my = cy + oy * L * 0.2f;   // the tip half, bright
    gl_hud_tri(tx, ty, mx - px * L * 0.42f, my - py * L * 0.42f, mx + px * L * 0.42f, my + py * L * 0.42f, mix565(col, 0xFFFF, 0.45f));
#else
    fill_tri_flat(tipx + 1, tipy + 1, lx + 1, ly + 1, rx + 1, ry + 1, 0);
    fill_tri_flat(tipx, tipy, lx, ly, rx, ry, col);
#endif
}
#include "gr_dash.inc"
static void draw_hud(void) {
    char b[48];
    const bool dash = dash_on();   // the dash shows the speed, gas, health and directions, so the top of the view stays clear
    snprintf(b, sizeof b, "%d", u_speed(pc.spd));
#ifdef SDLGL
    bool glass = gx[GX_GLASS] != 0;
#else
    bool glass = false;
#endif
    // the labels after MPH: cruise, handbrake, saucer. When they would run under the store guide they go on a second line
    const char *lab[3]; uint16_t lc[3]; int nl = 0;
    char cb[24];
    const bool bare = dash && state != ST_MENU;   // the Dash view hides the HUD. Only short messages show, and with touch buttons the directions
    if (bare) {}
    else if (pc.cruise) { snprintf(cb, sizeof cb, "Cruise %d", u_speed(pc.cruise_v)); lab[nl] = cb; lc[nl++] = GOLD; }
    if (hand_on && !bare) { lab[nl] = "Handbrake"; lc[nl++] = rgb565(255, 86, 70); }
    if (ufo_holds() && !bare) { lab[nl] = "Saucer Has You"; lc[nl++] = rgb565(120, 255, 140); }
    const int ay = dash_touch() ? 40 : 21; const bool alt = alt_on() && !dash; char ab[16]; snprintf(ab, sizeof ab, "%d", alt ? alt_now() : 0);   // flying: the altitude under the speed
    bool guide = !pc.dead && near_n > 0 && !nav_on && !dash, navg = !pc.dead && nav_on && (!dash || dash_touch());
    int nav_rows_n = !navg ? 0 : !nn.ok ? 2 : state == ST_MENU ? 2 : 3;   // paused, the trip line gives way to the menu's name
    char nav_l2[48] = "", nav_l3[48] = "", nav_d1[16] = "", nav_d2[16] = "";
    int nav_hw = GUIDE_HW;
    if (navg) {   // the arrow straight there, the next turn beside it, the road to turn onto, then the trip
        float dx = nav_st.x - pc.p.x, dz = nav_st.z - pc.p.z;
        snprintf(nav_d1, sizeof nav_d1, "%.1f %s", u_far(sqrtf(dx * dx + dz * dz) / 1000), u_fn());
        if (nn.ok) nav_next(nav_d2, sizeof nav_d2);
        snprintf(nav_l2, sizeof nav_l2, "%s", nn.ok ? nn.road : store_name(nav_st.x, nav_st.z));
        road_fit(nav_l2, (RW - 146) / F0->w);
        if (nn.ok) { char t[16]; nav_dist(t, sizeof t, nn.trip); snprintf(nav_l3, sizeof nav_l3, "Trip %s, %d min", t, nn.mins); }
        int w = text_w(F0, nav_l2) / 2 + 6, w3 = text_w(F0, nav_l3) / 2 + 6, wa = (text_w(F0, nav_d1) + text_w(F0, nav_d2) + 46) / 2 + 4;
        if (w3 > w) w = w3;
        if (wa > w) w = wa;
        if (w > nav_hw) nav_hw = w;
        if (nav_hw > RW / 2 - 58) nav_hw = RW / 2 - 58;
        if (w3 > nav_hw) memmove(nav_l3, nav_l3 + 5, strlen(nav_l3 + 5) + 1);   // no room for the word Trip
    }
    top_hw = guide ? GUIDE_HW : navg ? nav_hw : -RW; top_h = navg ? 8 + nav_rows_n * 12 : 31;
    int lx[3], ly[3], w1 = dash ? 2 : 8 + text_w(F1, b) + text_w(F0, u_sn()), w2 = 0;
    {
        int hx = w1 + 4, gl = dash && !dash_touch() ? RW : RW / 2 - (navg ? nav_hw : GUIDE_HW) - 4;
        bool line2 = false;
        for (int k = 0; k < nl; k++) {
            int w = text_w(F0, lab[k]);
            if (!line2 && hx + w > gl) { line2 = true; hx = 5; }
            lx[k] = hx; ly[k] = !line2 ? 5 : alt ? ay + 19 : 21;
            hx += w + 6;
            if (line2) w2 = hx - 3; else w1 = hx - 3;
        }
    }
    if (glass) {   // glass panels behind each part: black for the numbers, gray for the guide, beige for the health bar
        if (w1 > 2) gl_glass(1, 1, w1, 19, 0);
        if (alt) gl_glass(1, ay - 1, 8 + text_w(F1, ab) + text_w(F0, alt_n()), ay + 17, 0);
        if (w2) gl_glass(1, alt ? ay + 18 : 20, w2, alt ? ay + 31 : 33, 0);
        int rw = text_w(F0, cash_s(coins)) + 8;
        if (!bare) gl_glass(RW - rw - 1, 1, RW - 1, 14, 0);
        if (msg2_t > 0) gl_glass(RW - text_w(F0, msg2) - 7, msg2_y(), RW - 1, msg2_y() + 11, 0);
        if (msg2_t > 0 && msg3[0]) gl_glass(RW - text_w(F0, msg3) - 7, msg2_y() + 11, RW - 1, msg2_y() + 22, 0);
        if (guide) gl_glass(RW / 2 - GUIDE_HW, 1, RW / 2 + GUIDE_HW, near_n > 2 ? 31 : 17, 1);
        if (navg) gl_glass(RW / 2 - nav_hw, 1, RW / 2 + nav_hw, top_h, 1);
    }
    if (!dash) { text(F1, b, 4, 3, WHITE); text(F0, u_sn(), 6 + text_w(F1, b), 5, DIM); }
    if (alt) { text(F1, ab, 4, ay + 1, WHITE); text(F0, alt_n(), 6 + text_w(F1, ab), ay + 3, DIM); }
    for (int k = 0; k < nl; k++) text(F0, lab[k], lx[k], ly[k], lc[k]);
    snprintf(b, sizeof b, "%s", cash_s(coins));
    if (!bare) text(F0, b, RW - 4 - text_w(F0, b), 2, coins < 0 ? rgb565(240, 110, 100) : rgb565(150, 230, 150));
    if (msg2_t > 0) text(F0, msg2, RW - 4 - text_w(F0, msg2), msg2_y(), msg2_t > 0.3f || ((int)(msg2_t * 20) & 1) ? GOLD : DIM);   // short messages, under the money
    if (msg2_t > 0 && msg3[0]) text(F0, msg3, RW - 4 - text_w(F0, msg3), msg2_y() + 11, msg3_col);
    // the guide to the four nearest stores: an arrow and the distance for each, in its zone's color, nearest first
    if (guide) for (int k = 0; k < near_n; k++) {
        Site *st = &near_st[k];
        float dx = st->x - pc.p.x, dz = st->z - pc.p.z;
        float ang = wrap_pi(atan2f(dx, dz) - pc.yaw);
        int dist = (int)sqrtf(dx * dx + dz * dz);
        snprintf(b, sizeof b, "%.1f", u_far(dist / 1000.0f));   // the unit is said once on the Navigator page
        rgb_t zc = ZONE_COL[st->zone];
        uint16_t col = rgb565(CR(zc), CG(zc), CB(zc));
        int cx = RW / 2 - GUIDE_HW + 3 + (k & 1) * GUIDE_HW, cy = 1 + (k >> 1) * 14;
        draw_arrow(cx + 6, cy + 7, ang, 5, col);
        text(F0, b, cx + 14, cy + 2, col);
    }
    if (navg) {
        float dx = nav_st.x - pc.p.x, dz = nav_st.z - pc.p.z;
        uint16_t col = d565(ZONE_COL[nav_st.zone]);
        int w = 14 + text_w(F0, nav_d1) + (nn.ok ? 32 + text_w(F0, nav_d2) : 0), x = RW / 2 - w / 2;
        draw_arrow(x + 6, 9, wrap_pi(atan2f(dx, dz) - pc.yaw), 5, col);
        text(F0, nav_d1, x + 14, 4, col);
        if (nn.ok) { int x2 = x + 14 + text_w(F0, nav_d1) + 14; turn_icon(x2, 3, 13, WHITE); text(F0, nav_d2, x2 + 18, 4, WHITE); }
        text_c(F0, nav_l2, RW / 2, 17, nn.ok && nn.kind != NK_ARRIVE ? WHITE : col);
        if (nav_rows_n > 2) text_c(F0, nav_l3, RW / 2, 29, DIM);
    }
    // a hit: the screen's edges flash red for a moment, stronger the more damage the car has
    if (pc.hurt_t < 0.35f && !pc.dead && pc.hp < 100) {
        uint16_t rc = rgb565(230, 30, 30);
        int t = 2 + (int)((100 - pc.hp) / 25);
        fill_rect(0, 0, RW, t, rc); fill_rect(0, RH - t, RW, RH, rc); fill_rect(0, 0, t, RH, rc); fill_rect(RW - t, 0, RW, RH, rc);
    }
    if (!dash) {   // the car's health
    int w = 56, fill = (int)(pc.hp / 100 * w + 0.5f);
    uint16_t hc = pc.hp > 55 ? rgb565(90, 220, 90) : pc.hp > 25 ? rgb565(240, 200, 50) : rgb565(240, 60, 50);
    if (glass) gl_glass(1, RH - 11, 4 + w + 5, RH - 1, 2);   // beige glass around it shows how long the bar is when full
    else fill_rect(3, RH - 9, 4 + w + 3, RH - 2, rgb565(210, 214, 224));   // a light frame shows how long the bar is when full
    fill_rect(4, RH - 8, 4 + w + 2, RH - 3, rgb565(34, 34, 42));      // the empty part, dark
    gloss_rect(5, RH - 7, 5 + fill, RH - 4, hc);
    if (costs_on()) {   // the gas gauge beside it, amber, red when low
        int gx0 = 4 + w + 10, gw = 40, gf = (int)(fuel_lvl() * gw + 0.5f);
        uint16_t gc = fuel < 0.15f ? rgb565(240, 60, 50) : rgb565(240, 170, 40);
        int tw = text_w(F0, "Gas");
        if (glass) gl_glass(gx0 - 3, RH - 11, gx0 + tw + 4 + gw + 3, RH - 1, 2);
        text(F0, "Gas", gx0, RH - 12, fuel <= 0 && ((int)(game_t * 3) & 1) ? rgb565(240, 60, 50) : WHITE);
        int bx = gx0 + tw + 3;
        fill_rect(bx, RH - 8, bx + gw + 2, RH - 3, rgb565(34, 34, 42));
        if (gf > 0) gloss_rect(bx + 1, RH - 7, bx + 1 + gf, RH - 4, gc);
    }
    }
    if (msg_t > 0) text_c(F1, msg, RW / 2, 40, msg_t > 0.3f || ((int)(msg_t * 20) & 1) ? WHITE : DIM);
    if (pc.dead) { snprintf(b, sizeof b, "Replacement Car Arriving in %d", (int)(4.99f - pc.dead_t)); text(F0, b, RW - 4 - text_w(F0, b), msg2_y() + 11, WHITE); }   // under the claim line, top right
}

// ---------- the garage, which is also the start screen. It shows the same menu as the pause menu, without the driving rows.
#ifdef __EMSCRIPTEN__
#define MI_SHOWN (MI_N - 1)   // a web page has no Exit
#else
#define MI_SHOWN MI_N
#endif
static int64_t gv_total_all(void);
static int c_row;
#define CARROW_N 8   // Car, Paint, Wheels, Wing, Stripe, Pattern, Pattern Color, Lights
static state_t car_back = ST_TITLE;   // where Esc on the Car page goes
static int opt_count(int row) { return row == 0 ? 4 : row == 1 ? 24 : row == 2 ? 6 : row == 3 ? 3 : 6; }
static int *opt_ref(int row) { return row == 0 ? &spec.model : row == 1 ? &spec.paint : row == 2 ? &spec.rim : row == 3 ? &spec.wing : &spec.stripe; }
static bool opt_ok(int row, int v) { return row == 0 ? true : is_unlocked(row == 1 ? 0 : row == 2 ? 1 : row == 3 ? 2 : 3, v); }
static void spec_save(void) {
    settings_set("gr_car", spec.model); settings_set("gr_paint", spec.paint); settings_set("gr_rim", spec.rim); settings_set("gr_wing", spec.wing); settings_set("gr_stripe", spec.stripe);
}
static void tune_save(void);
static int locked_count(void) {
    int n = 0;
    for (int r = 1; r < 5; r++) for (int v = 0; v < opt_count(r); v++) n += !opt_ok(r, v);
    return n;
}
static void menu_rows(int y0);
static void draw_garage(void) {
    char b[64];
#ifdef SDLGL
    gl_title(RW / 2, 8, RW * 0.88f);
#else
    text_c(F3, "GRODE ROAD", RW / 2, 4, rgb565(255, 190, 60));
#endif
    { int64_t gt = gv_total_all(); if (gt > 0) snprintf(b, sizeof b, "Wins %d   %s   Given $%lld", chests, cash_s(coins), (long long)gt); else snprintf(b, sizeof b, "Wins %d   %s", chests, cash_s(coins)); }
#ifdef SDLGL
    text_c(F0, b, RW / 2, 8 + (int)(RW * 0.88f * TITLE_H / TITLE_W) + 7, WHITE);   // a little room under the title
#else
    text_c(F0, b, RW / 2, 30, WHITE);
#endif
    darken(0, 0, RW, RH);   // the whole view, like the pause menu, so the title and text glow
#ifdef GR_BUILD
    { char vb[16]; snprintf(vb, sizeof vb, "Build %d", GR_BUILD); text(F0, vb, RW - 4 - text_w(F0, vb), RH - 12, DIM); }   // which build is running
#endif
    menu_rows(70);
}
// ---------- the menu while driving
static int view_idx(void);
// The pause menu, grouped the way big open world games do it: playing first (Resume, the store or landing when they apply, Map,
// Navigator, the treasure and getting unstuck), then your things, your car, saved games and the world, settings, help, exit.
// My Stuff, Car and Settings each open their own short list with Back at the end.
enum { MI_RESUME, MI_STORE, MI_LAND, MI_MAP, MI_NAV, MI_SKIP, MI_ROAD, MI_STUFF, MI_CARS, MI_WORLD, MI_SETTINGS, MI_HELP, MI_EXIT,
       MI_COLL, MI_FOUND, MI_RUMORS, MI_GARAGE, MI_SHOP, MI_SAVEDCARS, MI_SKY, MI_GFX, MI_CTRL, MI_TOUCH, MI_VIEW, MI_UNITS, MI_COSTS, MI_ECO, MI_PRIZE, MI_BACK, MI_N };
static int m_sel;
static int m_sub;   // 0 the main rows, or the short list showing in their place: 1 My Stuff, 2 Car, 3 Settings
static inline int mi_group(int i) { return i < MI_COLL ? 0 : i <= MI_RUMORS ? 1 : i <= MI_SAVEDCARS ? 2 : 3; }
static int mi_sub_of(int i) { return i == MI_STUFF ? 1 : i == MI_CARS ? 2 : i == MI_SETTINGS ? 3 : 0; }
static const Site *store_by_door(void);
static bool touch_menu(void);
static int menu_items(int *out) {   // the rows shown now: Land only while flying or carried, no Exit on a web page. The start screen has the same menu without the driving rows
    int n = 0;
    bool title = state == ST_TITLE;
    for (int i = 0; i < MI_N; i++) {
        if (title && (i == MI_STORE || i == MI_LAND || i == MI_MAP || i == MI_NAV || i == MI_SKIP || i == MI_ROAD)) continue;
        if (i == MI_LAND && !(fly.on || ufo_holds() || ufo.st == UF_BEAM)) continue;
        if (i == MI_STORE && !store_by_door()) continue;   // only beside a store
        if (i == MI_EXIT && MI_SHOWN < MI_N) continue;
        if (i == MI_TOUCH && !touch_menu()) continue;   // on the web, or once the screen has been touched
        if (i == MI_BACK ? !m_sub : mi_group(i) != m_sub) continue;   // a short list shows only its own rows, with Back at the end
        out[n++] = i;
    }
    return n;
}
static void draw_menu(void) {
    darken(0, 0, RW, RH);
    int y0 = 26;   // under the guide arrow
#ifdef SDLGL
    float th = RW * 0.88f * TITLE_H / TITLE_W;   // the same letter height as the title on the main menu
    gl_paused(RW / 2, 34, th);   // below the guide arrow and its distance
    y0 = 34 + (int)th + 9;
#else
    text_c(F1, "Paused", RW / 2, 34, GOLD);
    y0 = 54;
#endif
    menu_rows(y0);
#ifdef GR_BUILD
    { char vb[16]; snprintf(vb, sizeof vb, "Build %d", GR_BUILD); text(F0, vb, RW - 4 - text_w(F0, vb), RH - 12, DIM); }   // which build is running, as on the title
#endif
}
// The one menu, on the start screen and when paused: the same rows, names and short lists in both
static void menu_rows(int y0) {
    static const char *const MN[MI_N] = {"Resume", "Go Into Store", "Land (Stop Flying)", "Map", "Navigator", "Skip This Treasure", "Back on the Road", "Inventory", "Car", "Saved Games and World", "Settings", "Help and Tips", "Exit",
                                         "Collection", "Found List", "Rumors Heard", "Change Look", "Tuning", "Saved Cars", "Sky and Weather", "Graphics", "Controls", "Touch Controls", "View", "Units", "Costs", "Economy", "Prize Glow", "Back"};
    static const char *const SUBN[4] = {"", "Inventory", "Car", "Settings"};
    if (m_sub) { text_c(F0, SUBN[m_sub], RW / 2, y0 - 2, DIM); y0 += 12; }
    int mi[MI_N], mn = menu_items(mi);
    for (int r = 0; r < mn; r++) {
        int i = mi[r];
        char b[40];
        if (i == MI_COSTS) snprintf(b, sizeof b, costs_on() ? "Costs On" : "Costs Off");
        else if (i == MI_UNITS) snprintf(b, sizeof b, metric() ? "Units Metric" : "Units Imperial");
        else if (i == MI_ECO) snprintf(b, sizeof b, "Economy %s", eco()->name);
        else if (i == MI_PRIZE) { static const char *const PN[3] = {"Prize Glow Off", "Prize Glow On", "Prize Glow and Beam"}; snprintf(b, sizeof b, "%s", PN[prize_light()]); }
        else if (i == MI_VIEW) { static const char *const VN[8] = {"Bumper", "Hood", "Dash", "Chase 1", "Chase 2", "Chase 3", "Chase 4", "Chase 5"}; snprintf(b, sizeof b, "View %s", VN[view_idx()]); }
        else if (i == MI_NAV && nav_on) snprintf(b, sizeof b, "Navigator, On");
        else if (i == MI_RESUME && state == ST_TITLE) snprintf(b, sizeof b, "%s", driving || have_spot ? "Back to Driving" : "Drive");
        else snprintf(b, sizeof b, "%s", MN[i]);
        int step = (RH - 4 - y0) / mn; if (step > 12) step = 12;
        int y = y0 + r * step;
        if (r == m_sel) { gloss_rect(56, y, RW - 56, y + 12, sel_bar()); }
        text_c(F0, b, RW / 2, y, r == m_sel ? GOLD : WHITE);
    }
}
// ---------- the Navigator: every store in reach, nearest first. Picking one points the way there, in place of the four arrows
#define NV_MAX 60
static Site nv_st[NV_MAX];
static int nv_n, nv_sel;
static int nv_cmp(const void *a, const void *b) {
    const Site *p = a, *q = b;
    float dp = (p->x - pc.p.x) * (p->x - pc.p.x) + (p->z - pc.p.z) * (p->z - pc.p.z), dq = (q->x - pc.p.x) * (q->x - pc.p.x) + (q->z - pc.p.z) * (q->z - pc.p.z);
    return dp < dq ? -1 : dp > dq;
}
static void nav_open(void) {
    static Site ss[400];
    int n = store_near(pc.p.x, pc.p.z, 12000, ss, 400);
    qsort(ss, (size_t)n, sizeof ss[0], nv_cmp);
    nv_n = n < NV_MAX ? n : NV_MAX;
    memcpy(nv_st, ss, sizeof(Site) * (size_t)nv_n);
    nv_sel = 0;
    state = ST_NAV;
}
static int nav_rows(void) { return nv_n + (nav_on ? 1 : 0); }   // with one going, Stop Navigating is first
// Going to a store from the Navigator or Rumors Heard: Drive There (picked first) points the way, Teleport There puts the car
// in front of it at once, for the Teleport Tax: a share of what your things are worth at that store, bigger for a better place to trade.
static int page_back;   // the screen Esc returns to
static Site gp_site;
static bool gp_on;
static int gp_row;
static void store_close(void);
static int tele_tax(const Site *st, int *pct);
static int gp_tax, gp_pct;
static void go_pick_open(const Site *s) { gp_site = *s; gp_on = true; gp_row = 0; gp_tax = tele_tax(s, &gp_pct); }
static void teleport_to(const Site *st) {
    if (ufo_holds() || ufo.st == UF_BEAM) ufo_release();
    if (fly.on) fly_toggle();
    float a = st->yaw;
    pc.p = V3(st->x + sinf(a) * 24, 0, st->z + cosf(a) * 24);   // out front, facing the door, so a short roll forward goes in
    chunks_update(pc.p.x, pc.p.z, 1000);
    pc.p.y = floor_at(pc.p.x, pc.p.z, 200) + 0.5f;
    pc.yaw = a + PI_F; pc.vel = V3(0, 0, 0); pc.spd = 0; pc.cruise = false;
    player_W(pc.W);
    nav_on = false;
    char b[48]; snprintf(b, sizeof b, "Teleported to %s", town_name(st->x, st->z)); pop(b); msg2_t = 2.5f;
}
static bool leave_ask, store_bought(void); static int leave_row; static void leave_key(uint16_t c); static void leave_draw(void);
static void go_pick_do(void) {
    if (gp_row == 1 && gp_tax > 0) { coins -= gp_tax; settings_set("gr_coins", coins); }
    gp_on = false;
    if (state == ST_STORE || page_back == ST_STORE) store_close();
    state = ST_PLAY;
    if (gp_row == 0) { char b[48]; nav_st = gp_site; nav_on = true; snprintf(b, sizeof b, "Going to %s", town_name(gp_site.x, gp_site.z)); pop(b); msg2_t = 2.5f; }
    else teleport_to(&gp_site);
}
static void go_pick_key(uint16_t c) {   // returns to driving after either choice, Back closes the choice
    if (leave_ask) { leave_key(c); return; }
    if (c == K_UP || c == K_DOWN || c == K_W || c == K_S) gp_row ^= 1;
    else if (c == K_ESC || c == K_M || c == K_LEFT) gp_on = false;
    else if (c == K_ENTER || c == K_SPACE) {
        if (gp_row == 1 && coins < gp_tax) { char b[48]; snprintf(b, sizeof b, "Teleport Tax Needs $%d More", gp_tax - coins); pop(b); return; }   // stays open, Drive There still works
        if (store_bought()) { leave_ask = true; leave_row = 0; } else go_pick_do();   // from inside a store this leaves it
    }
}
static void go_pick_draw(void) {
    if (!gp_on) return;
    if (leave_ask) { leave_draw(); return; }
    char g1[48], b[48];   // the tax is on the Teleport row only. Driving there is free
    if (gp_tax > 0) snprintf(g1, sizeof g1, "Teleport There, $%d Tax", gp_tax); else snprintf(g1, sizeof g1, "Teleport There, No Tax");
    if (gp_tax > 0) snprintf(b, sizeof b, "Teleport tax is %d%% of your things.", gp_pct); else snprintf(b, sizeof b, "No teleport tax, nothing to carry.");
    const char *G[2] = {"Drive There, Free", g1};
    int w = text_w(F0, b); if (text_w(F0, g1) > w) w = text_w(F0, g1); w += 12; if (w < 150) w = 150;
    int x0 = RW / 2 - w / 2, y0 = RH / 2 - 30;
    fill_rect(x0 - 8, y0 - 20, x0 + w + 8, y0 + 46, rgb565(12, 12, 18));   // a solid box, so the list behind never shows through
    for (int k = 0; k < 2; k++) { draw_line(x0 - 8 + k, y0 - 20 + k, x0 + w + 8 - k, y0 - 20 + k, GOLD); draw_line(x0 - 8 + k, y0 + 46 - k, x0 + w + 8 - k, y0 + 46 - k, GOLD); draw_line(x0 - 8 + k, y0 - 20 + k, x0 - 8 + k, y0 + 46 - k, GOLD); draw_line(x0 + w + 8 - k, y0 - 20 + k, x0 + w + 8 - k, y0 + 46 - k, GOLD); }
    text_c(F0, town_name(gp_site.x, gp_site.z), RW / 2, y0 - 14, GOLD);
    for (int k = 0; k < 2; k++) { int y = y0 + k * 14; if (k == gp_row) gloss_rect(x0, y - 1, x0 + w, y + 12, sel_bar()); text_c(F0, G[k], RW / 2, y, k == 1 && gp_tax > coins ? rgb565(230, 120, 110) : k == gp_row ? GOLD : WHITE); }
    text_c(F0, b, RW / 2, y0 + 30, DIM);
}
static void nav_key(uint16_t c) {
    if (gp_on) { go_pick_key(c); return; }
    int n = nav_rows();
    if (c == K_UP || c == K_W) { if (n) nv_sel = (nv_sel + n - 1) % n; }
    else if (c == K_DOWN || c == K_S) { if (n) nv_sel = (nv_sel + 1) % n; }
    else if (c == K_ESC || c == K_M || c == K_LEFT) state = ST_MENU;
    else if ((c == K_ENTER || c == K_SPACE || c == K_RIGHT) && n) {
        char b[48];
        (void)b;
        if (nav_on && nv_sel == 0) { nav_on = false; pop("Navigator Off"); state = ST_PLAY; }
        else go_pick_open(&nv_st[nv_sel - (nav_on ? 1 : 0)]);
    }
}
static bool nav_hint(const Site *st, char *b, size_t n, uint16_t *col);
static void draw_nav(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Navigator", RW / 2, 3, GOLD);
    text_c(F0, !nv_n ? "No stores in reach." : metric() ? "Stores nearest first, distances in km." : "Stores nearest first, distances in miles.", RW / 2, 19, DIM);
    int n = nav_rows(), y0 = 34, rh = 24, vis = (RH - y0 - 14) / rh, first = nv_sel - vis / 2;
    if (first > n - vis) first = n - vis;
    if (first < 0) first = 0;
    for (int r = first; r < n && r < first + vis; r++) {
        int y = y0 + (r - first) * rh;
        bool on = r == nv_sel;
        if (on) {   // the chosen row: the bar, a gold edge all round and a gold stripe at its left, so it stands out from the colored town names
            int y1 = y + rh - 2;
            gloss_rect(6, y - 2, RW - 6, y1, sel_bar());
            fill_rect(6, y - 3, RW - 6, y - 2, GOLD); fill_rect(6, y1, RW - 6, y1 + 1, GOLD);
            fill_rect(5, y - 3, 6, y1 + 1, GOLD); fill_rect(RW - 6, y - 3, RW - 5, y1 + 1, GOLD);
            fill_rect(6, y - 2, 9, y1, GOLD);
        }
        if (nav_on && r == 0) { text(F0, "Stop Navigating", 12, y + 5, on ? GOLD : WHITE); continue; }
        const Site *st = &nv_st[r - (nav_on ? 1 : 0)];
        char b[64];
        float dx = st->x - pc.p.x, dz = st->z - pc.p.z;
        int d = (int)sqrtf(dx * dx + dz * dz);
        snprintf(b, sizeof b, "%.1f", u_far(d / 1000.0f));
        text(F0, b, RW - 12 - text_w(F0, b), y, on ? GOLD : WHITE);
        char nm[40]; snprintf(nm, sizeof nm, "%s", store_name(st->x, st->z));
        int fit = (RW - 30 - text_w(F0, b) - 12) / F0->w;
        if (fit > 0 && fit < (int)sizeof nm) nm[fit] = 0;
        text(F0, nm, 12, y, on ? GOLD : WHITE);
        rgb_t zc = ZONE_COL[st->zone];
        snprintf(b, sizeof b, "%s, %s", town_name(st->x, st->z), ZONE_NAME[st->zone]);
        text(F0, b, 12, y + 10, rgb565(CR(zc), CG(zc), CB(zc)));
        if (nav_on && st->key == nav_st.key) text(F0, "Going", RW - 12 - text_w(F0, "Going"), y + 10, rgb565(150, 230, 150));
        else {   // where to sell what you have, or else a tip about the store's trade
            char hb[64]; uint16_t hc;
            if (nav_hint(st, hb, sizeof hb, &hc)) {
                int room = (RW - 12 - (12 + text_w(F0, b) + 10)) / F0->w;
                if (room > 4 && room < (int)sizeof hb && (int)strlen(hb) > room) hb[room] = 0;
                if (room > 4) text(F0, hb, RW - 12 - text_w(F0, hb), y + 10, hc);
            }
        }
    }
    if (KEY_HINTS) text(F0, "Enter Goes   Esc Back", 10, RH - 12, DIM);
    go_pick_draw();
}
// ---------- the Found List: every prize, named once it has been found
static int f_page;
// Inventory: Collection, Found List and Rumors Heard are tabs of one page. Q and E, Tab, the shoulder buttons or the touch L and R move between them
static void inv_tabs_draw(void) {
    static const char *const TN[3] = {"Collection", "Found List", "Rumors Heard"};
    int cur = state == ST_COLL ? 0 : state == ST_FOUND ? 1 : 2, w = 0;
    for (int i = 0; i < 3; i++) w += text_w(F0, TN[i]) + (i ? 24 : 0);
    int x = RW / 2 - w / 2;
    for (int i = 0; i < 3; i++) {
        int tw = text_w(F0, TN[i]);
        text(F0, TN[i], x, 4, i == cur ? GOLD : rgb565(150, 150, 165));
        if (i == cur) fill_rect(x, 15, x + tw, 16, GOLD);
        x += tw + 24;
    }
    if (!tc_on) { const char *l = KEY_HINTS ? "Q" : "L1", *r = KEY_HINTS ? "E" : "R1"; text(F0, l, RW / 2 - w / 2 - 14 - text_w(F0, l), 4, DIM); text(F0, r, RW / 2 + w / 2 + 14, 4, DIM); }
}
static void draw_found(void) {
    darken(0, 0, RW, RH);
    int n = found_count();
    char b[48];
    inv_tabs_draw();
    int pages = (NPRIZE + 31) / 32;
    if (f_page >= pages) f_page = 0;
    for (int k = 0; k < 32; k++) {
        int i = f_page * 32 + k;
        if (i >= NPRIZE) break;
        bool got = found_has(i);
        int x = k < 16 ? 8 : RW / 2 + 4, y = 24 + (k % 16) * 13;
        char hn[40];   // not found yet: the first letter of each word, the rest as blanks, a hint of what to look for
        snprintf(hn, sizeof hn, "%s", prize_name(i));
        if (!got) for (int q = 0; hn[q]; q++) if (q > 0 && hn[q - 1] != ' ' && hn[q] != ' ' && hn[q] != '-') hn[q] = '_';
        snprintf(b, sizeof b, "%d  %s", i + 1, hn);
        text(F0, b, x, y, got ? WHITE : DIM);
    }
    if (n == NPRIZE) snprintf(b, sizeof b, "All %d found.   Page %d of %d", NPRIZE, f_page + 1, pages); else snprintf(b, sizeof b, "%d of %d found.   Page %d of %d", n, NPRIZE, f_page + 1, pages);
    text_c(F0, b, RW / 2, RH - 10, DIM);
}
static int h_page;   // Help and Tips: 0 tips, 1 the controls, 2 model credits
static void help_controls(int y0);
static void draw_help(void) {
    darken(0, 0, RW, RH);
    text_c(F1, h_page == 2 ? "Model Credits" : h_page ? "Help and Tips, Controls" : "Help and Tips", RW / 2, 4, GOLD);
    if (h_page == 0) {
        static const char *const T[] = {
            "Treasure prizes go on the Found List.",
            "Stores sell what is made near them.",
            "Far stores pay more. Other kinds of town too.",
            "Rumors tell of sales and shows that pay more.",
            "Inventory keeps every rumor you heard.",
            "The Navigator gives turn by turn directions.",
            "Teleport There skips the drive.",
            "One car, animal, building and thing from",
            "one kind of town make a set. It pays once.",
            "The house sign marks your home town.",
            "Stuck? Pick Back on the Road in the menu.",
            "The game saves by itself.",
        };
        for (int i = 0; i < (int)(sizeof T / sizeof T[0]); i++) text(F0, T[i], 10, 24 + i * 14, WHITE);
    } else if (h_page == 2) {   // the free models seen up close, CC-BY 3.0 asks for a credit
        static const char *const T[] = {
            "Animals, things, some cars and buildings use",
            "free models. CC-BY 3.0 models by Poly by",
            "Google, Danni Bittman, elkiotbear, Pixel,",
            "jeremy, madtrollstudio, alwayshasbean,",
            "Pat Siefring, toofball, Smirnoff Alexander,",
            "Sherkiz, KolosStudios, Jason Wilhelm,",
            "Jarlan Perez, Jordan Diamante, Google Data",
            "Arts Team and Quaternius. CC0 models by",
            "Quaternius, Kenney and hat_my_guy.",
            "All were reshaped and recolored.",
            "The full list is in MODEL_CREDITS.md",
            "on GitHub at wozlol/grode-road.",
            "Billboard photos: CC0, iNaturalist.",
        };
        for (int i = 0; i < (int)(sizeof T / sizeof T[0]); i++) text(F0, T[i], 10, 24 + i * 14, WHITE);
    } else help_controls(24);
    text_c(F0, KEY_HINTS ? "Left Right Page   Esc Back" : "D-pad Page   B Back", RW / 2, RH - 12, DIM);
}

// ---------- Tuning: how the car drives, nothing to earn
static int s_row;
static const char *const PRESET_NAME[NPRESET + 1] = {"Stock", "Supercar", "Muscle Car", "Tuner", "Rally", "Electric", "Hypercar", "Monster Truck", "Custom"};
static const char *const CURVE_NAME[5] = {"Low End Torque", "Even Pull", "Turbo Rush", "Electric Instant", "Truck Steady"};
static const char *const STEER_NAME[5] = {"Slow", "Easy", "Normal", "Quick", "Sharp"};
static const char *const SLIDE_NAME[4] = {"Short", "Normal", "Long", "Endless"};
static const char *const TOUGH_NAME[5] = {"Fragile", "Normal", "Tough", "Tank", "Unbreakable"};
static const char *const AIR_NAME[3] = {"Off", "Some", "Full"};
static const char *const ROCKET_NAME[4] = {"Slow", "Normal", "Fast", "Rapid"};
static const char *const TIRE_NAME[2] = {"Road", "Off Road"};
#define SROW_LOOK 3   // Paint, Pattern and Pattern Color, the same ones as on the Change Look page, of the car being driven
#define SROW_N (SROW_LOOK + TU_N + 3)   // then Preset, one row for each number, then Fly Speed and Gas Tank, which no preset changes
#define SROW_FLY (SROW_LOOK + TU_N + 1)
#define SROW_TANK (SROW_LOOK + TU_N + 2)
static const uint8_t LOOK_ROW[SROW_LOOK] = {1, 5, 6};   // where they are on the Change Look page
static void car_row_text(int r, char *b, size_t n);
static rgb_t car_row_color(int r, bool *has);
static void garage_step(int dir);
static void tune_save(void) {
    settings_set("gr_tp", tune_preset);
    for (int i = 0; i < TU_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_t%d", i); settings_set(k, tune[i]); }
}
static void tune_load(void) {
    tune_preset = settings_get("gr_tp", 0);
    if (tune_preset < 0 || tune_preset > NPRESET) tune_preset = 0;
    for (int i = 0; i < TU_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_t%d", i); int v = settings_get(k, tune[i]); tune[i] = v < 0 || v >= TU_COUNT[i] ? tune[i] : v; }
    fly_sp = settings_get("gr_flysp", 0); if (fly_sp < 0 || fly_sp >= NFLYSP) fly_sp = 0;
    if (getenv("GR_FLYSP")) fly_sp = atoi(getenv("GR_FLYSP")) % NFLYSP;   // test: this Fly Speed
}
static void shop_step(int dir) {
    if (s_row < SROW_LOOK) { int k = c_row; c_row = LOOK_ROW[s_row]; garage_step(dir); c_row = k; return; }
    if (s_row == SROW_FLY) { fly_sp = (fly_sp + dir + NFLYSP) % NFLYSP; settings_set("gr_flysp", fly_sp); return; }
    if (s_row == SROW_TANK) {   // the gas in it stays the same, up to what the new tank holds
        float gas = fuel_lvl() * TANK_X[tank_ix()];
        tank_i = (tank_ix() + dir + NTANK) % NTANK; settings_set("gr_tank", tank_i);
        if (costs_on()) fuel_put(gas / TANK_X[tank_i]);
        return;
    }
    if (s_row == SROW_LOOK) {
        int p = tune_preset >= NPRESET ? (dir > 0 ? 0 : NPRESET - 1) : (tune_preset + dir + NPRESET) % NPRESET;
        tune_preset = p;
    } else {
        int i = s_row - SROW_LOOK - 1, n = TU_COUNT[i];
        tune[i] = (tune[i] + dir + n) % n;
        tune_preset = NPRESET;
    }
    tune_apply();
    tune_save();
}
static void draw_shop(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Car Tuning", RW / 2, 4, GOLD);
    static const char *const RN[SROW_N] = {"Paint", "Pattern", "Pattern Color", "Preset", "Top Speed", "Acceleration", "Power Curve", "Grip", "Brakes", "Steering", "Handbrake Slide", "Toughness", "Air Control", "Rocket Rate", "Tires", "Fly Speed", "Gas Tank"};
    for (int r = 0; r < SROW_N; r++) {
        char v[32], b[40];
        int i = r - SROW_LOOK - 1;
        if (r < SROW_LOOK) car_row_text(LOOK_ROW[r], v, sizeof v);
        else if (r == SROW_LOOK) snprintf(v, sizeof v, "%s", PRESET_NAME[tune_preset]);
        else if (i == TU_TOP) snprintf(v, sizeof v, "%d %s", u_mph(TOP_MPH[tune[i]]), metric() ? "km/h" : "mph");
        else if (i == TU_ACC || i == TU_GRIP || i == TU_BRAKE) snprintf(v, sizeof v, "%d of %d", tune[i] + 1, TU_COUNT[i]);
        else if (i == TU_CURVE) snprintf(v, sizeof v, "%s", CURVE_NAME[tune[i]]);
        else if (i == TU_STEER) snprintf(v, sizeof v, "%s", STEER_NAME[tune[i]]);
        else if (i == TU_SLIDE) snprintf(v, sizeof v, "%s", SLIDE_NAME[tune[i]]);
        else if (i == TU_TOUGH) snprintf(v, sizeof v, "%s", TOUGH_NAME[tune[i]]);
        else if (i == TU_AIR) snprintf(v, sizeof v, "%s", AIR_NAME[tune[i]]);
        else if (i == TU_ROCKET) snprintf(v, sizeof v, "%s", ROCKET_NAME[tune[i]]);
        else if (i == TU_TIRES) snprintf(v, sizeof v, "%s", TIRE_NAME[tune[i]]);
        else if (r == SROW_TANK) { static const char *const TKN[NTANK] = {"Standard", "Large", "Huge", "Giant"}; snprintf(v, sizeof v, "%s, %.0f %s", TKN[tank_ix()], u_far(30.0f * TANK_X[tank_ix()]), u_fn()); }
        else if (fly_sp == 0) snprintf(v, sizeof v, "%d %s", u_mph(70), metric() ? "km/h" : "mph");
        else snprintf(v, sizeof v, "%s, %d %s", FLY_NAME[fly_sp], u_mph(FLY_MPH[fly_sp]), metric() ? "km/h" : "mph");
        int y = 22 + r * 12;
        uint16_t col = r == s_row ? GOLD : WHITE;
        text(F0, RN[r], 10, y, col);
        snprintf(b, sizeof b, r == s_row ? "< %s >" : "  %s", v);
        text(F0, b, 106, y, col);
        { bool has = false; rgb_t q = r < SROW_LOOK ? car_row_color(LOOK_ROW[r], &has) : 0; if (has) { fill_rect(RW - 24, y, RW - 8, y + 9, WHITE); fill_rect(RW - 23, y + 1, RW - 9, y + 8, rgb565(CR(q), CG(q), CB(q))); } }   // the color itself
    }
}

// ---------- the World page: how the land is made. Changes take effect on leaving the page.
#ifdef __EMSCRIPTEN__
enum { WR_START, WR_FIRST, WR_MAKE = WR_FIRST + WO_N, WR_SAVE, WR_LOAD, WR_DOWN, WR_UP, WR_N };
#else
enum { WR_START, WR_FIRST, WR_MAKE = WR_FIRST + WO_N, WR_SAVE, WR_LOAD, WR_N };
#endif
static char wf_msg[64];   // what saving or loading the world file did
static int w_row;
static bool world_dirty, world_remake;
static const char *const WO_NAME[WO_N] = {"Hills", "Road Curves", "Ramps", "Bridges", "Road Obstacles", "Traffic", "Scenery", "Area Size", "Saucers"};
static const char *const WO_STEP[WO_N][5] = {
    {"Flat", "Low", "Normal", "High", "Huge"}, {"Straight", "Gentle", "Normal", "Twisty", "Wild"}, {"None", "Few", "Some", "Many", "Lots"},
    {"None", "Few", "Some", "Many", "Every Crossing"}, {"None", "Few", "Some", "Many", "Lots"}, {"None", "Light", "Normal", "Busy", "Heavy"},
    {"Sparse", "Light", "Normal", "Dense", "Packed"}, {"Tiny", "Small", "Normal", "Large", "Huge"}, {"None", "Rare", "Some", "Many", "Invasion"},
};
static void world_save(void) {
    settings_set("gr_wany", wo_any_start);
    for (int i = 0; i < WO_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_w%d", i); settings_set(k, wo[i]); }
}
static void world_load(void) {
    int any = settings_get("gr_wany", -1);
    if (any < 0) { any = settings_get("gr_seed", 0) != 0; settings_set("gr_wany", any); }   // a world made before Start Area defaulted to City keeps its old start, so it does not change under the player
    wo_any_start = any != 0;
    for (int i = 0; i < WO_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_w%d", i); int v = settings_get(k, 2); wo[i] = v < 0 || v > 4 ? 2 : v; }
}
static void world_step(int dir) {
    if (w_row == WR_START) { wo_any_start = !wo_any_start; world_dirty = true; }
    else if (w_row >= WR_MAKE) return;
    else if (w_row < WR_MAKE) { int i = w_row - WR_FIRST; wo[i] = (wo[i] + dir + 5) % 5; world_dirty = true; }
    world_save();
}
static void draw_world_page(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "World", RW / 2, 2, GOLD);
    for (int r = 0; r < WR_N; r++) {
        char v[32], b[40];
        const char *name;
        if (r == WR_START) { name = "Start Area"; snprintf(v, sizeof v, "%s", wo_any_start ? "Anywhere" : "City"); }
        else if (r == WR_MAKE) { name = world_remake ? "New World Made" : "Make a New World"; v[0] = 0; }
        else if (r == WR_SAVE) { name = "Save Game"; v[0] = 0; }
        else if (r == WR_LOAD) { name = "Load Game"; v[0] = 0; }
#ifdef __EMSCRIPTEN__
        else if (r == WR_DOWN) { name = "Download Backup"; v[0] = 0; }
        else if (r == WR_UP) { name = "Upload Backup"; v[0] = 0; }
#endif
        else { name = WO_NAME[r - WR_FIRST]; snprintf(v, sizeof v, "%s", WO_STEP[r - WR_FIRST][wo[r - WR_FIRST]]); }
        int y = 20 + r * 11;
        uint16_t col = r == w_row ? GOLD : WHITE;
        text(F0, name, 6, y, col);
        if (v[0]) { snprintf(b, sizeof b, r == w_row ? "< %s >" : "  %s", v); text(F0, b, 124, y, col); }
    }
    if (wf_msg[0]) text_c(F0, wf_msg, RW / 2, RH - 14, rgb565(150, 230, 150));
#ifdef __EMSCRIPTEN__
    else text_c(F0, "Saves stay in this browser. Download a backup to keep.", RW / 2, RH - 14, DIM);
#else
    else text_c(F0, "Saved games are files in the worlds folder.", RW / 2, RH - 14, DIM);
#endif
}

// ---------- the map, drawn a few rows at a time so the screen answers at once
static uint16_t *map_img;
static float map_cx, map_cz, map_mpp = 8;
static int map_row = 9999;   // past the last row: nothing left to draw
static rgb_t map_color(float x, float z) {
    static const rgb_t BC[NB] = {C3(150, 150, 146), C3(96, 126, 80), C3(222, 206, 154), C3(130, 176, 80), C3(222, 172, 112), C3(52, 98, 54)};
    BMix m;
    biome_mix(x, z, &m);
    float b = base_h(x, z, &m);
    if (b < -0.5f && road_dist(x, z, NULL) > 12) return b < -6 ? C3(30, 84, 140) : C3(46, 112, 168);
    rgb_t c = BC[m.dom];
    if (m.p.ridge > 20) { float e = clampf(m.p.ridge * 0.5f * (0.5f + 0.5f * fbm2(x * (1 / 300.0f), z * (1 / 300.0f), 2, wseed + 31)) / 60, 0, 1); c = cmix(c, C3(150, 140, 130), e); }
    return c;
}
static Site map_st[300];
static int map_ns;
static float map_scx, map_scz;   // where the store list was found from
static void map_stores(void) {
    float R = fminf(RW * 0.5f * map_mpp * 1.3f, 9000);
    map_ns = store_near(map_cx, map_cz, R, map_st, 300);
    map_scx = map_cx; map_scz = map_cz;
}
static void map_refresh(void) { map_row = 0; map_stores(); }   // drawn again from the top, a few rows a frame
static void map_open(void) { map_cx = pc.p.x; map_cz = pc.p.z; map_refresh(); }
static void map_px(int x, int row) {   // one 2 by 2 dot of the land
    float wx = map_cx + (x - RW / 2) * map_mpp, wz = map_cz - (row - RH / 2) * map_mpp;
    uint16_t c = c565(map_color(wx, wz));
    for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) map_img[(row + dy) * RW + x + dx] = c;
}
// Moving around: the picture slides and only the strip that comes into view is worked out, so it follows the D-pad at once
static void map_shift(int sx, int sy) {   // in screen dots, even numbers. Positive moves the view right and down
    map_cx += sx * map_mpp; map_cz -= sy * map_mpp;
    int valid = map_row > RH ? RH : map_row;
    if (sy > 0) { if (sy < valid) memmove(map_img, map_img + sy * RW, (size_t)(valid - sy) * RW * 2); valid = valid - sy < 0 ? 0 : valid - sy; }
    else if (sy < 0) {
        int d = -sy, keep = valid + d > RH ? RH - d : valid;
        if (keep > 0) memmove(map_img + d * RW, map_img, (size_t)keep * RW * 2);
        valid = keep + d > RH ? RH : keep + d;
        for (int r = 0; r < d && r < RH; r += 2) for (int x = 0; x < RW; x += 2) map_px(x, r);
    }
    if (sx) for (int r = 0; r < valid; r++) {
        uint16_t *row = map_img + r * RW;
        if (sx > 0 && sx < RW) memmove(row, row + sx, (size_t)(RW - sx) * 2);
        else if (sx < 0 && -sx < RW) memmove(row - sx, row, (size_t)(RW + sx) * 2);
    }
    if (sx) for (int r = 0; r < valid; r += 2) { if (sx > 0) for (int x = RW - sx; x < RW; x += 2) map_px(x, r); else for (int x = 0; x < -sx; x += 2) map_px(x, r); }
    map_row = valid;
    float mx = map_cx - map_scx, mz = map_cz - map_scz;
    if (mx * mx + mz * mz > (RW * map_mpp * 0.3f) * (RW * map_mpp * 0.3f)) map_stores();
}
static void map_pan(float dt) {   // held arrows or W A S D move the view, faster the longer they are held
    static float fx, fy, held;
    float vx = (kdown(K_RIGHT) || kdown(K_D) ? 1.0f : 0) - (kdown(K_LEFT) || kdown(K_A) ? 1.0f : 0);
    float vy = (kdown(K_DOWN) || kdown(K_S) ? 1.0f : 0) - (kdown(K_UP) || kdown(K_W) ? 1.0f : 0);
    if (!vx && !vy) { held = 0; fx = fy = 0; return; }
    held += dt;
    float sp = 70 + 160 * fminf(1, held);   // dots a second
    fx += vx * sp * dt; fy += vy * sp * dt;
    int sx = (int)fx / 2 * 2, sy = (int)fy / 2 * 2;
    if (!sx && !sy) return;
    fx -= sx; fy -= sy;
    map_shift(sx, sy);
}
static void map_work(int rows) {
    for (int k = 0; k < rows && map_row < RH; k++, map_row += 2) {
        for (int x = 0; x < RW; x += 2) {
            float wx = map_cx + (x - RW / 2) * map_mpp, wz = map_cz - (map_row - RH / 2) * map_mpp;
            uint16_t c = c565(map_color(wx, wz));
            for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) map_img[(map_row + dy) * RW + x + dx] = c;
        }
    }
}
static inline void map_xy(float wx, float wz, float *sx, float *sy) { *sx = RW / 2 + (wx - map_cx) / map_mpp; *sy = RH / 2 - (wz - map_cz) / map_mpp; }
static void draw_map(void) {
    if (nav_on && !nn.ok) nav_update(0);
    memcpy(fb, map_img, (size_t)RW * map_row * 2);
    if (map_row < RH) fill_rect(0, map_row, RW, RH, rgb565(20, 24, 30));
    // roads
    float half = RW / 2 * map_mpp + 50;
    uint16_t rc = rgb565(60, 60, 64);
    int k0 = (int)floorf((map_cx - half) / NS_SP + 0.5f) - 1, k1 = (int)floorf((map_cx + half) / NS_SP + 0.5f) + 1;
    for (int k = k0; k <= k1; k++) {
        float px = 0, py = 0;
        for (int i = 0; i <= 44; i++) {
            float z = map_cz - RH / 2 * map_mpp - 40 + i * (RH * map_mpp + 80) / 44.0f, sx, sy;
            map_xy(ns_x(k, z), z, &sx, &sy);
            if (i) { draw_line(px, py, sx, sy, rc); draw_line(px + 1, py, sx + 1, sy, rc); }
            px = sx; py = sy;
        }
    }
    int j0 = (int)floorf((map_cz - half) / EW_SP + 0.5f) - 1, j1 = (int)floorf((map_cz + half) / EW_SP + 0.5f) + 1;
    for (int j = j0; j <= j1; j++) {
        float px = 0, py = 0;
        for (int i = 0; i <= 56; i++) {
            float x = map_cx - RW / 2 * map_mpp - 40 + i * (RW * map_mpp + 80) / 56.0f, sx, sy;
            map_xy(x, ew_z(j, x), &sx, &sy);
            if (i) { draw_line(px, py, sx, sy, rc); draw_line(px, py + 1, sx, sy + 1, rc); }
            px = sx; py = sy;
        }
    }
    for (int ix = (int)floorf((map_cx - half) / BCELL); ix <= (int)ceilf((map_cx + half) / BCELL); ix++) for (int iz = (int)floorf((map_cz - half) / BCELL); iz <= (int)ceilf((map_cz + half) / BCELL); iz++) {   // beltways, wider, and diagonals
        const XCity *c = xcity_at(ix, iz);
        for (int w = 0; w < 5; w++) if (xr_has(c, w)) {
            float px = 0, py = 0, lo = xr_lo(c, w), hi = xr_hi(c, w);
            for (int i = 0; i <= 28; i++) {
                float s = lo + (hi - lo) * i / 28, sl, v = xr_eval(c, w, s, &sl), sx, sy;
                map_xy(xr_axis(w) == 4 ? v : s, xr_axis(w) == 4 ? s : v, &sx, &sy);
                if (i && (sx > -40 || px > -40) && (sx < RW + 40 || px < RW + 40) && (sy > -40 || py > -40) && (sy < RH + 40 || py < RH + 40)) { draw_line(px, py, sx, sy, rc); draw_line(px + 1, py, sx + 1, sy, rc); if (w < 4) draw_line(px, py + 1, sx, sy + 1, rc); }
                px = sx; py = sy;
            }
        }
    }
    if (nav_on && nn.ok) {   // the way to go, a bright line with a dark edge over the roads
        for (int pass = 0; pass < 2; pass++) {
            float px, py; map_xy(pc.p.x, pc.p.z, &px, &py);
            for (int i = rt_at + 1; i < rtn; i++) {
                float sx, sy; map_xy(rt[i].x, rt[i].z, &sx, &sy);
                if (i < rtn - 1 && fabsf(sx - px) + fabsf(sy - py) < 3) continue;
                if ((sx > -20 || px > -20) && (sx < RW + 20 || px < RW + 20) && (sy > -20 || py > -20) && (sy < RH + 20 || py < RH + 20)) {
                    if (!pass) for (int k = -1; k <= 2; k++) { draw_line(px + k, py - 1, sx + k, sy - 1, rgb565(20, 40, 60)); draw_line(px + k, py + 2, sx + k, sy + 2, rgb565(20, 40, 60)); }
                    else { uint16_t c = rgb565(90, 215, 255); draw_line(px, py, sx, sy, c); draw_line(px + 1, py, sx + 1, sy, c); draw_line(px, py + 1, sx, sy + 1, c); }
                }
                px = sx; py = sy;
            }
        }
    }
    uint16_t lc = rgb565(235, 235, 225);
    if (NS_SP / map_mpp > 110) for (int k = k0; k <= k1; k++) {   // road names, when zoomed in far enough that they have room
        float y = RH * (0.22f + 0.5f * (float)(((k % 3) + 3) % 3) / 3), z = map_cz - (y - RH / 2) * map_mpp, sx, sy;
        map_xy(ns_x(k, z), z, &sx, &sy);
        const char *nm = road_name(0, k);
        if (sx > 4 && sx + 6 + text_w(F0, nm) < RW - 4) text(F0, nm, (int)sx + 5, (int)sy - 6, lc);
    }
    if (EW_SP / map_mpp > 60) for (int j = j0; j <= j1; j++) {
        float x0s = RW * (0.08f + 0.55f * (float)(((j % 3) + 3) % 3) / 3), x = map_cx + (x0s - RW / 2) * map_mpp, sx, sy;
        map_xy(x, ew_z(j, x), &sx, &sy);
        const char *nm = road_name(1, j);
        if (sy > 14 && sy < RH - 20) text(F0, nm, (int)sx, (int)sy - 14, lc);
    }
    if (EW_SP / map_mpp > 60) for (int ix = (int)floorf((map_cx - half) / BCELL); ix <= (int)ceilf((map_cx + half) / BCELL); ix++) for (int iz = (int)floorf((map_cz - half) / BCELL); iz <= (int)ceilf((map_cz + half) / BCELL); iz++) {
        const XCity *c = xcity_at(ix, iz);
        for (int w = 0; w < 5; w += w ? 3 : 1) if (w != 1 && xr_has(c, w)) {   // one name for each beltway, one for each diagonal
            float s = (xr_lo(c, w) + xr_hi(c, w)) * 0.5f, sl, x = xr_eval(c, w, s, &sl), sx, sy; map_xy(x, s, &sx, &sy);
            const char *nm = road_name(4, xr_idx(ix, iz, w));
            if (sx + 6 + text_w(F0, nm) >= RW - 4) sx -= text_w(F0, nm) + 10;   // no room on the right: on the left of it
            if (sx > 4 && sx + 6 + text_w(F0, nm) < RW - 4 && sy > 14 && sy < RH - 20) text(F0, nm, (int)sx + 5, (int)sy - 6, lc);
        }
    }
    char b[56];
    for (int i = 0; i < map_ns; i++) {   // stores, a small house in their zone's color
        float sx, sy;
        map_xy(map_st[i].x, map_st[i].z, &sx, &sy);
        if (sx < 3 || sx > RW - 4 || sy < 3 || sy > RH - 4) continue;
        rgb_t zc = ZONE_COL[map_st[i].zone];
        uint16_t col = rgb565(CR(zc), CG(zc), CB(zc));
        fill_rect((int)sx - 3, (int)sy - 1, (int)sx + 4, (int)sy + 4, 0);
        fill_rect((int)sx - 2, (int)sy, (int)sx + 3, (int)sy + 3, col);
        fill_tri_flat(sx - 4, sy, sx + 4, sy, sx, sy - 4, col);
        if (map_mpp <= 12) { const char *tn = town_name(map_st[i].x, map_st[i].z); text_c(F0, tn, (int)sx, (int)sy + 5, col); }   // its town's name under it
    }
    if (chest.on) {   // the treasure: a big gold star that pulses, only where it is on the map, no pointer from the edge
        float sx, sy;
        map_xy(chest.p.x, chest.p.z, &sx, &sy);
        if (sx > 6 && sx < RW - 7 && sy > 6 && sy < RH - 7) {
            float r = 7 + 2 * sinf(game_t * 5);
            uint16_t gc = rgb565(255, 220, 60), ring = rgb565(255, 255, 200);
            for (int k = 0; k < 5; k++) {
                float a = k * 1.2566f - 1.5708f, a2 = a + 0.6283f, a3 = a - 0.6283f;
                fill_tri_flat(sx + cosf(a) * r, sy + sinf(a) * r, sx + cosf(a2) * r * 0.42f, sy + sinf(a2) * r * 0.42f, sx + cosf(a3) * r * 0.42f, sy + sinf(a3) * r * 0.42f, gc);
            }
            fill_rect((int)sx - 2, (int)sy - 2, (int)sx + 3, (int)sy + 3, gc);
            for (int k = 0; k < 16; k++) { float a = k * 0.3927f + game_t; int px = (int)(sx + cosf(a) * (r + 4)), py = (int)(sy + sinf(a) * (r + 4)); fill_rect(px, py, px + 1, py + 1, ring); }
        }
    }
    if (nav_on) {   // where the Navigator is going: a ring round that store
        float sx, sy;
        map_xy(nav_st.x, nav_st.z, &sx, &sy);
        if (sx > -10 && sx < RW + 10 && sy > -10 && sy < RH + 10) for (int k = 0; k < 20; k++) { float a = k * 0.314f + game_t * 2; int qx = (int)(sx + cosf(a) * 9), qy = (int)(sy + sinf(a) * 9); fill_rect(qx, qy, qx + 2, qy + 2, GOLD); }
    }
    float px, py;
    map_xy(pc.p.x, pc.p.z, &px, &py);
    if (px > 2 && px < RW - 3 && py > 2 && py < RH - 3) draw_arrow((int)px, (int)py, pc.yaw, 5, WHITE);
    else {   // the car is off the map: an arrow at the edge points back to it
        float ax = px - RW / 2, ay = py - RH / 2, k = fminf((RW / 2 - 10) / fmaxf(fabsf(ax), 1), (RH / 2 - 14) / fmaxf(fabsf(ay), 1));
        draw_arrow((int)(RW / 2 + ax * k), (int)(RH / 2 + ay * k), atan2f(ax, -ay), 5, WHITE);
    }
    fill_rect(RW / 2 - 3, RH / 2, RW / 2 + 4, RH / 2 + 1, rgb565(235, 235, 225)); fill_rect(RW / 2, RH / 2 - 3, RW / 2 + 1, RH / 2 + 4, rgb565(235, 235, 225));   // a small cross in the middle
    if (nav_on && nn.ok) {   // the next step and the trip, in the corner
        char l1[72], l2[72], d[16], t[16];
        nav_dist(d, sizeof d, nn.dist); nav_dist(t, sizeof t, nn.trip);
        if (nn.kind == NK_BACK) snprintf(l1, sizeof l1, "%s %s", nav_verb(), nn.road); else snprintf(l1, sizeof l1, "%s, %s %s", d, nav_verb(), nn.road); snprintf(l2, sizeof l2, "Trip %s, %d min", t, nn.mins);
        road_fit(l1, (RW - 12) / F0->w);
        int w = text_w(F0, l1) > text_w(F0, l2) ? text_w(F0, l1) : text_w(F0, l2);
        darken(0, 15, w + 9, 41); darken(0, 15, w + 9, 41);
        text(F0, l1, 4, 16, WHITE); text(F0, l2, 4, 28, rgb565(90, 215, 255));
    }
    text(F0, "Map", 4, 3, WHITE);
    snprintf(b, sizeof b, KEY_HINTS ? "Arrows Move  + - Zoom  Enter Car  Esc Back" : tc_on ? "D-pad Move   + - Zoom   A Car   B Back" : "D-pad Move   L R Zoom   A Car");
    text(F0, b, 4, RH - 14, WHITE);
}
