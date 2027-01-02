// Start up, keys, one frame, the sending task for the cyberdeck, and a test run for a computer that writes pictures.
// Included by groderoad.c.

// The spot: the world number, where the car is and which way it faces, the time of day and the drive's mayhem.
// Kept every 15 seconds of driving, on going into and out of a store, on pausing, on leaving, on power off, and on the web when the tab is hidden or closed.
static float spot_timer;
static int tp_row;   // the row chosen on the Touch Controls page
static void touch_page_key(uint16_t c);
static void draw_touch_page(void);
static void touch_draw(void);
static void spot_save(void) {
    if (getenv("GR_SPOTLOG")) SDL_Log("spot save: driving %d at %.0f %.0f", driving, pc.p.x, pc.p.z);
    if (!driving) return;   // not driven since the start, the spot kept before stays
    spot_timer = 0;
    settings_set("gr_px", (int32_t)lrintf(pc.p.x * 10));
    settings_set("gr_pz", (int32_t)lrintf(pc.p.z * 10));
    settings_set("gr_pyt", (int32_t)lrintf((wrap_pi(pc.yaw) + PI_F) * 1000) * 100000 + (int32_t)(tod * 99999));
    settings_set("gr_pmh", mayhem);
    settings_set("gr_pseed", (int32_t)wseed);
}
static void spot_load(void) {
    have_spot = false;
    if (settings_get("gr_pseed", 0) != (int32_t)wseed) return;
    int32_t yt = settings_get("gr_pyt", 0);
    spot_p = V3(settings_get("gr_px", 0) / 10.0f, 0, settings_get("gr_pz", 0) / 10.0f);
    spot_yaw = (yt / 100000) / 1000.0f - PI_F;
    spot_mh = settings_get("gr_pmh", 0);
    if (sk[SK_DAYLEN] != 0) tod = (yt % 100000) / 99999.0f;   // a stopped clock keeps its own hour
    have_spot = true;
    if (getenv("GR_SPOTLOG")) SDL_Log("spot load: %.0f %.0f", spot_p.x, spot_p.z);
}
static void save_all(void) {
    sale_final();   // a sale still showing its Undo choice is kept
    spot_save();
    if (mayhem > best_mayhem) { best_mayhem = mayhem; settings_set("gr_best", best_mayhem); }
    settings_set("gr_coins", coins);
    spec_save();
}
#if defined(SDLGL)
static bool sdl_quit;
static void platform_exit(void) { save_all(); sdl_quit = true; }
#elif !defined(HOST)
static void platform_exit(void) { save_all(); display_busy_mark(); if (!app_switch("terminal")) launcher_guard_go_loader(); }
#else
static bool host_exit;
static void platform_exit(void) { host_exit = true; }
#endif

static int start_mix(void) {   // how many kinds of town the four stores nearest the start are
    static Site ss[300];
    float x = ns_x(0, 0);
    int n = store_near(x, 0, 7000, ss, 300), k = 0;
    bool seen_z[ZN_N] = {false};
    for (int t = 0; t < 4 && n > 0; t++) {
        int bi = 0; float bd = 1e18f;
        for (int i = 0; i < n; i++) { float d = (ss[i].x - x) * (ss[i].x - x) + ss[i].z * ss[i].z; if (d < bd) { bd = d; bi = i; } }
        if (!seen_z[ss[bi].zone]) { seen_z[ss[bi].zone] = true; k++; }
        ss[bi] = ss[--n];
    }
    return k;
}
static void new_seed(void) {   // a new world, picked so the four nearest stores are four different kinds of town
    have_spot = false;
    int best = 0, bk = -1;
    double t0 = SDL_GetTicks();
    for (int t = 0; t < 80; t++) {
        int ws = (int)(entropy() & 0x7FFFFFFF) | 1;
        wseed = (uint32_t)ws;
        int k = start_mix();
        if (k > bk) { bk = k; best = ws; }
        if (k >= 4) break;
    }
    if (getenv("GR_SEEDLOG")) SDL_Log("new world: %d kinds of town nearest, %.0f ms", bk, SDL_GetTicks() - t0);
    settings_set("gr_seed", best);
    wseed = (uint32_t)best;
}
// After a World page change: everything near is made again from the new rules and the car goes back on a road.
static void world_rebuild(void) {
    for (int i = 0; i < CHN * CHN; i++) chunks[i].ok = 0;
    for (int l = 0; l < 2; l++) for (int i = 0; i < TC_N * TC_N; i++) tcache[l][i].ok = 0;
    memset(deb, 0, sizeof(Debris) * MAXDEB);
    memset(veh, 0, sizeof(Veh) * MAXVEH);
    if (world_remake) pc.p = V3(ns_x(0, 0), 0, 0);
    place_on_road(pc.p.x, pc.p.z, pc.yaw);
    chunks_update(pc.p.x, pc.p.z, 1000);
    place_on_road(pc.p.x, pc.p.z, pc.yaw);
    new_map();
    cur_biome = -1;
    world_dirty = world_remake = false;
}
#include "gr_cars.inc"
// Every view in one line, nearest first: the bumper with no car showing, the hood, the dash, then five chase distances.
static int view_idx(void) { return view ? 3 + zoom : hood; }
static void view_set(int i) { i = (i % 8 + 8) % 8; view = i >= 3; if (view) zoom = i - 3; else hood = i; }
static void view_save(void) { settings_set("gr_view", view); settings_set("gr_hood", hood); settings_set("gr_zoom", zoom); }
static void start_drive(void) {
    build_player();
    if (!driving) { new_drive(); driving = true; }
    else respawn();
    state = ST_PLAY;
}

