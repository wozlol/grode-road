// Time of day and weather: the settings, the clock and the weather that blends from one kind to the next.
// gr_sky.inc turns them into colors and draws the sky. Included by groderoad.c before gr_render.inc.

// ---------- the Sky and Weather page
enum { SK_DAYLEN, SK_TIME, SK_DUSK, SK_NIGHT, SK_WEATHER, SK_WCHANGE, SK_N };
enum { WX_CLEAR, WX_CLOUDS, WX_RAIN, WX_STORM, WX_FOG, WX_SNOW, WX_N, WX_CHANGING = WX_N };
enum { NL_NATURAL, NL_NEON, NL_GRID };
static int sk[SK_N] = {2, 0, 1, NL_GRID, WX_CHANGING, 1};
static const int SK_COUNT[SK_N] = {5, 24, 4, 3, 7, 3};
static const float DAY_SEC[5] = {0, 240, 600, 1440, 3600};
static const float DUSK_W[4] = {0.10f, 0.18f, 0.28f, 0.40f};   // how far the sun's height runs through the sunset colors
static const float WX_HOLD[3] = {300, 150, 60};
static const char *const SK_NAME[SK_N] = {"Day Length", "Time of Day", "Sunset Length", "Night Look", "Weather", "Weather Changes"};
static const char *const DAYLEN_NAME[5] = {"Stopped", "4 Min", "10 Min", "24 Min", "60 Min"};
static const char *const DUSK_NAME[4] = {"Quick", "Normal", "Long", "Golden Hours"};
static const char *const NIGHT_NAME[3] = {"Natural", "Neon", "Neon Grid"};
static const char *const WX_NAME[WX_N + 1] = {"Clear", "Clouds", "Rain", "Storm", "Fog", "Snow", "Changing"};
static const char *const WCH_NAME[3] = {"Slow", "Normal", "Fast"};

static float tod = 0.42f;   // time of day, 0 midnight, 0.25 sunrise, 0.5 noon, 0.75 sunset
static float sun_e;         // the sun's height, -1 to 1
static v3 sunDir;
static float night_f, snow_cover, bolt_f;
static float moon_phase = 0.5f;   // 0 new, 0.25 first quarter, 0.5 full, 0.75 last quarter
static uint32_t sky_rng = 0x9e3779b9u;
static inline float srand01(void) { sky_rng ^= sky_rng << 13; sky_rng ^= sky_rng >> 17; sky_rng ^= sky_rng << 5; return (sky_rng & 0xFFFFFF) / 16777216.0f; }

// the weather: what the sky does now, blended from the last weather into the next
typedef struct { float cloud, gray, light, fog1, rain, snow, fogwhite; } WxP;
static const WxP WX[WX_N] = {
    {0.3f, 0.00f, 1.00f, 470, 0, 0, 0},       // clear
    {0.85f, 0.22f, 0.88f, 470, 0, 0, 0},      // clouds
    {1.0f, 0.50f, 0.72f, 330, 1, 0, 0},       // rain
    {1.0f, 0.70f, 0.56f, 280, 1.6f, 0, 0},    // storm
    {0.0f, 0.30f, 0.86f, 165, 0, 0, 1},       // fog
    {0.9f, 0.45f, 0.86f, 280, 0, 1, 0.45f},   // snow
};
static int wx_from = WX_CLEAR, wx_to = WX_CLEAR;
static float wx_k = 1, wx_len = 20, wx_hold = 120;
static WxP wx;

static void wx_go(int w, float blend_s) {
    if (w == wx_to) return;
    wx_from = wx_to; wx_to = w; wx_k = 0; wx_len = blend_s;
}
static int wx_pick(void) {   // the next weather, by what is likely in this land
    static const float WGT[NB][WX_N] = {
        {4, 3, 2, 1, 1, 0.5f}, {3, 3, 1.5f, 1, 1.5f, 2.5f}, {6, 2, 1, 1, 0.5f, 0}, {4, 3, 2, 1.5f, 1, 0.7f}, {8, 1.5f, 0.3f, 0.5f, 0.2f, 0}, {3, 3, 2.5f, 1, 2, 1},
    };
    int b = cur_biome >= 0 && cur_biome < NB ? cur_biome : B_PLAINS;
    float sum = 0;
    for (int i = 0; i < WX_N; i++) if (i != wx_to) sum += WGT[b][i];
    float r = srand01() * sum;
    for (int i = 0; i < WX_N; i++) { if (i == wx_to) continue; r -= WGT[b][i]; if (r <= 0) return i; }
    return WX_CLEAR;
}

