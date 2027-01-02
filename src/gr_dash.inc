// The dashboard, seen from the driver's seat in the Dash view. Included by gr_ui.inc.
// A dash is one row of DASH: its colors and the parts it is made of. Each part draws itself in the box it is given, so another dash
// is another row with other colors, other parts or other places. car_dash() picks the row for the car being driven.
typedef struct { int x, y, w, h; } DBox;
typedef struct DashStyle DashStyle;
typedef void (*DashPart)(const DashStyle *D, DBox b);
struct DashStyle {
    const char *name;
    rgb_t body, edge, face, ink, ink2, ghost, warn, rim;   // the panel, the line along its top, the dark glass, lit numbers, lit bars, unlit parts, red, the wheel
    int height, hump;      // of the panel, and how much it rises over the gauges
    DashPart gauges, screen, wheel;
};
static float dash_in, dash_turn;   // 0 out of sight to 1 in place. How far the wheel is turned, -1 to 1
static float dash_clip;             // the wheel goes behind the screen, right of here
static inline uint16_t d565(rgb_t c) { return rgb565(CR(c), CG(c), CB(c)); }
static void dash_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c) {   // sharp while driving, under the rows of the menu when paused
#ifdef SDLGL
    if (state == ST_PLAY) { gl_hud_tri(x0, y0, x1, y1, x2, y2, c); return; }
#endif
    fill_tri_flat(x0, y0, x1, y1, x2, y2, c);
}
static void dash_quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, uint16_t c) { dash_tri(ax, ay, bx, by, cx, cy, c); dash_tri(ax, ay, cx, cy, dx, dy, c); }
static void dash_arrow(float cx, float cy, float ang, float L, uint16_t c) {   // a notched arrowhead
    float s = sinf(ang), k = cosf(ang), tx = cx + s * L, ty = cy - k * L, nx = cx - s * L * 0.3f, ny = cy + k * L * 0.3f;
    dash_tri(tx, ty, cx - s * L * 0.8f - k * L * 0.75f, cy + k * L * 0.8f - s * L * 0.75f, nx, ny, c);
    dash_tri(tx, ty, nx, ny, cx - s * L * 0.8f + k * L * 0.75f, cy + k * L * 0.8f + s * L * 0.75f, c);
}
// The picture for the next step in a square of side s: a bent arrow for a turn, a U for turning around, a pin for the store.
static void turn_icon(float x, float y, float s, uint16_t c) {
    float t = s * 0.16f;   // half the width of the line
    if (nn.kind == NK_HEAD) { dash_arrow(x + s * 0.5f, y + s * 0.5f, nn.ang, s * 0.5f, c); return; }
    if (nn.kind == NK_ARRIVE) {   // a pin
        float cx = x + s * 0.5f, cy = y + s * 0.36f, r = s * 0.34f;
        for (int i = 0; i < 12; i++) { float a = i * 0.5236f, b = a + 0.5236f; dash_quad(cx + cosf(a) * r, cy + sinf(a) * r, cx + cosf(b) * r, cy + sinf(b) * r, cx + cosf(b) * r * 0.4f, cy + sinf(b) * r * 0.4f, cx + cosf(a) * r * 0.4f, cy + sinf(a) * r * 0.4f, c); }
        dash_tri(cx - r * 0.86f, cy + r * 0.5f, cx + r * 0.86f, cy + r * 0.5f, cx, y + s, c);
        return;
    }
    float m = nn.kind == NK_LEFT ? -1.0f : 1.0f, cx = x + s * 0.5f;
#define TX(u) (cx + m * (u) * s)
#define TY(v) (y + (v) * s)
#define TQ(u0, v0, u1, v1) dash_quad(TX(u0), TY(v0), TX(u1), TY(v0), TX(u1), TY(v1), TX(u0), TY(v1), c)
    float w = t / s;
    if (nn.kind == NK_BACK) {
        TQ(-0.36f, 0.12f, -0.36f + 2 * w, 1.0f); TQ(-0.36f, 0.12f, 0.36f, 0.12f + 2 * w); TQ(0.36f - 2 * w, 0.12f, 0.36f, 0.6f);
        dash_tri(TX(0.36f - w - 0.28f), TY(0.58f), TX(0.36f - w + 0.28f), TY(0.58f), TX(0.36f - w), TY(0.95f), c);
    } else {
        TQ(-0.36f, 0.3f, -0.36f + 2 * w, 1.0f); TQ(-0.36f, 0.3f, 0.15f, 0.3f + 2 * w);
        dash_tri(TX(0.12f), TY(0.3f + w - 0.3f), TX(0.5f), TY(0.3f + w), TX(0.12f), TY(0.3f + w + 0.3f), c);
    }
#undef TQ
#undef TX
#undef TY
}
// ---------- parts
static const char *cash_k(void) {   // the money in a few letters: $950, $472k, $1.5M. Cut short, never up, so it never shows more than there is
    static char b[16];
    int v = abs(coins);
    const char *m = coins < 0 ? "-" : "";
    if (v > 999999) snprintf(b, sizeof b, "%s$%d.%dM", m, v / 1000000, v / 100000 % 10);
    else if (v > 999) snprintf(b, sizeof b, "%s$%dk", m, v / 1000);
    else snprintf(b, sizeof b, "%s$%d", m, v);
    return b;
}
static uint16_t cash_col(void) { return coins < 0 ? rgb565(240, 110, 100) : rgb565(150, 230, 150); }
static bool alt_on(void) { return !pc.dead && (fly.on || fly_fall) && !ufo_holds(); }
static const char *alt_n(void) { return metric() ? "M" : "FT"; }
static int alt_now(void) { float h = (pc.p.y - floor_at(pc.p.x, pc.p.z, -1e6f)) * (metric() ? 1 : 3.281f); return h > 0 ? (int)(h + 0.5f) : 0; }   // above the land or water, not above roofs and bridges
static void seg_digit(int x, int y, int d, uint16_t on, uint16_t off) {   // one lit number of seven bars, 11 by 19
    static const uint8_t S[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    static const int8_t B[7][4] = {{2, 0, 9, 2}, {9, 1, 11, 9}, {9, 10, 11, 18}, {2, 17, 9, 19}, {0, 10, 2, 18}, {0, 1, 2, 9}, {2, 8, 9, 10}};
    for (int k = 0; k < 7; k++) { bool lit = d >= 0 && (S[d] >> k & 1); fill_rect(x + B[k][0], y + B[k][1], x + B[k][2], y + B[k][3], lit ? on : off); }
}
static void dash_bar(const DashStyle *D, int x, int y, float v, const char *name, int side, rgb_t c) {   // ten small blocks and the name under them, at the left end, the middle or the right end
    int on = (int)ceilf(clampf(v, 0, 1) * 10 - 0.01f);
    bool blink = v <= 0.15f && ((int)(game_t * 3) & 1);
    for (int i = 0; i < 10; i++) fill_rect(x + i * 5, y, x + i * 5 + 4, y + 5, d565(i < on ? (v <= 0.25f ? D->warn : c) : D->ghost));
    text(F0, name, x + (49 - text_w(F0, name)) * (side + 1) / 2, y + 5, blink ? d565(D->warn) : rgb565(170, 178, 186));
}
static void gauges_digital(const DashStyle *D, DBox b) {   // lit numbers under an arc of lights, then the car's health and its gas
    int cx = b.x + b.w / 2, mph = u_speed(pc.spd);
    float cy = b.y + b.h + 16, top = u_mph(fly.on ? 600 : 160), f = clampf(mph / top, 0, 1);
    for (int i = 0; i < 25; i++) {   // the arc fills with speed
        float a = (-58 + i * 4.83f) * DEG, a1 = a + 3.4f * DEG, r0 = 66, r1 = 72;
        rgb_t c = f * 25 > i + 0.02f ? (i > 20 ? D->warn : i > 14 ? D->ink2 : D->ink) : D->ghost;
        dash_quad(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * r1, cy - cosf(a) * r1, cx + sinf(a1) * r1, cy - cosf(a1) * r1, cx + sinf(a1) * r0, cy - cosf(a1) * r0, d565(c));
    }
    int nd = mph > 999 ? 4 : 3, x = cx - (nd * 14 - 1 + text_w(F0, u_sn())) / 2, v = mph > 9999 ? 9999 : mph, y = b.y + 15;
    for (int k = nd - 1, p = v; k >= 0; k--, p /= 10) seg_digit(x + k * 14, y, p || k == nd - 1 ? p % 10 : -1, d565(D->ink), d565(D->ghost));
    text(F0, u_sn(), x + nd * 14, y + 8, alt_on() && pc.cruise ? d565(D->ink2) : rgb565(170, 178, 186));   // flying, the unit lights up for Cruise, since the altitude has the lamp's place
    const char *lamp = ufo_holds() ? "Saucer" : hand_on ? "Brake" : pc.cruise ? "Cruise" : NULL;   // one lamp on the bottom row: between Gas and Car, or right of Car when gas is free
    if (alt_on()) {
        char s[16]; snprintf(s, sizeof s, "%d", alt_now());
        int w = text_w(F0, s), ax = (costs_on() ? cx + 1 : cx + 40) - (w + 3 + text_w(F0, alt_n())) / 2, ay = b.y + b.h - 14;
        text(F0, s, ax, ay, d565(D->ink)); text(F0, alt_n(), ax + w + 3, ay, rgb565(170, 178, 186));
    } else if (lamp) text(F0, lamp, costs_on() ? cx - text_w(F0, lamp) / 2 + 1 : cx + 22, b.y + b.h - 14, d565(hand_on && !ufo_holds() ? D->warn : D->ink2));
    if (costs_on()) { dash_bar(D, cx - 54, b.y + b.h - 19, fuel_lvl(), "Gas", -1, D->ink2); dash_bar(D, cx + 5, b.y + b.h - 19, pc.hp / 100, "Car", 1, D->ink); }
    else dash_bar(D, cx - 25, b.y + b.h - 19, pc.hp / 100, "Car", 0, D->ink);
}
static void screen_nav(const DashStyle *D, DBox b) {   // directions while the Navigator is on, else the four nearest stores and the road
    char s[48];
    int x = b.x + 4, y = b.y + 2, w = b.w - 8, ch = w / F0->w;
    uint16_t ink = d565(D->ink), dim = rgb565(170, 178, 186);
    if (nav_on) {
        float dx = nav_st.x - pc.p.x, dz = nav_st.z - pc.p.z, m = sqrtf(dx * dx + dz * dz);
        uint16_t zc = d565(ZONE_COL[nav_st.zone]);
        snprintf(s, sizeof s, "%.1f", u_far(m / 1000));   // straight there, as the raven flies
        int sw = text_w(F0, s);
        text(F0, s, b.x + b.w - 4 - sw, y + 2, zc);
        dash_arrow(b.x + b.w - 11 - sw, y + 9, wrap_pi(atan2f(dx, dz) - pc.yaw), 6, zc);
        if (nn.ok) {
            turn_icon(x, y + 1, 18, ink);
            nav_next(s, sizeof s); if (nn.kind == NK_BACK) text(F0, s, x + 23, y + 4, WHITE); else text(F1, s, x + 23, y + 2, WHITE);
            snprintf(s, sizeof s, "%s", nn.road); road_fit(s, ch); text(F0, s, x, y + 20, ink);
            char t[24]; nav_dist(t, sizeof t, nn.trip); snprintf(s, sizeof s, "Trip %s, %d min", t, nn.mins);
            if ((int)strlen(s) > ch) snprintf(s, sizeof s, "%s, %d min", t, nn.mins);
            text(F0, s, x, y + 31, dim);
        }
        if (state == ST_MENU) return;   // the build number sits there on the pause menu
        snprintf(s, sizeof s, "%s", nn.ok && nn.kind == NK_ARRIVE ? town_name(nav_st.x, nav_st.z) : store_name(nav_st.x, nav_st.z)); road_fit(s, ch - (int)strlen(cash_k()) - 1); text(F0, s, x, y + 42, zc);
        text(F0, cash_k(), b.x + b.w - 4 - text_w(F0, cash_k()), y + 42, cash_col());   // the other lines are full
        return;
    }
    for (int k = 0; k < near_n; k++) {
        float dx = near_st[k].x - pc.p.x, dz = near_st[k].z - pc.p.z;
        uint16_t zc = d565(ZONE_COL[near_st[k].zone]);
        int px = x + (k & 1) * (w / 2), py = y + (k >> 1) * 15;
        dash_arrow(px + 7, py + 8, wrap_pi(atan2f(dx, dz) - pc.yaw), 6, zc);
        snprintf(s, sizeof s, "%.1f %s", u_far(sqrtf(dx * dx + dz * dz) / 1000), u_fn()); text(F0, s, px + 17, py + 2, zc);
    }
    text_c(F0, cash_k(), b.x + b.w / 2, y + 30, cash_col());   // the money, between the stores and the road
    static const char *const CP[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    const char *c = CP[(int)floorf(pc.yaw / (PI_F / 4) + 0.5f + 800) & 7];
    text(F0, c, b.x + b.w - 4 - text_w(F0, c), y + 42, WHITE);
    snprintf(s, sizeof s, "%s", road_now()); road_fit(s, ch - 3); text(F0, s[0] ? s : "Off Road", x, y + 42, s[0] ? ink : dim);
}
static void wheel_thin(const DashStyle *D, DBox b) {   // the top of a thin wheel around the gauges, with a mark that shows how far it is turned
    float cx = b.x + b.w / 2, cy = b.y + b.h + 16, r0 = 76, r1 = 82, tn = dash_turn * 75 * DEG;
    uint16_t c = d565(D->rim), hi = d565(cmix(D->rim, C3(255, 255, 255), 0.22f)), mk = d565(D->ink2);
    for (int i = 0; i < 36; i++) {
        float a = (-90 + i * 5) * DEG, a1 = a + 5 * DEG;
        if (cx + sinf(a1) * r1 > dash_clip && cy - cosf(a1) * r1 > b.y) break;
        dash_quad(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * r1, cy - cosf(a) * r1, cx + sinf(a1) * r1, cy - cosf(a1) * r1, cx + sinf(a1) * r0, cy - cosf(a1) * r0, c);
        dash_quad(cx + sinf(a) * (r1 - 1.6f), cy - cosf(a) * (r1 - 1.6f), cx + sinf(a) * r1, cy - cosf(a) * r1, cx + sinf(a1) * r1, cy - cosf(a1) * r1, cx + sinf(a1) * (r1 - 1.6f), cy - cosf(a1) * (r1 - 1.6f), hi);
    }
    float a = tn - 3 * DEG, a1 = tn + 3 * DEG;
    dash_quad(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * r1, cy - cosf(a) * r1, cx + sinf(a1) * r1, cy - cosf(a1) * r1, cx + sinf(a1) * r0, cy - cosf(a1) * r0, mk);
}
// ---------- the dashes
static const DashStyle DASH[] = {
    {"Retro", C3(30, 31, 38), C3(96, 100, 116), C3(8, 12, 18), C3(110, 240, 215), C3(255, 176, 66), C3(24, 34, 40), C3(255, 78, 66), C3(20, 20, 25), 62, 10, gauges_digital, screen_nav, wheel_thin},
};
static const DashStyle *car_dash(void) { return &DASH[0]; }   // one dash for every car for now
static bool dash_on(void) { return dash_in > 0.02f; }
#ifdef SDLGL
static bool tc_on;
static bool dash_touch(void) { return tc_on; }
static bool touch_on(void) { return tc_on; }
#else
static bool dash_touch(void) { return false; }
static bool touch_on(void) { return false; }
#endif
static void dash_draw(void) {
    if (!dash_on()) return;
    const DashStyle *D = car_dash();
    int push = (int)((1 - smooth01(dash_in)) * (D->height + D->hump + 24)), top = RH - D->height + push;
    int gw = 156, gx0 = RW / 4 + 3 - gw / 2, sx = RW / 2 + 5;
    if (gx0 < 0) gx0 = -20;   // a square screen: the wheel runs off the left and behind the screen, the gauges still fit
    if (sx < gx0 + gw + 3) sx = gx0 + (gx0 < 0 ? 140 : gw + 3);
    dash_clip = sx - 2;
    int sw = RW - 6 - sx; if (sw > 150) sw = 150;
    const bool scr = !dash_touch();
    if (!scr) { gx0 = (int)(RW * 0.42f) - gw / 2; dash_clip = RW; }   // touch buttons sit on the right: the gauges move to the middle and the directions go to the top
    float hc = gx0 + gw / 2, night = 1 - 0.45f * lamp_f;
    rgb_t body = cscale(D->body, night), edge = cscale(D->edge, night);
    for (int x = 0; x < RW; x++) {   // the panel: flat, rising in one smooth curve over the gauges, a light line along its top
        float u = fabsf(x - hc) / 96;
        int y = top - (u < 1 ? (int)(D->hump * (0.5f + 0.5f * cosf(u * PI_F)) + 0.5f) : 0);
        for (int k = y < 0 ? 0 : y; k < RH; k++) fb[k * RW + x] = d565(k == y ? edge : k < y + 5 ? cmix(edge, body, 0.55f + (k - y) * 0.11f) : body);
    }
    DBox g = {gx0, RH - 60 + push, gw, 60}, s = {sx, RH - 58 + push, sw, 56};
    if (scr) {
    fill_rect(s.x - 1, s.y, s.x + s.w + 1, s.y + s.h, d565(edge)); fill_rect(s.x, s.y - 1, s.x + s.w, s.y + s.h + 1, d565(edge));   // the screen, soft corners
    fill_rect(s.x, s.y, s.x + s.w, s.y + s.h, d565(D->face));
    }
    if (push > 40) return;
    D->gauges(D, g); if (scr) D->screen(D, s); D->wheel(D, g);
    if (!scr) text(F0, cash_k(), 5, RH - 14 + push, cash_col());   // no screen with touch buttons: the empty left corner
}