static void wlist_key(uint16_t c);
static void draw_wlist(void);
static void world_file_load(void);
static void world_backup_download(void);
static void world_backup_upload(void);
static void world_file_poll(void);
static void handle_key(uint16_t c) {
    if ((state == ST_COLL || state == ST_FOUND || state == ST_RUMOR) && (c == K_Q || c == K_E || c == K_TAB) && !gp_on && cl_menu < 0) {   // Inventory tabs
        static const state_t TABS[3] = {ST_COLL, ST_FOUND, ST_RUMOR};
        int i = state == ST_COLL ? 0 : state == ST_FOUND ? 1 : 2;
        i = (i + (c == K_Q ? 2 : 1)) % 3;
        cl_look = false; if (page_back != ST_STORE) st_view = 0; else st_view = 0;
        state = TABS[i];
        return;
    }
    switch (state) {
    case ST_CAR:
        if (c == K_UP) c_row = (c_row + CARROW_N - 1) % CARROW_N;
        else if (c == K_DOWN) c_row = (c_row + 1) % CARROW_N;
        else if (c == K_LEFT || c == K_A) garage_step(-1);
        else if (c == K_RIGHT || c == K_D || c == K_ENTER) garage_step(1);
        else if (c == K_ESC || c == K_M) state = car_back;
        break;
    case ST_PLAY:
        if (c == K_ESC || c == K_M) { state = ST_MENU; m_sel = 0; m_sub = 0; spot_save(); }
        else if (c == K_TAB) { map_open(); state = ST_MAP; }
        else if (c == K_R && !pc.dead) roadside();
        else if (c == K_CAPS && !pc.dead) {   // sets cruise at the speed now, like a real car, from 10 mph up
            float v = fly.on ? fly.vf : vdot(pc.vel, V3(sinf(pc.yaw), 0, cosf(pc.yaw)));   // flying, cruise holds the forward speed
            if (pc.cruise) pc.cruise = false;
            else if (v >= 4.4f) { pc.cruise = true; pc.cruise_v = v; pc.cruise_i = 0; }
            else say(metric() ? "Cruise Starts at 16 km/h" : "Cruise Starts at 10 mph");
        }
        else if (c == K_DOWN || (c == K_S && !fly.on)) pc.cruise = false;   // a tap on the brake ends cruise, like a real car. Flying, Brake sinks and Down tips back, so only Down ends it
        else if (c == K_H) { gx[GX_HUD] = !gx[GX_HUD]; gx_save(); }
        else if ((c == K_F || c == K_Y || c == K_ENTER) && !fly.on) fly_toggle();   // Fly takes off, then climbs while held. Going all the way down lands
        else if (c == K_MINUS) { if (view) { if (zoom > 0) zoom--; else { view = 0; hood = 2; } } else if (hood > 0) hood--; view_save(); }   // nearer, all the way into the car
        else if (c == K_EQUAL) { if (view) { if (zoom < 4) zoom++; } else if (hood < 2) hood++; else { view = 1; zoom = 0; } view_save(); }   // farther, out of the car to behind it
        break;
    case ST_TITLE:
    case ST_MENU: {
        bool title = state == ST_TITLE;
        state_t here = state;
        int mi[MI_N], mn = menu_items(mi), it = mi[m_sel < mn ? m_sel : 0];
        if (c == K_UP) m_sel = (m_sel + mn - 1) % mn;
        else if (c == K_DOWN) m_sel = (m_sel + 1) % mn;
        else if ((c == K_ESC || c == K_M) && m_sub) { int was = m_sub == 1 ? MI_STUFF : m_sub == 2 ? MI_CARS : MI_SETTINGS; m_sub = 0; m_sel = 0; int mm[MI_N], k = menu_items(mm); for (int r = 0; r < k; r++) if (mm[r] == was) m_sel = r; }   // out of a short list, back on its row
        else if (c == K_ESC || c == K_M) { if (!title) state = ST_PLAY; else if (driving) state = ST_PLAY; else platform_exit(); }
        else if (it == MI_PRIZE && (c == K_LEFT || c == K_RIGHT || c == K_ENTER)) prize_light_set((prize_light() + (c == K_LEFT ? 2 : 1)) % 3);
        else if (it == MI_COSTS && (c == K_LEFT || c == K_RIGHT || c == K_ENTER)) { costs_set(!costs_on()); if (!costs_on()) fuel_put(1); }
        else if (it == MI_UNITS && (c == K_LEFT || c == K_RIGHT || c == K_ENTER)) metric_set(!metric());
        else if (it == MI_ECO && (c == K_LEFT || c == K_RIGHT || c == K_ENTER)) eco_set((eco_lv() + (c == K_LEFT ? 5 : 1)) % 6);
        else if (it == MI_VIEW && (c == K_LEFT || c == K_RIGHT || c == K_ENTER)) { view_set(view_idx() + (c == K_LEFT ? -1 : 1)); view_save(); }
        else if (c == K_ENTER || (title && c == K_SPACE)) {
            page_back = here; car_back = here;   // each page goes back to the menu it came from
            switch (it) {
            case MI_RESUME: if (title) start_drive(); else state = ST_PLAY; break;
            case MI_STUFF: case MI_CARS: case MI_SETTINGS: m_sub = mi_sub_of(it); m_sel = 0; break;
            case MI_RUMORS: rm_sel = 0; state = ST_RUMOR; break;
            case MI_BACK: handle_key(K_ESC); break;
            case MI_STORE: { const Site *st = store_by_door(); if (st) store_open(st); else state = ST_PLAY; break; }
            case MI_LAND: if (ufo_holds() || ufo.st == UF_BEAM) ufo_release(); else if (fly.on) fly_toggle(); state = ST_PLAY; break;
            case MI_MAP: map_open(); state = ST_MAP; break;
            case MI_NAV: nav_open(); break;
            case MI_GARAGE: c_row = 0; state = ST_CAR; break;
            case MI_SHOP: s_row = 0; state = ST_SHOP; break;
            case MI_SAVEDCARS: sc_open(); break;
            case MI_WORLD: w_row = 0; state = ST_WORLD; break;
            case MI_SKY: k_row = 0; state = ST_SKY; break;
            case MI_GFX: x_row = 0; state = ST_GFX; break;
            case MI_CTRL: ct_row = 0; ct_wait = 0; state = ST_CTRL; break;
            case MI_TOUCH: tp_row = 0; state = ST_TOUCH; break;
            case MI_SKIP: new_map(); state = ST_PLAY; break;
            case MI_ROAD: if (!pc.dead) roadside(); state = ST_PLAY; break;
            case MI_HELP: state = ST_HELP; break;
            case MI_FOUND: f_page = 0; state = ST_FOUND; break;
            case MI_COLL: cl_sel = 0; cl_lv = 0; cl_look = false; state = ST_COLL; break;
            case MI_EXIT: platform_exit(); break;
            }
        }
        break;
    }
    case ST_MAP:
        if ((c == K_EQUAL || c == K_E || c == K_PGUP) && map_mpp > 2.5f) { map_mpp *= 0.5f; map_refresh(); }   // zoom in round the middle
        else if ((c == K_MINUS || c == K_Q || c == K_PGDN) && map_mpp < 60) { map_mpp *= 2; map_refresh(); }
        else if (c == K_ENTER || c == K_SPACE || c == K_C) map_open();   // back to the car
        else if (c == K_ESC || c == K_TAB || c == K_M) state = ST_PLAY;
        break;
    case ST_HELP:
        if (c == K_ESC || c == K_ENTER || c == K_M) { state = (state_t)page_back; h_page = 0; }
        else if (c == K_RIGHT || c == K_DOWN) h_page = (h_page + 1) % 3;
        else if (c == K_LEFT || c == K_UP) h_page = (h_page + 2) % 3;
        break;
    case ST_FOUND:
        if (c == K_ESC || c == K_ENTER || c == K_M) state = (state_t)page_back;
        else if (c == K_RIGHT || c == K_DOWN) f_page++;
        else if (c == K_LEFT || c == K_UP) f_page = f_page > 0 ? f_page - 1 : (NPRIZE + 31) / 32 - 1;
        break;
    case ST_SHOP:
        if (c == K_UP) s_row = (s_row + SROW_N - 1) % SROW_N;
        else if (c == K_DOWN) s_row = (s_row + 1) % SROW_N;
        else if (c == K_LEFT || c == K_A) shop_step(-1);
        else if (c == K_RIGHT || c == K_D || c == K_ENTER) shop_step(1);
        else if (c == K_ESC || c == K_M) state = (state_t)page_back;
        break;
    case ST_WORLD:
        if (c == K_UP) w_row = (w_row + WR_N - 1) % WR_N;
        else if (c == K_DOWN) w_row = (w_row + 1) % WR_N;
        else if (w_row == WR_MAKE && c == K_ENTER) { new_seed(); world_remake = world_dirty = true; }
        else if (w_row == WR_SAVE && c == K_ENTER) rename_open_world();
        else if (w_row == WR_LOAD && c == K_ENTER) world_file_load();
#ifdef __EMSCRIPTEN__
        else if (w_row == WR_DOWN && c == K_ENTER) world_backup_download();
        else if (w_row == WR_UP && c == K_ENTER) world_backup_upload();
        else if (w_row >= WR_DOWN) {}
#endif
        else if (c == K_LEFT || c == K_A) world_step(-1);
        else if (c == K_RIGHT || c == K_D || c == K_ENTER) world_step(1);
        else if (c == K_ESC || c == K_M) { if (world_dirty) world_rebuild(); state = (state_t)page_back; }
        break;
    case ST_CTRL: ctrl_key(c); break;
    case ST_STORE: store_key(c); break;
    case ST_COLL: coll_key(c); break;
    case ST_RENAME: rename_key(c); break;
    case ST_WLIST: wlist_key(c); break;
    case ST_CARS: cars_key(c); break;
    case ST_NAV: nav_key(c); break;
    case ST_TOUCH: touch_page_key(c); break;
    case ST_RUMOR: rumors_key(c); break;
    case ST_GFX:
        if (c == K_UP) x_row = (x_row + GX_ROWS - 1) % GX_ROWS;
        else if (c == K_DOWN) x_row = (x_row + 1) % GX_ROWS;
        else if (c == K_LEFT || c == K_A) gfx_step(x_row, -1);
        else if (c == K_RIGHT || c == K_D || c == K_ENTER) gfx_step(x_row, 1);
        else if (c == K_ESC || c == K_M) state = (state_t)page_back;
        break;
    case ST_SKY:
        if (c == K_UP) k_row = (k_row + SK_N - 1) % SK_N;
        else if (c == K_DOWN) k_row = (k_row + 1) % SK_N;
        else if (c == K_LEFT || c == K_A) sky_step(k_row, -1);
        else if (c == K_RIGHT || c == K_D || c == K_ENTER) sky_step(k_row, 1);
        else if (c == K_ESC || c == K_M) state = (state_t)page_back;
        break;
    }
}