static void sky_save(void) {
    for (int i = 0; i < SK_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_s%d", i); settings_set(k, sk[i]); }
}
static void sky_load(void) {
    static const int DEF[SK_N] = {2, 10, 1, NL_GRID, WX_CHANGING, 1};
    for (int i = 0; i < SK_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_s%d", i); int v = settings_get(k, DEF[i]); sk[i] = v < 0 || v >= SK_COUNT[i] ? DEF[i] : v; }
    tod = sk[SK_TIME] / 24.0f;
    sky_rng ^= entropy() | 1u;
    wx_to = sk[SK_WEATHER] == WX_CHANGING ? wx_pick() : sk[SK_WEATHER];
    wx_from = wx_to; wx_k = 1;
    wx_hold = WX_HOLD[sk[SK_WCHANGE]] * (0.6f + 0.8f * srand01());
    snow_cover = WX[wx_to].snow;
    moon_phase = srand01();
}
static void sky_step(int row, int dir) {
    if (row == SK_TIME) {   // jumps the clock by an hour, and the drive starts at that hour next time
        int h = ((int)floorf(tod * 24 + 0.001f) + dir + 24) % 24;
        tod = h / 24.0f; sk[SK_TIME] = h;
    } else sk[row] = (sk[row] + dir + SK_COUNT[row]) % SK_COUNT[row];
    if (row == SK_WEATHER) {
        if (sk[SK_WEATHER] == WX_CHANGING) wx_hold = WX_HOLD[sk[SK_WCHANGE]] * 0.5f;
        else wx_go(sk[SK_WEATHER], 4);
    }
    sky_save();
}

static int t_day;   // days gone by in this world, for town events and rare finds
// time passes only while driving or in the garage, the weather keeps blending on the settings page so a change shows
static void sky_update(float dt, bool time_runs) {
    if (time_runs && sk[SK_DAYLEN]) {
        float before = tod;
        tod += dt / DAY_SEC[sk[SK_DAYLEN]];
        if (tod >= 1) { tod -= 1; t_day++; settings_set("gr_day", t_day); }   // a new day: new town events and rare finds
        if (before < 0.75f && tod >= 0.75f) moon_phase = srand01();   // a new moon phase each evening
    }
    if (wx_k < 1) wx_k = fminf(1, wx_k + dt / wx_len);
    if (time_runs && sk[SK_WEATHER] == WX_CHANGING && wx_k >= 1) {
        wx_hold -= dt;
        if (wx_hold <= 0) { wx_go(wx_pick(), 20); wx_hold = WX_HOLD[sk[SK_WCHANGE]] * (0.6f + 0.8f * srand01()); }
    }
    float k = wx_k * wx_k * (3 - 2 * wx_k);
    const WxP *a = &WX[wx_from], *b = &WX[wx_to];
    wx.cloud = lerpf(a->cloud, b->cloud, k); wx.gray = lerpf(a->gray, b->gray, k); wx.light = lerpf(a->light, b->light, k);
    wx.fog1 = lerpf(a->fog1, b->fog1, k); wx.rain = lerpf(a->rain, b->rain, k); wx.snow = lerpf(a->snow, b->snow, k); wx.fogwhite = lerpf(a->fogwhite, b->fogwhite, k);
    snow_cover += (wx.snow - snow_cover) * fminf(1, dt / (wx.snow > snow_cover ? 30 : 60));
    if (bolt_f > 0) bolt_f = fmaxf(0, bolt_f - dt * 4);
    if (time_runs && wx.rain > 1.2f && srand01() < dt * 0.12f) bolt_f = 1;
}

