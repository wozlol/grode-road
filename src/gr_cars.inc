// Saved Cars: any car you drive, garage or store, kept as a design to drive, copy, download and share. A design is a row of small numbers and
// nothing else: which car, its paint, wheels, pattern and tuning. A file from someone else must have the right first line and exactly that many
// numbers, each inside its own range, or it is turned away whole. No words from a file are ever shown, and nothing in it is ever run.
// A store car made from a design is free to drive but is not in Collection, so it can never be sold.
#define CF_HEAD "Grode Road Car File 1"
#define SC_MAX 48
enum { SC_STORE, SC_KIND, SC_VAR, SC_LOOK, SC_PAINT, SC_RIM, SC_WING, SC_STRIPE, SC_PAT, SC_PATC, SC_LIGHTS, SC_TEX1, SC_TEX2, SC_PRESET, SC_TUNE, SC_N = SC_TUNE + TU_N };
typedef struct { int32_t v[SC_N]; } SCar;
static SCar sc_car[SC_MAX];
static int sc_n, sc_row, sc_act = -1, sc_sure;   // sc_act: the row of the list of things to do with one car, -1 the list of cars
static bool sc_loaded;
static char sc_msg[64];
#ifdef __EMSCRIPTEN__
#define SC_WEB 1
#else
#define SC_WEB 0
#endif
enum { SA_DRIVE, SA_COPY, SA_OVER, SA_FILE, SA_DEL, SA_N };
static void cf_write(int n, const char *txt);   // a car file out, and car files in
static void cf_read(void);
static int sc_top(const SCar *c, int i) {   // the biggest each number may be
    switch (i) {
    case SC_STORE: case SC_LIGHTS: return 1;
    case SC_KIND: return c->v[SC_STORE] ? V_KINDS - 1 : 3;
    case SC_VAR: return 255;
    case SC_LOOK: return c->v[SC_STORE] ? CAR_FREE_MAX : 0;
    case SC_PAINT: return c->v[SC_STORE] ? 24 : 23;
    case SC_RIM: return c->v[SC_STORE] ? 6 : 5;
    case SC_WING: return 2;
    case SC_STRIPE: return 5;
    case SC_PAT: return 18;
    case SC_PATC: return 23;
    case SC_TEX1: case SC_TEX2: return 65535;
    case SC_PRESET: return NPRESET;
    default: return i - SC_TUNE < TU_N ? TU_COUNT[i - SC_TUNE] - 1 : 0;
    }
}
static bool sc_parse(const char *p, SCar *out) {
    SCar c;
    memset(&c, 0, sizeof c);
    for (int i = 0; i < SC_N; i++) {
        long v = 0; int d = 0;
        while (*p == ' ') p++;
        for (; *p >= '0' && *p <= '9' && d < 6; p++, d++) v = v * 10 + (*p - '0');
        if (!d || v > sc_top(&c, i) || (*p != ' ' && *p != 0 && *p != '\n')) return false;
        c.v[i] = (int32_t)v;
    }
    while (*p == ' ') p++;
    if (*p && *p != '\n') return false;
    if (c.v[SC_LOOK] > car_free_n[c.v[SC_KIND]] && c.v[SC_STORE]) c.v[SC_LOOK] = 0;
    *out = c;
    return true;
}
static int sc_line(const SCar *c, char *b, int cap) {
    int o = 0;
    for (int i = 0; i < SC_N && o < cap - 8; i++) o += snprintf(b + o, (size_t)(cap - o), i ? " %d" : "%d", (int)c->v[i]);
    return o;
}
static bool sc_file(const char *t, SCar *out) {   // a whole car file: its first line, then the numbers, then nothing but empty space
    size_t h = strlen(CF_HEAD);
    if (strlen(t) > 1024 || strncmp(t, CF_HEAD, h) || (t[h] != '\n' && t[h] != '\r')) return false;
    char b[1100]; int o = 0;
    for (const char *p = t + h; *p; p++) b[o++] = *p == '\r' || *p == '\n' || *p == '\t' ? ' ' : *p;
    b[o] = 0;
    return sc_parse(b, out);
}
static void sc_save(void) {
    static char b[SC_MAX * 160]; int o = 0;
    b[0] = 0;
    for (int i = 0; i < sc_n; i++) { o += sc_line(&sc_car[i], b + o, (int)sizeof b - o - 2); b[o++] = '\n'; b[o] = 0; }
    blob_save("cars", b);
}
static void sc_load(void) {
    if (sc_loaded) return;
    sc_loaded = true; sc_n = 0;
    char *s = blob_load("cars");
    if (!s) return;
    for (char *l = strtok(s, "\r\n"); l && sc_n < SC_MAX; l = strtok(NULL, "\r\n")) if (sc_parse(l, &sc_car[sc_n])) sc_n++;
    free(s);
}
static SCar sc_now(void) {   // the car being driven, as a design
    SCar c; memset(&c, 0, sizeof c);
    const Item *it = drive_item();
    if (it) {
        uint32_t tx = item_txid(it);
        c.v[SC_STORE] = 1; c.v[SC_KIND] = (it->type - IT_CAR) % V_KINDS; c.v[SC_VAR] = it->var; c.v[SC_LOOK] = it->look; c.v[SC_PAINT] = it->paint; c.v[SC_RIM] = it->rim;
        c.v[SC_PAT] = it->pat; c.v[SC_PATC] = it->patc; c.v[SC_LIGHTS] = it->lights; c.v[SC_TEX1] = (int32_t)(tx >> 16); c.v[SC_TEX2] = (int32_t)(tx & 65535);
    } else { c.v[SC_KIND] = spec.model; c.v[SC_PAINT] = spec.paint; c.v[SC_RIM] = spec.rim; c.v[SC_WING] = spec.wing; c.v[SC_STRIPE] = spec.stripe; c.v[SC_PAT] = spec_pat; c.v[SC_PATC] = spec_patc; }
    c.v[SC_PRESET] = tune_preset;
    for (int i = 0; i < TU_N; i++) c.v[SC_TUNE + i] = tune[i];
    for (int i = 0; i < SC_N; i++) { int t = sc_top(&c, i); if (c.v[i] < 0 || c.v[i] > t) c.v[i] = 0; }
    return c;
}
static void sc_item(const SCar *c, Item *it) {
    memset(it, 0, sizeof *it);
    it->type = (uint8_t)(IT_CAR + c->v[SC_KIND]); it->cat = CT_CARS; it->var = (uint8_t)c->v[SC_VAR]; it->look = (uint8_t)c->v[SC_LOOK]; it->paint = (uint8_t)c->v[SC_PAINT]; it->rim = (uint8_t)c->v[SC_RIM];
    it->pat = (uint8_t)c->v[SC_PAT]; it->patc = (uint8_t)c->v[SC_PATC]; it->lights = (uint8_t)c->v[SC_LIGHTS]; it->tex = (uint32_t)c->v[SC_TEX1] << 16 | (uint32_t)c->v[SC_TEX2];
    item_name(it);
}
static void design_save(void) {   // the store car being driven from a design goes with the other settings, so a saved game holds it too
    SCar c = sc_now(); char k[12];
    for (int i = 0; i < SC_TUNE; i++) { snprintf(k, sizeof k, "gr_sd%d", i); settings_set(k, c.v[i]); }
}
static bool design_load(void) {
    SCar c; char k[12];
    memset(&c, 0, sizeof c);
    for (int i = 0; i < SC_TUNE; i++) { snprintf(k, sizeof k, "gr_sd%d", i); c.v[i] = settings_get(k, -1); if (c.v[i] < 0 || c.v[i] > sc_top(&c, i)) return false; }
    if (!c.v[SC_STORE]) return false;
    if (c.v[SC_LOOK] > car_free_n[c.v[SC_KIND]]) c.v[SC_LOOK] = 0;
    sc_item(&c, &design_it);
    return true;
}
static void sc_drive(const SCar *c) {
    for (int i = 0; i < TU_N; i++) tune[i] = c->v[SC_TUNE + i];
    tune_preset = c->v[SC_PRESET]; tune_apply(); tune_save();
    if (c->v[SC_STORE]) { sc_item(c, &design_it); drive_set(-2); design_save(); }
    else {
        spec.model = c->v[SC_KIND]; spec.paint = c->v[SC_PAINT]; spec.rim = c->v[SC_RIM]; spec.wing = c->v[SC_WING]; spec.stripe = c->v[SC_STRIPE];
        spec_pat = c->v[SC_PAT]; spec_patc = c->v[SC_PATC]; settings_set("gr_pat", spec_pat); settings_set("gr_patc", spec_patc);
        spec_save(); drive_set(-1);
    }
}
static void sc_name(int i, char *b, size_t n) {   // its own look says what it is called
    const SCar *c = &sc_car[i];
    const char *car = c->v[SC_STORE] ? VK_NAME[c->v[SC_KIND]] : CAR_NAME[c->v[SC_KIND]];
    int p = c->v[SC_PAINT] - (c->v[SC_STORE] ? 1 : 0);
    if (p < 0 || !strncmp(car, PAINT_NAME[p % 24], strlen(PAINT_NAME[p % 24]))) snprintf(b, n, "%d. %s", i + 1, car); else snprintf(b, n, "%d. %s %s", i + 1, PAINT_NAME[p % 24], car);
}
static bool sc_add(const SCar *c) {
    sc_load();
    if (sc_n >= SC_MAX) { snprintf(sc_msg, sizeof sc_msg, "All %d Places Are Full", SC_MAX); return false; }
    sc_car[sc_n++] = *c; sc_save();
    return true;
}
static void sc_take(const char *t) {   // a file that came in
    SCar c; char nm[48];
    if (!sc_file(t, &c)) { snprintf(sc_msg, sizeof sc_msg, "That File Is Not a Car"); return; }
    if (sc_add(&c)) { sc_name(sc_n - 1, nm, sizeof nm); snprintf(sc_msg, sizeof sc_msg, "Added %s", nm); sc_row = 2 + sc_n - 1; }
}
static void sc_open(void) { sc_load(); sc_row = 0; sc_act = -1; sc_sure = 0; sc_msg[0] = 0; state = ST_CARS; }
static void cars_key(uint16_t c) {
    int rows = 2 + sc_n, i = sc_row - 2;
    char nm[48];
    if (sc_act >= 0) {
        if (c == K_UP) { sc_act = (sc_act + SA_N - 1) % SA_N; sc_sure = 0; }
        else if (c == K_DOWN) { sc_act = (sc_act + 1) % SA_N; sc_sure = 0; }
        else if (c == K_ESC || c == K_M || c == K_LEFT) { sc_act = -1; sc_sure = 0; }
        else if (c == K_ENTER || c == K_RIGHT) {
            sc_name(i, nm, sizeof nm);
            switch (sc_act) {
            case SA_DRIVE: sc_drive(&sc_car[i]); snprintf(sc_msg, sizeof sc_msg, "Driving %s", nm); sc_act = -1; break;
            case SA_COPY: { SCar k = sc_car[i]; if (sc_add(&k)) { sc_row = 2 + sc_n - 1; snprintf(sc_msg, sizeof sc_msg, "Copied %s", nm); } sc_act = -1; break; }
            case SA_OVER: sc_car[i] = sc_now(); sc_save(); sc_name(i, nm, sizeof nm); snprintf(sc_msg, sizeof sc_msg, "Saved %s", nm); sc_act = -1; break;
            case SA_FILE: { char b[256]; int o = snprintf(b, sizeof b, "%s\n", CF_HEAD); o += sc_line(&sc_car[i], b + o, (int)sizeof b - o - 2); b[o++] = '\n'; b[o] = 0; cf_write(i + 1, b); sc_act = -1; break; }
            case SA_DEL:
                if (!sc_sure) { sc_sure = 1; break; }   // asks once
                memmove(&sc_car[i], &sc_car[i + 1], sizeof sc_car[0] * (size_t)(sc_n - i - 1)); sc_n--; sc_save();
                snprintf(sc_msg, sizeof sc_msg, "Deleted %s", nm); sc_act = -1; sc_sure = 0; if (sc_row >= 2 + sc_n) sc_row = 1 + sc_n; break;
            }
        }
        return;
    }
    if (c == K_UP) sc_row = (sc_row + rows - 1) % rows;
    else if (c == K_DOWN) sc_row = (sc_row + 1) % rows;
    else if (c == K_ESC || c == K_M || c == K_LEFT) state = (state_t)page_back;
    else if (c == K_ENTER || c == K_RIGHT) {
        if (sc_row == 0) { SCar k = sc_now(); if (sc_add(&k)) { sc_name(sc_n - 1, nm, sizeof nm); snprintf(sc_msg, sizeof sc_msg, "Saved %s", nm); } }
        else if (sc_row == 1) cf_read();
        else { sc_act = 0; sc_msg[0] = 0; }
    }
}
static void sc_chips(const SCar *c, int x, int y) {   // its paint and its pattern color
    int p = c->v[SC_PAINT] - (c->v[SC_STORE] ? 1 : 0);
    if (p >= 0) { rgb_t q = PAINT[p % 24]; fill_rect(x, y, x + 9, y + 8, rgb565(CR(q), CG(q), CB(q))); }
    if (c->v[SC_PAT]) { rgb_t q = PAINT[c->v[SC_PATC] % 24]; fill_rect(x + 11, y, x + 20, y + 8, rgb565(CR(q), CG(q), CB(q))); }
}
static void row_cars(int r, int x0, int x1, int y, bool on) {
    char b[48];
    uint16_t col = on ? GOLD : WHITE;
    if (r == 0) { text(F0, "Save This Car", x0, y + 1, col); return; }
    if (r == 1) { text(F0, SC_WEB ? "Upload a Car" : "Add Cars From Files", x0, y + 1, col); return; }
    sc_name(r - 2, b, sizeof b); text(F0, b, x0, y + 1, col);
    sc_chips(&sc_car[r - 2], x1 - 21, y + 2);
}
static void draw_cars(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Saved Cars", RW / 2, 4, GOLD);
    char b[64];
    if (sc_act >= 0) {
        static const char *const AN[SA_N] = {"Drive", "Copy", "Save This Car Over It", SC_WEB ? "Download" : "Save to a File", "Delete"};
        const SCar *c = &sc_car[sc_row - 2];
        sc_name(sc_row - 2, b, sizeof b); text_c(F0, b, RW / 2, 26, WHITE);
        snprintf(b, sizeof b, "%s, %s", PAT_NAME[c->v[SC_PAT]], PRESET_NAME[c->v[SC_PRESET]]); if (!c->v[SC_PAT]) snprintf(b, sizeof b, "%s", PRESET_NAME[c->v[SC_PRESET]]);
        text_c(F0, b, RW / 2, 38, DIM); sc_chips(c, RW / 2 - 10, 52);
        for (int i = 0; i < SA_N; i++) text_c(F0, i == SA_DEL && sc_sure && sc_act == i ? "Delete for Good" : AN[i], RW / 2, 74 + i * 16, i == sc_act ? GOLD : WHITE);
        return;
    }
    list_rows(2 + sc_n, sc_row, 20, RW - 20, 26, (RH - 26 - 34) / 12, row_cars);
    if (sc_msg[0]) text_c(F0, sc_msg, RW / 2, RH - 26, rgb565(150, 230, 150));
    text_c(F0, SC_WEB ? "Cars stay in this browser. Download one to keep or share it." : "Car files are in the cars folder.", RW / 2, RH - 13, DIM);
}