// One frame: rules, camera, picture. dt is in seconds.
static void game_frame(float dt) {
    world_file_poll();
    static bool fire_armed;   // a fire key held from a menu, or pressed while the drive was starting, never fires: it must be let go first
    if (state != ST_PLAY) fire_armed = false;
    if (state == ST_PLAY) {
        static int test_gas = -1;
        if (test_gas < 0) test_gas = getenv("GR_GAS") ? atoi(getenv("GR_GAS")) : 0;   // test: hold the gas for this many frames
        if (test_gas > 0) test_gas--;
        float gas = kdown(K_UP) || kdown(K_W) || test_gas > 0 ? 1.0f : 0, brake = kdown(K_DOWN) || kdown(K_S) ? 1.0f : 0;
        float st = (kdown(K_RIGHT) || kdown(K_D) ? 1.0f : 0) - (kdown(K_LEFT) || kdown(K_A) ? 1.0f : 0);
        if (touch_steer != 0) st = touch_steer;   // the touch stick steers by how far it is pushed
        dash_turn += (st - dash_turn) * (1 - expf(-9 * dt));
        nav_update(dt);
        // Flying has a usual height, the one it pops up to, 3 m over what is below. Tapping Fly takes off and rises to it. Holding Fly again climbs above it.
        // Going down stops at it, like a notch, and pressing down again there lands.
        static bool low_was = true, low_hold, rising, up_armed, was_fly;   // a button held from before never lands or climbs, it must be pressed again
        if (fly.on && !was_fly) { rising = true; up_armed = false; low_hold = false; }
        was_fly = fly.on;
        if (!fly.on) low_was = true;
        if (fly.on) {   // flying: Gas or Up flies forward, Down slows and backs up, Fly climbs and Brake sinks
            static int test_fwd = -1;
            if (test_fwd < 0) test_fwd = getenv("GR_FLYFWD") != NULL;   // test: fly forward
            float pin = (kdown(K_UP) || kdown(K_W) || test_fwd ? 1.0f : 0) - (kdown(K_DOWN) ? 1.0f : 0);   // Gas stays the throttle: it flies forward
            static int test_up = -1; if (test_up < 0) test_up = getenv("GR_FLYUP") ? atoi(getenv("GR_FLYUP")) : 0;   // test: climb for this many frames
            static int up_f; bool up_k = kdown(K_ENTER) || kdown(K_F) || kdown(K_Y) || (test_up && up_f++ < test_up && up_f > 5);   // only Fly climbs. Enter and Backslash too, for one hand on the right of the keyboard
            if (test_up && up_f == test_up && getenv("GR_FLYDROP")) { up_f++; fly_toggle(); return; }   // test: then switch flying off
            if (!up_k) up_armed = true;
            bool up = up_k && up_armed;
            bool low = kdown(K_S) || kdown(K_BSLASH) || kdown(K_DOWN) || kdown(K_LSHIFT);   // Handbrake (either Shift, its button, its touch button) brings it down too
            float hov = floor_at(pc.p.x, pc.p.z, pc.p.y + 1) + 3;
            bool at_notch = pc.p.y < hov + 1.0f;   // the pop settles a little over 3 m
            if (up || low) rising = false;
            if (rising && pc.p.y >= hov - 0.3f) rising = false;
            if (!low) low_hold = false;
            if (low && low_was && at_notch) low_hold = true;   // came down to the usual height with it held: stop there
            bool land = low && !low_was && at_notch && !up;
            low_was = low;
            bool sink = (kdown(K_S) || kdown(K_BSLASH) || kdown(K_LSHIFT)) && !low_hold;
            float climb = up ? 1.0f : rising ? clampf((hov - pc.p.y) / 4, 0.15f, 1) : 0;   // eases in so it settles at the usual height
            float sinkv = !sink ? 0 : low_was && pc.p.y > hov ? clampf((pc.p.y - hov) / 4, 0.15f, 1) : 1;
            fly_update(dt, pin, st, climb, sinkv);
            if (getenv("GR_FLYLOG")) { static int fc; if (++fc % 15 == 0) SDL_Log("fly h %.2f over floor, rising %d, %.0f mph", pc.p.y - (hov - 3), rising, fly.vf * 2.237f); }
            if (land) fly_toggle();
        } else if (!ufo_holds()) { if (brake > 0 || kdown(K_LSHIFT)) pc.cruise = false; player_update(dt, gas, brake, st, kdown(K_LSHIFT)); }
        static int test_hand = -1;
        if (test_hand < 0) test_hand = getenv("GR_HAND") != NULL;   // test: show the handbrake as held
        hand_on = (((brake > 0 || kdown(K_LSHIFT)) && !pc.rev) || test_hand) && !fly.on && !ufo_holds();
        if (pc.dead) fly.on = false;
        if (pc.cd > 0) pc.cd -= dt;   // rockets reload driving, flying and carried alike
        ufo_update(dt, (kdown(K_UP) ? 1.0f : 0) - (kdown(K_DOWN) ? 1.0f : 0), st, kdown(K_LSHIFT) || kdown(K_S));
        birds_update(dt);
        static int test_fire = -1;
        if (test_fire < 0) test_fire = getenv("GR_FIRE") != NULL;   // test: a rocket every 2 seconds
        bool fk = kdown(K_SPACE) || kdown(K_LCTRL) || kdown(K_SLASH);
        if (!fk) fire_armed = true;
        if ((fk && fire_armed) || (test_fire && fmodf(game_t, 2.0f) < 0.02f)) fire_rocket();
        spot_timer += dt;
        if (spot_timer > 15) spot_save();   // kept every 15 s, flying too, since a spot is always put back on the ground: a few numbers in memory, written with the settings once a second
    }
    bool garage = state == ST_TITLE || state == ST_CAR || ((state == ST_GFX || state == ST_CTRL) && page_back == ST_TITLE);
    if (state == ST_PLAY || garage) world_update(dt);
    sky_update(dt, state == ST_PLAY || garage);
    chunks_update(pc.p.x, pc.p.z, 3);
    if (state == ST_MAP) { map_pan(dt); map_work(10); draw_map(); return; }
    bool bare = !gx[GX_HUD] && !garage && !pc.dead;   // HUD off: nothing over the view
    // the camera
    // Screen Shake: Max is the full shake. Low and Medium keep small knocks nearly still and save the big shake for the worst hits
    float shk = gx[GX_SHAKE] == 0 ? 0 : gx[GX_SHAKE] == 1 ? fminf(shake, shake * shake * shake * 0.5f) : gx[GX_SHAKE] == 2 ? fminf(shake, shake * shake * 0.75f) : shake;
    float sx = shk > 0 ? frange(-1, 1) * shk * 0.12f : 0, sy = shk > 0 ? frange(-1, 1) * shk * 0.08f : 0;
    int own = 0; bool seat = false;   // seat: in the driver's seat, with the dash
    if (garage) {
        float a = game_t * 0.25f + 2.2f;
        v3 tgt = vadd(pc.p, V3(0, 0.7f, 0));
        v3 eye = vadd(pc.p, V3(sinf(a) * 7.2f, 2.0f, cosf(a) * 7.2f));
        float gy = mesh_h(eye.x, eye.z) + 0.8f;
        if (eye.y < gy) eye.y = gy;
        v3 d = vsub(tgt, eye);
        cam_set(eye, atan2f(d.x, d.z), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0);
        own = 2;
    } else if (pc.dead) {
        float a = pc.yaw + 2.4f + pc.dead_t * 0.35f, r = 9 + pc.dead_t * 1.5f;
        v3 tgt = vadd(pc.p, V3(0, 0.5f, 0));
        v3 eye = vadd(pc.p, V3(sinf(a) * r, 3 + pc.dead_t * 1.2f, cosf(a) * r));
        float gy = mesh_h(eye.x, eye.z) + 1;
        if (eye.y < gy) eye.y = gy;
        v3 d = vsub(tgt, eye);
        cam_set(eye, atan2f(d.x, d.z), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0);
    } else {   // the camera glides along one line: inside the car at -1, then behind it at the five distances 0 to 4
        static const float ZD[5] = {5.5f, 7.5f, 10.5f, 15, 22}, ZH[5] = {2.0f, 2.7f, 4.0f, 6.5f, 10.5f};
        static float cyaw, vz;
        static bool cinit;
        float want = view ? (float)zoom : -1;
        if (!cinit || garage) { cyaw = pc.yaw; vz = want; cinit = true; }
        cyaw += wrap_pi(pc.yaw - cyaw) * (1 - expf(-4.5f * dt));
        vz += (want - vz) * (1 - expf(-5.0f * dt));
        if (fabsf(want - vz) < 0.002f) vz = want;
        // behind the car, between the two nearest distances
        float zc = fmaxf(vz, 0); int z0 = (int)zc; if (z0 > 3) z0 = 3;
        float csz = fmaxf(1, cdim.hl / 2.3f);   // a bus or a fire engine: the camera backs off to fit it
        static float fk;   // 0 driving, 1 flying, eased: flying the camera comes down a little and the car sits low on the screen, so the way ahead is clear
        fk += ((fly.on && !ufo_holds() ? 1.0f : 0) - fk) * (1 - expf(-3.0f * dt));
        float zt = zc - z0, zd = lerpf(ZD[z0], ZD[z0 + 1], zt) * csz, zh = lerpf(ZH[z0], ZH[z0 + 1], zt) * (0.4f + 0.6f * csz) * (1 - 0.4f * fk);
        v3 f = V3(sinf(cyaw), 0, cosf(cyaw));
        zh += fk * fmaxf(0, -pc.pitch) * zd * 0.9f;   // flying with the nose down, the camera rises to see over the raised back of the car
        v3 te = vadd(pc.p, V3(-f.x * zd, zh, -f.z * zd));
        float gy = floor_at(te.x, te.z, te.y) + 0.7f;
        if (te.y < gy) te.y = gy;
        v3 tgt = vadd(pc.p, V3(f.x * 4, 1.0f, f.z * 4));
        v3 d = vsub(tgt, te);
        v3 dc = vsub(vadd(pc.p, V3(0, 0.6f, 0)), te);   // the car sits on the lower third line at every distance
        float third = atanf((RH * (1 / 6.0f + 0.16f * fk)) / foc);   // driving on the lower third line, flying near the bottom
        float tyaw = atan2f(d.x, d.z), tpit = atan2f(dc.y, sqrtf(dc.x * dc.x + dc.z * dc.z)) + third + (ufo_holds() ? pc.pitch : 0);   // carried: the view tips with the car. Flying it stays level, so tipping the nose never drops the car into the middle of the view
        if (vz >= 0) { cam_set(te, tyaw + sx, tpit + sy, 0); own = 2; }
        else {   // inside the car, or on the way in or out
            v3 fe = vadd(pc.p, mat_v(pc.W, V3(cdim.eye_x, cdim.eye_y, cdim.eye_z)));
            float froll = (fly.on || ufo_holds()) ? 0 : pc.roll * 0.7f;   // flying or carried the view stays level, so the sky and clouds never tilt
            float k = smooth01(vz + 1);   // 0 inside, 1 just behind
            v3 eye = vadd(fe, vmul(vsub(te, fe), k));
            float yaw = pc.yaw + wrap_pi(tyaw - pc.yaw) * k, pit = lerpf(pc.pitch - 0.035f, tpit, k);
            cam_set(eye, yaw + sx, pit + sy, froll * (1 - k));
            own = k > 0.45f ? 2 : hood ? 1 : 0;
        }
        seat = vz < -0.9f && hood == 2;
    }
    dash_in = clampf(dash_in + (seat ? dt : -dt) * 5, 0, 1);
    if (garage || pc.dead) dash_in = 0;
    render_world(own);
    draw_precip(dt);
    if (flash > 0) {   // a blast lights the whole view for a moment
        int a = (int)(flash * 14);
#ifdef SDLGL
        gl_flash(a);
        a = 0;
        if (0)
#endif
        for (int i = 0; i < RW * RH; i++) {
            uint16_t p = fb[i];
            int r = ((p >> 11) & 31) + a, g = ((p >> 5) & 63) + a, b = (p & 31) + a / 3;
            fb[i] = (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b));
        }
    }
    if (state == ST_TITLE) draw_garage();
    else if (state == ST_CAR) draw_car_page();
    else if (state == ST_SHOP) draw_shop();
    else if (state == ST_WORLD) draw_world_page();
    else if (state == ST_NAV) draw_nav();
    else if (state == ST_TOUCH) draw_touch_page();
    else if (state == ST_RUMOR) draw_rumors();
    else if (state == ST_SKY) draw_sky_page();
    else if (state == ST_GFX) draw_gfx_page();
    else if (state == ST_CTRL) draw_ctrl_page();
    else if (state == ST_STORE) draw_store();
    else if (state == ST_COLL) draw_coll();
    else if (state == ST_RENAME) draw_rename();
    else if (state == ST_WLIST) draw_wlist();
    else if (state == ST_CARS) draw_cars();
    else if (state == ST_HELP) draw_help();   // full pages, no driving gauges under them
    else if (state == ST_FOUND) draw_found();
    else { dash_draw(); if (!bare) draw_hud(); }
    if (state == ST_MENU) draw_menu();
    conf_draw(dt);   // over every page, so it keeps falling as the page changes
    touch_draw();
}

static int set_in(const char *k, int d, int hi) { int v = settings_get(k, d); return v < 0 || v > hi ? d : v; }   // a saved choice, or its default when out of range
static void progress_load(void) {   // everything saved: the World page, tuning, sky, graphics, view, the world itself, coins and finds, the car
    world_load();
    tune_load();
    sky_load();
    gx_load();
    view = settings_get("gr_view", 0) != 0; hood = settings_get("gr_hood", 1); if (hood < 0 || hood > 2) hood = 1; zoom = settings_get("gr_zoom", 1);
    if (zoom < 0 || zoom > 4) zoom = 1;
    int ws = settings_get("gr_seed", 0);
    if (ws == 0) new_seed();   // the same world every start, until Make a New World
    else wseed = (uint32_t)ws;
    best_mayhem = settings_get("gr_best", 0); coins = settings_get("gr_coins", 0); t_day = settings_get("gr_day", 0); found_mask[0] = (uint32_t)settings_get("gr_found", 0); for (int i = 1; i < 8; i++) { char b[12]; snprintf(b, sizeof b, "gr_found%d", i); found_mask[i] = (uint32_t)settings_get(b, 0); }
    pc.hp = settings_get("gr_hp", 100); if (pc.hp < 1 || pc.hp > 100) pc.hp = 100; hp_saved = pc.hp;
    unlocked = settings_get("gr_unl", 0); chests = settings_get("gr_chests", 0);
    outlines = settings_get("gr_edges", 1) != 0;
    spec_pat = set_in("gr_pat", 0, 18); spec_patc = set_in("gr_patc", 1, 23); spec.model = set_in("gr_car", 0, 3); spec.paint = set_in("gr_paint", 2, 23); spec.rim = set_in("gr_rim", 0, 5);
    spec.wing = set_in("gr_wing", 0, 2); spec.stripe = set_in("gr_stripe", 0, 5);
    if (coins < -999999999) coins = -999999999;
    if (coins > 999999999) coins = 999999999;
    if (t_day < 0) t_day = 0;
    if (!opt_ok(1, spec.paint)) spec.paint = 2;
    if (!opt_ok(2, spec.rim)) spec.rim = 0;
    if (!opt_ok(3, spec.wing)) spec.wing = 0;
    if (!opt_ok(4, spec.stripe)) spec.stripe = 0;
}
static void game_init(void) {
    F0 = a11_font_get(0, true); F1 = a11_font_get(1, true); F3 = a11_font_get(3, true);
    load_step(21);
    meshes_init();
    lib_store = xalloc(sizeof(MPart) * LIB_CAP);
    build_props();
    load_step(95);
    chest_model = lib[P_LOOT][0];
    coll_load();
    mset(star_parts, 6);   // the gold star high over the treasure: three crossed spikes and a bright middle
    for (int k = 0; k < 3; k++) { MPart *q = PR(M_BOX, k == 0 ? 3.2f : 0.5f, k == 1 ? 3.2f : 0.5f, k == 2 ? 3.2f : 0.5f, 0, 0, 0, 0, 0, 0.785f, C3(255, 214, 70)); q->f |= PF_GLOW; }
    { MPart *q = P(M_ICO, 1.3f, 1.3f, 1.3f, 0, 0, 0, C3(255, 246, 200)); q->f |= PF_GLOW; }
    star_n = cmn;
    chunks = xalloc(sizeof(Chunk) * CHN * CHN);
    tcache[0] = xalloc(sizeof(TCell) * TC_N * TC_N);
    tcache[1] = xalloc(sizeof(TCell) * TC_N * TC_N);
    deb = xalloc(sizeof(Debris) * MAXDEB);
    prt = xalloc(sizeof(Prt) * MAXPRT);
    veh = xalloc(sizeof(Veh) * MAXVEH);
    zb = ialloc((size_t)RW * RH * 2);
    map_img = xalloc((size_t)RW * RH * 2);
    foc = fminf(RW, RH * 4 / 3.0f) * 0.5f / tanf(36.0f * DEG);   // wider than 4:3 shows more to the sides, the same up and down
    midx = RW / 2.0f; midy = RH / 2.0f;
    sunW = vnorm(V3(0.45f, 0.8f, 0.3f));
    progress_load();
    rng ^= entropy();
    if (!rng) rng = 1;
    build_player();
    spot_load();
    pc.p = V3(ns_x(0, 0), 0, 0);
    pc.yaw = 0;
    place_on_road(pc.p.x, pc.p.z, 0);
    if (have_spot) { chunks_update(spot_p.x, spot_p.z, 1000); spot_place(); }   // the garage shows the car where it was left
    player_W(pc.W);
    load_step(97);
    chunks_update(pc.p.x, pc.p.z, 1000);
    load_step(100);
    state = ST_TITLE;
}

// ---------- sending: the frame is doubled to the screen in 32 pixel rows, and only 16 pixel squares that changed are sent
#define TILE 16
static uint16_t *fb_a, *fb_b, *fb_sent, *sendbuf;   // fb_a is drawn into, fb_b is the copy being sent, fb_sent is what the screen shows
static void emit_rect(int x, int y, int w, int h, uint16_t *buf);
static long sent_px;
static void send_frame(const uint16_t *f, bool all) {
    for (int ty = 0; ty < RH / TILE; ty++) {
        bool ch[RW / TILE];
        for (int tx = 0; tx < RW / TILE; tx++) {
            ch[tx] = all;
            if (!all) for (int r = 0; r < TILE && !ch[tx]; r++) {
                int o = (ty * TILE + r) * RW + tx * TILE;
                if (memcmp(f + o, fb_sent + o, TILE * 2)) ch[tx] = true;
            }
        }
        for (int tx = 0; tx < RW / TILE;) {
            if (!ch[tx]) { tx++; continue; }
            int t0 = tx;
            while (tx < RW / TILE && ch[tx]) tx++;
            int x0 = t0 * TILE, w = (tx - t0) * TILE;
            for (int r = 0; r < TILE; r++) {
                const uint16_t *src = f + (ty * TILE + r) * RW + x0;
                uint16_t *d = sendbuf + r * 2 * (w * 2);
                for (int i = 0; i < w; i++) { uint16_t p = (uint16_t)((src[i] >> 8) | (src[i] << 8)); d[i * 2] = p; d[i * 2 + 1] = p; }
                memcpy(d + w * 2, d, (size_t)w * 2 * 2);
                memcpy(fb_sent + (ty * TILE + r) * RW + x0, src, (size_t)w * 2);
            }
            emit_rect(x0 * 2, ty * TILE * 2, w * 2, TILE * 2, sendbuf);
            sent_px += (long)w * 2 * TILE * 2;
        }
    }
}

#if defined(SDLGL)
#include "gr_sdl.inc"
#elif !defined(HOST)
static void emit_rect(int x, int y, int w, int h, uint16_t *buf) { display_draw_pixels(x, y, w, h, buf); }
static SemaphoreHandle_t sem_ready, sem_free;
static int bright_idx = 5;
static void do_power_off(void) {
    save_all();
    display_sleep(true);
    if (!a11_keys_prepare_sleep()) { display_sleep(false); return; }
    status_led_off(true);
    status_led_override(false, 0, 0, 0);
    display_power_off();
    a11_keys_deep_sleep();
}
static QueueHandle_t keyq;
static void game_task(void *arg) {
    (void)arg;
    int64_t last = esp_timer_get_time(), fps_t = last;
    int frames = 0;
    uint32_t work_us = 0;
    for (;;) {
        a11_event_t ev;
        while (xQueueReceive(keyq, &ev, 0) == pdTRUE) {
            if (!ev.down) continue;
            if (ev.code == A11_KEY_OFF) { do_power_off(); continue; }
            if (app_bright_wake(&bright_idx, ev.code)) { status_led_set_brightness(1); continue; }
            if (ev.code == A11_KEY_BACKLIGHT) { app_bright_button(&bright_idx, a11_keys_down(A11_HID_LEFT_CTRL)); status_led_set_brightness(1); continue; }
            if (ev.code == A11_HID_ESCAPE && a11_keys_down(A11_HID_LEFT_GUI)) continue;   // GUI and Esc go to the loader, handled elsewhere
            if (ev.code >= 0xF000) continue;
            handle_key(ev.code);
        }
        int64_t now = esp_timer_get_time();
        float dt = (now - last) / 1e6f;
        last = now;
        if (dt > 0.06f) dt = 0.06f;
        fb = fb_a;
        game_frame(dt);
        int64_t done = esp_timer_get_time();
        work_us += (uint32_t)(done - now);
        xSemaphoreTake(sem_free, portMAX_DELAY);   // the sender has finished with the last frame
        memcpy(fb_b, fb_a, (size_t)RW * RH * 2);
        xSemaphoreGive(sem_ready);
        frames++;
        if (done - fps_t > 10000000) {
            ESP_LOGI(TAG, "fps %.1f, %lu ms drawing a frame, %d faces, internal free %u K", frames * 1e6f / (done - fps_t), (unsigned long)(work_us / (uint32_t)frames / 1000), last_items,
                     (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
            frames = 0; work_us = 0; fps_t = done;
        }
        vTaskDelay(1);
    }
}
void app_main(void) {
    ESP_LOGI(TAG, "reset reason %d", (int)esp_reset_reason());
    launcher_guard_start();
    display_init();
    status_led_start();
    status_led_set_brightness(1);
    settings_init();
    int bi = settings_get("bl", 5);
    bright_idx = bi < 0 || bi > 5 ? 5 : bi;
    display_set_backlight((uint8_t)app_bright_percent(bright_idx));
    display_busy_mark();   // building the world takes a moment
    fb_a = ialloc((size_t)RW * RH * 2);   // drawn into, fast RAM
    fb_b = xalloc((size_t)RW * RH * 2);   // the copy being sent
    fb_sent = xalloc((size_t)RW * RH * 2);
    sendbuf = ialloc((size_t)RW * 2 * TILE * 2 * 2);
    if (!fb_a || !fb_b || !fb_sent || !sendbuf) { ESP_LOGE(TAG, "no memory for the picture"); launcher_guard_go_loader(); return; }
    game_init();
    sem_ready = xSemaphoreCreateBinary();
    sem_free = xSemaphoreCreateBinary();
    xSemaphoreGive(sem_free);
    display_raw(true);
    keyq = xQueueCreate(32, sizeof(a11_event_t));
    a11_keys_start(keyq);
    ESP_LOGI(TAG, "ready, %d library parts, internal free %u K", lib_used, (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
    xTaskCreatePinnedToCore(game_task, "grgame", 16384, NULL, 5, NULL, 1);
    bool first = true;
    for (;;) {   // this task sends the frames on core 0 while the game draws the next one on core 1
        xSemaphoreTake(sem_ready, portMAX_DELAY);
        send_frame(fb_b, first);
        first = false;
        xSemaphoreGive(sem_free);
    }
}

#else   // ------------------------------------------------------------ test run on a computer, writes pictures

#include <time.h>
static uint16_t *host_panel;
static void emit_rect(int x, int y, int w, int h, uint16_t *buf) {
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) { uint16_t p = buf[r * w + c]; host_panel[(y + r) * 480 + x + c] = (uint16_t)((p >> 8) | (p << 8)); }
}
static void save_ppm(const char *dir, const char *name) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n480 320\n255\n");
    for (int i = 0; i < 480 * 320; i++) {
        uint16_t p = host_panel[i];
        uint8_t px[3] = {(uint8_t)(((p >> 11) & 31) * 255 / 31), (uint8_t)(((p >> 5) & 63) * 255 / 63), (uint8_t)((p & 31) * 255 / 31)};
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}
static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static double rend_ms;
static long nframes, maxitems, drops;
static void frame(const char *dir, const char *snap) {
    double a = now_ms();
    fb = fb_a;
    game_frame(1 / 30.0f);
    rend_ms += now_ms() - a;
    nframes++;
    if (last_items > maxitems) maxitems = last_items;
    drops += ndrop;
    send_frame(fb, nframes == 1);
    if (snap) { save_ppm(dir, snap); printf("%s: ground %d road %d things %d cars %d all %d dropped %d, car at %.0f %.0f %.1f hp %.0f dead %d state %d\n", snap, cnt_ground, cnt_road, cnt_obj, cnt_veh, last_items, ndrop, pc.p.x, pc.p.z, pc.p.y, pc.hp, pc.dead, state); }
}
static void press(uint16_t c) { handle_key(c); }
static void run(const char *dir, int n, const char *snap) { for (int i = 0; i < n; i++) frame(dir, i == n - 1 ? snap : NULL); }
// Moves the car to a place where the given land is strongest, on a road.
static void go_biome(int b) {
    float bestw = 0, bx = 0, bz = 0;
    for (int iz = -6; iz <= 6; iz++) for (int ix = -6; ix <= 6; ix++) {
        float x = ix * BCELL, z = iz * BCELL;
        if (biome_cell(ix, iz) != b) continue;
        BMix m;
        biome_mix(x, z, &m);
        if (m.w[b] > bestw) { bestw = m.w[b]; bx = x; bz = z; }
    }
    place_on_road(bx, bz, 0);
    pc.hp = 100;
    chunks_update(pc.p.x, pc.p.z, 1000);
}
static void autopilot(int axis, int idx) {   // test only: steers along a road, the nearest when axis is below zero
    RoadHit rh;
    road_dist(pc.p.x, pc.p.z, &rh);
    if (axis >= 0) { rh.axis = axis; rh.idx = idx; }
    v3 p;
    float tx, tz;
    float s0 = !(rh.axis & 1) ? pc.p.z : pc.p.x;
    road_point(rh.axis, rh.idx, s0, &p, &tx, &tz);
    float dir = sinf(pc.yaw) * tx + cosf(pc.yaw) * tz >= 0 ? 1 : -1;
    road_point(rh.axis, rh.idx, s0 + dir * 25 * (!(rh.axis & 1) ? tz : tx), &p, &tx, &tz);
    v3 tgt = V3(p.x + tz * 1.8f * dir, 0, p.z - tx * 1.8f * dir);
    float a = wrap_pi(atan2f(tgt.x - pc.p.x, tgt.z - pc.p.z) - pc.yaw);
    host_keys[K_RIGHT] = a > 0.03f; host_keys[K_LEFT] = a < -0.03f;
}
int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    const char *dir = argc > 1 ? argv[1] : "/tmp/grtest";
    int seed = argc > 2 ? atoi(argv[2]) : 5;
    host_panel = calloc(480 * 320, 2);
    fb_a = calloc(RW * RH, 2); fb_b = calloc(RW * RH, 2); fb_sent = calloc(RW * RH, 2); sendbuf = calloc(RW * 2 * TILE * 2 * 2, 2);
    double t0 = now_ms();
    game_init();
    wseed = (uint32_t)seed * 2654435761u | 1;   // a fixed world for the test
    for (int i = 0; i < CHN * CHN; i++) chunks[i].ok = 0;
    for (int i = 0; i < TC_N * TC_N; i++) { tcache[0][i].ok = 0; tcache[1][i].ok = 0; }
    place_on_road(ns_x(0, 0), 0, 0);
    chunks_update(pc.p.x, pc.p.z, 1000);
    printf("start up %.0f ms, library parts %d\n", now_ms() - t0, lib_used);
    if (argc > 3 && !strcmp(argv[3], "drive")) {   // the driving checks: numbers printed, pictures saved
        for (int i = 0; i < MAXVEH; i++) veh[i].on = 0;
        state = ST_PLAY; driving = true; pc.hp = 100;
        fb = fb_a;
        float dt = 1 / 30.0f;
        #define STEP(n) for (int _i = 0; _i < (n); _i++) { game_frame(dt); }
        #define CLEARK() memset(host_keys, 0, sizeof host_keys)
        // rolling back, then gas
        place_on_road(pc.p.x, pc.p.z, pc.yaw);
        pc.vel = V3(-sinf(pc.yaw) * 6, 0, -cosf(pc.yaw) * 6);
        host_keys[K_UP] = true;
        int t = 0;
        game_frame(dt); t = 1;
        while (pc.spd < 0 && t < 200) { game_frame(dt); t++; }
        int t2 = t;
        while (pc.spd < 10 && t2 < 400) { game_frame(dt); t2++; }
        printf("rolling back 6 m/s, gas: stopped in %.2f s, 10 m/s forward at %.2f s\n", t * dt, t2 * dt);
        // top speed run and braking
        for (int i = 0; i < 240; i++) { autopilot(-1, 0); game_frame(dt); }
        host_keys[K_LEFT] = host_keys[K_RIGHT] = false;
        float v0 = pc.spd;
        CLEARK(); host_keys[K_DOWN] = true;
        t = 0;
        while (pc.spd > 0.31f && t < 300) { game_frame(dt); t++; }
        STEP(6);
        float after = pc.spd;
        STEP(30);
        printf("braking from %.1f m/s: stopped in %.2f s, 0.2 s later %.2f m/s, 1.2 s later %.2f m/s (reverse)\n", v0, t * dt, after, pc.spd);
        CLEARK();
        // steering: a tap and a hold at 25 m/s
        place_on_road(pc.p.x, pc.p.z, pc.yaw);
        pc.vel = V3(sinf(pc.yaw) * 25, 0, cosf(pc.yaw) * 25);
        host_keys[K_UP] = true;
        float y0 = pc.yaw;
        host_keys[K_RIGHT] = true; STEP(3); host_keys[K_RIGHT] = false; STEP(20);
        printf("steering at 25 m/s: a 0.1 s tap turns %.1f degrees\n", wrap_pi(pc.yaw - y0) / DEG);
        y0 = pc.yaw;
        host_keys[K_RIGHT] = true; STEP(30); host_keys[K_RIGHT] = false;
        printf("steering at %.0f m/s: a 1 s hold turns %.1f degrees\n", pc.spd, wrap_pi(pc.yaw - y0) / DEG);
        CLEARK();
        // turning in place
        place_on_road(pc.p.x, pc.p.z, pc.yaw);
        y0 = pc.yaw;
        host_keys[K_LEFT] = true; STEP(30); host_keys[K_LEFT] = false;
        printf("stopped, left held 1 s: turns %.1f degrees, moved %.2f m/s\n", wrap_pi(pc.yaw - y0) / DEG, pc.spd);
        // cruise
        place_on_road(pc.p.x, pc.p.z, pc.yaw);
        press(K_CAPS); STEP(5);
        printf("cruise at a stop: %s\n", pc.cruise ? "on" : "off (needs 10 mph)");
        host_keys[K_UP] = true; STEP(60); host_keys[K_UP] = false;
        float vset = pc.spd;
        press(K_CAPS); STEP(150);
        float vc = pc.spd;
        printf("cruise set at %.1f m/s, after 5 s %.1f m/s\n", vset, vc);
        press(K_DOWN); host_keys[K_DOWN] = true; STEP(2); host_keys[K_DOWN] = false;
        for (int q = 0; q < 6; q++) { STEP(5); printf("  after the tap %.2f s: %.1f m/s, air %d, onroad %d\n", (q + 1) * 5 / 30.0f, pc.spd, pc.air, pc.onroad); }
        printf("cruise 3 s: %.1f m/s, a tap on Down: cruise %s, %.1f m/s a second later\n", vc, pc.cruise ? "still on" : "off", pc.spd);
        // a ramp on the road ahead
        CLEARK();
        place_on_road(pc.p.x, pc.p.z, pc.yaw);
        for (int v = 0; v < NRAMP; v++) {
            place_on_road(pc.p.x + sinf(pc.yaw) * 200, pc.p.z + cosf(pc.yaw) * 200, pc.yaw);
            chunks_update(pc.p.x, pc.p.z, 1000);
            v3 rp = vadd(pc.p, V3(sinf(pc.yaw) * 40, 0, cosf(pc.yaw) * 40));
            Chunk *c = chunk_get((int)floorf(rp.x / CHUNK), (int)floorf(rp.z / CHUNK));
            if (c) c->n = c->n < CHMAX ? c->n : CHMAX - 1;
            force_var = v;
            Obj *o = c ? chunk_add(c, P_RAMP, rp.x, rp.z, pc.yaw, 1, 0) : NULL;
            if (!o) { c->n = 0; force_var = v; o = chunk_add(c, P_RAMP, rp.x, rp.z, pc.yaw, 1, 0); }
            { float hl = ramp_len(&RD[v]) * 0.5f; o->y = fminf(floor_at(rp.x, rp.z, rp.y + 2), mesh_h(rp.x - sinf(pc.yaw) * hl, rp.z - cosf(pc.yaw) * hl)) - 0.03f; }
            pc.vel = V3(sinf(pc.yaw) * 26, 0, cosf(pc.yaw) * 26);
            host_keys[K_UP] = true;
            float maxh = 0, air = 0;
            bool shot = false;
            for (int i = 0; i < 150; i++) {
                game_frame(dt);
                float g = mesh_h(pc.p.x, pc.p.z);
                if (getenv("RAMPDBG") && atoi(getenv("RAMPDBG")) == v && i < 75) { v3 dd = vsub(pc.p, V3(o->x, o->y, o->z)); printf("  f%d along %.1f y %.2f floor %.2f ground %.2f vy %.2f spd %.1f air %d block %d\n", i, dd.x * sinf(o->yaw) + dd.z * cosf(o->yaw), pc.p.y - o->y, floor_at(pc.p.x, pc.p.z, pc.p.y + 0.6f) - o->y, g - o->y, pc.vy, pc.spd, pc.air, ramp_block); }
                if (pc.air) air += dt;
                if (pc.p.y - g > maxh) maxh = pc.p.y - g;
                if (v == 4 && pc.air && !shot) { view = 1; fb = fb_a; game_frame(0.001f); send_frame(fb, true); save_ppm(dir, "d_ramp_jump"); view = 0; shot = true; }
            }
            printf("ramp %d at 26 m/s: %.2f s in the air, %.1f m over the ground at most, hp %.0f\n", v, air, maxh, pc.hp);
            pc.hp = 100;
            if (v == 4) { view = 1; o->alive = 1; pc.p = vsub(V3(o->x, o->y, o->z), V3(sinf(pc.yaw) * 30, 0, cosf(pc.yaw) * 30)); pc.p.y = floor_at(pc.p.x, pc.p.z, pc.p.y + 2); pc.vel = V3(0, 0, 0); CLEARK(); fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_ramp_third"); view = 0; }
        }
        CLEARK();
        // a bridge: under it on the lower road, then over it on the raised one
        int bk = 99, bj = 0;
        for (int r = 0; r < 6 && bk == 99; r++) for (int j = -r; j <= r && bk == 99; j++) for (int k = -r; k <= r; k++) if (bridge_on(k, j)) { bk = k; bj = j; break; }
        if (bk != 99) {
            float zc = ew_z(bj, bk * NS_SP), xc = ns_x(bk, zc);
            zc = ew_z(bj, xc); xc = ns_x(bk, zc);
            pc.p = V3(ns_x(bk, zc - 70), 0, zc - 70);
            place_on_road(pc.p.x, pc.p.z, 0);
            chunks_update(pc.p.x, pc.p.z, 1000);
            place_on_road(pc.p.x, pc.p.z, 0);
            pc.yaw = atan2f(ns_x(bk, zc) - pc.p.x, zc - pc.p.z);
            fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_bridge_ahead");
            view = 1; zoom = 2; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_bridge_third"); view = 0; zoom = 1;
            host_keys[K_UP] = true;
            float ymax = 0;
            for (int i = 0; i < 150; i++) { autopilot(0, bk); game_frame(dt); if (fabsf(pc.p.z - zc) < 3) ymax = pc.p.y; }
            printf("under the bridge at %.0f %.0f: car height there %.1f, deck %.1f, hp %.0f\n", xc, zc, ymax, road_h(xc, zc) + BR_H, pc.hp);
            CLEARK();
            pc.p = V3(xc - 200, 0, ew_z(bj, xc - 200));
            pc.yaw = PI_F / 2;
            place_on_road(pc.p.x, pc.p.z, PI_F / 2);
            chunks_update(pc.p.x, pc.p.z, 1000);
            place_on_road(pc.p.x, pc.p.z, PI_F / 2);
            host_keys[K_UP] = true;
            float yon = 0;
            bool shot = false;
            for (int i = 0; i < 400 && pc.p.x < xc + 60; i++) {
                autopilot(1, bj);
                game_frame(dt);
                if (fabsf(pc.p.x - xc) < 3) yon = pc.p.y;
                if (!shot && pc.p.x > xc - 90) { fb = fb_a; game_frame(0.001f); send_frame(fb, true); save_ppm(dir, "d_bridge_climb"); shot = true; }
            }
            printf("over the bridge: car height on top %.1f, deck %.1f, lower road %.1f, hp %.0f\n", yon, road_h(xc, zc) + BR_H, road_h(xc, zc), pc.hp);
            CLEARK();
            pc.p = V3(xc + 40, 0, zc + 25);
            pc.p.y = mesh_h(pc.p.x, pc.p.z) + 3;
            fb = fb_a;
            v3 eye = V3(xc + 45, road_h(xc, zc) + 5, zc + 40), d = vsub(V3(xc, road_h(xc, zc) + 4, zc), eye);
            cam_set(eye, atan2f(d.x, d.z), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0);
            render_world(0); send_frame(fb, true); save_ppm(dir, "d_bridge_side");
        } else printf("no bridge within 6 crossings\n");
        // rubble: how long a building's pieces last
        {
            int ccx = (int)floorf(pc.p.x / CHUNK), ccz = (int)floorf(pc.p.z / CHUNK);
            Obj *best = NULL;
            for (int r = 0; r < 40 && !best; r++) {
                go_biome(B_CITY);
                ccx = (int)floorf(pc.p.x / CHUNK); ccz = (int)floorf(pc.p.z / CHUNK);
                for (int cz = ccz - 6; cz <= ccz + 6 && !best; cz++) for (int cx = ccx - 6; cx <= ccx + 6 && !best; cx++) {
                    Chunk *c = chunk_get(cx, cz);
                    if (c) for (int i = 0; i < c->n; i++) if (c->o[i].alive && c->o[i].type == P_BLDG) { best = &c->o[i]; break; }
                }
                if (!best) break;
            }
            if (best) {
                obj_destroy(best, V3(best->x, best->y, best->z - 5), 6);
                for (int sec = 0; sec <= 4; sec++) {
                    int n = 0;
                    for (int i = 0; i < MAXDEB; i++) n += deb[i].on;
                    printf("building pieces after %d s: %d\n", sec, n);
                    STEP(30);
                }
            } else printf("no building found\n");
        }
        // the pages and views
        go_biome(B_FOREST);
        state = ST_PLAY; view = 0; hood = false; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_view_bare");
        hood = true; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_view_hood");
        view = 1;
        for (int z = 0; z < 5; z += 2) { zoom = z; char nm[24]; snprintf(nm, sizeof nm, "d_view_third%d", z); fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, nm); }
        view = 0; zoom = 1;
        add_mayhem(400); fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_points");
        state = ST_SHOP; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_shop");
        state = ST_WORLD; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_world");
        state = ST_MENU; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_menu");
        state = ST_HELP; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_help");
        state = ST_TITLE; fb = fb_a; game_frame(dt); send_frame(fb, true); save_ppm(dir, "d_garage");
        return 0;
    }
    if (argc > 3 && !strcmp(argv[3], "v214")) {   // rain waves, save and resume, color schemes, the grid with Outlines off
        // rain: ten minutes of waves
        int hi = 0, run = 0, maxrun = 0, gusts = 0; float sum = 0, mn = 1, mx = 0; bool ing = false;
        int N = 30 * 600;
        for (int i = 0; i < N; i++) {
            shower_step(1 / 30.0f);
            sum += shw; mn = fminf(mn, shw); mx = fmaxf(mx, shw);
            if (shw > 0.85f) { hi++; run++; if (run > maxrun) maxrun = run; } else run = 0;
            if (gst > 1.3f && !ing) gusts++;
            ing = gst > 1.3f;
        }
        printf("rain over 10 min: mean %.2f of full, low %.2f, high %.2f, at full strength %.1f%% of the time, longest full stretch %.1f s, gusts %d\n",
               sum / N, mn, mx, 100.0f * hi / N, maxrun / 30.0f, gusts);
        // save and resume
        state = ST_PLAY; driving = true; pc.hp = 100;
        fb = fb_a;
        host_keys[K_UP] = true;
        for (int i = 0; i < 300; i++) { autopilot(-1, 0); game_frame(1 / 30.0f); }
        memset(host_keys, 0, sizeof host_keys);
        for (int i = 0; i < 120; i++) game_frame(1 / 30.0f);
        v3 was = pc.p; float wy = pc.yaw, wt = tod; int32_t wm = mayhem;
        sk[SK_DAYLEN] = 2; sky_save();
        settings_set("gr_seed", (int32_t)wseed);
        save_all();
        driving = false; pc.p = V3(0, 0, 0); tod = 0.1f; mayhem = 0;
        uint32_t ws0 = wseed;
        game_init();
        printf("resume: world same %s, spot kept %s\n", wseed == ws0 ? "yes" : "no", have_spot ? "yes" : "no");
        start_drive();
        printf("resume: was %.1f %.1f facing %.2f, time %.3f, mayhem %d. now %.1f %.1f facing %.2f, time %.3f, mayhem %d\n",
               was.x, was.z, wy, wt, (int)wm, pc.p.x, pc.p.z, pc.yaw, tod, (int)mayhem);
        // colors: city by day, with traffic
        float bx = 0, bz = 0;
        bool found = false;
        for (int k = -6; k <= 6 && !found; k++) for (int zz = -6000; zz <= 6000 && !found; zz += 100) {
            float x = ns_x(k, (float)zz);
            BMix bm; biome_mix(x, (float)zz, &bm);
            if (bm.dom == B_CITY && bm.w[B_CITY] > 0.8f) { bx = x; bz = (float)zz; found = true; }
        }
        place_on_road(bx, bz, 0);
        chunks_update(pc.p.x, pc.p.z, 1000);
        sk[SK_DAYLEN] = 0; wx_from = wx_to = WX_CLEAR; wx_k = 1; snow_cover = 0;
        static const char *const CN[4] = {"v01_city_a", "v02_city_b", "v03_city_c", "v04_city_d"};
        for (int k = 0; k < 4; k++) {
            tod = 0.45f; view = 1; hood = true;
            pc.yaw += k * 1.4f;
            for (int i = 0; i < 90; i++) { world_update(1 / 30.0f); }
            for (int i = 0; i < 20; i++) game_frame(1 / 30.0f);
            send_frame(fb, true); save_ppm(dir, CN[k]);
        }
        // night grid, Outlines on and off
        tod = 0.92f; sk[SK_NIGHT] = NL_GRID;
        for (int k = 0; k < 2; k++) {
            outlines = k == 0;
            for (int i = 0; i < 40; i++) game_frame(1 / 30.0f);
            send_frame(fb, true); save_ppm(dir, k == 0 ? "v05_grid_outlines_on" : "v06_grid_outlines_off");
        }
        outlines = true;
        // rain: a light moment and a downpour
        tod = 0.55f; wx_from = wx_to = WX_STORM; wx_k = 1; view = 0;
        for (int k = 0; k < 2; k++) {
            shw = shw_to = k ? 1.0f : 0.25f; shw_t = 30; gst = gst_to = k ? 1.6f : 1; gst_t = 30;
            for (int i = 0; i < 40; i++) game_frame(1 / 30.0f);
            send_frame(fb, true); save_ppm(dir, k ? "v08_rain_burst" : "v07_rain_light");
        }
        return 0;
    }
    if (argc > 3 && !strcmp(argv[3], "sky")) {   // times of day, weather and night looks: pictures and drawing time
        float bx = 0, bz = 0;
        bool found = false;
        for (int k = -6; k <= 6 && !found; k++) for (int zz = -6000; zz <= 6000 && !found; zz += 100) {
            float x = ns_x(k, (float)zz);
            BMix bm; biome_mix(x, (float)zz, &bm);
            if (bm.dom == B_CITY && bm.w[B_CITY] > 0.8f) { bx = x; bz = (float)zz; found = true; }
        }
        printf("city %s at %.0f %.0f\n", found ? "found" : "not found", bx, bz);
        place_on_road(bx, bz, 0);
        chunks_update(pc.p.x, pc.p.z, 1000);
        state = ST_PLAY; driving = true; pc.hp = 100; view = 1; zoom = 1;
        fb = fb_a;
        for (int i = 0; i < 90; i++) { world_update(1 / 30.0f); }
        static const struct { const char *name; float tod; int night, w, view; } SH[] = {
            {"s01_noon", 0.5f, NL_GRID, WX_CLEAR, 1}, {"s02_morning", 0.3f, NL_GRID, WX_CLEAR, 0}, {"s03_sunset_neon", 0.745f, NL_GRID, WX_CLEAR, 1},
            {"s04_sunset_natural", 0.745f, NL_NATURAL, WX_CLEAR, 1}, {"s05_dusk_neon", 0.78f, NL_GRID, WX_CLOUDS, 1}, {"s06_night_natural", 0.92f, NL_NATURAL, WX_CLEAR, 1},
            {"s07_night_neon", 0.92f, NL_NEON, WX_CLEAR, 1}, {"s08_night_grid", 0.92f, NL_GRID, WX_CLEAR, 1}, {"s09_night_grid_fp", 0.92f, NL_GRID, WX_CLEAR, 0},
            {"s10_rain_day", 0.55f, NL_GRID, WX_RAIN, 0}, {"s11_storm_night", 0.95f, NL_GRID, WX_STORM, 1}, {"s12_fog", 0.4f, NL_GRID, WX_FOG, 1},
            {"s13_snow", 0.45f, NL_GRID, WX_SNOW, 1}, {"s14_clouds_day", 0.6f, NL_GRID, WX_CLOUDS, 1}, {"s15_dawn", 0.255f, NL_GRID, WX_CLEAR, 1},
        };
        for (unsigned i = 0; i < sizeof SH / sizeof SH[0]; i++) {
            tod = SH[i].tod; sk[SK_NIGHT] = SH[i].night; sk[SK_DAYLEN] = 0;
            wx_from = wx_to = SH[i].w; wx_k = 1; snow_cover = WX[SH[i].w].snow;
            view = SH[i].view; hood = true;
            for (int k = 0; k < 40; k++) game_frame(1 / 30.0f);
            double t = now_ms();
            for (int k = 0; k < 30; k++) game_frame(1 / 30.0f);
            double ms = (now_ms() - t) / 30;
            send_frame(fb, true); save_ppm(dir, SH[i].name);
            printf("%-22s %.2f ms a frame, faces %d, lamps %d\n", SH[i].name, ms, last_items, n_lamps);
        }
        for (int bi = 0; bi < 2; bi++) {   // the grid out in open land
            int want = bi ? B_PLAINS : B_DESERT;
            bool ok = false;
            for (int k = -6; k <= 6 && !ok; k++) for (int zz = -6000; zz <= 6000 && !ok; zz += 100) {
                float x = ns_x(k, (float)zz);
                BMix bm; biome_mix(x, (float)zz, &bm);
                if (bm.dom == want && bm.w[want] > 0.8f) { place_on_road(x, (float)zz, 0); ok = true; }
            }
            chunks_update(pc.p.x, pc.p.z, 1000);
            tod = 0.92f; sk[SK_NIGHT] = NL_GRID; wx_from = wx_to = WX_CLEAR; wx_k = 1; snow_cover = 0; view = 1; state = ST_PLAY;
            for (int k = 0; k < 40; k++) game_frame(1 / 30.0f);
            send_frame(fb, true); save_ppm(dir, bi ? "s17_plains_grid" : "s16_desert_grid");
            tod = 0.745f; for (int k = 0; k < 10; k++) game_frame(1 / 30.0f);
            pc.yaw = -1.4f; player_W(pc.W); for (int k = 0; k < 40; k++) game_frame(1 / 30.0f);
            send_frame(fb, true); save_ppm(dir, bi ? "s19_plains_sunset_west" : "s18_desert_sunset_west");
        }
        // clouds of each weather, and the moon in four phases, looking toward it
        {
            static const char *const CN[WX_N] = {"c0_clear", "c1_clouds", "c2_rain", "c3_storm", "c4_fog", "c5_snow"};
            tod = 0.62f; sk[SK_NIGHT] = NL_GRID; view = 1;
            for (int w = 0; w < WX_N; w++) {
                wx_from = wx_to = w; wx_k = 1; snow_cover = 0;
                for (int k = 0; k < 3; k++) game_frame(1 / 30.0f);
                send_frame(fb, true); save_ppm(dir, CN[w]);
            }
            wx_from = wx_to = WX_CLEAR; wx_k = 1;
            static const float PH[4] = {0.15f, 0.3f, 0.5f, 0.8f};
            static const char *const MN[4] = {"m0_crescent", "m1_waxing", "m2_full", "m3_waning"};
            for (int m = 0; m < 4; m++) {
                tod = 0.79f; moon_phase = PH[m]; sk[SK_NIGHT] = m == 3 ? NL_GRID : NL_NATURAL;
                game_frame(1 / 30.0f);
                v3 md = moon_dir(); pc.yaw = atan2f(md.x, md.z); player_W(pc.W);
                for (int k = 0; k < 30; k++) game_frame(1 / 30.0f);
                send_frame(fb, true); save_ppm(dir, MN[m]);
            }
        }
        state = ST_SKY; k_row = 4; fb = fb_a; game_frame(1 / 30.0f); send_frame(fb, true); save_ppm(dir, "s20_sky_page");
        state = ST_MENU; m_sel = 4; fb = fb_a; game_frame(1 / 30.0f); send_frame(fb, true); save_ppm(dir, "s21_menu");
        state = ST_TITLE; fb = fb_a; game_frame(1 / 30.0f); send_frame(fb, true); save_ppm(dir, "s22_garage");
        state = ST_CAR; c_row = 1; fb = fb_a; game_frame(1 / 30.0f); send_frame(fb, true); save_ppm(dir, "s23_car_page");
        {   // ramps made along the roads: how many, and how near a lane any comes
            int nr = 0, inlane = 0;
            float mind = 1e9f;
            v3 shot_at = V3(0, 0, 0); float shot_yaw = 0; bool have = false;
            for (int k = -2; k <= 2; k++) for (float zz = -20000; zz < 20000; zz += 64) {
                float x = ns_x(k, zz);
                chunks_update(x, zz, 1000);
                for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
                    Chunk *c = chunk_get((int)floorf(x / CHUNK) + dx, (int)floorf(zz / CHUNK) + dz);
                    if (!c) continue;
                    for (int i = 0; i < c->n; i++) if (c->o[i].type == P_RAMP && c->o[i].y > -1e8f && !(c->o[i].flash < 0)) {
                        Obj *o = &c->o[i];
                        float d = road_dist(o->x, o->z, NULL);
                        if (d < 15) { nr++; c->o[i].flash = -1; if (d < mind) mind = d; if (d - RD[o->var].w * o->sc * 0.5f < ROAD_HW) inlane++;
                            if (!have) { have = true; shot_at = V3(o->x, o->y, o->z); shot_yaw = o->yaw; } }
                    }
                }
            }
            printf("ramps beside 40 km of road: %d, nearest middle %.1f m from the road middle, overlapping the road %d\n", nr, mind, inlane);
            if (have) {
                place_on_road(shot_at.x - sinf(shot_yaw) * 25, shot_at.z - cosf(shot_yaw) * 25, shot_yaw);
                chunks_update(pc.p.x, pc.p.z, 1000);
                tod = 0.5f; state = ST_PLAY; view = 1; zoom = 2;
                for (int k = 0; k < 5; k++) game_frame(1 / 30.0f);
                send_frame(fb, true); save_ppm(dir, "s24_ramp_beside");
            }
        }
        return 0;
    }
    if (argc > 3) {   // close look at each car from four sides
        for (int m = 0; m < 3; m++) {
            spec.model = m; spec.paint = m == 0 ? 2 : m == 1 ? 4 : 0; spec.wing = m == 1 ? 2 : 0; spec.stripe = m == 2 ? 1 : 0;
            unlocked = 99;
            build_player();
            player_W(pc.W);
            for (int a = 0; a < 4; a++) {
                fb = fb_a;
                float ang = pc.yaw + a * 1.5708f + 0.6f;
                v3 eye = vadd(pc.p, V3(sinf(ang) * 6, 1.6f, cosf(ang) * 6));
                v3 d = vsub(vadd(pc.p, V3(0, 0.6f, 0)), eye);
                cam_set(eye, atan2f(d.x, d.z), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0);
                render_world(2);
                send_frame(fb, true);
                char nm[32];
                snprintf(nm, sizeof nm, "car%d_%d", m, a);
                save_ppm(dir, nm);
            }
            fb = fb_a;
            v3 eye = vadd(pc.p, mat_v(pc.W, V3(cdim.eye_x, cdim.eye_y, cdim.eye_z)));
            cam_set(eye, pc.yaw, pc.pitch - 0.035f, 0);
            render_world(1);
            send_frame(fb, true);
            char nm[32];
            snprintf(nm, sizeof nm, "car%d_seat", m);
            save_ppm(dir, nm);
        }
        return 0;
    }
    run(dir, 30, "01_title");
    press(K_DOWN); press(K_RIGHT); press(K_RIGHT); press(K_UP);
    run(dir, 10, "02_garage");
    press(K_ENTER);
    host_keys[K_UP] = true;
    run(dir, 60, "03_drive");
    run(dir, 90, "04_drive");
    host_keys[K_RIGHT] = true;
    run(dir, 20, "05_turn");
    host_keys[K_RIGHT] = false;
    host_keys[K_SPACE] = true;
    run(dir, 12, "06_fire");
    host_keys[K_SPACE] = false;
    run(dir, 8, "07_boom");
    run(dir, 30, "08_after");
    // a pickup with a boat right ahead, hit by a rocket
    host_keys[K_UP] = false;
    for (int i = 0; i < MAXVEH; i++) veh[i].on = 0;
    {
        Veh *v = &veh[0];
        memset(v, 0, sizeof *v);
        mset(v->parts, 34);
        build_vehicle(V_PICKUP, &v->d);
        v->np = (uint8_t)cmn;
        v->trailer = T_BOAT;
        mset(v->tparts, 22);
        v->taxle = build_trailer(T_BOAT, &v->td);
        v->ntp = (uint8_t)cmn;
        v->on = 1; v->state = 1; v->hp = 100;
        v->yaw = pc.yaw + 1.2f;
        v->p = vadd(pc.p, V3(sinf(pc.yaw) * 22, 0, cosf(pc.yaw) * 22));
        v->p.y = mesh_h(v->p.x, v->p.z);
        v->tax = vsub(veh_hitch(v), V3(sinf(v->yaw) * v->taxle, 0, cosf(v->yaw) * v->taxle));
        v->tyaw = v->yaw;
        pc.spd = 0; pc.vel = V3(0, 0, 0);
    }
    run(dir, 3, "09_pickup");
    v3 keep_p = pc.p;
    float keep_yaw = pc.yaw;
    go_biome(B_DESERT);
    for (int k = 0; k < V_KINDS; k++) {   // one of each kind, parked in a row for a look
        Veh *v = &veh[1 + (k % 13)];
        memset(v, 0, sizeof *v);
        mset(v->parts, 34);
        build_vehicle(k, &v->d);
        v->np = (uint8_t)cmn; v->kind = (uint8_t)k;
        if (k == V_PICKUP || k == V_SEDAN || k == V_RV) { v->trailer = k == V_PICKUP ? T_CAMPER : k == V_SEDAN ? T_UTIL : T_BOAT; mset(v->tparts, 22); v->taxle = build_trailer(v->trailer, &v->td); v->ntp = (uint8_t)cmn; }
        v->on = 1; v->state = 1; v->hp = 100;
        v->yaw = pc.yaw + 1.5708f;
        v->p = vadd(pc.p, V3(sinf(pc.yaw) * (10 + k * 7) + cosf(pc.yaw) * 14, 0, cosf(pc.yaw) * (10 + k * 7) - sinf(pc.yaw) * 14));
        v->p.y = mesh_h(v->p.x, v->p.z);
        v->tax = vsub(veh_hitch(v), V3(sinf(v->yaw) * v->taxle, 0, cosf(v->yaw) * v->taxle));
        v->tyaw = v->yaw;
    }
    {   // look at the row from the side
        fb = fb_a;
        v3 eye = vadd(pc.p, V3(sinf(pc.yaw) * 2 - cosf(pc.yaw) * 6, 5, cosf(pc.yaw) * 2 + sinf(pc.yaw) * 6));
        v3 d = vsub(vadd(pc.p, V3(sinf(pc.yaw) * 30 + cosf(pc.yaw) * 14, 0, cosf(pc.yaw) * 30 - sinf(pc.yaw) * 14)), eye);
        cam_set(eye, atan2f(d.x, d.z), atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), 0);
        render_world(0);
        send_frame(fb, true);
        save_ppm(dir, "09b_traffic");
        for (int k = 1; k < MAXVEH; k++) veh[k].on = 0;
        pc.p = keep_p; pc.yaw = keep_yaw;
        chunks_update(pc.p.x, pc.p.z, 1000);
    }
    fire_rocket();
    run(dir, 6, "10_pickup_boom");
    run(dir, 14, "11_pieces");
    run(dir, 60, "12_settled");
    const char *bn[NB] = {"13_city", "14_mountain", "15_beach", "16_plains", "17_desert", "18_forest"};
    for (int b = 0; b < NB; b++) {
        go_biome(b);
        host_keys[K_UP] = true;
        run(dir, 75, NULL);
        host_keys[K_UP] = false;
        run(dir, 1, bn[b]);
    }
    // a building right ahead, two rockets
    go_biome(B_CITY);
    {
        int ccx = (int)floorf(pc.p.x / CHUNK), ccz = (int)floorf(pc.p.z / CHUNK);
        Obj *best = NULL;
        float bd = 1e9f;
        for (int cz = ccz - 6; cz <= ccz + 6; cz++) for (int cx = ccx - 6; cx <= ccx + 6; cx++) {
            Chunk *c = chunk_get(cx, cz);
            if (!c) continue;
            for (int i = 0; i < c->n; i++) if (c->o[i].alive && (c->o[i].type == P_BLDG || c->o[i].type == P_HOUSE)) { float d = vlen(vsub(V3(c->o[i].x, c->o[i].y, c->o[i].z), pc.p)); if (d < bd) { bd = d; best = &c->o[i]; } }
        }
        if (best) {
            v3 bp = V3(best->x, best->y, best->z);
            place_on_road(bp.x, bp.z, 0);
            v3 d = vsub(bp, pc.p);
            pc.yaw = atan2f(d.x, d.z);
            pc.vel = V3(0, 0, 0);
            pc.p = vsub(pc.p, V3(sinf(pc.yaw) * 15, 0, cosf(pc.yaw) * 15));
            pc.p.y = mesh_h(pc.p.x, pc.p.z);
            printf("building %.0f m away\n", vlen(vsub(bp, pc.p)));
            run(dir, 2, "19_building");
            for (int k = 0; k < 4; k++) { fire_rocket(); run(dir, 12, NULL); }
            run(dir, 4, "20_collapse");
            run(dir, 20, "21_crumble");
            run(dir, 60, "22_rubble");
        } else printf("no building near\n");
    }
    // crash into a tree at speed
    press(K_TAB);
    run(dir, 40, "23_map");
    press(K_ESC);
    press(K_ESC);
    run(dir, 2, "24_menu");
    press(K_ESC);
    // drive a long way to stress the world making
    host_keys[K_UP] = true;
    int crashes = 0;
    for (int i = 0; i < 1800; i++) {
        host_keys[K_RIGHT] = (i / 90) % 5 == 1; host_keys[K_LEFT] = (i / 90) % 5 == 3;
        frame(dir, i == 1799 ? "25_long" : NULL);
        if (pc.dead) crashes++;
    }
    printf("frames %ld, %.2f ms a frame on this computer, most faces %ld, dropped %ld, sent %.0f%% of the pixels a frame\n", nframes, rend_ms / nframes, maxitems, drops, 100.0 * sent_px / nframes / (480.0 * 320));
    printf("mayhem %d, coins %d, hp %.0f, at %.0f %.0f, crashed frames %d\n", mayhem, coins, pc.hp, pc.p.x, pc.p.z, crashes);
    return 0;
}
#endif
